// Temporary PC-bench-only CH340C/UART test. No production XIAO code or inverter writes.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include "../../include/protocol.h"
#include "../../include/rtu_rx.h"
#include <cstddef>
#include <cstring>

namespace {
constexpr uint8_t UNIT=1;
constexpr uint16_t PORT=13031;
constexpr uint32_t MAGIC=0x5a443101;
constexpr char VERSION[]="d1-test-v0.1.0";
struct Config {
 uint32_t magic;
 char ssid[33],pass[65],admin[65],allowed[16],loxone[16];
 uint16_t crc;
};
Config cfg{};
ESP8266WebServer web(80);
WiFiServer tcp(PORT);
bool setupMode=false,online=false,armed=false,restarting=false;
uint32_t rebootAt=0,lastRetry=0,lastTx=0,okCount=0,errorCount=0;
String lastResult="Not tested",lastRequest="-",lastResponse="-";
IPAddress client1,client2;

bool privateIP(IPAddress a){return a[0]==10||(a[0]==172&&a[1]>=16&&a[1]<=31)||(a[0]==192&&a[1]==168);}
bool parseIP(const char* s,IPAddress& a){return a.fromString(s)&&privateIP(a)&&a[3]!=0&&a[3]!=255&&a.toString()==String(s);}
bool lan(IPAddress a){
 if(!online||!privateIP(a)||a==WiFi.localIP())return false;
 for(int i=0;i<3;i++)if(a[i]!=WiFi.localIP()[i])return false;
 return a[3]!=0&&a[3]!=255;
}
template<size_t N> bool field(char (&d)[N],const String& s){
 if(s.length()>=N||s.length()!=strlen(s.c_str()))return false;
 memset(d,0,N);memcpy(d,s.c_str(),s.length());return true;
}
bool configValid(const Config& c) {
 if(c.magic!=MAGIC||c.crc!=z::crc(reinterpret_cast<const uint8_t*>(&c),offsetof(Config,crc)))return false;
 if(!memchr(c.ssid,0,sizeof c.ssid)||!memchr(c.pass,0,sizeof c.pass)||!memchr(c.admin,0,sizeof c.admin)||!memchr(c.allowed,0,sizeof c.allowed)||!memchr(c.loxone,0,sizeof c.loxone))return false;
 IPAddress ip;return *c.ssid&&strlen(c.admin)>=12&&parseIP(c.allowed,ip)&&(!*c.loxone||parseIP(c.loxone,ip));
}
bool admin(){
 if(!lan(web.client().remoteIP())){web.send(403,"text/plain","Local /24 only");return false;}
 if(!web.authenticate("admin",cfg.admin)){web.requestAuthentication(BASIC_AUTH,"D1 bench test");return false;}
 return true;
}
bool setupClient(){
 auto a=web.client().remoteIP();return setupMode&&a[0]==192&&a[1]==168&&a[2]==4&&a[3]>1;
}
String hex(const uint8_t* b,size_t n){
 const char* h="0123456789ABCDEF";String s;s.reserve(3*n);
 for(size_t i=0;i<n;++i){if(i)s+=' ';s+=h[b[i]>>4];s+=h[b[i]&15];}return s;
}
z::Error fail(z::Error e,const char* why){++errorCount;lastResult=why;return e;}
z::Error readRegs(uint8_t fc,uint16_t start,uint16_t count,uint16_t* out){
 if(!online||!armed||restarting)return z::Error::Path;
 // Independent guard at the only Serial.write call. All writes are absent.
 if((fc!=3&&fc!=4)||count==0||count>125||uint32_t(start)+count>65536)return z::Error::Value;
 while(uint32_t(millis()-lastTx)<40)delay(1);
 uint32_t began=millis(),quiet=began;
 while(uint32_t(millis()-quiet)<40){
  while(Serial.available()){
   Serial.read();quiet=millis();
   if(uint32_t(quiet-began)>250)return fail(z::Error::Timeout,"No quiet RX");
  }
  if(uint32_t(millis()-began)>250)return fail(z::Error::Timeout,"No quiet RX");
  delay(1);
 }
 uint8_t q[8],r[256];
 z::readFrame(q,UNIT,fc,start,count);
 lastRequest=hex(q,sizeof q);lastResponse="-";
 if(Serial.write(q,sizeof q)!=sizeof q){lastTx=millis();return fail(z::Error::Failure,"UART TX failed");}
 Serial.flush();
 z::RtuRx frame(r,UNIT,fc,count);
 began=quiet=millis();
 bool settled=false;
 while(uint32_t(millis()-began)<3000){
  while(Serial.available()){
   int b=Serial.read();if(b<0)break;
   frame.push(uint8_t(b));quiet=millis();if(frame.invalid)break;
  }
  if(frame.invalid)break;
  if(frame.complete()&&uint32_t(millis()-quiet)>=40){settled=true;break;}
  delay(1);
 }
 lastTx=millis();lastResponse=hex(r,frame.n);
 if(!settled||!frame.valid())return fail(z::Error::Timeout,frame.n?"Invalid/incomplete RTU reply":"No reply");
 if(z::readResponse(r,frame.n,UNIT,fc,count,out)){++okCount;lastResult="CRC OK";return z::Error::OK;}
 uint8_t ex=z::exception(r,frame.n,UNIT,fc);
 return fail(ex?static_cast<z::Error>(ex):z::Error::Failure,"RTU exception");
}
const char SETUP[] PROGMEM=R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Zolee D1 test setup</title><style>body{font:16px system-ui;max-width:560px;margin:2em auto;padding:16px}label{display:block;margin:12px 0}input{display:block;width:95%;padding:8px}button{padding:10px}</style><h1>Zolee D1 mini – teszt</h1><p>Csak PC-s asztali próba; az inverter ne legyen csatlakoztatva. A teszt AP ideiglenes.</p><form method=post action=/setup><label>Otthoni 2,4 GHz-es Wi-Fi SSID<input name=ssid required maxlength=32></label><label>Wi-Fi jelszó<input name=pass type=password maxlength=64></label><label>Admin jelszó (legalább 12 karakter)<input name=admin type=password required minlength=12 maxlength=64></label><label>PC IPv4-címe (Modbus engedélylista, kötelező)<input name=client required maxlength=15 placeholder="192.168.2.10"></label><label>Loxone IPv4-címe (opcionális)<input name=loxone maxlength=15></label><button>Mentés és csatlakozás</button></form>)HTML";
const char HOME[] PROGMEM=R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Zolee D1 bench</title><style>body{font:16px system-ui;max-width:680px;margin:2em auto;padding:16px}button{margin:4px;padding:10px}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#eee;color:#222;padding:12px}</style><h1>Zolee D1 mini – olvasási próba</h1><p>USB kábellel a PC-re csatlakoztatva; indítsd el a COM-port szimulátort. Minden újraindításkor tiltva. Semmilyen regiszterírás nincs.</p><button onclick="post('/arm?confirm=PC-ONLY')">PC-s próba engedélyezése</button><button onclick="post('/disarm')">Olvasás leállítása</button><p><button onclick="get('/probe/0440')">0x0440 – 29 regiszter</button><button onclick="get('/probe/1044')">0x1044 – 19 regiszter</button><button onclick="get('/status')">Állapot</button></p><pre id=out>—</pre><script>async function req(p,m){try{let r=await fetch(p,{method:m,cache:'no-store'});document.getElementById('out').textContent=await r.text()}catch(e){document.getElementById('out').textContent=e}}function post(p){req(p,'POST')}function get(p){req(p,'GET')}get('/status')</script>)HTML";
String status(){
 return String("{\"version\":\"")+VERSION+"\",\"ip\":\""+WiFi.localIP().toString()+"\",\"armed\":"+(armed?"true":"false")+",\"ok\":"+okCount+",\"errors\":"+errorCount+",\"result\":\""+lastResult+"\",\"tx\":\""+lastRequest+"\",\"rx\":\""+lastResponse+"\"}";
}
void probe(uint16_t start,uint16_t count){
 if(!admin())return;
 uint16_t v[29];
 auto e=readRegs(3,start,count,v);
 if(e!=z::Error::OK){web.send(503,"application/json",status());return;}
 String s="{\"start\":"+String(start)+",\"registers\":[";
 for(uint16_t i=0;i<count;i++){if(i)s+=",";s+=String(v[i]);}s+="],\"diagnostics\":"+status()+"}";
 web.send(200,"application/json",s);
}
void setupWeb(){
 web.on("/",HTTP_GET,[]{if(setupMode){if(!setupClient()){web.send(403);return;}web.send_P(200,"text/html",SETUP);}else if(admin())web.send_P(200,"text/html",HOME);});
 web.on("/setup",HTTP_POST,[]{
  if(!setupClient()||restarting){web.send(403);return;}
  Config c{};c.magic=MAGIC;
  if(!field(c.ssid,web.arg("ssid"))||!field(c.pass,web.arg("pass"))||!field(c.admin,web.arg("admin"))||!field(c.allowed,web.arg("client"))||!field(c.loxone,web.arg("loxone"))){web.send(400,"text/plain","Invalid field length");return;}
  c.crc=z::crc(reinterpret_cast<const uint8_t*>(&c),offsetof(Config,crc));
  if(!configValid(c)){web.send(400,"text/plain","Invalid configuration");return;}
  WiFi.mode(WIFI_AP_STA);WiFi.begin(c.ssid,c.pass);
  uint32_t start=millis();while(WiFi.status()!=WL_CONNECTED&&uint32_t(millis()-start)<20000)delay(25);
  online=WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP())&&WiFi.subnetMask()==IPAddress(255,255,255,0);
  IPAddress a,b;bool allowedOK=online&&parseIP(c.allowed,a)&&lan(a)&&(!*c.loxone||(parseIP(c.loxone,b)&&lan(b)));
  if(!allowedOK){online=false;WiFi.disconnect(false);WiFi.mode(WIFI_AP);web.send(400,"text/plain","Wi-Fi / /24 / allowed IP error. Reconnect to setup AP and retry.");return;}
  EEPROM.put(0,c);if(!EEPROM.commit()){online=false;WiFi.disconnect(false);WiFi.mode(WIFI_AP);web.send(500,"text/plain","Save failed");return;}
  web.send(200,"text/plain","Saved. Admin: http://"+WiFi.localIP().toString()+"/ ; AP closes after restart.");
  online=false;restarting=true;rebootAt=millis()+2000;
 });
 web.on("/status",HTTP_GET,[]{if(!setupMode&&admin())web.send(200,"application/json",status());else if(setupMode)web.send(403);});
 web.on("/arm",HTTP_POST,[]{if(setupMode){web.send(403);return;}if(!admin())return;if(web.arg("confirm")!="PC-ONLY"){web.send(400);return;}armed=true;web.send(200,"application/json",status());});
 web.on("/disarm",HTTP_POST,[]{if(setupMode){web.send(403);return;}if(!admin())return;armed=false;web.send(200,"application/json",status());});
 web.on("/probe/0440",HTTP_GET,[]{if(setupMode)web.send(403);else probe(0x0440,29);});
 web.on("/probe/1044",HTTP_GET,[]{if(setupMode)web.send(403);else probe(0x1044,19);});
 web.onNotFound([]{web.send(404);});
 web.begin();
}
struct Client {WiFiClient conn;uint8_t b[260];size_t n=0;uint32_t start=0,last=0;};
Client clients[2];
void reset(Client& c){c.conn.stop();c.n=0;c.start=c.last=0;}
void serve(Client& c,size_t n){
 z::Request r{};uint8_t out[260];uint16_t values[125];
 auto err=z::parse(c.b,n,r,UNIT);
 if(err==z::Error::OK)err=readRegs(r.fc,r.start,r.count,values);
 z::put(out,r.tid);z::put(out+2,0);out[6]=r.unit;size_t len;
 if(err!=z::Error::OK){z::put(out+4,3);out[7]=r.fc|0x80;out[8]=uint8_t(err);len=9;}
 else {z::put(out+4,3+2*r.count);out[7]=r.fc;out[8]=2*r.count;for(size_t i=0;i<r.count;i++)z::put(out+9+2*i,values[i]);len=9+2*r.count;}
 if(c.conn.write(out,len)!=len)reset(c);
}
void pollTCP(){
 WiFiClient in=tcp.accept();
 if(in){bool accepted=false;if(lan(in.remoteIP())&&(in.remoteIP()==client1||in.remoteIP()==client2)){
   for(auto& c:clients)if(!c.conn||!c.conn.connected()){reset(c);c.conn=in;c.conn.setNoDelay(true);c.last=millis();accepted=true;break;}
  }if(!accepted)in.stop();}
 for(auto& c:clients){
  if(!c.conn||!c.conn.connected()){reset(c);continue;}
  uint32_t now=millis();
  if(uint32_t(now-c.last)>30000||(c.n&&uint32_t(now-c.start)>2000)){reset(c);continue;}
  while(c.conn.available()&&c.n<sizeof c.b){
   if(!c.n)c.start=millis();
   int x=c.conn.read();if(x<0)break;c.b[c.n++]=uint8_t(x);c.last=millis();
   if(c.n>=6){size_t len=z::be(c.b+4);if(z::be(c.b+2)!=0||len<2||len>254){reset(c);break;}
    if(c.n==len+6){serve(c,c.n);c.n=0;c.last=millis();break;}}
  }
 }
}
}
void setup(){
 Serial.setRxBufferSize(512);Serial.begin(9600,SERIAL_8N1);Serial.setDebugOutput(false);
 WiFi.persistent(false);EEPROM.begin(512);EEPROM.get(0,cfg);
 if(configValid(cfg)){
  parseIP(cfg.allowed,client1);if(*cfg.loxone)parseIP(cfg.loxone,client2);
  WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(cfg.ssid,cfg.pass);
 }else{
  setupMode=true;WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
  String ssid="Zolee-D1-Test-"+String(ESP.getChipId(),HEX);
  WiFi.softAP(ssid.c_str(),"ZoleeD1Setup",1,false,1);
 }
 setupWeb();
}
void loop(){
 if(restarting&&int32_t(millis()-rebootAt)>=0){ESP.restart();return;}
 if(setupMode){web.handleClient();delay(2);return;}
 bool connected=WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP())&&WiFi.subnetMask()==IPAddress(255,255,255,0);
 if(connected&&!online){online=true;tcp.begin();}
 if(!connected&&online){armed=false;online=false;for(auto&c:clients)reset(c);tcp.stop();}
 if(!connected&&uint32_t(millis()-lastRetry)>15000){lastRetry=millis();WiFi.reconnect();}
 if(online){web.handleClient();pollTCP();}
 delay(2);
}
