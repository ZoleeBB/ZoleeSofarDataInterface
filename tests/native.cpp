#include "protocol.h"
#include "rtu_rx.h"
#include "version.h"
#include "link_policy.h"
#include "settings_record.h"
#include "network_policy.h"
#include "modules.h"
#include "oled_panel.h"
#include "oled_pages.h"
#include <vector>
#include "ota_policy.h"
#include <cstring>
#include "soc.h"
#include "clock.h"
#include <cassert>
#include <iostream>
using namespace z;
struct Bus {
 Block b{};uint32_t t=0;int writes=0,ack=1;bool readable=true,apply=true;
 bool read(Block& out){out=b;return readable;}
 int write(const Block& v){writes++;if(apply){b=v;b[CI]=0;}return ack;}
 uint32_t now(){return t;}
};
struct Storage {
 bool pending=false,canSave=true,canFinish=true;Journal j{};
 bool save(const Journal& x){if(!canSave||pending)return false;j=x;pending=true;return true;}
 bool finish(const Journal&,bool){if(!canFinish||!pending)return false;pending=false;return true;}
};
Block original(){Block b{};b[DI]=75;b[EI]=90;return b;}
void step(Soc& s,Bus& b,Storage& st){b.t+=20000;s.tick(b.t,b,st,1,0);}
void finish(Soc& s,Bus& b,Storage& st){for(int i=0;i<20&&s.busy();i++)step(s,b,st);}
struct ModuleBus {
 uint32_t t=0,lastSelectedAt=0;uint16_t active=3,total=3,pack=48;
 uint8_t selected=0;int failIndex=-1,wrongIndex=-1,delayedReads=0,currentReads=0;
 uint16_t failAddress=0;bool confirmed=false;
 std::vector<uint16_t> selects,reads;
 uint32_t now()const{return t;}
 bool selectModule(uint8_t i){
  selects.push_back(selectorValue(i));selected=i;lastSelectedAt=t+=100;
  currentReads=0;confirmed=false;return i!=failIndex;
 }
 bool readModule(uint16_t address,uint16_t& value){
  reads.push_back(address);if(address==failAddress)return false;
  if(address==MODULE_ACTIVE)value=active;
  else if(address==MODULE_TOTAL)value=total;
  else if(address==PACK_SOC)value=pack;
  else if(address==MODULE_SELECT){
   assert(uint32_t(t-lastSelectedAt)>=MODULE_SETTLE_MS);
   if(selected==wrongIndex||currentReads++<delayedReads){value=0xffff;return true;}
   value=selectorValue(selected);confirmed=true;
  }
  else {
   assert(address==MODULE_SOC&&confirmed&&uint32_t(t-lastSelectedAt)>=MODULE_SETTLE_MS);
   value=selected==0?0:selected==1?48:100;
  }
  return true;
 }
};
void counts(ModuleScan& s,ModuleBus& b){s.tick(b,true,true);s.tick(b,true,true);}
void completeModule(ModuleScan& s,ModuleBus& b){
 s.tick(b,true,true);assert(s.stage==ModuleStage::Verify);b.t+=MODULE_SETTLE_MS;
 s.tick(b,true,true);assert(s.stage==ModuleStage::Read);s.tick(b,true,true);
 if(s.scanning()){assert(s.stage==ModuleStage::Gap);b.t+=MODULE_GAP_MS;s.tick(b,true,true);}
}
void packSocTests(){
 static_assert(PACK_SOC==1544&&PACK_SOC_POLL_MS==120000&&PACK_SOC_FRESH_MS>PACK_SOC_POLL_MS);
 ModuleBus b;PackSocPoll p;
 p.tick(b,false);assert(b.reads.empty()&&!p.fresh(b.t));
 p.tick(b,true);assert(p.fresh(b.t)&&p.sample.soc==48&&b.reads==std::vector<uint16_t>{1544}&&b.selects.empty());
 b.t=119999;p.tick(b,true);assert(b.reads.size()==1);
 b.t=120000;b.pack=0;p.tick(b,true);assert(p.fresh(b.t)&&p.sample.soc==0&&b.reads.size()==2);
 b.t=240000;b.pack=101;p.tick(b,true);assert(!p.fresh(b.t)&&b.reads.size()==3);
 b.t=360000;b.pack=100;p.tick(b,true);assert(p.fresh(b.t)&&p.sample.soc==100);
 b.t=510000;assert(!p.fresh(b.t));b.failAddress=PACK_SOC;p.tick(b,true);assert(!p.fresh(b.t));
 p.reset();b.failAddress=0;b.t=0xfffff000u;p.tick(b,true);assert(p.fresh(b.t));
 b.t+=119999;p.tick(b,true);assert(p.fresh(b.t));const size_t n=b.reads.size();
 b.t++;p.tick(b,true);assert(b.reads.size()==n+1&&p.fresh(b.t)&&b.selects.empty());
 p.reset();assert(!p.fresh(b.t));
}
void moduleTests(){
 static_assert(BATTERY_POLL_MS==60000&&BATTERY_FRESH_MS>BATTERY_POLL_MS&&LINK_FRESH_MS>BATTERY_POLL_MS);
 static_assert(selectorOverlap(MODULE_SELECT,1)&&selectorOverlap(MODULE_SELECT-1,2)&&!selectorOverlap(MODULE_SELECT-1,1)&&!selectorOverlap(MODULE_SELECT+1,1));
 static_assert(moduleCountAllowed(0)&&moduleCountAllowed(16)&&!moduleCountAllowed(17));
 {SettingsV7 old;std::strcpy(old.token,"example");old.autoUpdate=1;old.clockAuto=1;std::strcpy(old.gateway,"10.0.0.1");std::strcpy(old.dns,"10.0.0.2");Settings n;
  assert(migrateSettings(old,n)&&n.expectedModules==0&&n.autoUpdate&&n.clockAuto&&!strcmp(n.token,old.token)&&!strcmp(n.gateway,old.gateway)&&!strcmp(n.dns,old.dns));}
 {ModuleScan s;ModuleBus b;s.reset(3);counts(s,b);
  for(unsigned i=0;i<3;i++){
   s.tick(b,true,true);const size_t reads=b.reads.size();
   b.t+=MODULE_SETTLE_MS-1;s.tick(b,true,true);assert(b.reads.size()==reads);
   b.t++;s.tick(b,false,true);assert(b.reads.size()==reads);s.tick(b,true,true);
   assert(b.reads.back()==MODULE_SELECT&&s.stage==ModuleStage::Read);
   s.tick(b,true,true);assert(b.reads.back()==MODULE_SOC);
   assert(s.sampleFresh(i,b.t)&&s.samples[i].soc==(i==0?0:i==1?48:100));
   if(i<2){
    assert(s.stage==ModuleStage::Gap);
    b.t+=MODULE_GAP_MS-1;s.tick(b,true,true);assert(b.selects.size()==i+1);
    b.t++;s.tick(b,true,true);assert(s.stage==ModuleStage::Select);
   }
  }
  assert(!s.scanning()&&!strcmp(s.result,"complete")&&(b.selects==std::vector<uint16_t>{0,256,512}));
  assert(s.hasDuration&&s.lastDurationMs==5300);
  assert((b.reads==std::vector<uint16_t>{MODULE_ACTIVE,MODULE_TOTAL,MODULE_SELECT,MODULE_SOC,MODULE_SELECT,MODULE_SOC,MODULE_SELECT,MODULE_SOC}));
  b.t=119999;s.tick(b,true,true);assert(b.reads.size()==8);
  b.t=120000;s.tick(b,true,true);assert(b.reads.back()==MODULE_ACTIVE&&s.scanning());
  b.active=2;assert(s.active==3);
  s.offline();assert(!s.hasDuration&&!s.sampleFresh(0,b.t)&&!s.countsFresh(b.t));counts(s,b);
  assert(s.mismatch(b.t)&&!s.scanning()&&!strcmp(s.result,"count_mismatch"));
 }
 {ModuleScan s;ModuleBus b;s.reset(3);s.tick(b,true,false);s.tick(b,true,false);assert(b.selects.empty()&&!strcmp(s.result,"selector_disabled"));}
 {ModuleScan s;ModuleBus b;b.failAddress=MODULE_ACTIVE;s.reset(3);counts(s,b);assert(b.selects.empty()&&!s.countsFresh(b.t));}
 // Failed FC16 must not be followed by a SOC read.
 {ModuleScan s;ModuleBus b;b.failIndex=0;s.reset(3);counts(s,b);s.tick(b,true,true);assert(b.reads.size()==2&&!s.sampleFresh(0,b.t)&&s.index==1);
  b.t+=MODULE_GAP_MS;s.tick(b,true,true);completeModule(s,b);assert(s.sampleFresh(1,b.t));}
 // Readback can lag; retry only reads with a bounded delay, never FC16 again.
 {ModuleScan s;ModuleBus b;b.delayedReads=1;s.reset(3);counts(s,b);s.tick(b,true,true);
  b.t+=MODULE_SETTLE_MS;s.tick(b,true,true);assert(s.stage==ModuleStage::Verify&&b.selects.size()==1);
  b.t+=MODULE_SETTLE_MS-1;const auto n=b.reads.size();s.tick(b,true,true);assert(b.reads.size()==n);
  b.t++;s.tick(b,true,true);assert(s.stage==ModuleStage::Read&&b.selects.size()==1);
  s.tick(b,true,true);assert(s.sampleFresh(0,b.t));}
 // A mismatch or unreadable selector cannot publish a stale module SOC.
 for(bool noReply:{false,true}){
  ModuleScan s;ModuleBus b;if(noReply)b.failAddress=MODULE_SELECT;else b.wrongIndex=0;
  s.reset(3);counts(s,b);s.tick(b,true,true);
  for(uint8_t i=0;i<MODULE_VERIFY_ATTEMPTS;i++){b.t+=MODULE_SETTLE_MS;s.tick(b,true,true);}
  assert(s.index==1&&s.stage==ModuleStage::Gap&&!s.sampleFresh(0,b.t)&&b.selects.size()==1);
  assert(std::count(b.reads.begin(),b.reads.end(),MODULE_SOC)==0&&std::count(b.reads.begin(),b.reads.end(),MODULE_SELECT)==MODULE_VERIFY_ATTEMPTS);
 }
 // Timer rollover and a long/busy round must never start a second scan.
 {ModuleScan s;ModuleBus b;b.t=0xfffff000u;b.active=b.total=6;s.reset(6);
  counts(s,b);completeModule(s,b);b.t+=120000;s.tick(b,true,true);
  assert(s.scanning()&&b.selects.size()==2&&s.index==1);
  b.t+=MODULE_SETTLE_MS;s.tick(b,true,true);s.tick(b,true,true);
  b.t+=MODULE_GAP_MS;s.tick(b,true,true);
  for(unsigned i=2;i<6;i++)completeModule(s,b);
  assert(b.selects.size()==6&&!s.scanning()&&s.sampleFresh(5,b.t));s.tick(b,true,true);assert(s.scanning()&&b.selects.size()==6);}
 {ModuleScan s;ModuleBus b;s.reset(0);s.tick(b,true,true);assert(b.reads.empty()&&b.selects.empty());}
}
struct FakeOledBus {
 struct Packet {uint8_t control;std::vector<uint8_t> data;};
 std::vector<Packet> packets;
 unsigned starts=0;uint8_t beginError=0,sendError=0;bool present=true;
 uint8_t begin(){++starts;return beginError;}
 uint8_t send(uint8_t control,const uint8_t* data,size_t n){
  packets.push_back({control,std::vector<uint8_t>(data,data+n)});
  if(!present)return 2;
  const uint8_t e=sendError;sendError=0;return e;
 }
};
void oledTests(){
 assert(!strcmp(oledErrorText(0),"Nincs hiba"));
 assert(!strcmp(oledErrorText(1),"Túl hosszú adatcsomag (I2C puffer)"));
 assert(!strcmp(oledErrorText(2),"A kijelző nem válaszol a címzésre (NACK)"));
 assert(!strcmp(oledErrorText(3),"A kijelző nem nyugtázza az adatot (NACK)"));
 assert(!strcmp(oledErrorText(4),"Egyéb I2C kommunikációs hiba"));
 assert(!strcmp(oledErrorText(5),"I2C kommunikációs időtúllépés"));
 assert(!strcmp(oledErrorText(254),"Az I2C busz lezárása sikertelen"));
 assert(!strcmp(oledErrorText(255),"Az I2C busz inicializálása sikertelen"));
 assert(!strcmp(oledErrorText(99),"Ismeretlen I2C hibakód"));
 OledFrame f;
 f.pixel(0,0,0,1);f.pixel(0,7,0,1);f.pixel(127,63,0,1);
 assert(f.bytes[0]==0x81&&f.bytes[1023]==0x80);
 f.pixel(0,0,0,2);f.pixel(0,7,0,0);assert(f.bytes[0]==0);
 f.clear();f.pixel(0,0,2,1);assert(f.bytes[1023]==0x80);
 f.pixel(127,63,2,1);assert(f.bytes[0]==1);
 f.pixel(-1,0,0,1);f.pixel(128,0,0,1);f.pixel(0,64,0,1);
 f.clear();f.pixel(0,0,1,1);f.pixel(0,0,3,1);
 assert(f.bytes[127]==1&&f.bytes[896]==0x80);
 f.clear();
 OledService d;FakeOledBus bus;uint32_t t=0xffffff00u;unsigned renders=0;
 auto render=[&](){++renders;f.clear();f.bytes[1023]=0xA5;};
 auto tick=[&](){const auto n=bus.packets.size();d.tick(t,bus,f,64,render);assert(bus.packets.size()-n<=1);};
 tick();assert(bus.starts==0&&!strcmp(d.status(),"disabled"));
 d.start(t);tick();t+=OLED_START_MS-1;tick();assert(bus.starts==0);
 ++t;bus.present=false;tick();assert(d.attempts==1&&d.errors==1&&d.lastError==2&&!d.ready&&!strcmp(d.status(),"retry"));
 t+=OLED_RETRY_MS-1;tick();assert(bus.starts==1);
 ++t;bus.beginError=255;tick();assert(d.errors==2&&d.lastError==255&&d.attempts==2);
 t+=OLED_RETRY_MS;bus.present=true;bus.beginError=0;
 tick();assert(d.attempts==3&&!d.ready&&d.stage==OledStage::Address);
 assert(bus.packets.back().control==0&&bus.packets.back().data.front()==0xAE);
 assert(bus.packets.back().data[16]==0x81&&bus.packets.back().data[17]==64);
 ++t;tick();assert(renders==1&&bus.packets.back().data==std::vector<uint8_t>({0x21,0,127,0x22,0,7}));
 for(size_t i=0;i<OLED_FRAME_BYTES/OLED_CHUNK_BYTES;i++){
  ++t;tick();assert(!d.ready&&bus.packets.back().control==0x40&&bus.packets.back().data.size()==OLED_CHUNK_BYTES);
 }
 assert(bus.packets.back().data.back()==0xA5&&d.stage==OledStage::Enable);
 ++t;tick();assert(d.ready&&d.errors==2&&!strcmp(d.status(),"ready"));
 assert(bus.packets.back().data==std::vector<uint8_t>{0xAF});
 const auto n=bus.packets.size();t+=OLED_REFRESH_MS-1;tick();assert(bus.packets.size()==n);
 ++t;tick();assert(renders==2&&d.ready);
 ++t;bus.sendError=5;tick();assert(!d.ready&&d.errors==3&&d.lastError==5&&d.stage==OledStage::Wait);
 t+=OLED_RETRY_MS-1;tick();assert(d.attempts==3);
 ++t;tick();assert(d.attempts==4);++t;tick();
 for(size_t i=0;i<OLED_FRAME_BYTES/OLED_CHUNK_BYTES;i++){++t;tick();}
 ++t;bus.sendError=3;tick();assert(!d.ready&&d.errors==4&&d.lastError==3);
 t+=OLED_RETRY_MS;tick();++t;bus.sendError=4;tick();
 assert(!d.ready&&d.errors==5&&d.lastError==4&&d.attempts==5);
 t+=OLED_RETRY_MS;tick();++t;tick();
 for(size_t i=0;i<OLED_FRAME_BYTES/OLED_CHUNK_BYTES;i++){++t;tick();}
 ++t;tick();assert(d.ready&&d.attempts==6&&d.errors==5);
 t+=OLED_REFRESH_MS;tick();assert(d.ready&&d.stage==OledStage::Data);
 for(size_t i=0;i<OLED_FRAME_BYTES/OLED_CHUNK_BYTES;i++){++t;tick();assert(d.ready);}
 assert(d.stage==OledStage::Refresh&&bus.packets.back().control==0x40&&d.attempts==6);
}
// Host-side GFX substitute: assert all drawing calls stay on the 128x64
// panel, including 100%, 16 modules, maximum IPv4 and warning labels.
struct TestOledGfx {
 unsigned chars=0,accentPixels=0;
 void box(int x,int y,int w,int h){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=128&&y+h<=64);}
 void fillRect(int x,int y,int w,int h,uint16_t){box(x,y,w,h);++accentPixels;}
 void drawRect(int x,int y,int w,int h,uint16_t){box(x,y,w,h);}
 void drawFastHLine(int x,int y,int w,uint16_t){box(x,y,w,1);}
 void drawFastVLine(int x,int y,int h,uint16_t){box(x,y,1,h);}
 void drawChar(int x,int y,uint8_t c,uint16_t,uint16_t,uint8_t sx,uint8_t sy){
  assert(c!='?');box(x,y,6*sx,8*sy);++chars;
 }
 void drawLine(int x,int y,int xx,int yy,uint16_t){box(x,y,1,1);box(xx,yy,1,1);}
 void drawTriangle(int x,int y,int xx,int yy,int xxx,int yyy,uint16_t){
  box(x,y,1,1);box(xx,yy,1,1);box(xxx,yyy,1,1);
 }
 void drawCircle(int x,int y,int r,uint16_t){box(x-r,y-r,2*r+1,2*r+1);}
};
void oledPageTests(){
 assert(oledPageCount(0,false)==5&&oledPageCount(3,false)==9&&oledPageCount(16,false)==22);
 assert(oledPageCount(3,true)==6&&oledPageCount(255,false)==5);
 assert(oledPageAt(0,3,false).kind==OledPageKind::Pack);
 assert(oledPageAt(1,3,false).kind==OledPageKind::Minimum);
 assert(oledPageAt(2,3,false).kind==OledPageKind::Module&&oledPageAt(4,3,false).module==2);
 assert(oledPageAt(5,3,false).kind==OledPageKind::ModuleCount);
 assert(oledPageAt(2,3,true).kind==OledPageKind::ModuleCount);
 assert(oledPageAt(3,3,true).kind==OledPageKind::Inverter);
 assert(oledPageAt(4,0,false).kind==OledPageKind::System);
 OledPageCycle cycle;const uint32_t t=0xfffff000u;
 assert(cycle.tick(t,9,10)==0&&cycle.tick(t+9999,9,10)==0&&cycle.tick(t+10000,9,10)==1);
 assert(cycle.tick(t+90000,9,10)==2); // Never skip pages after a delay.
 assert(cycle.tick(t+90001,6,10)==0&&cycle.tick(t+90002,6,3)==0);
 for(unsigned i=1;i<=6;++i)assert(cycle.tick(t+90002+i*3000,6,3)==i%6);
 cycle.reset();assert(cycle.tick(0,5,0)==0&&cycle.seconds==OLED_PAGE_DEFAULT);
 assert(!validPageSeconds(2)&&validPageSeconds(3)&&validPageSeconds(60)&&!validPageSeconds(61));
 assert(oledTextLength("AKKU PACK TÖLTÖTTSÉG")==20);
 assert(oledTextLength("ÜZEMIDŐ")==7);
 for(uint16_t c:{0xc1,0xc9,0xcd,0xd3,0xd6,0x150,0xda,0xdc,0x170})assert(hungarianGlyph(c));
 TestOledGfx gfx;oledText(gfx,0,0,"ÁÉÍÓÖŐÚÜŰ");
 assert(gfx.chars==0&&gfx.accentPixels>0);
 OledSnapshot d;d.expected=16;d.active=16;d.total=16;d.countsFresh=true;
 d.wifi=d.uart=d.link=true;d.ip="192.168.255.255";d.rssi=-105;d.version="1.0.9";
 d.write=OledWrite::Enabled;d.update=OledUpdate::Current;d.uptime=UINT32_MAX/1000;
 for(int val:{0,1,48,99,100}){
  d.pack=d.minimum=d.moduleSoc=val;
  const auto n=oledPageCount(d.expected,false);
  for(uint8_t i=0;i<n;++i)renderOledPage(gfx,oledPageAt(i,d.expected,false),i,n,d);
 }
 d.pack=d.minimum=d.moduleSoc=-1;d.wifi=d.uart=d.link=false;d.countsFresh=false;
 d.update=OledUpdate::Error;d.scanning=true;
 for(uint8_t i=0;i<22;++i)renderOledPage(gfx,oledPageAt(i,16,false),i,22,d);
 d.countFault=d.countsFresh=true;d.active=65535;d.total=65535;d.uart=d.link=true;d.write=OledWrite::Locked;
 for(uint8_t i=0;i<6;++i)renderOledPage(gfx,oledPageAt(i,16,true),i,6,d);
 d.countFault=false;d.moduleBlocked=true;renderOledPage(gfx,{OledPageKind::Module,15},17,22,d);
 d.moduleBlocked=false;d.scanning=false;renderOledPage(gfx,{OledPageKind::Module,15},17,22,d);
 d.link=false;renderOledPage(gfx,{OledPageKind::Inverter},3,5,d);
 d.link=true;d.write=OledWrite::Busy;renderOledPage(gfx,{OledPageKind::Inverter},3,5,d);
 d.write=OledWrite::ReadOnly;renderOledPage(gfx,{OledPageKind::Inverter},3,5,d);
 renderOledSetup(gfx,"Zolee-Sofar-Setup",false);renderOledSetup(gfx,"Zolee-Sofar-Setup",true);
 renderOledConfigFault(gfx);
 assert(gfx.chars>0);
}
int main(){
 moduleTests();packSocTests();oledTests();oledPageTests();
 {SettingsV9 old;old.displayEnabled=0;old.flip=1;old.contrast=173;old.expectedModules=3;old.writes=1;
  std::strcpy(old.token,"preserved");std::strcpy(old.clients[0],"192.168.2.20");
  Settings next;assert(migrateSettings(old,next)&&next.magic==SETTINGS_MAGIC&&next.displayPageSeconds==10&&validDisplaySetting(next));
  assert(!next.displayEnabled&&next.flip&&next.contrast==173&&next.expectedModules==3&&next.writes&&!strcmp(next.token,old.token)&&!strcmp(next.clients[0],old.clients[0]));
  next.displayPageSeconds=3;assert(validDisplaySetting(next));next.displayPageSeconds=60;assert(validDisplaySetting(next));
  next.displayPageSeconds=2;assert(!validDisplaySetting(next));next.displayPageSeconds=61;assert(!validDisplaySetting(next));
  next.displayPageSeconds=10;next.reserved9[2]=1;assert(!validDisplaySetting(next));
  old.magic=0;assert(!migrateSettings(old,next));
 }
 {SettingsV8 old;old.expectedModules=3;old.contrast=255;old.flip=1;old.autoUpdate=1;old.clockAuto=1;
  std::strcpy(old.token,"preserved");std::strcpy(old.ip,"192.168.2.7");
  Settings next;assert(migrateSettings(old,next)&&next.magic==SETTINGS_MAGIC&&next.displayEnabled==1&&validDisplaySetting(next));
  assert(next.expectedModules==3&&next.contrast==255&&next.flip&&next.autoUpdate&&next.clockAuto&&!strcmp(next.token,old.token)&&!strcmp(next.ip,old.ip));
  next.displayEnabled=0;assert(validDisplaySetting(next));next.displayEnabled=2;assert(!validDisplaySetting(next));
  next.displayEnabled=1;next.reserved8[0]=1;assert(!validDisplaySetting(next));old.magic=0;assert(!migrateSettings(old,next));
 }
 {OledService d;OledFrame f;FakeOledBus b;unsigned renders=0;
  auto render=[&](){++renders;};
  for(uint32_t t=0;t<60000;t+=1000)d.tick(t,b,f,64,render);
  assert(!d.ready&&d.attempts==0&&d.errors==0&&b.starts==0&&b.packets.empty()&&renders==0&&!strcmp(d.status(),"disabled"));
  d.start(60000);b.present=false;d.tick(62000,b,f,64,render);assert(d.errors==1);
  d.disable();const auto n=b.packets.size();for(uint32_t t=63000;t<150000;t+=1000)d.tick(t,b,f,64,render);
  assert(b.starts==1&&b.packets.size()==n&&d.attempts==1&&d.errors==1&&!strcmp(d.status(),"disabled"));
 }
 {SettingsV6 old{};old.autoUpdate=1;old.clockAuto=1;old.flip=1;old.rawClient=2;old.writes=1;
  std::strcpy(old.ip,"192.168.10.7");std::strcpy(old.clients[1],"192.168.10.20");
  std::strcpy(old.token,"preserved");std::strcpy(old.updateKey,"obsolete");
  Settings next;assert(migrateSettings(old,next));assert(next.magic==SETTINGS_MAGIC&&next.clockAuto&&next.flip&&next.rawClient==2&&next.writes&&!next.autoUpdate);
  assert(!std::strcmp(next.ip,old.ip)&&!std::strcmp(next.clients[1],old.clients[1])&&!std::strcmp(next.token,old.token));
  assert(!*next.gateway&&!*next.dns&&!*next.updateKey&&!std::strcmp(next.netmask,"255.255.255.0"));
 }
 {using namespace net;uint32_t a,b,m;assert(parse("192.168.2.7",a)&&parse("192.168.2.1",b)&&parse("255.255.255.0",m)&&sameLAN(a,b,m));
  assert(!parse("192.168.2.256",a)&&!parse("192.168.2",a)&&!parse("192.168.2.1x",a));
  assert(validNetwork("192.168.2.7","255.255.255.0","192.168.2.1","192.168.2.1"));
  assert(validNetwork("192.168.2.7","255.255.255.0","",""));
  assert(validNetwork("192.168.3.0","255.255.254.0","192.168.2.1","1.1.1.1"));
  assert(!validNetwork("192.168.2.7","255.255.253.0","192.168.2.1","192.168.2.1"));
  assert(!validNetwork("192.168.2.7","255.255.255.0","192.168.3.1","192.168.2.1"));
  assert(!validNetwork("192.168.2.255","255.255.255.0","192.168.2.1","192.168.2.1"));
  assert(!validNetwork("192.168.2.7","255.255.255.0","192.168.2.1",""));
  assert(validNetwork("","255.255.255.0","",""));
 }
 {std::array<uint32_t,3> a{},b{};
  assert(ghota::version("v1.0.10",a)&&ghota::version("v1.0.9",b)&&a>b);
  assert(!ghota::version("v1.0.01",a)&&!ghota::version("v1.2.3-beta",a)&&!ghota::version("v1.2",a)&&!ghota::version("1.2.3",a)&&!ghota::version("v1.2.3.4",a));
  assert(ghota::allowedURL("https://api.github.com/repos/a/b/releases/latest")&&ghota::allowedURL("https://release-assets.githubusercontent.com/path?token=a"));
  assert(!ghota::allowedURL("http://github.com/x")&&!ghota::allowedURL("https://github.com.evil.example/x")&&!ghota::allowedURL("https://github.com@evil.example/x")&&!ghota::allowedURL("https://github.com:443/x")&&!ghota::allowedURL("https://github.com/x\\path"));
  const std::string h(64,'A');char out[65];
  assert(ghota::checksum(h+"  image.bin\n","image.bin",out)&&std::string(out)==std::string(64,'a'));
  assert(!ghota::checksum(h+"  image.bin.bak\n","image.bin",out));
  assert(!ghota::checksum(h+"  image.bin\n"+h+"  image.bin\n","image.bin",out));
  assert(!ghota::checksum(std::string(64,'z')+"  image.bin\n","image.bin",out));
 }

 static_assert(sizeof(SettingsV4)==336,"Legacy NVS ABI");
 Settings oldNew{};assert(oldNew.magic==SETTINGS_MAGIC&&validProfile(oldNew.serial)&&oldNew.serial.baud==115200&&oldNew.serial.stop==15);
 SettingsV4 old{};std::strcpy(old.ssid,"test");std::strcpy(old.token,"token");old.uart=old.writes=1;old.contrast=77;
 for(uint32_t magic:{0x5a444932u,0x5a444933u,0x5a444934u}){
  Settings migrated{};old.magic=magic;assert(migrateSettings(old,migrated));
  assert(migrated.magic==SETTINGS_MAGIC&&migrated.uart&&!migrated.writes&&migrated.contrast==77);
  assert(!std::strcmp(migrated.ssid,"test")&&!std::strcmp(migrated.token,"token"));
  assert(validProfile(migrated.serial)&&migrated.serial.baud==115200&&migrated.serial.stop==15);
 }
 old.magic=123;assert(!migrateSettings(old,oldNew));
 for(uint32_t baud:{4800u,9600u,19200u,38400u,57600u,115200u})
  for(uint8_t stop:{10,15,20}){
   Settings next{};next.uart=next.writes=1;
   UartProfile p{baud,stop,{}};assert(validProfile(p)&&changeProfile(next,p)&&sameProfile(next.serial,p));
   assert(next.uart&&next.writes&&readAllowed(3,0x1044,19));
  }
 {Settings next{};next.uart=1;const auto initial=next.serial;
  assert(!changeProfile(next,UartProfile{0,10,{}})&&!changeProfile(next,UartProfile{115200,11,{}}));
  assert(!changeProfile(next,UartProfile{9600,10,{1,0,0}})&&next.uart&&sameProfile(next.serial,initial));
  assert(!sameProfile(initial,UartProfile{115200,10,{}})&&!sameProfile(initial,UartProfile{9600,15,{}}));
 }
 assert(!supportedStop(256+10)&&!supportedBaud(1000000)&&!supportedStop(0));

 uint8_t f[260];auto n=readFrame(f,1,3,0,1);assert(n==8&&f[6]==0x84&&f[7]==0x0a&&crcOk(f,n));
 uint8_t q[]={0x12,0x34,0,0,0,6,1,3,0x10,0x44,0,19};Request r{};
 assert(parse(q,sizeof q,r,1)==Error::OK&&r.start==START&&r.tid==0x1234);
 q[7]=16;assert(parse(q,sizeof q,r,1)==Error::Value);q[7]=6;assert(parse(q,sizeof q,r,1)==Error::OK&&r.count==1);q[7]=3;q[11]=0;assert(parse(q,sizeof q,r,1)==Error::Value);
 q[11]=19;q[6]=0;assert(parse(q,sizeof q,r,1)==Error::Path);q[6]=1;q[2]=1;assert(parse(q,sizeof q,r,1)==Error::Value);
 uint8_t ans[]={1,3,2,0,75,0,0};appendCrc(ans,5);uint16_t out;assert(readResponse(ans,7,1,3,1,&out)&&out==75);ans[3]^=1;assert(!readResponse(ans,7,1,3,1,&out));
 // Exact requests captured from the factory USB logger.
 const uint8_t observed1[]={1,3,4,0x40,0,0x1d,0x85,0x27};
 const uint8_t observed2[]={1,3,0x10,0x44,0,0x13,0x40,0xd2};
 readFrame(f,1,3,0x0440,29);assert(std::equal(f,f+8,observed1)&&crcOk(observed1,8));
 readFrame(f,1,3,0x1044,19);assert(std::equal(f,f+8,observed2)&&crcOk(observed2,8));
 uint8_t rx[256],response[255]={1,3,250};appendCrc(response,253);
 {RtuRx a(rx,1,3,125);for(size_t i=0;i<64;i++)a.push(response[i]);assert(!a.complete()&&!a.invalid);
  for(size_t i=64;i<255;i++)a.push(response[i]);
  assert(a.valid());a.push(0);assert(a.invalid&&!a.valid());}
 {RtuRx a(rx,1,3,125);a.push(1);a.push(3);a.push(2);assert(a.invalid);}
 {RtuRx a(rx,1,3,125);a.push(2);assert(a.invalid);}
 {RtuRx a(rx,1,3,125);a.push(1);a.push(4);assert(a.invalid);}
 {RtuRx a(rx,1,3,125);response[254]^=1;for(auto b:response)a.push(b);assert(a.complete()&&!a.valid());response[254]^=1;}
 {uint8_t ex[]={1,0x83,2,0,0};appendCrc(ex,3);RtuRx a(rx,1,3,29);for(auto b:ex)a.push(b);assert(a.valid()&&exception(rx,a.n,1,3)==2);}
 assert(readAllowed(3,0x0440,29)&&readAllowed(4,0x042C,6)&&!readAllowed(16,0x1044,19));
 assert(!readAllowed(3,0xffff,2)&&readAllowed(3,0xffff,1)&&readAllowed(3,0,125)&&!readAllowed(3,0,126));
 {SettingsV5 legacy{};legacy.uart=1;legacy.writes=0;std::strcpy(legacy.token,"stored");legacy.contrast=99;
  Settings next;assert(migrateSettings(legacy,next,true)&&next.writes&&next.uart&&!next.flip&&!next.clockAuto&&!next.rawClient);
  assert(!std::strcmp(next.token,"stored")&&next.contrast==99);
  assert(migrateSettings(legacy,next,false)&&!next.writes);
  legacy.serial.baud=9600;assert(migrateSettings(legacy,next,true)&&!next.writes&&next.serial.baud==9600);
 }
 // Maximum legal FC16, malformed byte count, overflow, unknown FC, FC06 at 0xffff.
 {uint8_t b[260]{};b[6]=1;b[7]=16;put(b+4,253);put(b+8,65536-123);put(b+10,123);b[12]=246;
  assert(parse(b,259,r,1)==Error::OK&&r.count==123);
  b[12]=244;assert(parse(b,259,r,1)==Error::Value);b[12]=246;put(b+8,65536-122);assert(parse(b,259,r,1)==Error::Address);
  put(b+8,0);put(b+10,124);assert(parse(b,259,r,1)==Error::Value);
  put(b+4,6);b[7]=6;put(b+8,65535);put(b+10,65535);assert(parse(b,12,r,1)==Error::OK&&r.start==65535);
  b[7]=5;assert(parse(b,12,r,1)==Error::Function);
 }
 {uint8_t a[]={1,6,0xff,0xff,0x12,0x34,0,0};appendCrc(a,6);RtuRx x(rx,1,6,0x1234);for(auto c:a)x.push(c);assert(x.valid());}
 {ClockValues a{26,12,31,23,59,59},b{27,1,1,0,0,0},bad{26,2,29,0,0,0},good{28,2,29,0,0,0};
  assert(wallSeconds(b)==wallSeconds(a)+1&&!wallSeconds(bad)&&wallSeconds(good));
  assert(progressing(wallSeconds(a),wallSeconds(b))&&nearClock(wallSeconds(a),wallSeconds(b),30));
  assert(!progressing(wallSeconds(b),wallSeconds(a))&&!wallSeconds(ClockValues{26,0,1,0,0,0}));
  uint16_t values[]={26,12,31,23,59,59,1};assert(writeRegisters(f,1,RTC_WRITE,values,7)==23&&crcOk(f,23));
  assert(be(f+2)==RTC_WRITE&&be(f+4)==7&&f[6]==14&&be(f+19)==1);
  uint8_t ack[]={1,16,0x10,0x04,0,7,0,0};appendCrc(ack,6);assert(writeAck(ack,8,1,RTC_WRITE,7)&&!writeAck(ack,8,1));
 }
 int v;assert(socText("30",v)&&v==30&&!socText("9",v)&&!socText("100",v)&&!socText("30.0",v));
 Block expected,cmd;auto base=original();assert(target(base,0,30,expected,cmd)&&expected[DI]==70&&cmd[CI]==1);
 assert(!target(base,1,30,expected,cmd));assert(!target(base,0,9,expected,cmd));
 for(int ack:{1,0,-1}){
  Soc s;Bus b;Storage st;b.b=base;b.ack=ack;assert(s.enqueue(30,0));finish(s,b,st);assert(b.writes==1);
  if(ack==-1){assert(s.locked()&&st.pending);assert(s.reconcile(b.t));finish(s,b,st);}
  assert(!s.locked()&&!st.pending&&b.b[DI]==70);
 }
 {Soc s;Bus b;Storage st;b.b=base;assert(s.enqueue(25,0));finish(s,b,st);assert(!b.writes&&!st.pending);}
 {Soc s;Bus b;Storage st;b.b=base;st.canSave=false;s.enqueue(30,0);finish(s,b,st);assert(s.locked()&&!b.writes);}
 {Soc s;Bus b;Storage st;b.b=base;s.enqueue(30,0);step(s,b,st);b.b[4]=1;finish(s,b,st);assert(!b.writes&&!s.locked());}
 {Soc s;Bus b;Storage st;b.b=base;b.apply=false;b.ack=0;s.enqueue(30,0);finish(s,b,st);assert(s.locked()&&b.writes==1&&st.pending);assert(s.reconcile(b.t));finish(s,b,st);assert(!s.locked()&&b.writes==1);}
 {Soc s;Bus b;Storage st;b.b=base;s.enqueue(30,0);step(s,b,st);step(s,b,st);assert(st.pending&&b.writes==0);Soc reboot;reboot.j=st.j;reboot.lock("pending");assert(!reboot.enqueue(30,0));assert(reboot.reconcile(b.t));finish(reboot,b,st);assert(b.writes==0&&!st.pending);}
 {Soc s;Bus b;Storage st;b.b=base;s.enqueue(30,0);step(s,b,st);step(s,b,st);step(s,b,st);b.b[4]=2;finish(s,b,st);assert(s.locked()&&b.writes==1);}
 {Soc s;Bus b;Storage st;b.b=base;b.readable=false;s.enqueue(30,0);finish(s,b,st);assert(!s.locked()&&!b.writes);}
 {Soc s;Bus b;Storage st;b.b=base;st.canFinish=false;s.enqueue(30,0);finish(s,b,st);assert(s.locked()&&st.pending&&b.writes==1);}
 // The exact successful physical readback is a regression fixture, no runtime gate.
 Block live{{0,1,11,5000,0,0,420,3500,3500,50,90,300,4500,0,5,0,2,3,32}};
 {Soc s;Bus b;Storage st;b.b=live;assert(s.enqueue(55,0));finish(s,b,st);
  assert(b.writes==1&&b.b[DI]==45&&!s.locked()&&!st.pending);
  assert(s.enqueue(50,b.t));finish(s,b,st);assert(b.writes==2&&b.b==live);
  assert(s.enqueue(50,b.t));finish(s,b,st);assert(b.writes==2&&!std::strcmp(s.result,"unchanged"));}
 {uint8_t ack[]={1,16,0x10,0x44,0,0x13,0,0};appendCrc(ack,6);RtuRx a(rx,1,16,19);for(auto b:ack)a.push(b);
  assert(a.valid()&&writeAck(rx,a.n,1));ack[5]=0x12;appendCrc(ack,6);assert(!writeAck(ack,sizeof ack,1));}
 std::cout<<"Protocol / SOC safety tests passed\n";
}

