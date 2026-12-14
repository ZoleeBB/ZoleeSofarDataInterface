#include <Arduino.h>
#include <WiFi.h>
#include <USB.h>
#include <USBCDC.h>
#include <tusb.h>
#include "rtu_rx.h"
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <DNSServer.h>
#include <time.h>
#include "settings.h"
#include "ota.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "protocol.h"
#include "soc.h"
#if __has_include("local_config.h")
#include "local_config.h"
#else
#include "local_config.example.h"
#endif
namespace {
constexpr uint8_t UNIT=1;
constexpr int SDA_PIN=5, SCL_PIN=6; // XIAO D4, D5; native USB uses GPIO19/20
constexpr uint16_t PORT=13031;
USBCDC rtu(0);
bool usbReady=false;
bool usbMounted(){return usbReady&&tud_mounted();}
bool usbOpen(){return usbMounted()&&tud_cdc_n_connected(0);}
WebServer web(8095);
WiFiServer tcp(PORT);
Preferences prefs,settingsStore;
Settings cfg{},candidate{};
bool configured=false,configReady=false,provisioning=false,trying=false,configFault=false;
WebServer portal(80);DNSServer dns;
uint32_t tryStart=0,rebootAt=0;
String setupToken,setupMessage,otaResult="Nincs frissites";
ImageWriter uploaded;bool uploadOK=false,uploadAuthorized=false;String uploadSHA;uint32_t uploadAt=0;
bool updateRequested=false,ntpStarted=false;
uint32_t lastAutoDay=0;
z::Soc soc;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
bool displayReady=false, online=false, services=false, storageReady=false;
uint32_t lastPoll=0,lastOLED=0,lastReconnect=0,lastBusOK=0,lastExchangeEnd=0,cacheAt=0;
bool hasBusOK=false;
z::Block cached{};
bool cacheValid=false;
IPAddress configuredIP,mask,allowed,allowed2,allowed3;
uint32_t successful=0, failed=0;
const char* VERSION=FW_VERSION;
bool maintenance();
bool commissioned(){return configured&&cfg.uart!=0;}
bool writeEnabled(){return USB_WRITE_TESTED && commissioned() && cfg.writes && storageReady && !soc.locked() && !maintenance();}
bool lan(IPAddress ip){
 if(!online||!privateIP(ip)||ip==configuredIP)return false;
 for(int i=0;i<4;i++)if((ip[i]&mask[i])!=(configuredIP[i]&mask[i]))return false;
 return true;
}
bool maintenance(){return rebootAt||uploaded.busy()||updateRequested;}
bool safeOTA(){return storageReady&&!soc.busy()&&!soc.locked()&&!prefs.isKey("pending")&&!maintenance();}

bool auth(){
 if(!lan(web.client().remoteIP())||strlen(cfg.token)<32){web.send(403,"text/plain","Forbidden");return false;}
 String s=web.header("Authorization"),wanted=String("Bearer ")+cfg.token;
 if(s.length()!=wanted.length()){web.send(401,"text/plain","Unauthorized");return false;}
 unsigned diff=0;for(size_t i=0;i<s.length();i++)diff|=s[i]^wanted[i];
 if(diff){web.send(401,"text/plain","Unauthorized");return false;}return true;
}
void json(int code,const String& body){web.sendHeader("Cache-Control","no-store");web.send(code,"application/json",body);}
class Bus {
public:
 uint32_t now()const{return millis();}
 // One transaction at a time, native USB CDC device. The inverter is the USB host.
 size_t exchange(const uint8_t* req,size_t len,uint8_t* out,uint32_t timeout,bool& sent,bool& invalid){
  sent=false;invalid=false;
  if(!commissioned()||!usbOpen()||len<8)return 0;
  if(req[1]!=3&&req[1]!=4&&(!USB_WRITE_TESTED||req[1]!=16)){invalid=true;return 0;}
  while(uint32_t(millis()-lastExchangeEnd)<40)delay(1);
  uint32_t quiet=millis(),start=quiet;
  while(uint32_t(millis()-quiet)<40){
   while(rtu.available()){rtu.read();quiet=millis();if(uint32_t(quiet-start)>250){invalid=true;return 0;}}
   if(!usbOpen()||uint32_t(millis()-start)>250){invalid=true;return 0;}delay(1);
  }
  if(!usbOpen()||rtu.write(req,len)!=len){invalid=true;lastExchangeEnd=millis();return 0;}
  sent=true;z::RtuRx frame(out,req[0],req[1],z::be(req+4));start=millis();uint32_t last=start;
  while(uint32_t(millis()-start)<timeout){
   if(!usbOpen()){invalid=true;break;}
   while(rtu.available()){
    int byte=rtu.read();if(byte<0)break;
    frame.push(uint8_t(byte));last=millis();
    if(frame.invalid)break;
   }
   if(frame.invalid){invalid=true;break;}
   if(frame.complete()&&uint32_t(millis()-last)>=40){invalid=!frame.valid();lastExchangeEnd=millis();return frame.n;}
   delay(1);
  }
  invalid=invalid||frame.n!=0;lastExchangeEnd=millis();return frame.n;
 }
 uint8_t readRegs(uint8_t fc,uint16_t start,uint16_t count,uint16_t* out){
  if(!commissioned()||!usbOpen())return 10;
  uint8_t q[8],r[256];bool sent,invalid;
  auto l=z::readFrame(q,UNIT,fc,start,count);
  auto n=exchange(q,l,r,3000,sent,invalid);
  if(!invalid&&sent&&z::readResponse(r,n,UNIT,fc,count,out)){
   successful++;hasBusOK=true;lastBusOK=millis();return 0;
  }
  failed++;uint8_t ex=invalid?0:z::exception(r,n,UNIT,fc);return ex?ex:11;
 }
 bool read(z::Block& b){bool ok=readRegs(3,z::START,z::N,b.data())==0;cacheValid=ok;if(ok){cached=b;cacheAt=millis();}return ok;}
 int write(const z::Block& b){
  if(!USB_WRITE_TESTED||!commissioned()||!cfg.writes||!storageReady)return -1;
  cacheValid=false;uint8_t q[64],r[256];bool sent,invalid;
  size_t n=exchange(q,z::writeFrame(q,UNIT,b),r,15000,sent,invalid);
  if(!sent||invalid)return -1;
  if(!n)return 0;
  return z::writeAck(r,n,UNIT)?1:-1;
 }
} bus;
struct Receipt {z::Journal record;uint8_t applied;};
class Store {
public:
 bool save(const z::Journal& j){
  if(!storageReady||prefs.isKey("pending"))return false;
  if(prefs.putBytes("pending",&j,sizeof j)!=sizeof j)return false;
  z::Journal check{};
  return prefs.getBytes("pending",&check,sizeof check)==sizeof check&&check.valid(UNIT,Z_BATTERY_ID)&&check.before==j.before&&check.expected==j.expected;
 }
 bool finish(const z::Journal& j,bool applied){
  if(!storageReady||!prefs.isKey("pending"))return false;
  Receipt rec{};rec.record=j;rec.applied=applied;
  if(prefs.putBytes("last",&rec,sizeof rec)!=sizeof rec)return false;
  Receipt check{};if(prefs.getBytes("last",&check,sizeof check)!=sizeof check||!check.record.valid(UNIT,Z_BATTERY_ID)||check.record.expected!=j.expected||check.record.before!=j.before||check.applied!=rec.applied)return false;
  return prefs.remove("pending");
 }
} journal;
String blockJson(const z::Block& b){
 String s="[";for(size_t i=0;i<z::N;i++){if(i)s+=",";s+=String(b[i]);}s+="]";return s;
}
String state(){
 String s="{\"version\":\"";s+=VERSION;s+="\",\"uart_confirmed\":";s+=commissioned()?"true":"false";
 s+=",\"transport\":\"usb_cdc\",\"usb_mounted\":";s+=usbMounted()?"true":"false";s+=",\"usb_open\":";s+=usbOpen()?"true":"false";s+=",\"usb_confirmed\":";s+=commissioned()?"true":"false";
 s+=",\"writes_enabled\":";s+=writeEnabled()?"true":"false";s+=",\"pending\":";s+=(soc.busy()||soc.locked())?"true":"false";
 s+=",\"locked\":";s+=soc.locked()?"true":"false";s+=",\"result\":\"";s+=soc.result;s+="\"";
 s+=",\"uptime\":";s+=String(millis()/1000);
 s+=",\"ok\":";s+=String(successful);s+=",\"errors\":";s+=String(failed);
 if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){s+=",\"soc\":";s+=String(100-cached[z::DI]);s+=",\"dod\":";s+=String(cached[z::DI]);s+=",\"eod\":";s+=String(cached[z::EI]);}else s+=",\"soc\":null,\"dod\":null";
 s+=",\"fresh\":";s+=(cacheValid&&uint32_t(millis()-cacheAt)<15000)?"true":"false";s+="}";return s;
}
#include "ui.h"
void setupHTTP(){
 const char* headers[]={"Authorization"};web.collectHeaders(headers,1);
 web.on("/",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}web.send_P(200,"text/html",PAGE);});
 web.on("/healthz",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}json(200,String("{\"version\":\"")+VERSION+"\"}");});
 web.on("/api/status",HTTP_GET,[]{if(!auth())return;json(200,state());});
 web.on("/api/inspect",HTTP_GET,[]{if(!auth())return;if(soc.busy()||maintenance()){json(409,"{\"error\":\"busy\"}");return;}
  z::Block b;if(!bus.read(b)){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  lastPoll=millis();json(200,String("{\"start\":4164,\"registers\":")+blockJson(b)+"}");});
 web.on("/api/usb/probe",HTTP_GET,[]{if(!auth())return;if(soc.busy()||maintenance()){json(409,"{\"error\":\"busy\"}");return;}
  uint16_t v[29];if(bus.readRegs(3,0x0440,29,v)!=0){json(503,state());return;}
  String result="{\"start\":1088,\"registers\":[";for(size_t i=0;i<29;i++){if(i)result+=",";result+=String(v[i]);}json(200,result+"]}");});
 web.on("/api/logs",HTTP_GET,[]{if(!auth())return;String s="{\"state\":"+state();
  if(storageReady&&prefs.isKey("pending")){z::Journal j;if(prefs.getBytes("pending",&j,sizeof j)==sizeof j&&j.valid(UNIT,Z_BATTERY_ID)){s+=",\"before\":"+blockJson(j.before)+",\"expected\":"+blockJson(j.expected);}else s+=",\"journal_error\":true";}
  Receipt rec{};if(storageReady&&prefs.getBytesLength("last")==sizeof rec&&prefs.getBytes("last",&rec,sizeof rec)==sizeof rec&&rec.record.valid(UNIT,Z_BATTERY_ID)){s+=",\"last_expected\":"+blockJson(rec.record.expected);s+=",\"last_before\":"+blockJson(rec.record.before);s+=",\"last_applied\":";s+=rec.applied?"true":"false";}
  json(200,s+"}");});
 web.on("/api/soc",HTTP_POST,[]{if(!auth())return;int v;String val=web.arg("value");
  if(!z::socText(val.c_str(),v)){json(400,"{\"error\":\"integer 10..99 required\"}");return;}
  if(!writeEnabled()||!soc.enqueue(v,millis())){json(409,state());return;}json(202,state());});
 web.on("/api/review/reconcile",HTTP_POST,[]{if(!auth())return;
  if(maintenance()||web.arg("confirmed")!="true"||!storageReady||!commissioned()||!soc.j.valid(UNIT,Z_BATTERY_ID)||!soc.reconcile(millis())){json(409,state());return;}json(202,state());});
 web.on("/api/clock",HTTP_GET,[]{if(!auth())return;if(soc.busy()||maintenance()){json(409,"{\"error\":\"busy\"}");return;}
  uint16_t v[6];if(bus.readRegs(3,0x042C,6,v)!=0){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  char b[96];snprintf(b,sizeof b,"{\"rtc_raw\":[%u,%u,%u,%u,%u,%u]}",unsigned(v[0]),unsigned(v[1]),unsigned(v[2]),unsigned(v[3]),unsigned(v[4]),unsigned(v[5]));json(200,b);});
 web.on("/api/settings",HTTP_GET,[]{if(!auth())return;
 String s="{\"ip\":\""+String(cfg.ip)+"\",\"client1\":\""+cfg.clients[0]+"\",\"client2\":\""+cfg.clients[1]+"\",\"client3\":\""+cfg.clients[2]+"\",\"host\":\""+cfg.updateHost+"\",\"port\":"+String(cfg.updatePort)+",\"ntp\":\""+cfg.ntp+"\",\"auto\":"+String(cfg.autoUpdate)+",\"uart\":"+String(cfg.uart)+",\"writes\":"+String(cfg.writes)+",\"brightness\":"+String(cfg.contrast)+",\"key_set\":"+String(*cfg.updateKey?"true":"false")+"}";
 json(200,s);});
 web.on("/api/settings",HTTP_POST,[]{if(!auth())return;if(!safeOTA()){json(409,"{\"error\":\"busy or locked\"}");return;}
  Settings c=cfg;uint32_t port,contrast;
  if(!copyField(c.ip,web.arg("ip"))||!copyField(c.clients[0],web.arg("client1"))||!copyField(c.clients[1],web.arg("client2"))||!copyField(c.clients[2],web.arg("client3"))||!copyField(c.updateHost,web.arg("host"))||!copyField(c.ntp,web.arg("ntp"))||!number(web.arg("port"),port)||port<1||port>65535||!number(web.arg("brightness"),contrast)||contrast>255||(*web.arg("key").c_str()&&!copyField(c.updateKey,web.arg("key")))){json(400,"{\"error\":\"invalid settings\"}");return;}
  c.updatePort=port;c.contrast=contrast;c.autoUpdate=web.arg("auto")=="1";c.uart=web.arg("uart")=="1";c.writes=web.arg("writes")=="1";
  if(c.writes&&!USB_WRITE_TESTED){json(400,"{\"error\":\"read-only USB test firmware\"}");return;}
  if((c.uart&&!cfg.uart&&web.arg("hardware")!="YES")||(c.writes&&!cfg.writes&&web.arg("profile")!="YES")){json(400,"{\"error\":\"commissioning confirmation required\"}");return;}
  IPAddress ip;for(const char* x:{c.updateHost,c.ntp,c.clients[0],c.clients[1],c.clients[2]})if(*x&&(!localIP(x,ip)||!lan(ip))){json(400,"{\"error\":\"local subnet only\"}");return;}
  if(!saveSettings(settingsStore,c)){json(400,"{\"error\":\"settings invalid or save failed\"}");return;}
  json(200,"{\"result\":\"saved; rebooting\"}");rebootAt=millis()+1500;
 });
 web.on("/api/ota/status",HTTP_GET,[]{if(!auth())return;web.send(200,"text/plain",otaResult);});
 web.on("/api/ota/check",HTTP_POST,[]{if(!auth())return;if(!safeOTA()||!*cfg.updateHost||!*cfg.updateKey){web.send(409,"text/plain","Busy, locked or update source not configured");return;}updateRequested=true;otaResult="Ellenorzes sorban";web.send(202,"text/plain",otaResult);});
 web.on("/api/ota/upload",HTTP_POST,[]{
  if(!auth()){uploaded.abort();return;}
  if(!uploadAuthorized||!uploadOK||!uploaded.finish(uploadSHA)){uploaded.abort();web.send(400,"text/plain","OTA rejected: size, hash, busy or invalid image");uploadOK=uploadAuthorized=false;return;}
  uploadOK=uploadAuthorized=false;otaResult="Fajl telepitve";web.send(200,"text/plain","OK; restarting");rebootAt=millis()+1500;
 },[]{
  HTTPUpload& u=web.upload();
  if(u.status==UPLOAD_FILE_START){
   uploaded.abort();uploadAuthorized=false;uploadOK=false;
   uint32_t size;String header=web.header("Authorization");
   uploadSHA=web.arg("sha256");
   if(lan(web.client().remoteIP())&&sameSecret(header,String("Bearer ")+cfg.token)&&safeOTA()&&hexString(uploadSHA.c_str(),64)&&number(web.arg("size"),size)&&u.filename.endsWith(".bin")){
    uploadAuthorized=true;uploadAt=millis();uploadOK=uploaded.begin(size);}
  }else if(u.status==UPLOAD_FILE_WRITE){uploadAt=millis();if(uploadOK)uploadOK=uploaded.write(u.buf,u.currentSize);}
  else if(u.status==UPLOAD_FILE_ABORTED){uploaded.abort();uploadAuthorized=uploadOK=false;}
 });
 web.on("/api/wifi/reset",HTTP_POST,[]{if(!auth())return;if(!safeOTA()||web.arg("confirm")!="YES"){web.send(409);return;}if(!settingsStore.remove("config")){web.send(500);return;}web.send(200,"text/plain","Setup AP after reboot");rebootAt=millis()+1500;});
 web.onNotFound([]{web.send(404,"text/plain","Not found");});
}
struct Client {WiFiClient conn;uint8_t b[260];size_t n=0;uint32_t start=0,last=0;};
Client clients[3];
void reset(Client& c){c.conn.stop();c.n=0;c.start=c.last=0;}
void serve(Client& c,size_t n){
 z::Request r{};uint8_t out[260];uint16_t values[125];
 auto err=z::parse(c.b,n,r,UNIT);
 if(err==z::Error::OK){
  if(soc.busy()||maintenance())err=z::Error::Busy;
  else err=static_cast<z::Error>(bus.readRegs(r.fc,r.start,r.count,values));
 }
 z::put(out,r.tid);z::put(out+2,0);out[6]=r.unit;
 size_t len;
 if(err!=z::Error::OK){z::put(out+4,3);out[7]=r.fc|0x80;out[8]=uint8_t(err);len=9;}
 else {z::put(out+4,3+2*r.count);out[7]=r.fc;out[8]=2*r.count;for(size_t i=0;i<r.count;i++)z::put(out+9+2*i,values[i]);len=9+2*r.count;}
 if(c.conn.write(out,len)!=len)reset(c);
}
void pollTCP(){
 WiFiClient in=tcp.available();
 if(in){bool accepted=false;if(!maintenance()&&(in.remoteIP()==allowed||in.remoteIP()==allowed2||in.remoteIP()==allowed3)&&lan(in.remoteIP()))for(auto &c:clients)if(!c.conn||!c.conn.connected()){reset(c);c.conn=in;c.conn.setNoDelay(true);c.last=millis();accepted=true;break;}if(!accepted)in.stop();}
 for(auto &c:clients){
  if(!c.conn||!c.conn.connected()){reset(c);continue;}
  uint32_t now=millis();
  if(uint32_t(now-c.last)>30000||(c.n&&uint32_t(now-c.start)>2000)){reset(c);continue;}
  // Process at most one frame per client per loop, leaving pipelined bytes in TCP buffer.
  while(c.conn.available()&&c.n<sizeof c.b){
   if(!c.n)c.start=millis();
   int x=c.conn.read();if(x<0)break;c.b[c.n++]=uint8_t(x);c.last=millis();
   if(c.n>=6){size_t len=z::be(c.b+4);if(z::be(c.b+2)!=0||len<2||len>254){reset(c);break;}
    if(c.n==len+6){serve(c,c.n);c.n=0;c.last=millis();break;}}
  }
 }
}
void display(){
 if(!displayReady)return;
 oled.clearDisplay();oled.setTextSize(1);oled.setTextColor(SSD1306_WHITE);oled.setCursor(0,0);
 oled.println("ZOLEE SOFAR");
 if(provisioning){oled.println("WiFi SETUP");oled.println(WiFi.softAPSSID());oled.println("192.168.4.1");oled.println(trying?"Connecting...":"Open setup");}
 else if(configFault){oled.println("CONFIG ERROR");oled.println("USB service");}
 else if((millis()/5000)%3==0){oled.println("WiFi");oled.println(cfg.ssid);oled.println(online?WiFi.localIP().toString():String("Offline"));if(online){oled.print("RSSI ");oled.println(WiFi.RSSI());}oled.println(online?"Modbus TCP 13031":"Reconnecting");}
 else if((millis()/5000)%3==1){oled.print("USB: ");oled.println(!usbMounted()?"NO HOST":!usbOpen()?"NO DTR":!commissioned()?"DISABLED":hasBusOK&&millis()-lastBusOK<15000?"OK":"NO DATA");
 oled.print("Min SOC: ");if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){oled.print(100-cached[z::DI]);oled.println("%");}else oled.println("--");
 oled.println(soc.locked()?"WRITE LOCKED":soc.busy()?"WORKING":writeEnabled()?"SOC enabled":"READ ONLY");oled.print("OK ");oled.print(successful);oled.print(" ERR ");oled.println(failed);}
 else {oled.println(VERSION);oled.print("Up ");oled.print(millis()/1000);oled.println(" s");oled.println(otaResult.substring(0,42));}
 oled.display();
}
bool connectWiFi(const Settings& c,bool keepAP){
 WiFi.persistent(false);WiFi.mode(keepAP?WIFI_AP_STA:WIFI_STA);WiFi.setAutoReconnect(!keepAP);
 IPAddress a;if(*c.ip){if(!localIP(c.ip,a)||!WiFi.config(a,IPAddress(0,0,0,0),IPAddress(255,255,255,0),IPAddress(0,0,0,0),IPAddress(0,0,0,0)))return false;}
 else if(!WiFi.config(INADDR_NONE,INADDR_NONE,INADDR_NONE))return false;
 WiFi.begin(c.ssid,c.pass);return true;
}
bool portalClient(){return provisioning&&portal.client().localIP()==WiFi.softAPIP()&&portal.client().remoteIP()[0]==192&&portal.client().remoteIP()[1]==168&&portal.client().remoteIP()[2]==4;}
void setupPortal(){
 WiFi.persistent(false);WiFi.mode(WIFI_AP);WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
 String name="Zolee-Sofar-"+String(uint32_t(ESP.getEfuseMac()&0xffffff),HEX);
 if(!WiFi.softAP(name.c_str(),nullptr,1,0,1)){configFault=true;return;}
 provisioning=true;setupToken=randomToken();dns.start(53,"*",IPAddress(192,168,4,1));
 portal.on("/",HTTP_GET,[]{if(!portalClient()){portal.send(403);return;}String page=FPSTR(SETUP_PAGE);page.replace("%%TOKEN%%",setupToken);portal.sendHeader("Cache-Control","no-store");portal.send(200,"text/html",page);});
 portal.on("/setup",HTTP_POST,[]{if(!portalClient()){portal.send(403);return;}if(trying||rebootAt){portal.send(409);return;}
  Settings c{};if(!copyField(c.ssid,portal.arg("ssid"))||!copyField(c.pass,portal.arg("pass"))||!copyField(c.token,setupToken)||!copyField(c.ip,portal.arg("ip"))||!copyField(c.clients[0],portal.arg("client"))||!validSettings(c)){portal.send(400,"text/plain","Hibas beallitas");return;}
  candidate=c;trying=connectWiFi(candidate,true);tryStart=millis();setupMessage=trying?"Csatlakozas...":"Beallitasi hiba";portal.send(trying?202:400,"text/plain",setupMessage);
 });
 portal.on("/setup/status",HTTP_GET,[]{if(!portalClient()){portal.send(403);return;}portal.send(200,"text/plain",setupMessage);});
 portal.onNotFound([]{if(!portalClient()){portal.send(403);return;}portal.sendHeader("Location","http://192.168.4.1/");portal.send(302);});portal.begin();
}
void tickPortal(){
 dns.processNextRequest();portal.handleClient();
 if(trying){
  if(WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP())){
   if(saveSettings(settingsStore,candidate)){setupMessage="Mentve. Uj IP: "+WiFi.localIP().toString()+":8095; AP kikapcsol.";trying=false;rebootAt=millis()+4000;}
   else {setupMessage="Mentesi hiba";trying=false;WiFi.disconnect(false,false);WiFi.mode(WIFI_AP);}
  }else if(millis()-tryStart>=30000){trying=false;WiFi.disconnect(false,false);WiFi.mode(WIFI_AP);setupMessage="Nem sikerult. Ellenorizd az SSID-t es jelszot.";}
 }
}
bool networkConfigured=false;
void tickUpdates(){
 if(!online)return;
 IPAddress ntp,host;bool localTime=*cfg.ntp&&localIP(cfg.ntp,ntp)&&lan(ntp);
 if(localTime&&!ntpStarted){configTzTime("CET-1CEST,M3.5.0,M10.5.0/3",cfg.ntp);ntpStarted=true;}
 if(cfg.autoUpdate&&localTime&&!maintenance()&&safeOTA()){
  time_t now=time(nullptr);struct tm t{};
  if(now>1700000000&&localtime_r(&now,&t)&&t.tm_hour==0){
   uint32_t day=(t.tm_year+1900)*1000+t.tm_yday;
   if(day!=lastAutoDay&&settingsStore.putUInt("otaDay",day)==sizeof(uint32_t)){lastAutoDay=day;updateRequested=true;}
  }
 }
 if(!updateRequested)return;
 updateRequested=false;
 if(!safeOTA()||!*cfg.updateHost||!localIP(cfg.updateHost,host)||!lan(host)||!*cfg.updateKey){otaResult="Frissites tiltva / forras hiba";return;}
 for(auto& c:clients)reset(c);
 bool restart=false;otaResult=downloadUpdate(cfg,restart);if(restart)rebootAt=millis()+1500;
}
}
void setup(){
 // No console on the Modbus data channel. Do not emulate the CH343 identity.
 rtu.enableReboot(false);rtu.setTxTimeoutMs(100);bool usbBufferOK=rtu.setRxBufferSize(1024)==1024;rtu.begin(9600);
 USB.manufacturerName("Zolee");USB.productName("Zolee Sofar Data Interface");usbReady=USB.begin()&&usbBufferOK;
 storageReady=prefs.begin("zsofar",false);if(!storageReady)soc.lock("nvs_unavailable");
 else if(prefs.isKey("pending")){if(prefs.getBytesLength("pending")==sizeof soc.j&&prefs.getBytes("pending",&soc.j,sizeof soc.j)==sizeof soc.j&&soc.j.valid(UNIT,Z_BATTERY_ID))soc.lock("pending_after_reboot");else soc.lock("corrupt_pending");}
 configReady=settingsStore.begin("zsettings",false);
 if(configReady){
  lastAutoDay=settingsStore.getUInt("otaDay",0);
  if(settingsStore.isKey("config")){
   bool loaded=settingsStore.getBytesLength("config")==sizeof cfg&&settingsStore.getBytes("config",&cfg,sizeof cfg)==sizeof cfg;
   if(loaded&&cfg.magic==0x5a444932){
    cfg.magic=0x5a444933;cfg.uart=cfg.writes=0; // Old UART approval cannot approve USB.
    loaded=saveSettings(settingsStore,cfg);
   }
   configured=loaded&&validSettings(cfg);configFault=!configured;
  }
 }else configFault=true;
 if(Z_OLED){Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(30);Wire.beginTransmission(Z_OLED_ADDR);
  if(Wire.endTransmission()==0){displayReady=oled.begin(SSD1306_SWITCHCAPVCC,Z_OLED_ADDR,false,false);if(displayReady)oled.ssd1306_command(SSD1306_SETCONTRAST),oled.ssd1306_command(cfg.contrast);}}
 setupHTTP();if(configured)networkConfigured=connectWiFi(cfg,false);else if(!configFault)setupPortal();
 display();
}
void loop(){
 if(rebootAt&&int32_t(millis()-rebootAt)>=0){ESP.restart();return;}
 if(provisioning){tickPortal();if(millis()-lastOLED>=1000){lastOLED=millis();display();}delay(2);return;}
 bool connected=networkConfigured&&WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP());
 if(connected){configuredIP=WiFi.localIP();mask=WiFi.subnetMask();connected=mask==IPAddress(255,255,255,0); // explicit /24 LAN
  allowed=allowed2=allowed3=IPAddress(0,0,0,0);allowed.fromString(cfg.clients[0]);allowed2.fromString(cfg.clients[1]);allowed3.fromString(cfg.clients[2]);}
 online=connected;
 if(online&&!services){tcp.begin();web.begin();services=true;}
 if(!online&&services){for(auto &c:clients)reset(c);tcp.end();web.stop();services=false;ntpStarted=false;}
 if(networkConfigured&&!online&&millis()-lastReconnect>=15000){lastReconnect=millis();WiFi.reconnect();}
 if(uploaded.busy()&&millis()-uploadAt>15000){uploaded.abort();uploadAuthorized=uploadOK=false;}
 if(services){web.handleClient();if(!maintenance())pollTCP();tickUpdates();}
 if(!maintenance())soc.tick(millis(),bus,journal,UNIT,Z_BATTERY_ID);
 if(commissioned()&&!soc.busy()&&!maintenance()&&millis()-lastPoll>=10000){lastPoll=millis();bus.read(cached);}
 if(millis()-lastOLED>=1000){lastOLED=millis();display();}
 delay(2);
}
