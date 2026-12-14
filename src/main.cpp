#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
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
constexpr int RTU_RX_PIN=2, RTU_TX_PIN=1, SDA_PIN=5, SCL_PIN=6; // XIAO D1, D0, D4, D5; avoid boot-console UART0 pins
constexpr uint16_t PORT=13031;
HardwareSerial rtu(1);
WebServer web(8095);
WiFiServer tcp(PORT);
Preferences prefs;
z::Soc soc;
Adafruit_SSD1306 oled(128,64,&Wire,-1);
bool displayReady=false, online=false, services=false, storageReady=false;
uint32_t lastPoll=0,lastOLED=0,lastReconnect=0,lastBusOK=0,lastExchangeEnd=0,cacheAt=0;
bool hasBusOK=false;
z::Block cached{};
bool cacheValid=false;
IPAddress configuredIP,mask,allowed,allowed2,allowed3;
uint32_t successful=0, failed=0;
const char* VERSION="0.1.0-dev";
bool commissioned(){return Z_UART_CONFIRMED!=0;}
bool writeEnabled(){return commissioned() && Z_SOC_WRITES && storageReady && !soc.locked();}
bool lan(IPAddress ip){
 for(int i=0;i<4;i++)if((ip[i]&mask[i])!=(configuredIP[i]&mask[i]))return false;
 return true;
}
bool auth(){
 if(!lan(web.client().remoteIP())||strlen(Z_API_TOKEN)<32){web.send(403,"text/plain","Forbidden");return false;}
 String s=web.header("Authorization"),wanted=String("Bearer ")+Z_API_TOKEN;
 if(s.length()!=wanted.length()){web.send(401,"text/plain","Unauthorized");return false;}
 unsigned diff=0;for(size_t i=0;i<s.length();i++)diff|=s[i]^wanted[i];
 if(diff){web.send(401,"text/plain","Unauthorized");return false;}return true;
}
void json(int code,const String& body){web.sendHeader("Cache-Control","no-store");web.send(code,"application/json",body);}
class Bus {
public:
 uint32_t now()const{return millis();}
 // One transaction at a time; transport is disabled until hardware is verified.
 // Idle silence and inter-character gap at 9600 8N1. Never silently trim extra bytes.
 size_t exchange(const uint8_t* req,size_t len,uint8_t* out,uint32_t timeout,bool& sent,bool& invalid){
  sent=false;invalid=false;
  if(!commissioned())return 0;
  while(uint32_t(millis()-lastExchangeEnd)<5)delay(1);
  uint32_t quiet=millis(),start=quiet;
  while(uint32_t(millis()-quiet)<5){
   while(rtu.available()){rtu.read();quiet=millis();if(uint32_t(quiet-start)>100){invalid=true;return 0;}}
   if(uint32_t(millis()-start)>100){invalid=true;return 0;} delay(1);
  }
  if(rtu.write(req,len)!=len){invalid=true;return 0;}
  rtu.flush();sent=true;
  size_t n=0;start=millis();uint32_t last=start;
  while(uint32_t(millis()-start)<timeout){
   while(rtu.available()){
    if(n>=256){invalid=true;lastExchangeEnd=millis();return n;}
    out[n++]=uint8_t(rtu.read());last=millis();
   }
   if(n && uint32_t(millis()-last)>=6)break;
   delay(1);
  }
  lastExchangeEnd=millis();return n;
 }
 uint8_t readRegs(uint8_t fc,uint16_t start,uint16_t count,uint16_t* out){
  if(!commissioned())return 10;
  uint8_t q[8],r[256];bool sent,invalid;
  auto l=z::readFrame(q,UNIT,fc,start,count);
  auto n=exchange(q,l,r,1500,sent,invalid);
  if(!invalid&&sent&&z::readResponse(r,n,UNIT,fc,count,out)){
   successful++;hasBusOK=true;lastBusOK=millis();return 0;
  }
  failed++;uint8_t ex=invalid?0:z::exception(r,n,UNIT,fc);return ex?ex:11;
 }
 bool read(z::Block& b){bool ok=readRegs(3,z::START,z::N,b.data())==0;cacheValid=ok;if(ok){cached=b;cacheAt=millis();}return ok;}
 int write(const z::Block& b){
  if(!commissioned()||!Z_SOC_WRITES||!storageReady)return -1;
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
 s+=",\"writes_enabled\":";s+=writeEnabled()?"true":"false";s+=",\"pending\":";s+=(soc.busy()||soc.locked())?"true":"false";
 s+=",\"locked\":";s+=soc.locked()?"true":"false";s+=",\"result\":\"";s+=soc.result;s+="\"";
 s+=",\"uptime\":";s+=String(millis()/1000);
 s+=",\"ok\":";s+=String(successful);s+=",\"errors\":";s+=String(failed);
 if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){s+=",\"soc\":";s+=String(100-cached[z::DI]);s+=",\"dod\":";s+=String(cached[z::DI]);s+=",\"eod\":";s+=String(cached[z::EI]);}else s+=",\"soc\":null,\"dod\":null";
 s+=",\"fresh\":";s+=(cacheValid&&uint32_t(millis()-cacheAt)<15000)?"true":"false";s+="}";return s;
}
const char PAGE[] PROGMEM=R"HTML(<!doctype html><html lang="hu"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zolee Sofar Data Interface</title><style>body{background:#10222c;color:#edf5f5;font:16px system-ui;max-width:680px;margin:40px auto;padding:18px}h1{font-size:26px}section{background:#203743;padding:20px;border-radius:12px;margin:18px 0}input,button{box-sizing:border-box;padding:10px;border:1px solid #678;border-radius:6px;margin:4px}input{max-width:100%}button{background:#a6e2ca;color:#082723;cursor:pointer}pre{white-space:pre-wrap;overflow-wrap:anywhere}small{color:#c3d8d8}</style><h1>Zolee Sofar Data Interface</h1><p>Helyi inverter-átjáró · 13031/TCP</p><section><label>Helyi API-token <input type="password" id="token" autocomplete="off"></label><p><button onclick="call('/api/status')">Állapot</button><button onclick="call('/api/inspect')">Regiszterek</button><button onclick="call('/api/logs')">Napló</button></p><pre id="result">Várakozás</pre></section><section><h2>Minimum SOC</h2><input id="soc" type="number" min="10" max="99" placeholder="%"><button onclick="if(confirm('Minimum SOC módosítása?'))call('/api/soc?value='+encodeURIComponent(document.getElementById('soc').value),'POST')">Küldés</button><p><small>202: a kérés sorba került, az eredményt az Állapot gombbal olvasd. Ne ismételd timeout miatt.</small></p><button onclick="if(confirm('Az inverter kijelzőjén fizikailag ellenőriztem az eredményt.'))call('/api/review/reconcile?confirmed=true','POST')">Zárolás felülvizsgálata</button></section><script>async function call(path,method='GET'){let o=document.getElementById('result');try{let r=await fetch(path,{method,headers:{Authorization:'Bearer '+document.getElementById('token').value},cache:'no-store'});o.textContent=r.status+' '+await r.text()}catch(e){o.textContent='Kapcsolati hiba. Ellenőrizd az állapotot, ne ismételd az írást.'}}</script></html>)HTML";
void setupHTTP(){
 const char* headers[]={"Authorization"};web.collectHeaders(headers,1);
 web.on("/",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}web.send_P(200,"text/html",PAGE);});
 web.on("/healthz",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}json(200,"{\"version\":\"0.1.0-dev\"}");});
 web.on("/api/status",HTTP_GET,[]{if(!auth())return;json(200,state());});
 web.on("/api/inspect",HTTP_GET,[]{if(!auth())return;if(soc.busy()){json(409,"{\"error\":\"busy\"}");return;}
  z::Block b;if(!bus.read(b)){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  lastPoll=millis();json(200,String("{\"start\":4164,\"registers\":")+blockJson(b)+"}");});
 web.on("/api/logs",HTTP_GET,[]{if(!auth())return;String s="{\"state\":"+state();
  if(storageReady&&prefs.isKey("pending")){z::Journal j;if(prefs.getBytes("pending",&j,sizeof j)==sizeof j&&j.valid(UNIT,Z_BATTERY_ID)){s+=",\"before\":"+blockJson(j.before)+",\"expected\":"+blockJson(j.expected);}else s+=",\"journal_error\":true";}
  Receipt rec{};if(storageReady&&prefs.getBytesLength("last")==sizeof rec&&prefs.getBytes("last",&rec,sizeof rec)==sizeof rec&&rec.record.valid(UNIT,Z_BATTERY_ID)){s+=",\"last_expected\":"+blockJson(rec.record.expected);s+=",\"last_before\":"+blockJson(rec.record.before);s+=",\"last_applied\":";s+=rec.applied?"true":"false";}
  json(200,s+"}");});
 web.on("/api/soc",HTTP_POST,[]{if(!auth())return;int v;String val=web.arg("value");
  if(!z::socText(val.c_str(),v)){json(400,"{\"error\":\"integer 10..99 required\"}");return;}
  if(!writeEnabled()||!soc.enqueue(v,millis())){json(409,state());return;}json(202,state());});
 web.on("/api/review/reconcile",HTTP_POST,[]{if(!auth())return;
  if(web.arg("confirmed")!="true"||!storageReady||!commissioned()||!soc.j.valid(UNIT,Z_BATTERY_ID)||!soc.reconcile(millis())){json(409,state());return;}json(202,state());});
 web.on("/api/clock",HTTP_GET,[]{if(!auth())return;if(soc.busy()){json(409,"{\"error\":\"busy\"}");return;}
  uint16_t v[6];if(bus.readRegs(3,0x042C,6,v)!=0){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  char b[96];snprintf(b,sizeof b,"{\"rtc_raw\":[%u,%u,%u,%u,%u,%u]}",unsigned(v[0]),unsigned(v[1]),unsigned(v[2]),unsigned(v[3]),unsigned(v[4]),unsigned(v[5]));json(200,b);});
 web.onNotFound([]{web.send(404,"text/plain","Not found");});
}
struct Client {WiFiClient conn;uint8_t b[260];size_t n=0;uint32_t start=0,last=0;};
Client clients[3];
void reset(Client& c){c.conn.stop();c.n=0;c.start=c.last=0;}
void serve(Client& c,size_t n){
 z::Request r{};uint8_t out[260];uint16_t values[125];
 auto err=z::parse(c.b,n,r,UNIT);
 if(err==z::Error::OK){
  if(soc.busy())err=z::Error::Busy;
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
 if(in){bool accepted=false;if((in.remoteIP()==allowed||in.remoteIP()==allowed2||in.remoteIP()==allowed3)&&lan(in.remoteIP()))for(auto &c:clients)if(!c.conn||!c.conn.connected()){reset(c);c.conn=in;c.conn.setNoDelay(true);c.last=millis();accepted=true;break;}if(!accepted)in.stop();}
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
 oled.println(online?WiFi.localIP().toString():String("WiFi offline"));
 oled.print("RTU: ");oled.println(!commissioned()?"DISABLED":hasBusOK&&millis()-lastBusOK<15000?"OK":"NO DATA");
 oled.print("Min SOC: ");if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){oled.print(100-cached[z::DI]);oled.println("%");}else oled.println("--");
 oled.println(soc.locked()?"WRITE LOCKED":soc.busy()?"WORKING":writeEnabled()?"SOC enabled":"READ ONLY");
 oled.print("OK ");oled.print(successful);oled.print(" ERR ");oled.println(failed);
 oled.print("Up ");oled.print(millis()/1000);oled.println(" s");oled.display();
}
bool netConfig(){
 if(strlen(Z_WIFI_SSID)==0||strlen(Z_API_TOKEN)<32)return false;
 if(!configuredIP.fromString(Z_IP)||!mask.fromString(Z_NETMASK)||!allowed.fromString(Z_ALLOWED_CLIENT)||!allowed2.fromString(Z_ALLOWED_CLIENT2)||!allowed3.fromString(Z_ALLOWED_CLIENT3))return false;
 // Enforce private static address and a trusted same-subnet client; no default route/DNS.
 bool privateIP=configuredIP[0]==10||(configuredIP[0]==172&&configuredIP[1]>=16&&configuredIP[1]<=31)||(configuredIP[0]==192&&configuredIP[1]==168);
 if(!privateIP||mask!=IPAddress(255,255,255,0)||configuredIP[3]==0||configuredIP[3]==255||allowed[3]==0||allowed[3]==255||allowed==configuredIP||!lan(allowed))return false;
 for(auto ip:{allowed2,allowed3})if(ip!=IPAddress(0,0,0,0)&&(!lan(ip)||ip==configuredIP||ip[3]==0||ip[3]==255))return false;
 WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);
 if(!WiFi.config(configuredIP,IPAddress(0,0,0,0),mask,IPAddress(0,0,0,0),IPAddress(0,0,0,0))){WiFi.mode(WIFI_OFF);return false;}
 WiFi.begin(Z_WIFI_SSID,Z_WIFI_PASSWORD);return true;
}
bool networkConfigured=false;
}
void setup(){
 Serial.begin(115200);
 storageReady=prefs.begin("zsofar",false);if(!storageReady)soc.lock("nvs_unavailable");
 else if(prefs.isKey("pending")){if(prefs.getBytesLength("pending")==sizeof soc.j&&prefs.getBytes("pending",&soc.j,sizeof soc.j)==sizeof soc.j&&soc.j.valid(UNIT,Z_BATTERY_ID))soc.lock("pending_after_reboot");else soc.lock("corrupt_pending");}
 if(commissioned())rtu.begin(9600,SERIAL_8N1,RTU_RX_PIN,RTU_TX_PIN);else {pinMode(RTU_RX_PIN,INPUT);pinMode(RTU_TX_PIN,INPUT);}
 if(Z_OLED){Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(30);Wire.beginTransmission(Z_OLED_ADDR);
  if(Wire.endTransmission()==0){displayReady=oled.begin(SSD1306_SWITCHCAPVCC,Z_OLED_ADDR,false,false);if(displayReady)oled.ssd1306_command(SSD1306_SETCONTRAST),oled.ssd1306_command(Z_OLED_CONTRAST);}}
 setupHTTP();networkConfigured=netConfig();
 display();
}
void loop(){
 online=networkConfigured&&WiFi.status()==WL_CONNECTED&&WiFi.localIP()==configuredIP;
 if(online&&!services){tcp.begin();web.begin();services=true;}
 if(!online&&services){for(auto &c:clients)reset(c);tcp.end();web.stop();services=false;}
 if(networkConfigured&&!online&&millis()-lastReconnect>=15000){lastReconnect=millis();WiFi.reconnect();}
 if(services){web.handleClient();pollTCP();}
 soc.tick(millis(),bus,journal,UNIT,Z_BATTERY_ID);
 if(commissioned()&&!soc.busy()&&millis()-lastPoll>=10000){lastPoll=millis();bus.read(cached);}
 if(millis()-lastOLED>=1000){lastOLED=millis();display();}
 delay(2);
}
