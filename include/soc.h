#pragma once
#include "protocol.h"
namespace z {
// Persistent journal contains the full original and intended blocks. Never retry a write.
struct Journal {
 uint32_t magic=0x5a534f31; uint16_t unit=1,id=0; Block before{},expected{}; uint16_t checksum=0;
 uint16_t sum() const { // canonical bytes, no padding
  uint8_t b[84];put(b,unit);put(b+2,id);
  for(size_t i=0;i<N;i++){put(b+4+2*i,before[i]);put(b+4+2*N+2*i,expected[i]);}
  return crc(b,4+4*N);
 }
 bool valid(uint8_t u,uint16_t bid)const{
  if(magic!=0x5a534f31||unit!=u||id!=bid||checksum!=sum())return false;
  Block e,w;return target(before,id,100-int(expected[DI]),e,w)&&e==expected;
 }
};
enum class Stage {Idle,First,Second,Send,Verify,Locked,ReviewFirst,ReviewSecond};
class Soc {
public:
 Stage stage=Stage::Idle; Journal j{}; Block draft{},expected{},command{},review{};
 int requested=0; bool trial=false; unsigned attempt=0,consecutive=0; uint32_t due=0;
 const char* result="idle";
 bool busy()const{return stage!=Stage::Idle&&stage!=Stage::Locked;}
 bool locked()const{return stage==Stage::Locked;}
 void lock(const char* why){stage=Stage::Locked;result=why;}
 bool enqueue(int soc,uint32_t now){if(stage!=Stage::Idle||soc<10||soc>99)return false;
  requested=soc;trial=false;stage=Stage::First;due=now;attempt=0;result="precheck";return true;}
 bool enqueueTrial(uint32_t now){if(!enqueue(TRIAL_MIN_SOC,now))return false;trial=true;return true;}
 bool reconcile(uint32_t now){if(!locked())return false;stage=Stage::ReviewFirst;due=now;result="review";return true;}
 // Bus and Storage are small interfaces tested with deterministic fakes. All operations serialized.
 template<class Bus,class Storage> void tick(uint32_t now,Bus& bus,Storage& store,uint8_t unit,uint16_t id){
  if(!busy()||int32_t(now-due)<0)return;
  Block data{};
  switch(stage){
  case Stage::First:
   if(!bus.read(data)){if(++attempt<3){due=now+(attempt==1?2000:5000);return;}stage=Stage::Idle;result="precheck_timeout";return;}
   if(trial&&!trialBaseline(data,id)){stage=Stage::Idle;result="trial_baseline_mismatch";return;}
   if(!target(data,id,requested,expected,command)){stage=Stage::Idle;result="profile_mismatch";return;}
   draft=data;stage=Stage::Second;attempt=0;due=now+1000;return;
  case Stage::Second:
   if(!bus.read(data)){if(++attempt<3){due=now+(attempt==1?2000:5000);return;}stage=Stage::Idle;result="precheck_timeout";return;}
   if(data!=draft){stage=Stage::Idle;result="configuration_changed";return;}
   if(draft==expected){stage=Stage::Idle;result="unchanged";return;}
   j=Journal{};j.unit=unit;j.id=id;j.before=draft;j.expected=expected;j.checksum=j.sum();
   if(!store.save(j)){lock("journal_failure");return;}
   stage=Stage::Send;due=now;return;
  case Stage::Send:{
   int ack=bus.write(command); // 1 exact ACK; 0 no bytes; -1 invalid/partial/exception.
   if(ack<0){lock("invalid_ack");return;}
   attempt=consecutive=0;stage=Stage::Verify;due=bus.now()+(ack?5000:10000);result=ack?"verifying":"missing_ack";return;}
  case Stage::Verify:{
   bool ok=bus.read(data);++attempt;
   if(ok&&!compatible(data,j.before,j.expected)){lock("unexpected_readback");return;}
   consecutive=(ok&&data==j.expected)?consecutive+1:0;
   if(consecutive==2){if(!store.finish(j,true)){lock("journal_finish_failure");return;}stage=Stage::Idle;result="verified";return;}
   if(attempt>=6){lock("not_verified");return;}
   const uint32_t wait[]={5000,10000,10000,15000,15000};
   due=bus.now()+wait[attempt-1];return;}
  case Stage::ReviewFirst:
   if(!j.valid(unit,id)||!bus.read(data)||(data!=j.before&&data!=j.expected)){lock("review_mismatch");return;}
   review=data;stage=Stage::ReviewSecond;due=bus.now()+5000;return;
  case Stage::ReviewSecond:
   if(!bus.read(data)||data!=review){lock("review_mismatch");return;}
   if(!store.finish(j,data==j.expected)){lock("journal_finish_failure");return;}
   stage=Stage::Idle;result=data==j.expected?"verified_after_review":"not_applied";return;
  default:return;
  }
 }
};
}
