#pragma once
#include <array>
#include <cstdint>
#include <algorithm>
namespace z {
constexpr uint16_t MODULE_SELECT=36896, MODULE_SOC=36986, MODULE_ACTIVE=24580, MODULE_TOTAL=24736;
constexpr uint8_t MAX_MODULES=16;
constexpr uint32_t MODULE_CYCLE_MS=120000, MODULE_SETTLE_MS=1000, MODULE_GAP_MS=1000;
constexpr uint8_t MODULE_VERIFY_ATTEMPTS=3;
// A fresh result remains valid through the next nominal round plus a grace
// period. Longer configurations cannot overlap: include time for both RTU
// transactions and count reads per round, plus a bounded scheduling margin.
constexpr uint32_t moduleFreshMs(uint8_t n){
 // Bounded allowance for the FC16 write, up to three selector reads and
 // one SOC read (each may take 3 s), plus nonblocking waits.
 const uint32_t expected=uint32_t(n)*(MODULE_SETTLE_MS*MODULE_VERIFY_ATTEMPTS+MODULE_GAP_MS+15000)+6000;
 return (expected>MODULE_CYCLE_MS?expected:MODULE_CYCLE_MS)+30000;
}
constexpr bool moduleCountAllowed(uint32_t n){return n<=MAX_MODULES;}
constexpr bool selectorOverlap(uint16_t start,uint16_t count){
 return start<=MODULE_SELECT&&uint32_t(start)+count>MODULE_SELECT;
}
constexpr uint16_t selectorValue(uint8_t index){return uint16_t(index)*256u;}
enum class ModuleStage:uint8_t {Idle,Active,Total,Select,Verify,Read,Gap};
struct ModuleSample {
 int16_t soc=-1;
 uint32_t at=0;
 bool fresh(uint32_t now,uint32_t ttl) const{return soc>=0&&uint32_t(now-at)<ttl;}
};
// The inverter's battery-pack SOC is independent of the selected module.
// FC03 only; no selector writes or configuration changes.
constexpr uint16_t PACK_SOC=1544;
constexpr uint32_t PACK_SOC_POLL_MS=120000,PACK_SOC_FRESH_MS=150000;
struct PackSocPoll {
 ModuleSample sample{};
 uint32_t attemptedAt=0;
 bool attempted=false;
 void reset(){*this=PackSocPoll{};}
 bool fresh(uint32_t now)const{return sample.fresh(now,PACK_SOC_FRESH_MS);}
 template<class Bus> void tick(Bus& bus,bool busIdle){
  if(!busIdle)return;
  const uint32_t now=bus.now();
  if(attempted&&uint32_t(now-attemptedAt)<PACK_SOC_POLL_MS)return;
  attempted=true;attemptedAt=now;uint16_t value=0;
  if(bus.readModule(PACK_SOC,value)&&value<=100){
   sample.soc=int16_t(value);sample.at=bus.now();
  }else sample=ModuleSample{};
 }
};
struct ModuleScan {
 uint8_t expected=0,index=0,verifyAttempts=0;
 int32_t active=-1,total=-1,pendingActive=-1;
 std::array<ModuleSample,MAX_MODULES> samples{};
 ModuleStage stage=ModuleStage::Idle;
 uint32_t startedAt=0,countsAt=0,due=0,lastDurationMs=0;
 bool started=false,countsValid=false,cycleError=false,blocked=false,hasDuration=false;
 const char* result="disabled";
 void reset(uint8_t n){
  *this=ModuleScan{};expected=moduleCountAllowed(n)?n:0;
  result=expected?"waiting":"disabled";
 }
 bool scanning()const{return stage!=ModuleStage::Idle;}
 bool countsFresh(uint32_t now)const{return countsValid&&uint32_t(now-countsAt)<moduleFreshMs(expected);}
 bool mismatch(uint32_t now)const{return expected&&countsFresh(now)&&active!=expected;}
 bool incompatible(uint32_t now)const{return expected&&countsFresh(now)&&(total<active||total<expected);}
 void invalidate(){for(auto& sample:samples)sample=ModuleSample{};}
 // A lost connection or reset makes the selected module uncertain. Discard
 // cached values immediately, never resume a pre-disconnect selection.
 void offline(){
  if(!expected)return;
  reset(expected);result="offline";
 }
 bool sampleFresh(uint8_t i,uint32_t now)const{
  return i<expected&&countsFresh(now)&&!mismatch(now)&&!incompatible(now)&&samples[i].fresh(now,moduleFreshMs(expected));
 }
 void finish(const char* r,uint32_t now){
  stage=ModuleStage::Idle;result=r;lastDurationMs=uint32_t(now-startedAt);hasDuration=true;
 }
 void advance(uint32_t now){
  if(++index>=expected)finish(cycleError?"partial":"complete",now);
  else {due=now+MODULE_GAP_MS;stage=ModuleStage::Gap;}
 }
 void failSample(uint32_t now){samples[index]=ModuleSample{};cycleError=true;advance(now);}
 template<class Bus> void tick(Bus& bus,bool busIdle,bool writesAllowed){
  if(!expected)return;
  // Do not monopolize the serial transport during the one-second waits.
  // Priority goes to existing SOC/RTC writes and external transactions.
  if(!busIdle)return;
  const auto now=bus.now();
  if(stage==ModuleStage::Idle){
   if(started&&uint32_t(now-startedAt)<MODULE_CYCLE_MS)return;
   started=true;startedAt=now;index=0;cycleError=false;blocked=false;
   stage=ModuleStage::Active;result="scanning";
  }
  uint16_t value=0;
  switch(stage){
   case ModuleStage::Active:
    pendingActive=bus.readModule(MODULE_ACTIVE,value)?int32_t(value):-1;
    stage=ModuleStage::Total;
    return;
   case ModuleStage::Total:
    total=bus.readModule(MODULE_TOTAL,value)?int32_t(value):-1;active=pendingActive;
    countsAt=bus.now();countsValid=active>=0&&total>=0;
    if(!countsValid){invalidate();finish("count_read_failed",bus.now());return;}
    // Count mismatch means physical slot-to-active-index mapping is unverified.
    // Avoid displaying a previously selected module as a missing module.
    if(active!=expected||total<active){invalidate();finish("count_mismatch",bus.now());return;}
    if(!writesAllowed){invalidate();blocked=true;finish("selector_disabled",bus.now());return;}
    stage=ModuleStage::Select;
    return;
   case ModuleStage::Select:
    if(!writesAllowed){invalidate();blocked=true;finish("selector_disabled",bus.now());return;}
    if(!bus.selectModule(index)){failSample(bus.now());return;}
    // An FC16 acknowledgement alone is not evidence that the selector
    // actually changed. Wait one second, then read the control word back.
    verifyAttempts=0;due=bus.now()+MODULE_SETTLE_MS;stage=ModuleStage::Verify;return;
   case ModuleStage::Verify:
    if(!writesAllowed){invalidate();blocked=true;finish("selector_disabled",bus.now());return;}
    if(int32_t(now-due)<0)return;
    ++verifyAttempts;
    if(bus.readModule(MODULE_SELECT,value)&&value==selectorValue(index)){
     stage=ModuleStage::Read;return;
    }
    // Retry only the readback; never blindly repeat a selector write.
    if(verifyAttempts>=MODULE_VERIFY_ATTEMPTS){failSample(bus.now());return;}
    due=bus.now()+MODULE_SETTLE_MS;return;
   case ModuleStage::Read:
    if(!writesAllowed){invalidate();blocked=true;finish("selector_disabled",bus.now());return;}
    if(bus.readModule(MODULE_SOC,value)&&value<=100){
     samples[index].soc=int16_t(value);samples[index].at=bus.now();
    }else{failSample(bus.now());return;}
    advance(bus.now());return;
   case ModuleStage::Gap:
    if(!writesAllowed){invalidate();blocked=true;finish("selector_disabled",bus.now());return;}
    if(int32_t(now-due)<0)return;
    stage=ModuleStage::Select;return;
   default:return;
  }
 }
};
}
