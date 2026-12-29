#include <Arduino.h>
#include <driver/uart.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_sntp.h>
#include <atomic>
#include "board_profile.h"
#include "led_status.h"
#include <esp32-hal-rgb-led.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include "link_policy.h"
#include "modules.h"
#include "rtu_rx.h"
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <DNSServer.h>
#include <time.h>
#include "settings.h"
#include "ota.h"
#include "oled_gfx.h"
#include "protocol.h"
#include "soc.h"
#include "clock.h"
#if __has_include("local_config.h")
#include "local_config.h"
#else
#include "local_config.example.h"
#endif
namespace {
constexpr uint8_t UNIT=1;
constexpr uint16_t PORT=13031;
HardwareSerial& rtu=Serial0;
constexpr uart_port_t RTU_UART=UART_NUM_0;
bool uartReady=false;
String lastTxHex="-",lastRxHex="-",lastLinkResult="No data";
String writeTx="-",writeRx="-",writeResult="Not sent",writeTime="null";
bool writeSent=false;
uint32_t discardedRx=0;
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
uint32_t lastAutoDay=0,clockDay=0;
enum class ClockStage {Idle,Precheck,Verify,Review};
ClockStage clockStage=ClockStage::Idle;
bool clockLocked=false,clockCommissioned=false,clockManual=false;
uint32_t clockDue=0,clockPrevious=0,clockObserved=0;
unsigned clockAttempts=0;
const char* clockResult="idle";
bool clockBusy(){return clockStage!=ClockStage::Idle;}

z::Soc soc;
bool operationBusy(){return soc.busy()||clockBusy();}
OledGfx oled;
z::OledService oledService;
struct OledBus {
 bool started=false;
 uint8_t begin(){
  if(started){if(!Wire.end())return 254;started=false;}
  started=Wire.begin(SDA_PIN,SCL_PIN,z::OLED_CLOCK_HZ);
  if(!started)return 255;
  Wire.setTimeOut(30);return 0;
 }
 uint8_t send(uint8_t control,const uint8_t* data,size_t count){
  Wire.beginTransmission(Z_OLED_ADDR);
  const bool controlOK=Wire.write(control)==1;
  const bool dataOK=Wire.write(data,count)==count;
  const uint8_t result=Wire.endTransmission();
  return result?result:(!controlOK||!dataOK?1:0);
 }
} oledBus;
bool online=false, services=false, storageReady=false;
uint32_t lastPoll=0,lastReconnect=0,lastBusOK=0,lastExchangeEnd=0,cacheAt=0;
esp_reset_reason_t resetReason=ESP_RST_UNKNOWN;
const char* resetReasonName(){
 switch(resetReason){
  case ESP_RST_POWERON:return "power_on";
  case ESP_RST_EXT:return "external";
  case ESP_RST_SW:return "software";
  case ESP_RST_PANIC:return "panic";
  case ESP_RST_INT_WDT:return "interrupt_watchdog";
  case ESP_RST_TASK_WDT:return "task_watchdog";
  case ESP_RST_WDT:return "watchdog";
  case ESP_RST_DEEPSLEEP:return "deep_sleep";
  case ESP_RST_BROWNOUT:return "brownout";
  case ESP_RST_SDIO:return "sdio";
  default:return "unknown";
 }
}
bool hasBusOK=false;
z::Block cached{};
z::ModuleScan moduleScan;
z::PackSocPoll packSoc;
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
void startActivity(z::Activity a);
void stopActivity(bool error);
void disconnectClients();
void clearLinkEvidence(){
 hasBusOK=cacheValid=false;
 lastBusOK=cacheAt=discardedRx=successful=failed=0;
 lastTxHex=lastRxHex="-";lastLinkResult="No data";
 lastExchangeEnd=millis();lastPoll=lastExchangeEnd-BATTERY_POLL_MS;
 moduleScan.reset(cfg.expectedModules);packSoc.reset();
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
 return uartReady;
}
bool commissioned(){return configured&&uartReady;}
bool writeEnabled(){return commissioned()&&cfg.writes&&storageReady&&!soc.locked()&&!maintenance();}
bool socSendAuthorized(const z::Block& b){
 if(!writeEnabled()||soc.stage!=z::Stage::Send||!soc.j.valid(UNIT,Z_BATTERY_ID))return false;
 z::Block expected{},command{};
 if(!z::target(soc.j.before,Z_BATTERY_ID,soc.requested,expected,command)||expected!=soc.j.expected||command!=b)return false;
 z::Journal saved{};
 return prefs.getBytesLength("pending")==sizeof saved&&
  prefs.getBytes("pending",&saved,sizeof saved)==sizeof saved&&saved.valid(UNIT,Z_BATTERY_ID)&&
  saved.before==soc.j.before&&saved.expected==soc.j.expected;
}
bool lan(IPAddress ip){
 return online&&net::sameLAN(networkValue(configuredIP),networkValue(ip),networkValue(mask));
}
bool maintenance(){return rebootAt||uploaded.busy()||updateRequested||otaDownloading;}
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
 in.locked=soc.locked()||clockLocked;
 in.uart=uartReady;
 in.healthy=hasBusOK&&uint32_t(now-lastBusOK)<LINK_FRESH_MS;
 in.commissioned=commissioned();
 in.attempted=failed||successful;
 in.error=ledError&&(failed||successful);
 in.activity=activity;
 auto c=z::ledColor(in,now);
 static z::RGB previous{255,255,255};
 if(!(c==previous)){neopixelWrite(STATUS_RGB_PIN,c.r,c.g,c.b);previous=c;}
}
void startActivity(z::Activity a){ledActivity=a;ledInFlight=true;serviceLED();}
void stopActivity(bool error){if(ledInFlight)ledEndedAt=millis();ledInFlight=false;ledError=error;serviceLED();}
bool safeOTA(){return storageReady&&!operationBusy()&&!soc.locked()&&!clockLocked&&!prefs.isKey("pending")&&!maintenance();}

bool auth(){
 if(!lan(web.client().remoteIP())||strlen(cfg.token)<32){web.send(403,"text/plain","Forbidden");return false;}
 String s=web.header("Authorization"),wanted=String("Bearer ")+cfg.token;
 if(s.length()!=wanted.length()){web.send(401,"text/plain","Unauthorized");return false;}
 unsigned diff=0;for(size_t i=0;i<s.length();i++)diff|=s[i]^wanted[i];
 if(diff){web.send(401,"text/plain","Unauthorized");return false;}return true;
}
void json(int code,const String& body){web.sendHeader("Cache-Control","no-store");web.send(code,"application/json",body);}
String hexFrame(const uint8_t* b,size_t n){
 const char* h="0123456789ABCDEF";String s;s.reserve(3*n);
 for(size_t i=0;i<n;++i){if(i)s+=' ';s+=h[b[i]>>4];s+=h[b[i]&15];}return s;
}
class Bus {
public:
 uint32_t now()const{return millis();}
 // One transaction at a time; CH343P is the onboard USB-UART bridge.
 // UART initialization is not a measurement of USB host enumeration.
 size_t exchange(const uint8_t* req,size_t len,uint8_t* out,uint32_t timeout,bool& sent,bool& invalid){
  sent=false;invalid=false;
  if(!configured||!uartReady||!online||WiFi.status()!=WL_CONNECTED||maintenance()||len<8)return 0;
  // FC16: journal-checked SOC/RTC, authorized raw TCP, or the fixed module selector.
  if(!readAllowed(req[1],z::be(req+2),z::be(req+4))&&req[1]!=16&&req[1]!=6){invalid=true;return 0;}
  while(uint32_t(millis()-lastExchangeEnd)<40){serviceLED();delay(1);}
  uint32_t quiet=millis(),start=quiet;
  while(uint32_t(millis()-quiet)<40){
   while(rtu.available()){rtu.read();++discardedRx;quiet=millis();if(uint32_t(quiet-start)>250){invalid=true;lastLinkResult="No quiet RX";return 0;}}
   if(uint32_t(millis()-start)>250){invalid=true;lastLinkResult="No quiet RX";return 0;}serviceLED();delay(1);
  }
  if(WiFi.status()!=WL_CONNECTED){invalid=true;lastLinkResult="Wi-Fi lost; not sent";return 0;}
  startActivity((req[1]==16||req[1]==6)?z::Activity::Write:z::Activity::Read);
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
  lastTxHex=lastRxHex="-";lastLinkResult="Not sent";discardedRx=0;
  if(!commissioned()||!online)return 10;
  if(!readAllowed(fc,start,count))return 3;
  uint8_t q[8],r[256];bool sent,invalid;
  auto l=z::readFrame(q,UNIT,fc,start,count);lastTxHex=hexFrame(q,l);
  auto n=exchange(q,l,r,3000,sent,invalid);lastRxHex=hexFrame(r,n);
  if(!invalid&&sent&&z::readResponse(r,n,UNIT,fc,count,out)){
   successful++;hasBusOK=true;lastBusOK=millis();lastLinkResult="CRC OK";stopActivity(false);return 0;
  }
  failed++;uint8_t ex=invalid?0:z::exception(r,n,UNIT,fc);
  if(ex)lastLinkResult="RTU exception";
  else if(sent)lastLinkResult=n?"Invalid/incomplete RTU reply":"No reply";
  stopActivity(true);return ex?ex:11;
 }
 bool read(z::Block& b){bool ok=readRegs(3,z::START,z::N,b.data())==0;cacheValid=ok;if(ok){cached=b;cacheAt=millis();}return ok;}
 bool readModule(uint16_t address,uint16_t& value){
  if(address!=z::MODULE_ACTIVE&&address!=z::MODULE_TOTAL&&address!=z::MODULE_SOC&&address!=z::PACK_SOC&&address!=z::MODULE_SELECT)return false;
  return readRegs(3,address,1,&value)==0;
 }
 bool selectModule(uint8_t index){
  if(index>=cfg.expectedModules||!writeEnabled()||operationBusy()||clockLocked||prefs.isKey("pending"))return false;
  uint16_t value=z::selectorValue(index);uint8_t q[16],rx[256];bool sent=false,invalid=false;
  size_t len=z::writeRegisters(q,UNIT,z::MODULE_SELECT,&value,1);
  size_t n=exchange(q,len,rx,3000,sent,invalid);
  bool ok=sent&&!invalid&&z::writeAck(rx,n,UNIT,z::MODULE_SELECT,1);
  if(ok){++successful;hasBusOK=true;lastBusOK=millis();}else ++failed;
  stopActivity(!ok);return ok;
 }
 int sendWrite(uint16_t start,uint16_t count,const uint8_t* q,size_t qlen){
  uint8_t r[256];bool sent,invalid;
  writeTx=hexFrame(q,qlen);writeRx="-";writeSent=false;writeResult="Attempting";
  writeTime=ntpLastSyncEpoch.load()?localTimestamp(time(nullptr)):String("null");
  size_t n=exchange(q,qlen,r,15000,sent,invalid);
  bool ack=sent&&!invalid&&z::writeAck(r,n,UNIT,start,count);stopActivity(!ack);
  writeSent=sent;writeRx=hexFrame(r,n);
  writeResult=!sent?"Not sent or partial TX":invalid?"Invalid reply":!n?"No ACK":ack?"CRC OK":"Invalid ACK";
  if(!sent||invalid)return -1;
  if(!n)return 0;
  return ack?1:-1;
 }
 int write(const z::Block& b){
  if(!socSendAuthorized(b))return -1;
  cacheValid=false;uint8_t q[64];auto n=z::writeFrame(q,UNIT,b);
  return sendWrite(z::START,z::N,q,n);
 }
 uint8_t rawWrite(const uint8_t* tcpFrame,size_t length,const z::Request& r){
  if(!writeEnabled()||!cfg.rawClient||operationBusy()||clockLocked||prefs.isKey("pending"))return 6;
  uint8_t q[256],rx[256];bool sent=false,invalid=false;
  size_t n=length-6;std::memcpy(q,tcpFrame+6,n);n=z::appendCrc(q,n);
  writeTime=ntpLastSyncEpoch.load()?localTimestamp(time(nullptr)):String("null");
  writeTx=hexFrame(q,n);cacheValid=false;
  size_t got=exchange(q,n,rx,15000,sent,invalid);
  bool ok=sent&&!invalid&&got==8&&z::crcOk(rx,got)&&std::equal(q,q+6,rx);
  writeSent=sent;writeRx=hexFrame(rx,got);
  auto ex=invalid?0:z::exception(rx,got,r.unit,r.fc);
  writeResult=ok?"ACK only":ex?"RTU exception":!sent?"Not sent or partial TX":!got?"No ACK":"Invalid ACK";
  if(ok){++successful;hasBusOK=true;lastBusOK=millis();}else ++failed;
  stopActivity(!ok);return ok?0:ex?ex:11;
 }
 int writeClock(const z::ClockValues& v){
  if(!writeEnabled()||clockStage!=ClockStage::Precheck||!clockLocked||!prefs.getBool("rtcPending",false)||!z::wallSeconds(v)||v[0]>99)return -1;
  uint16_t values[7];std::copy(v.begin(),v.end(),values);values[6]=1;
  uint8_t q[32];auto n=z::writeRegisters(q,UNIT,z::RTC_WRITE,values,7);
  return sendWrite(z::RTC_WRITE,7,q,n);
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
// Bounded persistent history. Only completed commands write flash, never polling.
struct AuditEvent {uint32_t epoch=0;uint16_t target=0;char type[8]{},result[32]{};};
struct AuditLog {uint32_t magic=0x5a415531;uint8_t next=0,count=0;AuditEvent events[20]{};} audit;
void logEvent(const char* type,const char* result,int target=0){
 auto& e=audit.events[audit.next];e=AuditEvent{};
 e.epoch=ntpLastSyncEpoch.load()?uint32_t(time(nullptr)):0;e.target=target;
 snprintf(e.type,sizeof e.type,"%s",type);snprintf(e.result,sizeof e.result,"%s",result);
 audit.next=(audit.next+1)%20;if(audit.count<20)++audit.count;
 if(storageReady)prefs.putBytes("audit",&audit,sizeof audit);
}
String auditJson(){
 String s="[";
 for(unsigned i=0;i<audit.count;i++){
  const auto& e=audit.events[(audit.next+19-i)%20];if(i)s+=",";
  s+="{\"time\":"+localTimestamp(e.epoch)+",\"type\":\""+e.type+"\",\"result\":\""+e.result+"\",\"target\":"+String(e.target)+"}";
 }
 return s+"]";
}
bool localClock(z::ClockValues& v){
 time_t t=time(nullptr);struct tm tm{};
 if(!ntpLastSyncEpoch.load()||!localtime_r(&t,&tm)||tm.tm_year<120||tm.tm_year>199||
    t<time_t(ntpLastSyncEpoch.load())||t-time_t(ntpLastSyncEpoch.load())>86400)return false;
 v={uint16_t(tm.tm_year-100),uint16_t(tm.tm_mon+1),uint16_t(tm.tm_mday),uint16_t(tm.tm_hour),uint16_t(tm.tm_min),uint16_t(tm.tm_sec)};return true;
}
bool readClock(z::ClockValues& v){return bus.readRegs(3,z::RTC_READ,6,v.data())==0&&z::wallSeconds(v);}
String clockText(const z::ClockValues& v){
 char b[32];snprintf(b,sizeof b,"%04u-%02u-%02uT%02u:%02u:%02u",unsigned(v[0]<100?2000+v[0]:v[0]),unsigned(v[1]),unsigned(v[2]),unsigned(v[3]),unsigned(v[4]),unsigned(v[5]));return String(b);
}
bool requestClock(bool manual,bool review=false){
 z::ClockValues now{};
 if(operationBusy()||maintenance()||!storageReady||!online||!localClock(now)||soc.locked())return false;
 if(review?!clockLocked:(!writeEnabled()||clockLocked))return false;
 if(!review&&manual){uint32_t day=uint32_t(now[0])*10000+now[1]*100+now[2];if(prefs.putUInt("rtcDay",day)!=sizeof(uint32_t))return false;clockDay=day;}
 clockManual=manual;clockPrevious=clockAttempts=0;clockDue=millis();
 clockStage=review?ClockStage::Review:ClockStage::Precheck;clockResult=review?"review":"precheck";return true;
}
void finishClock(const char* result,bool clearPending=false,bool synced=false){
 if(clearPending){
  // A verified, running RTC is required before clearing a persisted uncertainty.
  if(synced&&!prefs.putBool("rtcVerified",true)){result="storage_failure";clockLocked=true;}
  else if(!synced&&!prefs.putBool("rtcVerified",false)){result="storage_failure";clockLocked=true;}
  else if(!prefs.remove("rtcPending")){result="storage_failure";clockLocked=true;}
  else {clockLocked=false;clockCommissioned=synced;}
 }
 clockResult=result;clockStage=ClockStage::Idle;logEvent("clock",result);
}
void tickClock(){
 if(!clockBusy()||int32_t(millis()-clockDue)<0||maintenance())return;
 z::ClockValues now{},remote{};uint16_t control=0xffff;
 if(!online||!localClock(now)){finishClock("ntp_or_network_unavailable");return;}
 if(clockStage==ClockStage::Precheck){
  if(!writeEnabled()||!readClock(remote)||bus.readRegs(3,z::RTC_CONTROL,1,&control)||control!=0||!localClock(now)){finishClock("precheck_failed");return;}
  auto d=z::drift(z::wallSeconds(now),z::wallSeconds(remote));
  if(!clockManual&&(d>=-5&&d<=5)){finishClock("unchanged");return;}
  if(!clockManual&&(d < -7200||d > 7200)){finishClock("review_required");return;}
  if(!prefs.putBool("rtcPending",true)){finishClock("storage_failure");return;}
  clockLocked=true;
  int ack=bus.writeClock(now);if(ack<0){finishClock("invalid_ack");return;}
  clockStage=ClockStage::Verify;clockDue=millis()+(ack?5000:10000);clockResult="verifying";return;
 }
 bool ok=bus.readRegs(3,z::RTC_CONTROL,1,&control)==0&&control==0&&readClock(remote)&&localClock(now);
 clockObserved=ok?z::wallSeconds(remote):0;
 bool accurate=ok&&z::nearClock(z::wallSeconds(now),clockObserved,30);
 bool reviewing=clockStage==ClockStage::Review;
 if(ok&&(accurate||reviewing)){
  if(z::progressing(clockPrevious,clockObserved)){finishClock(accurate?(reviewing?"verified_after_review":"verified"):"reviewed_not_synced",true,accurate);return;}
  clockPrevious=clockObserved;
 }else clockPrevious=0;
 if(++clockAttempts>=6){finishClock("not_verified");return;}
 clockDue=millis()+5000;
}
String clockState(){
 String s="{\"enabled\":";s+=cfg.clockAuto?"true":"false";
 s+=",\"can_sync\":";s+=(writeEnabled()&&!operationBusy()&&!clockLocked&&ntpLastSyncEpoch.load())?"true":"false";
 s+=",\"commissioned\":";s+=clockCommissioned?"true":"false";
 s+=",\"pending\":";s+=(clockBusy()||clockLocked)?"true":"false";
 s+=",\"locked\":";s+=clockLocked?"true":"false";
 s+=",\"schedule\":\"04:15\",\"result\":\"";s+=clockResult;s+="\"";
 s+=",\"device_time\":"+localTimestamp(ntpLastSyncEpoch.load()?time(nullptr):0);
 return s;
}
String moduleState(){
 const uint32_t now=millis();
 String s="{\"expected\":"+String(unsigned(moduleScan.expected));
 s+=",\"active\":";s+=moduleScan.countsFresh(now)?String(long(moduleScan.active)):String("null");
 s+=",\"total\":";s+=moduleScan.countsFresh(now)?String(long(moduleScan.total)):String("null");
 s+=",\"pack_soc\":";s+=packSoc.fresh(now)?String(int(packSoc.sample.soc)):String("null");
 s+=",\"warning\":";s+=(moduleScan.mismatch(now)||moduleScan.incompatible(now))?"true":"false";
 s+=",\"scanning\":";s+=moduleScan.scanning()?"true":"false";
 s+=",\"last_round_ms\":";s+=moduleScan.hasDuration?String(moduleScan.lastDurationMs):String("null");
 s+=",\"result\":\"";s+=moduleScan.result;s+="\",\"soc\":[";
 for(uint8_t i=0;i<moduleScan.expected;++i){
  if(i)s+=',';
  s+=moduleScan.sampleFresh(i,now)?String(int(moduleScan.samples[i].soc)):String("null");
 }
 return s+"]}";
}
String state(){
 String s="{\"version\":\"";s+=VERSION;s+="\",\"board\":\""+String(BOARD_ID)+"\",\"transport\":\""+String(TRANSPORT_ID)+"\",\"uart_ready\":";s+=uartReady?"true":"false";
 s+=",\"uart_baud\":"+String(cfg.serial.baud)+",\"uart_stop\":"+String(cfg.serial.stop)+",\"uart_format\":\""+String(stopLabel(cfg.serial.stop))+"\"";
 s+=",\"link_ok\":";s+=(hasBusOK&&uint32_t(millis()-lastBusOK)<LINK_FRESH_MS)?"true":"false";
 s+=",\"write_sent\":";s+=writeSent?"true":"false";
 s+=",\"write_tx\":\""+writeTx+"\",\"write_rx\":\""+writeRx+"\",\"write_result\":\""+writeResult+"\",\"write_time\":"+writeTime;
 s+=",\"writes_enabled\":";s+=writeEnabled()?"true":"false";s+=",\"pending\":";s+=(soc.busy()||soc.locked())?"true":"false";
 s+=",\"locked\":";s+=soc.locked()?"true":"false";s+=",\"result\":\"";s+=soc.result;s+="\"";
 s+=",\"clock\":"+clockState()+"}";s+=",\"raw_write_client\":"+String(cfg.rawClient);s+=",\"display_flip\":"+String(cfg.flip);s+=",\"display_present\":";s+=oledService.ready?"true":"false";
 s+=",\"display_enabled\":";s+=(Z_OLED&&cfg.displayEnabled)?"true":"false";
 s+=",\"display_status\":\""+String(oledService.status())+"\"";
 s+=",\"display_init_attempts\":"+String(oledService.attempts);
 s+=",\"display_errors\":"+String(oledService.errors);
 s+=",\"display_last_error\":"+String(oledService.lastError);
 s+=",\"display_last_error_text\":\"";s+=z::oledErrorText(oledService.lastError);s+="\"";
 s+=",\"display_i2c_hz\":"+String(z::OLED_CLOCK_HZ);
 s+=",\"reset_reason\":\""+String(resetReasonName())+"\"";
 s+=",\"reset_reason_code\":"+String(int(resetReason));
 s+=",\"uptime\":"+String(millis()/1000);
 s+=wifiDiagnostics();s+=clockDiagnostics();
 s+=",\"gateway\":\""+WiFi.gatewayIP().toString()+"\",\"dns\":\""+WiFi.dnsIP(0).toString()+"\",\"netmask\":\""+WiFi.subnetMask().toString()+"\"";
 s+=",\"ota_result\":\""+otaResult+"\"";
 s+=",\"ok\":"+String(successful)+",\"errors\":"+String(failed);
 s+=",\"last_read_tx\":\""+lastTxHex+"\",\"last_read_rx\":\""+lastRxHex+"\",\"last_read_result\":\""+lastLinkResult+"\"";
 const bool fresh=cacheValid&&uint32_t(millis()-cacheAt)<BATTERY_FRESH_MS&&z::validBlock(cached,Z_BATTERY_ID);
 if(fresh){s+=",\"soc\":"+String(100-cached[z::DI])+",\"dod\":"+String(cached[z::DI])+",\"eod\":"+String(cached[z::EI]);}else s+=",\"soc\":null,\"dod\":null,\"eod\":null";
 s+=",\"fresh\":";s+=fresh?"true":"false";s+=",\"modules\":"+moduleState();return s+"}";
}
bool confirmed(){String b=web.arg("plain");b.replace(" ","");b.replace("\n","");b.replace("\r","");b.replace("\t","");return web.arg("confirmed")=="true"||b=="{\"confirmed\":true}";}
String socArgument(){
 if(web.hasArg("value"))return web.arg("value");
 String b=web.arg("plain");b.trim();if(!b.startsWith("{")||!b.endsWith("}"))return "";
 b=b.substring(1,b.length()-1);b.trim();if(!b.startsWith("\"value\""))return "";
 b=b.substring(7);b.trim();if(!b.startsWith(":"))return "";
 b=b.substring(1);b.trim();return b;
}
#include "ui.h"
bool githubNetworkReady(){
 const auto now=time(nullptr);
 const auto last=ntpLastSyncEpoch.load();
 return online&&net::sameLAN(networkValue(configuredIP),networkValue(WiFi.gatewayIP()),networkValue(mask))&&
  net::unicast(networkValue(WiFi.dnsIP(0)))&&last&&now>=time_t(last)&&now-time_t(last)<=86400;
}
void setupHTTP(){
 const char* headers[]={"Authorization"};web.collectHeaders(headers,1);
 web.on("/",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}web.sendHeader("Cache-Control","no-store");web.send_P(200,"text/html",PAGE);});
 web.on("/healthz",HTTP_GET,[]{if(!lan(web.client().remoteIP())){web.send(403);return;}json(200,String("{\"version\":\"")+VERSION+"\",\"boot_id\":"+String(bootId)+",\"uptime\":"+String(millis()/1000)+"}");});
 web.on("/api/status",HTTP_GET,[]{if(!auth())return;json(200,state());});
 web.on("/api/inspect",HTTP_GET,[]{if(!auth())return;if(operationBusy()||maintenance()){json(409,"{\"error\":\"busy\"}");return;}
  z::Block b;if(!bus.read(b)){json(503,"{\"error\":\"inverter unavailable\"}");return;}
  lastPoll=millis();json(200,String("{\"start\":4164,\"registers\":")+blockJson(b)+"}");});
 web.on("/api/uart/profile",HTTP_POST,[]{if(!auth())return;
  if(!configReady||!safeOTA()){json(409,"{\"error\":\"busy or locked\"}");return;}
  uint32_t baud,stop;
  if(!number(web.arg("baud"),baud)||!number(web.arg("stop"),stop)||!supportedBaud(baud)||!supportedStop(stop)){
   json(400,"{\"error\":\"unsupported UART profile\"}");return;
  }
  UartProfile profile{baud,uint8_t(stop),{}};
  if(sameProfile(cfg.serial,profile)&&uartReady){json(200,state());return;}
  Settings next=cfg;if(!changeProfile(next,profile)){json(400,"{\"error\":\"invalid UART profile\"}");return;}
  // Suspend data paths throughout the UART reconfiguration.
  uartReady=false;rtu.end();clearLinkEvidence();disconnectClients();
  if(!saveSettings(settingsStore,next)){json(500,"{\"error\":\"profile save failed; UART disabled, retry\"}");return;}
  cfg=next;
  if(!initUART()){json(503,state());return;}
  json(200,state());
 });
 web.on("/api/logs",HTTP_GET,[]{if(!auth())return;String s="{\"state\":"+state()+",\"events\":"+auditJson();
  if(storageReady&&prefs.isKey("pending")){z::Journal j;if(prefs.getBytes("pending",&j,sizeof j)==sizeof j&&j.valid(UNIT,Z_BATTERY_ID)){s+=",\"before\":"+blockJson(j.before)+",\"expected\":"+blockJson(j.expected);}else s+=",\"journal_error\":true";}
  Receipt rec{};if(storageReady&&prefs.getBytesLength("last")==sizeof rec&&prefs.getBytes("last",&rec,sizeof rec)==sizeof rec&&rec.record.valid(UNIT,Z_BATTERY_ID)){s+=",\"last_expected\":"+blockJson(rec.record.expected);s+=",\"last_before\":"+blockJson(rec.record.before);s+=",\"last_applied\":";s+=rec.applied?"true":"false";}
  json(200,s+"}");});
 web.on("/api/soc",HTTP_POST,[]{if(!auth())return;int v;String val=socArgument();
  if(val.length()!=2||!z::socText(val.c_str(),v)){json(400,"{\"error\":\"integer 10..99 required\"}");return;}
  if(!writeEnabled()||clockBusy()||!soc.enqueue(v,millis())){json(409,state());return;}json(202,state());});
 web.on("/api/review/reconcile",HTTP_POST,[]{if(!auth())return;
  if(maintenance()||clockBusy()||!confirmed()||!storageReady||!commissioned()||!soc.j.valid(UNIT,Z_BATTERY_ID)||!soc.reconcile(millis())){json(409,state());return;}json(202,state());});
 web.on("/api/clock",HTTP_GET,[]{if(!auth())return;
  String s=clockState();z::ClockValues remote{},now{};
  if(!operationBusy()&&!maintenance()&&readClock(remote)){
   s+=",\"inverter_time\":\""+clockText(remote)+"\"";
   s+=",\"drift_seconds\":";
   if(localClock(now))s+=String(long(z::drift(z::wallSeconds(now),z::wallSeconds(remote))));else s+="null";
  }else s+=",\"inverter_time\":null,\"drift_seconds\":null";
  json(200,s+"}");
 });
 web.on("/api/clock/sync",HTTP_POST,[]{if(!auth())return;if(!confirmed()||!requestClock(true)){json(409,clockState()+"}");return;}json(202,clockState()+"}");});
 web.on("/api/clock/review",HTTP_POST,[]{if(!auth())return;if(!confirmed()||!requestClock(true,true)){json(409,clockState()+"}");return;}json(202,clockState()+"}");});
 web.on("/api/settings",HTTP_GET,[]{if(!auth())return;
 String s="{\"ip\":\""+String(cfg.ip)+"\",\"gateway\":\""+cfg.gateway+"\",\"dns\":\""+cfg.dns+"\",\"netmask\":\""+cfg.netmask+"\",\"client1\":\""+cfg.clients[0]+"\",\"client2\":\""+cfg.clients[1]+"\",\"client3\":\""+cfg.clients[2]+"\",\"ntp\":\""+cfg.ntp+"\",\"auto\":"+String(cfg.autoUpdate)+",\"flip\":"+String(cfg.flip)+",\"clockAuto\":"+String(cfg.clockAuto)+",\"rawClient\":"+String(cfg.rawClient)+",\"writes\":"+String(cfg.writes)+",\"brightness\":"+String(cfg.contrast)+",\"expectedModules\":"+String(unsigned(cfg.expectedModules))+",\"displayEnabled\":"+String(unsigned(cfg.displayEnabled))+"}";
 json(200,s);});
 web.on("/api/settings",HTTP_POST,[]{if(!auth())return;if(!safeOTA()){json(409,"{\"error\":\"Foglalt vagy zarolt\"}");return;}
  Settings c=cfg;uint32_t contrast,raw;
  if(!copyField(c.ip,web.arg("ip"))||!copyField(c.gateway,web.arg("gateway"))||!copyField(c.dns,web.arg("dns"))||!copyField(c.netmask,web.arg("netmask"))||
     !copyField(c.clients[0],web.arg("client1"))||!copyField(c.clients[1],web.arg("client2"))||!copyField(c.clients[2],web.arg("client3"))||!copyField(c.ntp,web.arg("ntp"))||
     !number(web.arg("brightness"),contrast)||contrast>255){json(400,"{\"error\":\"Hibas mezo vagy fenyero\"}");return;}
  if(!*c.ip){copyField(c.gateway,"");copyField(c.dns,"");copyField(c.netmask,"255.255.255.0");}
  if(!net::validNetwork(c.ip,c.netmask,c.gateway,c.dns)){json(400,"{\"error\":\"Hibas IP, maszk, atjaro vagy DNS\"}");return;}
  if(!number(web.arg("rawClient"),raw)||raw>3){json(400,"{\"error\":\"Hibas Modbus irasi kliens\"}");return;}c.rawClient=raw;
  if(web.hasArg("expectedModules")){
   uint32_t modules=0;
   if(!number(web.arg("expectedModules"),modules)||!z::moduleCountAllowed(modules)){json(400,"{\"error\":\"Hibas elvart modulszam (0-16)\"}");return;}
   c.expectedModules=uint8_t(modules);
  }
  if(web.hasArg("displayEnabled")){
   const String enabled=web.arg("displayEnabled");
   if(enabled!="0"&&enabled!="1"){json(400,"{\"error\":\"Hibas OLED beallitas\"}");return;}
   c.displayEnabled=enabled=="1";
  }
  c.contrast=contrast;c.autoUpdate=web.arg("auto")=="1";c.uart=1;c.flip=web.arg("flip")=="1";c.clockAuto=web.arg("clockAuto")=="1";c.writes=web.arg("writes")=="1";
  if(c.autoUpdate&&(!*c.ntp||(*c.ip&&(!*c.gateway||!*c.dns)))){json(400,"{\"error\":\"GitHub OTA: NTP, atjaro es DNS szukseges\"}");return;}
  if(c.clockAuto&&!*c.ntp){json(400,"{\"error\":\"Napi oraszinchronhoz NTP szukseges\"}");return;}
  uint32_t base=networkValue(configuredIP),subnet=networkValue(mask);
  if(*c.ip){net::parse(c.ip,base);net::parse(c.netmask,subnet);}
  for(const char* x:{c.ntp,c.clients[0],c.clients[1],c.clients[2]}){
   uint32_t ip;if(*x&&(!net::parse(x,ip)||!net::sameLAN(base,ip,subnet))){json(400,"{\"error\":\"NTP es Modbus kliens csak a helyi alhalozatbol\"}");return;}
  }
  if(!validSettings(c)){json(400,"{\"error\":\"Hibas beallitas vagy hianyzo irasi kliens\"}");return;}
  if(!saveSettings(settingsStore,c)){json(500,"{\"error\":\"NVS mentesi hiba\"}");return;}
  if(!c.displayEnabled&&cfg.displayEnabled){
   // Blank a functioning OLED once before disabling; never probe a missing
   // or failed display on the way out. No further I2C traffic follows.
   if(oledService.ready){const uint8_t off=0xAE;oledBus.send(0x00,&off,1);}
   oledService.disable();cfg.displayEnabled=0;
  }
  json(200,"{\"result\":\"saved; rebooting\"}");rebootAt=millis()+1500;
 });
 web.on("/api/ota/status",HTTP_GET,[]{if(!auth())return;web.send(200,"text/plain",otaResult);});
 web.on("/api/ota/check",HTTP_POST,[]{if(!auth())return;
  if(!safeOTA()){web.send(409,"text/plain","Foglalt vagy zarolt");return;}
  if(!githubNetworkReady()){web.send(409,"text/plain","GitHub OTA: ellenorizd az atjarot, DNS-t es NTP szinkront");return;}
  updateRequested=true;otaResult="Ellenorzes sorban";web.send(202,"text/plain",otaResult);
 });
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
  if(operationBusy()||maintenance())err=z::Error::Busy;
  else if(r.fc==3||r.fc==4)err=static_cast<z::Error>(bus.readRegs(r.fc,r.start,r.count,values));
  else {
   IPAddress writer;
   if(!cfg.rawClient||!cfg.writes||!writer.fromString(cfg.clients[cfg.rawClient-1])||c.conn.remoteIP()!=writer||!lan(writer))err=z::Error::Function;
   else if(!writeEnabled()||soc.locked()||clockLocked||prefs.isKey("pending")||(cfg.expectedModules&&z::selectorOverlap(r.start,r.count)))err=z::Error::Busy;
   else {err=static_cast<z::Error>(bus.rawWrite(c.b,n,r));logEvent("modbus",writeResult.c_str(),r.start);}
  }
 }
 z::put(out,r.tid);z::put(out+2,0);out[6]=r.unit;
 size_t len;
 if(err!=z::Error::OK){z::put(out+4,3);out[7]=r.fc|0x80;out[8]=uint8_t(err);len=9;}
 else if(r.fc==6||r.fc==16){z::put(out+4,6);std::memcpy(out+7,c.b+7,5);len=12;}
 else {z::put(out+4,3+2*r.count);out[7]=r.fc;out[8]=2*r.count;for(size_t i=0;i<r.count;i++)z::put(out+9+2*i,values[i]);len=9+2*r.count;}
 if(c.conn.write(out,len)!=len)reset(c);
}
void pollTCP(){
 WiFiClient in=tcp.available();
 if(in){bool accepted=false;if(!maintenance()&&(in.remoteIP()==allowed||in.remoteIP()==allowed2||in.remoteIP()==allowed3)&&lan(in.remoteIP()))for(auto &c:clients)if(!c.conn||!c.conn.connected()){reset(c);c.conn=in;c.conn.setNoDelay(true);c.last=millis();accepted=true;break;}if(!accepted)in.stop();}
 static unsigned cursor=0;
 for(unsigned i=0;i<3;i++){
  auto& c=clients[(cursor+i)%3];
  if(!c.conn||!c.conn.connected()){reset(c);continue;}
  uint32_t now=millis();
  if(uint32_t(now-c.last)>30000||(c.n&&uint32_t(now-c.start)>2000)){reset(c);continue;}
  // Process at most one frame per client per loop, leaving pipelined bytes in TCP buffer.
  while(c.conn.available()&&c.n<sizeof c.b){
   if(!c.n)c.start=millis();
   int x=c.conn.read();if(x<0)break;c.b[c.n++]=uint8_t(x);c.last=millis();
   if(c.n>=6){size_t len=z::be(c.b+4);if(z::be(c.b+2)!=0||len<2||len>254){reset(c);break;}
    if(c.n==len+6){serve(c,c.n);c.n=0;c.last=millis();cursor=(cursor+i+1)%3;return;}}
  }
 }
}
void drawDisplay(){
 oled.setRotation(cfg.flip?2:0);oled.clearDisplay();oled.setTextSize(1);oled.setTextColor(z::OLED_WHITE);oled.setTextWrap(true);oled.setCursor(0,0);
 const uint32_t now=millis();
 const unsigned page=(now/5000)%(3+(moduleScan.expected+3)/4);
 if(!provisioning&&!configFault&&page>=3){
  oled.setTextWrap(false);oled.print("AKKU ");if(moduleScan.countsFresh(now))oled.print(moduleScan.active);else oled.print("--");
  oled.print("/");oled.print(moduleScan.expected);oled.print(" TOT ");
  if(moduleScan.countsFresh(now))oled.println(moduleScan.total);else oled.println("--");
  if(moduleScan.mismatch(now)||moduleScan.incompatible(now))oled.println("! MODULSZAM HIBA");
  else oled.println(moduleScan.scanning()?"Olvasas...":"Modul SOC");
  const unsigned first=(page-3)*4;
  for(unsigned i=first;i<moduleScan.expected&&i<first+4;++i){
   const int y=16+(i-first)*12;
   oled.setCursor(0,y);oled.print("M");oled.print(i+1);
   oled.drawRect(25,y,68,8,z::OLED_WHITE);
   oled.setCursor(97,y);
   if(moduleScan.sampleFresh(i,now)){
    const int value=moduleScan.samples[i].soc;
    if(value)oled.fillRect(26,y+1,(66*value+99)/100,6,z::OLED_WHITE);
    oled.print(value);oled.print("%");
   }else oled.print("--");
  }
  return;
 }
 oled.println("ZOLEE SOFAR");
 if(provisioning){oled.println("WiFi SETUP");oled.println(WiFi.softAPSSID());oled.println("192.168.4.1");oled.println(trying?"Connecting...":"Open setup");}
 else if(configFault){oled.println("CONFIG ERROR");oled.println("USB service");}
 else if(page==0){oled.println("WiFi");oled.println(cfg.ssid);oled.println(online?WiFi.localIP().toString():String("Offline"));if(online){oled.print("RSSI ");oled.println(WiFi.RSSI());}oled.println(online?"Modbus TCP 13031":"Reconnecting");}
 else if(page==1){oled.print("CH343: ");oled.println(!uartReady?"UART ERR":hasBusOK&&millis()-lastBusOK<LINK_FRESH_MS?"OK":"NO DATA");
 oled.print(cfg.serial.baud);oled.print(" ");oled.println(stopLabel(cfg.serial.stop));
 oled.print("Min SOC: ");if(cacheValid&&millis()-cacheAt<BATTERY_FRESH_MS&&z::validBlock(cached,Z_BATTERY_ID)){oled.print(100-cached[z::DI]);oled.println("%");}else oled.println("--");
 oled.println((soc.locked()||clockLocked)?"WRITE LOCKED":operationBusy()?"WORKING":writeEnabled()?"SOC enabled":"READ ONLY");oled.print("OK ");oled.print(successful);oled.print(" ERR ");oled.println(failed);if(moduleScan.mismatch(now)||moduleScan.incompatible(now))oled.println("! MODULSZAM HIBA");}
 else {oled.println(VERSION);oled.print("Up ");oled.print(millis()/1000);oled.println(" s");oled.println(otaResult.substring(0,42));}
}
void serviceOLED(){
 if(Z_OLED&&cfg.displayEnabled)oledService.tick(millis(),oledBus,oled.frame,cfg.contrast,drawDisplay);
}
bool connectWiFi(const Settings& c,bool keepAP){
 WiFi.persistent(false);if(!WiFi.mode(keepAP?WIFI_AP_STA:WIFI_STA))return false;WiFi.setAutoReconnect(!keepAP);
 applyWiFiRadioProfile();
 IPAddress a,subnet,g(0,0,0,0),d(0,0,0,0);
 if(*c.ip){
  if(!net::validNetwork(c.ip,c.netmask,c.gateway,c.dns)||!a.fromString(c.ip)||!subnet.fromString(c.netmask))return false;
  if(*c.gateway&&(!g.fromString(c.gateway)||!d.fromString(c.dns)))return false;
  if(!WiFi.config(a,g,subnet,d,IPAddress(0,0,0,0)))return false;
 }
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
  Settings c{};if(!copyField(c.ssid,portal.arg("ssid"))||!copyField(c.pass,portal.arg("pass"))||!copyField(c.token,setupToken)||!copyField(c.ip,portal.arg("ip"))||!copyField(c.clients[0],portal.arg("client"))||!copyField(c.gateway,portal.arg("gateway"))||!copyField(c.dns,portal.arg("dns"))||!copyField(c.netmask,portal.arg("netmask"))||!copyField(c.ntp,portal.arg("ntp"))){portal.send(400,"text/plain","Hibas beallitas");return;}
  if(!*c.ip){copyField(c.gateway,"");copyField(c.dns,"");copyField(c.netmask,"255.255.255.0");}
  if(!validSettings(c)){portal.send(400,"text/plain","Hibas IP, maszk, atjaro, DNS vagy kliensbeallitas");return;}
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
 IPAddress ntp;bool localTime=*cfg.ntp&&localIP(cfg.ntp,ntp)&&lan(ntp);
 if(localTime&&!ntpStarted){sntp_set_time_sync_notification_cb(ntpSyncNotification);configTzTime("CET-1CEST,M3.5.0,M10.5.0/3",cfg.ntp);ntpStarted=true;}
 if(cfg.autoUpdate&&localTime&&githubNetworkReady()&&safeOTA()){
  time_t now=time(nullptr);struct tm t{};
  if(ntpLastSyncEpoch.load()!=0&&now>1700000000&&localtime_r(&now,&t)&&t.tm_hour==0){
   uint32_t day=(t.tm_year+1900)*1000+t.tm_yday;
   if(day!=lastAutoDay&&settingsStore.putUInt("otaDay",day)==sizeof(uint32_t)){lastAutoDay=day;updateRequested=true;}
  }
 }
 if(!updateRequested&&cfg.clockAuto&&clockCommissioned&&!clockLocked&&!operationBusy()&&!maintenance()&&writeEnabled()){
  z::ClockValues t{};
  if(localClock(t)&&(t[3]>4||(t[3]==4&&t[4]>=15))){
   uint32_t day=uint32_t(t[0])*10000+t[1]*100+t[2];
   if(day>clockDay&&prefs.putUInt("rtcDay",day)==sizeof(uint32_t)){clockDay=day;requestClock(false);}
  }
 }
 if(!updateRequested)return;
 updateRequested=false;
 if(!safeOTA()||!githubNetworkReady()){otaResult="GitHub OTA: foglalt vagy atjaro/DNS/NTP hiba";return;}
 for(auto& c:clients)reset(c);
 bool restart=false;
 // Keep LED in OTA state throughout blocking download.
 otaDownloading=true;serviceLED();otaResult=downloadUpdate(restart);otaDownloading=false;if(restart)rebootAt=millis()+1500;
}
}
void setup(){
 // Do not write application debug output to the inverter UART0. ROM/bootloader output is separate.
 resetReason=esp_reset_reason();
 esp_log_level_set("*",ESP_LOG_NONE);
 neopixelWrite(STATUS_RGB_PIN,0,0,0);
 storageReady=prefs.begin("zsofar",false);if(!storageReady)soc.lock("nvs_unavailable");
 else if(prefs.isKey("pending")){if(prefs.getBytesLength("pending")==sizeof soc.j&&prefs.getBytes("pending",&soc.j,sizeof soc.j)==sizeof soc.j&&soc.j.valid(UNIT,Z_BATTERY_ID))soc.lock("pending_after_reboot");else soc.lock("corrupt_pending");}
 if(storageReady){
  clockLocked=prefs.getBool("rtcPending",false);clockCommissioned=prefs.getBool("rtcVerified",false);clockDay=prefs.getUInt("rtcDay",0);
  if(clockLocked)clockResult="pending_after_reboot";
  if(prefs.getBytesLength("audit")==sizeof audit){
   AuditLog a{};if(prefs.getBytes("audit",&a,sizeof a)==sizeof a&&a.magic==audit.magic&&a.next<20&&a.count<=20){
    bool valid=true;for(const auto& e:a.events)if(!memchr(e.type,0,sizeof e.type)||!memchr(e.result,0,sizeof e.result))valid=false;
    if(valid)audit=a;
   }
  }
 }
 configReady=settingsStore.begin("zsettings",false);
 if(configReady){
  lastAutoDay=settingsStore.getUInt("otaDay",0);
  if(settingsStore.isKey("config")){
   const size_t len=settingsStore.getBytesLength("config");
   bool loaded=false;
   if(len==sizeof cfg)loaded=settingsStore.getBytes("config",&cfg,sizeof cfg)==sizeof cfg;
   else if(len==sizeof(SettingsV8)){
    SettingsV8 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg)&&saveSettings(settingsStore,cfg);
   }
   else if(len==sizeof(SettingsV7)){
    SettingsV7 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg)&&saveSettings(settingsStore,cfg);
   }
   else if(len==sizeof(SettingsV6)){
    SettingsV6 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg)&&saveSettings(settingsStore,cfg);
   }
   else if(len==sizeof(SettingsV5)){
    SettingsV5 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg,settingsStore.getString("board")==BOARD_ID)&&saveSettings(settingsStore,cfg);
   }
   else if(len==sizeof(SettingsV4)){
    SettingsV4 old{};
    loaded=settingsStore.getBytes("config",&old,sizeof old)==sizeof old&&
     migrateSettings(old,cfg)&&saveSettings(settingsStore,cfg);
   }
   configured=loaded&&validSettings(cfg);configFault=!configured;
   if(configured&&settingsStore.getString("board")!=BOARD_ID){
    if(!saveSettings(settingsStore,cfg)||settingsStore.putString("board",BOARD_ID)!=strlen(BOARD_ID)){configured=false;configFault=true;}
   }
  }
 }else configFault=true;
 // Apply the persisted serial profile before serving requests.
 if(!configFault)initUART();
 setupHTTP();if(configured)networkConfigured=connectWiFi(cfg,false);else if(!configFault)setupPortal();
 bootId=esp_random(); // Opaque per-boot marker for browser-side restart confirmation.
 if(Z_OLED&&cfg.displayEnabled)oledService.start(millis());
}
void loop(){
 if(rebootAt&&int32_t(millis()-rebootAt)>=0){ESP.restart();return;}
 if(provisioning){tickPortal();serviceLED();serviceOLED();delay(2);return;}
 bool connected=networkConfigured&&WiFi.status()==WL_CONNECTED&&privateIP(WiFi.localIP());
 if(connected){configuredIP=WiFi.localIP();mask=WiFi.subnetMask();connected=net::host(networkValue(configuredIP),networkValue(mask));
  allowed=allowed2=allowed3=IPAddress(0,0,0,0);allowed.fromString(cfg.clients[0]);allowed2.fromString(cfg.clients[1]);allowed3.fromString(cfg.clients[2]);}
 if(connected&&!online){applyWiFiRadioProfile();lastPoll=millis()-BATTERY_POLL_MS;}
 if(!connected&&online){++wifiDisconnects;moduleScan.offline();packSoc.reset();}
 online=connected;serviceLED();
 if(online&&!services){tcp.begin();web.begin();services=true;}
 if(!online&&services){for(auto &c:clients)reset(c);tcp.end();web.stop();services=false;ntpStarted=false;}
 if(networkConfigured&&!online&&millis()-lastReconnect>=15000){lastReconnect=millis();WiFi.reconnect();}
 if(uploaded.busy()&&millis()-uploadAt>15000){uploaded.abort();uploadAuthorized=uploadOK=false;}
 if(services){web.handleClient();if(!maintenance())pollTCP();tickUpdates();}
 if(!maintenance()){
  bool was=soc.busy();
  if(!clockBusy())soc.tick(millis(),bus,journal,UNIT,Z_BATTERY_ID);
  if(was&&!soc.busy())logEvent("soc",soc.result,soc.requested);
  if(!soc.busy())tickClock();
 }
 if(online&&commissioned()&&!operationBusy()&&!maintenance()&&millis()-lastPoll>=BATTERY_POLL_MS){lastPoll=millis();bus.read(cached);}
 if(online&&commissioned()){
  const bool idle=!operationBusy()&&!maintenance();
  packSoc.tick(bus,idle);
  moduleScan.tick(bus,idle,writeEnabled()&&!clockLocked&&!prefs.isKey("pending"));
 }
 serviceOLED();
 serviceLED();delay(2);
}


