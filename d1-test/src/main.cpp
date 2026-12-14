// Temporary manually armed two-request CH340C/UART field probe. No register writes or TCP gateway.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>
#include "../../include/protocol.h"
#include "../../include/rtu_rx.h"
#include "probe_policy.h"
#include <cstddef>
#include <cstring>

namespace {
constexpr uint8_t UNIT=1;
constexpr uint32_t MAGIC=0x5a443101;
constexpr char VERSION[]="d1-test-v0.2.0";
struct Config {
 uint32_t magic;
 char ssid[33],pass[65],admin[65],allowed[16],loxone[16];
 uint16_t crc;
};
Config cfg{};
ESP8266WebServer web(80);
bool setupMode=false,online=false,armed=false,restarting=false;
uint32_t rebootAt=0,lastRetry=0,lastTx=0,okCount=0,errorCount=0,onlineSince=0,lastProbe=0;
bool hasProbed=false,lastSent=false;
uint32_t dropped=0;
String lastPair="null";
String lastResult="Not tested",lastRequest="-",lastResponse="-";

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
 lastRequest=lastResponse="-";lastResult="Not sent";lastSent=false;dropped=0;
 if(!online||WiFi.status()!=WL_CONNECTED||!armed||restarting)return z::Error::Path;
 // Independent exact allowlist at the only Serial.write call.
 if(!fieldReadAllowed(fc,start,count))return z::Error::Value;
 while(uint32_t(millis()-lastTx)<40)delay(1);
 uint32_t began=millis(),quiet=began;
 while(uint32_t(millis()-quiet)<40){
  while(Serial.available()){
   Serial.read();++dropped;quiet=millis();
   if(uint32_t(quiet-began)>250)return fail(z::Error::Timeout,"No quiet RX");
  }
  if(uint32_t(millis()-began)>250)return fail(z::Error::Timeout,"No quiet RX");
  delay(1);
 }
 uint8_t q[8],r[256];
 z::readFrame(q,UNIT,fc,start,count);
 lastRequest=hex(q,sizeof q);lastResponse="-";
 if(WiFi.status()!=WL_CONNECTED)return fail(z::Error::Path,"Wi-Fi lost; not sent");
 if(Serial.write(q,sizeof q)!=sizeof q){lastTx=millis();return fail(z::Error::Failure,"UART TX failed");}
 lastSent=true;Serial.flush();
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
const char SETUP[] PROGMEM=R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Zolee D1 test setup</title><style>body{font:16px system-ui;max-width:560px;margin:2em auto;padding:16px}label{display:block;margin:12px 0}input{display:block;width:95%;padding:8px}button{padding:10px}</style><h1>Zolee D1 mini – teszt</h1><p>Kísérleti, kézi, kétkéréses USB-UART olvasási próba. Először PC-n teszteld. A teszt AP ideiglenes.</p><form method=post action=/setup><label>Otthoni 2,4 GHz-es Wi-Fi SSID<input name=ssid required maxlength=32></label><label>Wi-Fi jelszó<input name=pass type=password maxlength=64></label><label>Admin jelszó (legalább 12 karakter)<input name=admin type=password required minlength=12 maxlength=64></label><label>PC IPv4-címe (Modbus engedélylista, kötelező)<input name=client required maxlength=15 placeholder="192.168.2.10"></label><label>Loxone IPv4-címe (opcionális)<input name=loxone maxlength=15></label><button>Mentés és csatlakozás</button></form>)HTML";
const char HOME[] PROGMEM=R"HTML(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Zolee D1 inverter teszt</title><style>body{font:16px system-ui;max-width:780px;margin:2em auto;padding:16px;color:#18212b}button{margin:4px;padding:12px;border:1px solid #bbb;border-radius:6px;cursor:pointer}button:disabled{opacity:.5}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#eee;color:#222;padding:12px}#run{background:#176541;color:white}</style><h1>Zolee D1 mini – USB olvasási próba</h1><p>Alapállapotban nincs adatküldés. Egyetlen indítás pontosan két FC03 olvasást próbál (0x0440 / 29 és 0x1044 / 19), majd automatikusan letiltja a küldést. Nincs Modbus TCP továbbítás, polling vagy regiszterírás. A firmware nem tudja igazolni az USB host enumerációját vagy a táp terhelhetőségét.</p><p>Csak ellenőrzött tápellátás és gyártói csatlakoztatási feltételek mellett próbáld; soha ne tápláld egyidejűleg PC-ről és inverterről. Asztalon a PC-s szimulátorral is használható.</p><button id=run onclick="run()">Mindkét regisztertartomány egyszeri olvasása</button><button onclick="read()">Állapot / utolsó eredmény</button><pre id=out>—</pre><script>const runBtn=document.getElementById('run'),o=document.getElementById('out');async function req(p,m){runBtn.disabled=true;try{let r=await fetch(p,{method:m,headers:{'X-Zolee-Probe':'two-reads'},cache:'no-store'});let t=await r.text();try{o.textContent=JSON.stringify(JSON.parse(t),null,2)}catch(e){o.textContent=t}}catch(e){o.textContent=e}finally{runBtn.disabled=false}}function read(){req('/status','GET')}function run(){if(confirm('Ellenőrzött tápellátás, megfelelő USB-kapcsolat? Két olvasás indul.')){o.textContent='Olvasás folyamatban (legfeljebb kb. 12 másodperc)...';req('/probe/all','POST')}}read()</script>)HTML";
bool ready(){return online&&WiFi.status()==WL_CONNECTED&&!restarting&&!armed&&uint32_t(millis()-onlineSince)>=5000&&millis()>=15000&&(!hasProbed||uint32_t(millis()-lastProbe)>=10000);}
String status(){
 return String("{\"version\":\"")+VERSION+"\",\"ip\":\""+WiFi.localIP().toString()+"\",\"uptime_s\":"+String(millis()/1000)+",\"rssi_dbm\":"+String(WiFi.RSSI())+",\"ready\":"+(ready()?"true":"false")+",\"armed\":"+(armed?"true":"false")+",\"ok\":"+okCount+",\"errors\":"+errorCount+",\"last_pair\":"+lastPair+"}";
}
String oneProbe(uint16_t start,uint16_t count){
 uint16_t v[29]{};uint32_t began=millis();auto e=readRegs(3,start,count,v);
 String s="{\"start\":"+String(start)+",\"count\":"+String(count)+",\"sent\":"+(lastSent?"true":"false")+",\"modbus_error\":"+String(uint8_t(e))+",\"result\":\""+lastResult+"\",\"tx\":\""+lastRequest+"\",\"rx\":\""+lastResponse+"\",\"discarded_rx_bytes\":"+String(dropped)+",\"elapsed_ms\":"+String(uint32_t(millis()-began))+",\"registers\":";
 if(e!=z::Error::OK)return s+"null}";
 s+="[";for(uint16_t i=0;i<count;i++){if(i)s+=",";s+=String(v[i]);}return s+"]}";
}
void probeBoth(){
 if(setupMode){web.send(403);return;}if(!admin())return;
 // Browser cross-origin forms cannot add this header; no CORS permission.
 if(web.header("X-Zolee-Probe")!="two-reads"){web.send(403,"text/plain","Explicit probe required");return;}
 if(!ready()){web.send(409,"application/json",status());return;}
 armed=true;
 String first=oneProbe(0x0440,29);
 // Match the observed logger's slower cadence and avoid a stale first reply.
 delay(4000);
 String second=oneProbe(0x1044,19);
 armed=false;hasProbed=true;lastProbe=millis();
 lastPair="["+first+","+second+"]";
 web.send(200,"application/json",status());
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
 web.collectHeaders("X-Zolee-Probe");
 web.on("/probe/all",HTTP_POST,[]{probeBoth();});
 web.onNotFound([]{web.send(404);});
 web.begin();
}
}
void setup(){
 Serial.setRxBufferSize(512);Serial.begin(9600,SERIAL_8N1);Serial.setDebugOutput(false);
 WiFi.persistent(false);EEPROM.begin(512);EEPROM.get(0,cfg);
 if(configValid(cfg)){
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
 if(connected&&!online){online=true;onlineSince=millis();}
 if(!connected&&online){armed=false;online=false;}
 if(!connected&&uint32_t(millis()-lastRetry)>15000){lastRetry=millis();WiFi.reconnect();}
 if(online)web.handleClient();
 delay(2);
}
