#include <Arduino.h>
#include <driver/uart.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_sntp.h>
#include <atomic>
#include "board_profile.h"
#include "led_status.h"
#if defined(ZSDI_BOARD_N16R8)
#include <esp32-hal-rgb-led.h>
#endif
#include <WiFi.h>
#include <esp_wifi.h>
#include "link_policy.h"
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
constexpr uint16_t PORT=13031;
#if defined(ZSDI_BOARD_N16R8)
HardwareSerial& rtu=Serial0; // Onboard CH343P is hardwired to UART0.
#else
HardwareSerial rtu(RTU_PORT); // External CH343P, isolated from ROM/console.
#endif
constexpr uart_port_t RTU_UART=static_cast<uart_port_t>(RTU_PORT);
bool uartReady=false,probeActive=false,probePassed=false,hasProbed=false;
uint32_t onlineSince=0,lastProbe=0,uartChangedAt=0;
String lastPair="null",lastTxHex="-",lastRxHex="-",lastLinkResult="Not tested";
bool lastSent=false;
String trialTxHex="-",trialRxHex="-",trialWriteResult="Not sent",trialAttemptTime="null";
bool trialWriteSent=false;
uint32_t discardedRx=0;
uint8_t startupRx[256]{};size_t startupRxStored=0;
uint32_t startupRxTotal=0,startupRxFirstMs=0,startupRxLastMs=0;
WebServer web(8095);
WiFiServer tcp(PORT);
Preferences prefs,settingsStore;
Settings cfg{},candidate{};
bool configured=false,configReady=false,provisioning=false,trying=false,configFault=false;
WebServer portal(80);DNSServer dns;
uint32_t tryStart=0,rebootAt=0;
String setupToken,setupMessage,otaResult="Nincs frissites";
ImageWriter uploaded;bool uploadOK=false,uploadAuthorized=false;String uploadSHA;uint32_t uploadAt=0;
bool updateRequested=false,ntpStarted=false,otaDownloading=false;
std::atomic<uint32_t> ntpLastSyncEpoch{0};
void ntpSyncNotification(struct timeval* tv){
 if(tv&&tv->tv_sec>1700000000)ntpLastSyncEpoch.store(uint32_t(tv->tv_sec));
}
String localTimestamp(time_t t){
 if(t<=1700000000)return "null";
 struct tm local{};char out[40]{};
 if(!localtime_r(&t,&local)||!strftime(out,sizeof out,"%Y-%m-%dT%H:%M:%S%z",&local))return "null";
 return String("\"")+out+"\"";
}
String clockDiagnostics(){
 const uint32_t last=ntpLastSyncEpoch.load();
 String s=",\"ntp_server\":\"";s+=cfg.ntp;s+="\",\"ntp_started\":";s+=ntpStarted?"true":"false";
 s+=",\"ntp_synced\":";s+=last?"true":"false";
 s+=",\"ntp_last_sync\":";s+=last?localTimestamp(time_t(last)):String("null");
 s+=",\"device_time\":";s+=last?localTimestamp(time(nullptr)):String("null");
 return s;
}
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
uint32_t wifiDisconnects=0,bootId=0;
bool wifiRadioConfigOK=false;
// 80 quarter-dBm = 20 dBm requested ceiling. The PHY/driver and regulatory limits
// still govern actual per-rate transmit power. Never change the country setting.
void applyWiFiRadioProfile(){
 const bool sta=(WiFi.getMode() & WIFI_MODE_STA)!=0;
 bool psOK=true;
 if(sta){
  // Arduino core 2.x returns false if the requested sleep mode is already set.
  // Keep the Arduino preference in sync, then check the ESP-IDF setter directly.
  WiFi.setSleep(false);
  const esp_err_t psResult=esp_wifi_set_ps(WIFI_PS_NONE);
  psOK=psResult==ESP_OK;
 }
 const esp_err_t txResult=esp_wifi_set_max_tx_power(80);
 wifiRadioConfigOK=psOK&&txResult==ESP_OK;
}
String wifiDiagnostics(){
 wifi_ps_type_t ps=WIFI_PS_NONE;
 int8_t power=0;
 const bool associated=WiFi.status()==WL_CONNECTED;
 const bool psKnown=esp_wifi_get_ps(&ps)==ESP_OK;
 const bool powerKnown=esp_wifi_get_max_tx_power(&power)==ESP_OK;
 String s=",\"wifi_rssi_dbm\":";
 s+=associated?String(WiFi.RSSI()):String("null");
 s+=",\"wifi_channel\":";
 s+=associated?String(WiFi.channel()):String("null");
 s+=",\"wifi_bssid\":";
 if(associated){s+="\"";s+=WiFi.BSSIDstr();s+="\"";}else s+="null";
 s+=",\"wifi_max_tx_power_dbm\":";
 s+=powerKnown?String(float(power)/4.0f,2):String("null");
 s+=",\"wifi_power_save\":";
 s+=psKnown?(ps==WIFI_PS_NONE?"false":"true"):"null";
 s+=",\"wifi_radio_config_ok\":";
 s+=(wifiRadioConfigOK&&psKnown&&ps==WIFI_PS_NONE&&powerKnown)?"true":"false";
 s+=",\"wifi_disconnects\":";
 s+=String(wifiDisconnects);
 return s;
}
const char* VERSION=FW_VERSION;
bool maintenance();
void serviceLED();
void ledWait(uint32_t duration);
void startActivity(z::Activity a);
void stopActivity(bool error);
void disconnectClients();
void clearLinkEvidence(){
 probeActive=probePassed=hasProbed=hasBusOK=cacheValid=lastSent=false;
 startupRxStored=0;startupRxTotal=startupRxFirstMs=startupRxLastMs=0;
 lastProbe=lastBusOK=cacheAt=discardedRx=successful=failed=0;
 lastPair="null";lastTxHex=lastRxHex="-";lastLinkResult="Not tested";
 lastPoll=lastExchangeEnd=uartChangedAt=millis();
}
bool initUART(){
 uartReady=false;
 rtu.end();
 clearLinkEvidence();
 if(!validProfile(cfg.serial))return false;
 bool rxBufferOK=rtu.setRxBufferSize(1024)==1024;
 if(!rxBufferOK)return false;
 rtu.begin(cfg.serial.baud,SERIAL_8N1,RTU_RX_PIN,RTU_TX_PIN);
 rtu.setDebugOutput(false);
 if(!rtu){rtu.end();return false;}
 const uart_stop_bits_t wanted=cfg.serial.stop==10?UART_STOP_BITS_1:cfg.serial.stop==15?UART_STOP_BITS_1_5:UART_STOP_BITS_2;
 uart_stop_bits_t actual=UART_STOP_BITS_1;
 uint32_t actualBaud=0;
 uartReady=uart_set_stop_bits(RTU_UART,wanted)==ESP_OK&&
  uart_get_stop_bits(RTU_UART,&actual)==ESP_OK&&actual==wanted&&
  uart_get_baudrate(RTU_UART,&actualBaud)==ESP_OK&&
  actualBaud>=cfg.serial.baud-cfg.serial.baud/50&&actualBaud<=cfg.serial.baud+cfg.serial.baud/50;
 if(!uartReady)rtu.end();
 uartChangedAt=millis();
 return uartReady;
}
bool commissioned(){return configured&&uartReady&&cfg.uart!=0;}
bool writeEnabled(){return RTU_WRITE_TESTED && commissioned() && cfg.writes && storageReady && !soc.locked() && !maintenance();}
bool trialSupported(){return RTU_WRITE_TRIAL&&Z_BATTERY_ID==0;}
bool trialHardwareReady(){
 return trialSupported()&&commissioned()&&online&&WiFi.status()==WL_CONNECTED&&
 cfg.serial.baud==115200&&cfg.serial.stop==15&&!cfg.writes&&storageReady&&!maintenance()&&!probeActive;
}
bool trialUsed(){return storageReady&&prefs.isKey("last");}
bool trialAvailable(){
 return trialHardwareReady()&&!soc.busy()&&!soc.locked()&&!prefs.isKey("pending")&&!trialUsed()&&
 cacheValid&&uint32_t(millis()-cacheAt)<15000&&z::trialBaseline(cached,Z_BATTERY_ID);
}
bool trialSendAuthorized(){
 if(!trialHardwareReady()||!soc.trial||soc.stage!=z::Stage::Send||trialUsed()||
    !z::trialBaseline(soc.j.before,Z_BATTERY_ID)||!soc.j.valid(UNIT,Z_BATTERY_ID)||
    !z::trialCommand(soc.command,Z_BATTERY_ID))return false;
 z::Block expected=soc.command;expected[z::CI]=0;if(soc.j.expected!=expected)return false;
 z::Journal saved{};
 return prefs.getBytesLength("pending")==sizeof saved&&
  prefs.getBytes("pending",&saved,sizeof saved)==sizeof saved&&saved.valid(UNIT,Z_BATTERY_ID)&&
  saved.before==soc.j.before&&saved.expected==soc.j.expected;
}
bool trialFrameAllowed(const uint8_t* req,size_t len){
 if(!trialSendAuthorized())return false;
 uint8_t expected[64];const size_t n=z::writeFrame(expected,UNIT,soc.command);
 return n==len&&std::equal(expected,expected+n,req);
}
bool lan(IPAddress ip){
 if(!online||!privateIP(ip)||ip==configuredIP)return false;
 for(int i=0;i<4;i++)if((ip[i]&mask[i])!=(configuredIP[i]&mask[i]))return false;
 return true;
}
bool maintenance(){return rebootAt||uploaded.busy()||updateRequested||otaDownloading;}
#if defined(ZSDI_BOARD_N16R8)
z::Activity ledActivity=z::Activity::None;
bool ledInFlight=false,ledError=false;
uint32_t ledEndedAt=0;
void serviceLED(){
 const auto now=millis();
 const auto activity=(ledInFlight||uint32_t(now-ledEndedAt)<220)?ledActivity:z::Activity::None;
 z::LedInputs in{};
 in.fault=configFault||!storageReady;
 in.provisioning=provisioning;
 in.wifi=online&&WiFi.status()==WL_CONNECTED;
 in.updating=maintenance();
 in.locked=soc.locked();
 in.uart=uartReady;
 in.healthy=hasBusOK&&uint32_t(now-lastBusOK)<15000;
 in.commissioned=commissioned();
 in.attempted=hasProbed||failed||successful;
 in.error=ledError&&(failed||successful);
 in.activity=activity;
 auto c=z::ledColor(in,now);
 static z::RGB previous{255,255,255};
 if(!(c==previous)){neopixelWrite(STATUS_RGB_PIN,c.r,c.g,c.b);previous=c;}
}
void startActivity(z::Activity a){ledActivity=a;ledInFlight=true;serviceLED();}
void stopActivity(bool error){if(ledInFlight)ledEndedAt=millis();ledInFlight=false;ledError=error;serviceLED();}
#else
void serviceLED(){}
void startActivity(z::Activity){}
void stopActivity(bool){}
#endif
void ledWait(uint32_t duration){const uint32_t start=millis();while(uint32_t(millis()-start)<duration){serviceLED();delay(1);}}
bool safeOTA(){return storageReady&&!soc.busy()&&!soc.locked()&&!prefs.isKey("pending")&&!maintenance();}

bool auth(){
 if(!lan(web.client().remoteIP())||strlen(cfg.token)<32){web.send(403,"text/plain","Forbidden");return false;}
 String s=web.header("Authorization"),wanted=String("Bearer ")+cfg.token;
 if(s.length()!=wanted.length()){web.send(401,"text/plain","Unauthorized");return false;}
 unsigned diff=0;for(size_t i=0;i<s.length();i++)diff|=s[i]^wanted[i];
 if(diff){web.send(401,"text/plain","Unauthorized");return false;}return true;
}
void json(int code,const String& body){web.sendHeader("Cache-Control","no-store");web.send(code,"application/json",body);}
bool probeReady(){
 return configured&&online&&uartReady&&!probeActive&&!soc.busy()&&!maintenance()&&
 millis()>=15000&&uint32_t(millis()-uartChangedAt)>=5000&&uint32_t(millis()-onlineSince)>=5000&&(!hasProbed||uint32_t(millis()-lastProbe)>=10000);
}
String hexFrame(const uint8_t* b,size_t n){
 const char* h="0123456789ABCDEF";String s;s.reserve(3*n);
 for(size_t i=0;i<n;++i){if(i)s+=' ';s+=h[b[i]>>4];s+=h[b[i]&15];}return s;
}
// Passive capture before the first probe. Only UART payloads, not USB packets.
void captureStartupRx(){
 if(!uartReady||commissioned()||probeActive||hasProbed)return;
 for(unsigned i=0;i<256&&rtu.available();++i){
  int value=rtu.read();if(value<0)break;
  const uint32_t now=millis();if(!startupRxTotal)startupRxFirstMs=now;
  startupRxLastMs=now;if(startupRxTotal!=UINT32_MAX)++startupRxTotal;
  if(startupRxStored<sizeof startupRx)startupRx[startupRxStored++]=uint8_t(value);
 }
}
class Bus {
public:
 uint32_t now()const{return millis();}
 // One transaction at a time; CH343P is an external USB device and UART bridge.
 // UART initialization is not a measurement of USB host enumeration.
 size_t exchange(const uint8_t* req,size_t len,uint8_t* out,uint32_t timeout,bool& sent,bool& invalid){
  sent=false;invalid=false;
  if(!configured||!uartReady||!online||WiFi.status()!=WL_CONNECTED||maintenance()||len<8)return 0;
  if(!readAllowed(commissioned(),probeActive,req[1],z::be(req+2),z::be(req+4))&&
     (!RTU_WRITE_TESTED||!commissioned()||probeActive||req[1]!=16)&&
     !trialFrameAllowed(req,len)){invalid=true;return 0;}
  while(uint32_t(millis()-lastExchangeEnd)<40){serviceLED();delay(1);}
  uint32_t quiet=millis(),start=quiet;
  while(uint32_t(millis()-quiet)<40){
   while(rtu.available()){rtu.read();++discardedRx;quiet=millis();if(uint32_t(quiet-start)>250){invalid=true;lastLinkResult="No quiet RX";return 0;}}
   if(uint32_t(millis()-start)>250){invalid=true;lastLinkResult="No quiet RX";return 0;}serviceLED();delay(1);
  }
  if(WiFi.status()!=WL_CONNECTED){invalid=true;lastLinkResult="Wi-Fi lost; not sent";return 0;}
  startActivity(req[1]==16?z::Activity::Write:z::Activity::Read);
  if(rtu.write(req,len)!=len){invalid=true;lastExchangeEnd=millis();lastLinkResult="UART TX failed";return 0;}
  rtu.flush(true);sent=true;
  z::RtuRx frame(out,req[0],req[1],z::be(req+4));start=millis();uint32_t last=start;
  while(uint32_t(millis()-start)<timeout){
   while(rtu.available()){
    int byte=rtu.read();if(byte<0)break;
    frame.push(uint8_t(byte));last=millis();
    if(frame.invalid)break;
   }
   if(frame.invalid){invalid=true;break;}
   if(frame.complete()&&uint32_t(millis()-last)>=40){invalid=!frame.valid();lastExchangeEnd=millis();return frame.n;}
   serviceLED();delay(1);
  }
  invalid=invalid||frame.n!=0;lastExchangeEnd=millis();return frame.n;
 }
 uint8_t readRegs(uint8_t fc,uint16_t start,uint16_t count,uint16_t* out){
  lastTxHex=lastRxHex="-";lastLinkResult="Not sent";lastSent=false;discardedRx=0;
  if(!uartReady||!online||(!commissioned()&&!probeActive))return 10;
  if(!readAllowed(commissioned(),probeActive,fc,start,count))return 3;
  uint8_t q[8],r[256];bool sent,invalid;
  auto l=z::readFrame(q,UNIT,fc,start,count);lastTxHex=hexFrame(q,l);
  auto n=exchange(q,l,r,3000,sent,invalid);lastSent=sent;lastRxHex=hexFrame(r,n);
  if(!invalid&&sent&&z::readResponse(r,n,UNIT,fc,count,out)){
   successful++;hasBusOK=true;lastBusOK=millis();lastLinkResult="CRC OK";stopActivity(false);return 0;
  }
  failed++;uint8_t ex=invalid?0:z::exception(r,n,UNIT,fc);
  if(ex)lastLinkResult="RTU exception";
  else if(sent)lastLinkResult=n?"Invalid/incomplete RTU reply":"No reply";
  stopActivity(true);return ex?ex:11;
 }
 bool read(z::Block& b){bool ok=readRegs(3,z::START,z::N,b.data())==0;cacheValid=ok;if(ok){cached=b;cacheAt=millis();}return ok;}
 int write(const z::Block& b){
  const bool trialOK=trialSendAuthorized()&&z::trialCommand(b,Z_BATTERY_ID);
  if(!(RTU_WRITE_TESTED&&commissioned()&&cfg.writes&&storageReady)&&!trialOK)return -1;
  cacheValid=false;uint8_t q[64],r[256];bool sent,invalid;
  const size_t qlen=z::writeFrame(q,UNIT,b);
  if(trialOK){trialTxHex=hexFrame(q,qlen);trialRxHex="-";trialWriteSent=false;trialWriteResult="Attempting";trialAttemptTime=ntpLastSyncEpoch.load()?localTimestamp(time(nullptr)):String("null");}
  size_t n=exchange(q,qlen,r,15000,sent,invalid);
  bool ack=sent&&!invalid&&n&&z::writeAck(r,n,UNIT);stopActivity(!ack);
  if(trialOK){trialWriteSent=sent;trialRxHex=hexFrame(r,n);
   trialWriteResult=!sent?"Not sent or partial TX":invalid?"Invalid reply":!n?"No ACK":ack?"CRC OK":"Invalid ACK";}
  if(!sent||invalid)return -1;
  if(!n)return 0;
  return ack?1:-1;
 }
} bus;
String probeOne(uint16_t start,uint16_t count,bool& pass){
 uint16_t v[29]{};uint32_t began=millis();
 uint8_t e=bus.readRegs(3,start,count,v);pass=e==0;
 String s="{\"start\":"+String(start)+",\"count\":"+String(count)+",\"sent\":"+(lastSent?"true":"false")+",\"modbus_error\":"+String(e)+",\"result\":\""+lastLinkResult+"\",\"tx\":\""+lastTxHex+"\",\"rx\":\""+lastRxHex+"\",\"discarded_rx_bytes\":"+String(discardedRx)+",\"elapsed_ms\":"+String(uint32_t(millis()-began))+",\"registers\":";
 if(!pass)return s+"null}";
 s+="[";for(uint16_t i=0;i<count;i++){if(i)s+=",";s+=String(v[i]);}return s+"]}";
}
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
 s+=",\"board\":\""+String(BOARD_ID)+"\",\"image_profile\":\""+String(IMAGE_PROFILE)+"\",\"transport\":\""+String(TRANSPORT_ID)+"\",\"usb_host_status\":\"not_observable\",\"uart_ready\":";s+=uartReady?"true":"false";
 s+=",\"uart_baud\":"+String(cfg.serial.baud)+",\"uart_stop\":"+String(cfg.serial.stop)+",\"uart_format\":\""+String(stopLabel(cfg.serial.stop))+"\"";
 s+=",\"link_ok\":";s+=(hasBusOK&&uint32_t(millis()-lastBusOK)<15000)?"true":"false";
 s+=",\"probe_ready\":";s+=probeReady()?"true":"false";s+=",\"probe_passed\":";s+=probePassed?"true":"false";
 s+=",\"last_pair\":";s+=lastPair;
 s+=",\"startup_rx_bytes\":";s+=String(startupRxTotal);
 s+=",\"startup_rx_hex\":\"";s+=hexFrame(startupRx,startupRxStored);s+="\"";
 s+=",\"startup_rx_first_ms\":";s+=String(startupRxFirstMs);
 s+=",\"startup_rx_last_ms\":";s+=String(startupRxLastMs);
 s+=",\"startup_rx_truncated\":";s+=startupRxTotal>startupRxStored?"true":"false";

 s+=",\"trial_supported\":";s+=trialSupported()?"true":"false";
 s+=",\"trial_available\":";s+=trialAvailable()?"true":"false";
 s+=",\"trial_used\":";s+=trialUsed()?"true":"false";
 s+=",\"trial_write_sent\":";s+=trialWriteSent?"true":"false";
 s+=",\"trial_write_tx\":\"";s+=trialTxHex;s+="\"";
 s+=",\"trial_write_rx\":\"";s+=trialRxHex;s+="\"";
 s+=",\"trial_write_result\":\"";s+=trialWriteResult;s+="\"";
 s+=",\"trial_attempt_time\":";s+=trialAttemptTime;
 s+=",\"writes_enabled\":";s+=writeEnabled()?"true":"false";s+=",\"pending\":";s+=(soc.busy()||soc.locked())?"true":"false";
 s+=",\"locked\":";s+=soc.locked()?"true":"false";s+=",\"result\":\"";s+=soc.result;s+="\"";
 s+=",\"uptime\":";s+=String(millis()/1000);
 s+=wifiDiagnostics();s+=clockDiagnostics();
 s+=",\"ok\":";s+=String(successful);s+=",\"errors\":";s+=String(failed);
 if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){s+=",\"soc\":";s+=String(100-cached[z::DI]);s+=",\"dod\":";s+=String(cached[z::DI]);s+=",\"eod\":";s+=String(cached[z::EI]);}else s+=",\"soc\":null,\"dod\":null";
 s+=",\"fresh\":";s+=(cacheValid&&uint32_t(millis()-cacheAt)<15000)?"true":"false";s+="}";return s;
}
#include "ui.h"
void setupHTTP(){
 const char* headers[]={"Authorization"};web.collectHeaders(headers,1);
 web.on("/",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}web.sendHeader("Cache-Control","no-store");web.send_P(200,"text/html",PAGE);});
 web.on("/healthz",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}json(200,String("{\"version\":\"")+VERSION+"\",\"boot_id\":"+String(bootId)+",\"uptime\":"+String(millis()/1000)+"}");});
 web.on("/api/status",HTTP_GET,[]{if(!auth())return;json(200,state());});
 web.on("/api/inspect",HTTP_GET,[]{if(!auth())return;if(soc.busy()||maintenance()){json(409,"{\"error\":\"busy\"}");return;}
  z::Block b;if(!bus.read(b)){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  lastPoll=millis();json(200,String("{\"start\":4164,\"registers\":")+blockJson(b)+"}");});
 web.on("/api/uart/profile",HTTP_POST,[]{if(!auth())return;
  if(!configReady||probeActive||!safeOTA()){json(409,"{\"error\":\"busy or locked\"}");return;}
  uint32_t baud,stop;
  if(!number(web.arg("baud"),baud)||!number(web.arg("stop"),stop)||!supportedBaud(baud)||!supportedStop(stop)){
   json(400,"{\"error\":\"unsupported UART profile\"}");return;
  }
  UartProfile profile{baud,uint8_t(stop),{}};
  if(sameProfile(cfg.serial,profile)&&uartReady){json(200,state());return;}
  Settings next=cfg;if(!changeProfile(next,profile)){json(400,"{\"error\":\"invalid UART profile\"}");return;}
  // Suspend all data paths before saving. No traffic can be sent with stale approval.
  uartReady=false;rtu.end();clearLinkEvidence();disconnectClients();cfg.uart=cfg.writes=0;
  if(!saveSettings(settingsStore,next)){json(500,"{\"error\":\"profile save failed; UART disabled, retry\"}");return;}
  cfg=next;
  if(!initUART()){json(503,state());return;}
  json(200,state());
 });
 web.on("/api/uart/probe",HTTP_POST,[]{if(!auth())return;
  if(web.arg("confirmed")!="YES"||!probeReady()){json(409,state());return;}
  captureStartupRx();probeActive=true;probePassed=false;bool firstOK=false,secondOK=false;
  String first=probeOne(0x0440,29,firstOK);
  ledWait(4000);
  String second=probeOne(0x1044,19,secondOK);
  probeActive=false;hasProbed=true;lastProbe=millis();probePassed=firstOK&&secondOK;
  lastPair="["+first+","+second+"]";lastPoll=millis();json(200,state());
 });
 web.on("/api/logs",HTTP_GET,[]{if(!auth())return;String s="{\"state\":"+state();
  if(storageReady&&prefs.isKey("pending")){z::Journal j;if(prefs.getBytes("pending",&j,sizeof j)==sizeof j&&j.valid(UNIT,Z_BATTERY_ID)){s+=",\"before\":"+blockJson(j.before)+",\"expected\":"+blockJson(j.expected);}else s+=",\"journal_error\":true";}
  Receipt rec{};if(storageReady&&prefs.getBytesLength("last")==sizeof rec&&prefs.getBytes("last",&rec,sizeof rec)==sizeof rec&&rec.record.valid(UNIT,Z_BATTERY_ID)){s+=",\"last_expected\":"+blockJson(rec.record.expected);s+=",\"last_before\":"+blockJson(rec.record.before);s+=",\"last_applied\":";s+=rec.applied?"true":"false";}
  json(200,s+"}");});
 web.on("/api/soc/trial",HTTP_POST,[]{if(!auth())return;
  if(web.arg("confirmed")!="YES"||!trialAvailable()||!soc.enqueueTrial(millis())){json(409,state());return;}
  json(202,state());
 });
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
  if(c.writes&&!RTU_WRITE_TESTED){json(400,"{\"error\":\"read-only CH343P test firmware\"}");return;}
  if((c.uart&&!cfg.uart&&(!probePassed||web.arg("hardware")!="YES"))||(c.writes&&!cfg.writes&&web.arg("profile")!="YES")){json(400,"{\"error\":\"commissioning confirmation required\"}");return;}
  IPAddress ip;for(const char* x:{c.updateHost,c.ntp,c.clients[0],c.clients[1],c.clients[2]})if(*x&&(!localIP(x,ip)||!lan(ip))){json(400,"{\"error\":\"local subnet only\"}");return;}
  if(!saveSettings(settingsStore,c)){json(400,"{\"error\":\"settings invalid or save failed\"}");return;}
  json(200,"{\"result\":\"saved; rebooting\"}");rebootAt=millis()+1500;
 });
 web.on("/api/ota/status",HTTP_GET,[]{if(!auth())return;web.send(200,"text/plain",otaResult);});
 web.on("/api/ota/check",HTTP_POST,[]{if(!auth())return;if(!safeOTA()||!*cfg.updateHost||!*cfg.updateKey){web.send(409,"text/plain","Busy, locked or update source not configured");return;}updateRequested=true;otaResult="Ellenorzes sorban";web.send(202,"text/plain",otaResult);});
 web.on("/api/ota/upload",HTTP_POST,[]{
  if(!auth()){uploaded.abort();return;}
  if(!uploadAuthorized||!uploadOK||!uploaded.finish(uploadSHA)){uploaded.abort();web.send(400,"text/plain","OTA rejected: size, hash, hardware profile, busy or invalid image");uploadOK=uploadAuthorized=false;return;}
  uploadOK=uploadAuthorized=false;otaResult="Fajl telepitve";web.send(200,"text/plain","OK; restarting");rebootAt=millis()+1500;
 },[]{
  HTTPUpload& u=web.upload();
  if(u.status==UPLOAD_FILE_START){
   uploaded.abort();uploadAuthorized=false;uploadOK=false;
   uint32_t size;String header=web.header("Authorization");
   uploadSHA=web.arg("sha256");
   if(lan(web.client().remoteIP())&&sameSecret(header,String("Bearer ")+cfg.token)&&safeOTA()&&hexString(uploadSHA.c_str(),64)&&number(web.arg("size"),size)&&u.filename.endsWith(".bin")){
    uploadAuthorized=true;uploadAt=millis();uploadOK=uploaded.begin(size);serviceLED();}
  }else if(u.status==UPLOAD_FILE_WRITE){uploadAt=millis();if(uploadOK)uploadOK=uploaded.write(u.buf,u.currentSize);}
  else if(u.status==UPLOAD_FILE_ABORTED){uploaded.abort();uploadAuthorized=uploadOK=false;}
 });
 web.on("/api/wifi/reset",HTTP_POST,[]{if(!auth())return;if(!safeOTA()||web.arg("confirm")!="YES"){web.send(409);return;}if(!settingsStore.remove("config")){web.send(500);return;}web.send(200,"text/plain","Setup AP after reboot");rebootAt=millis()+1500;});
 web.onNotFound([]{web.send(404,"text/plain","Not found");});
}
struct Client {WiFiClient conn;uint8_t b[260];size_t n=0;uint32_t start=0,last=0;};
Client clients[3];
void reset(Client& c){c.conn.stop();c.n=0;c.start=c.last=0;}
void disconnectClients(){for(auto& c:clients)reset(c);}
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
 else if((millis()/5000)%3==1){oled.print("CH343: ");oled.println(!uartReady?"UART ERR":!commissioned()?(probePassed?"TEST OK":"TEST ONLY"):hasBusOK&&millis()-lastBusOK<15000?"OK":"NO DATA");
 oled.print(cfg.serial.baud);oled.print(" ");oled.println(stopLabel(cfg.serial.stop));
 oled.print("Min SOC: ");if(cacheValid&&millis()-cacheAt<15000&&z::validBlock(cached,Z_BATTERY_ID)){oled.print(100-cached[z::DI]);oled.println("%");}else oled.println("--");
 oled.println(soc.locked()?"WRITE LOCKED":soc.busy()?"WORKING":writeEnabled()?"SOC enabled":"READ ONLY");oled.print("OK ");oled.print(successful);oled.print(" ERR ");oled.println(failed);}
 else {oled.println(VERSION);oled.print("Up ");oled.print(millis()/1000);oled.println(" s");oled.println(otaResult.substring(0,42));}
 oled.display();
}
bool connectWiFi(const Settings& c,bool keepAP){
 WiFi.persistent(false);if(!WiFi.mode(keepAP?WIFI_AP_STA:WIFI_STA))return false;WiFi.setAutoReconnect(!keepAP);
 applyWiFiRadioProfile();
 IPAddress a;if(*c.ip){if(!localIP(c.ip,a)||!WiFi.config(a,IPAddress(0,0,0,0),IPAddress(255,255,255,0),IPAddress(0,0,0,0),IPAddress(0,0,0,0)))return false;}
 else if(!WiFi.config(INADDR_NONE,INADDR_NONE,INADDR_NONE))return false;
 WiFi.begin(c.ssid,c.pass);applyWiFiRadioProfile();return true;
}
bool portalClient(){return provisioning&&portal.client().localIP()==WiFi.softAPIP()&&portal.client().remoteIP()[0]==192&&portal.client().remoteIP()[1]==168&&portal.client().remoteIP()[2]==4;}
void setupPortal(){
 WiFi.persistent(false);WiFi.mode(WIFI_AP);WiFi.softAPConfig(IPAddress(192,168,4,1),IPAddress(192,168,4,1),IPAddress(255,255,255,0));
 String name="Zolee-Sofar-"+String(uint32_t(ESP.getEfuseMac()&0xffffff),HEX);
 if(!WiFi.softAP(name.c_str(),nullptr,1,0,1)){configFault=true;return;}
 applyWiFiRadioProfile();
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
   applyWiFiRadioProfile();
   if(saveSettings(settingsStore,candidate)){setupMessage="Mentve. Uj IP: "+WiFi.localIP().toString()+":8095; AP kikapcsol.";trying=false;rebootAt=millis()+4000;}
   else {setupMessage="Mentesi hiba";trying=false;WiFi.disconnect(false,false);WiFi.mode(WIFI_AP);applyWiFiRadioProfile();}
  }else if(millis()-tryStart>=30000){trying=false;WiFi.disconnect(false,false);WiFi.mode(WIFI_AP);applyWiFiRadioProfile();setupMessage="Nem sikerult. Ellenorizd az SSID-t es jelszot.";}
 }
}
bool networkConfigured=false;
void tickUpdates(){
 if(!online)return;
 IPAddress ntp,host;bool localTime=*cfg.ntp&&localIP(cfg.ntp,ntp)&&lan(ntp);
 if(localTime&&!ntpStarted){sntp_set_time_sync_notification_cb(ntpSyncNotification);configTzTime("CET-1CEST,M3.5.0,M10.5.0/3",cfg.ntp);ntpStarted=true;}
 if(cfg.autoUpdate&&localTime&&!maintenance()&&safeOTA()){
  time_t now=time(nullptr);struct tm t{};
  if(ntpLastSyncEpoch.load()!=0&&now>1700000000&&localtime_r(&now,&t)&&t.tm_hour==0){
   uint32_t day=(t.tm_year+1900)*1000+t.tm_yday;
   if(day!=lastAutoDay&&settingsStore.putUInt("otaDay",day)==sizeof(uint32_t)){lastAutoDay=day;updateRequested=true;}
  }
 }
 if(!updateRequested)return;
 updateRequested=false;
 if(!safeOTA()||!*cfg.updateHost||!localIP(cfg.updateHost,host)||!lan(host)||!*cfg.updateKey){otaResult="Frissites tiltva / forras hiba";return;}
 for(auto& c:clients)reset(c);
 bool restart=false;
 // Keep LED in OTA state throughout blocking download.
 otaDownloading=true;serviceLED();otaResult=downloadUpdate(cfg,restart);otaDownloading=false;if(restart)rebootAt=millis()+1500;
}
}
void setup(){
#if defined(ZSDI_BOARD_N16R8)
 // Do not write application debug output to the inverter UART0. ROM/bootloader output is separate.
 esp_log_level_set("*",ESP_LOG_NONE);
 neopixelWrite(STATUS_RGB_PIN,0,0,0);
#endif
 storageReady=prefs.begin("zsofar",false);if(!storageReady)soc.lock("nvs_unavailable");
 else if(prefs.isKey("pending")){if(prefs.getBytesLength("pending")==sizeof soc.j&&prefs.getBytes("pending",&soc.j,sizeof soc.j)==sizeof soc.j&&soc.j.valid(UNIT,Z_BATTERY_ID))soc.lock("pending_after_reboot");else soc.lock("corrupt_pending");}
 configReady=settingsStore.begin("zsettings",false);
 if(configReady){
  lastAutoDay=settingsStore.getUInt("otaDay",0);
  if(settingsStore.isKey("config")){
   const size_t len=settingsStore.getBytesLength("config");
   bool loaded=false;
   if(len==sizeof cfg)loaded=settingsStore.getBytes("config",&cfg,sizeof cfg)==sizeof cfg;
   else if(len==sizeof(SettingsV4)){
    SettingsV4 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg)&&saveSettings(settingsStore,cfg);
   }
   configured=loaded&&validSettings(cfg);configFault=!configured;
   if(configured&&settingsStore.getString("board")!=BOARD_ID){
    cfg.uart=cfg.writes=0;
    if(!saveSettings(settingsStore,cfg)||settingsStore.putString("board",BOARD_ID)!=strlen(BOARD_ID)){configured=false;configFault=true;}
   }
  }
 }else configFault=true;
 // Load the saved profile before touching the inverter UART; no automatic reads before approval.
 if(!configFault)initUART();
 if(Z_OLED){Wire.begin(SDA_PIN,SCL_PIN);Wire.setTimeOut(30);Wire.beginTransmission(Z_OLED_ADDR);
  if(Wire.endTransmission()==0){displayReady=oled.begin(SSD1306_SWITCHCAPVCC,Z_OLED_ADDR,false,false);if(displayReady)oled.ssd1306_command(SSD1306_SETCONTRAST),oled.ssd1306_command(cfg.contrast);}}
 setupHTTP();if(configured)networkConfigured=connectWiFi(cfg,false);else if(!configFault)setupPortal();
 bootId=esp_random(); // Opaque per-boot marker for browser-side restart confirmation.
 display();
}
void loop(){
 captureStartupRx();
 if(rebootAt&&int32_t(millis()-rebootAt)>=0){ESP.restart();return;}
 if(provisioning){tickPortal();serviceLED();if(millis()-lastOLED>=1000){lastOLED=millis();display();}delay(2);return;}
 bool connected=networkConfigured&&WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP());
 if(connected){configuredIP=WiFi.localIP();mask=WiFi.subnetMask();connected=mask==IPAddress(255,255,255,0); // explicit /24 LAN
  allowed=allowed2=allowed3=IPAddress(0,0,0,0);allowed.fromString(cfg.clients[0]);allowed2.fromString(cfg.clients[1]);allowed3.fromString(cfg.clients[2]);}
 if(connected&&!online){applyWiFiRadioProfile();onlineSince=millis();}
 if(!connected&&online){probePassed=false;++wifiDisconnects;}
 online=connected;serviceLED();
 if(online&&!services){tcp.begin();web.begin();services=true;}
 if(!online&&services){for(auto &c:clients)reset(c);tcp.end();web.stop();services=false;ntpStarted=false;}
 if(networkConfigured&&!online&&millis()-lastReconnect>=15000){lastReconnect=millis();WiFi.reconnect();}
 if(uploaded.busy()&&millis()-uploadAt>15000){uploaded.abort();uploadAuthorized=uploadOK=false;}
 if(services){web.handleClient();if(!maintenance())pollTCP();tickUpdates();}
 if(!maintenance())soc.tick(millis(),bus,journal,UNIT,Z_BATTERY_ID);
 if(online&&commissioned()&&!soc.busy()&&!maintenance()&&millis()-lastPoll>=10000){lastPoll=millis();bus.read(cached);}
 if(millis()-lastOLED>=1000){lastOLED=millis();display();}
 serviceLED();delay(2);
}


