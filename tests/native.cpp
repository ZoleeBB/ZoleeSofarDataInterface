#include "protocol.h"
#include "rtu_rx.h"
#include "version.h"
#include "link_policy.h"
#include "settings_record.h"
#include <cstring>
#include "soc.h"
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
int main(){
 static_assert(sizeof(SettingsV4)==336,"Legacy NVS ABI");
 Settings oldNew{};assert(oldNew.magic==SETTINGS_MAGIC&&validProfile(oldNew.serial)&&oldNew.serial.baud==115200&&oldNew.serial.stop==15);
 SettingsV4 old{};std::strcpy(old.ssid,"test");std::strcpy(old.token,"token");old.uart=old.writes=1;old.contrast=77;
 for(uint32_t magic:{0x5a444932u,0x5a444933u,0x5a444934u}){
  Settings migrated{};old.magic=magic;assert(migrateSettings(old,migrated));
  assert(migrated.magic==SETTINGS_MAGIC&&!migrated.uart&&!migrated.writes&&migrated.contrast==77);
  assert(!std::strcmp(migrated.ssid,"test")&&!std::strcmp(migrated.token,"token"));
  assert(validProfile(migrated.serial)&&migrated.serial.baud==115200&&migrated.serial.stop==15);
 }
 old.magic=123;assert(!migrateSettings(old,oldNew));
 for(uint32_t baud:{4800u,9600u,19200u,38400u,57600u,115200u})
  for(uint8_t stop:{10,15,20}){
   Settings next{};next.uart=next.writes=1;
   UartProfile p{baud,stop,{}};assert(validProfile(p)&&changeProfile(next,p)&&sameProfile(next.serial,p));
   assert(!next.uart&&!next.writes&&!readAllowed(next.uart,false,3,0x1044,19));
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
 q[7]=16;assert(parse(q,sizeof q,r,1)==Error::Function);q[7]=3;q[11]=0;assert(parse(q,sizeof q,r,1)==Error::Value);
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
 static_assert(!RTU_WRITE_TESTED,"Initial CH343P test release must not write");
 assert(knownProbe(3,0x0440,29)&&knownProbe(3,0x1044,19));
 assert(!readAllowed(false,false,3,0x0440,29)&&readAllowed(false,true,3,0x0440,29)&&readAllowed(false,true,3,0x1044,19));
 assert(!readAllowed(false,true,3,0x0440,28)&&!readAllowed(true,true,4,0x0440,29));
 assert(readAllowed(true,false,4,0x042C,6)&&!readAllowed(true,false,16,0x1044,19));
 assert(!readAllowed(true,false,3,0xffff,2));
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
 // Bounded live trial: exact baseline, only DOD 50 -> 45 and transient CTRL 1.
 assert(trialBaseline(TRIAL_BEFORE,0)&&!trialBaseline(TRIAL_BEFORE,1));
 Block trialExpected{},trialWrite{};
 assert(target(TRIAL_BEFORE,0,TRIAL_MIN_SOC,trialExpected,trialWrite));
 assert(TRIAL_MIN_SOC==55&&trialExpected[DI]==45&&trialExpected[EI]==90&&trialWrite[CI]==1);
 assert(trialCommand(trialWrite,0)&&!trialCommand(trialExpected,0)&&!trialCommand(trialWrite,1));
 for(size_t i=0;i<N;i++){Block changed=TRIAL_BEFORE;changed[i]^=1;assert(!trialBaseline(changed,0));}
 for(size_t i=0;i<N;i++){Block changed=trialWrite;changed[i]^=1;assert(!trialCommand(changed,0));}
 {uint8_t ack[]={1,16,0x10,0x44,0,0x13,0,0};appendCrc(ack,6);RtuRx a(rx,1,16,19);for(auto b:ack)a.push(b);
  assert(a.valid()&&writeAck(rx,a.n,1));ack[5]=0x12;appendCrc(ack,6);assert(!writeAck(ack,sizeof ack,1));}
 {Soc s;Bus b;Storage st;b.b=TRIAL_BEFORE;assert(s.enqueueTrial(0));finish(s,b,st);
  assert(b.writes==1&&b.b==trialExpected&&!s.locked()&&!st.pending&&!std::strcmp(s.result,"verified"));}
 {Soc s;Bus b;Storage st;b.b=base;assert(s.enqueueTrial(0));finish(s,b,st);
  assert(!b.writes&&!st.pending&&!std::strcmp(s.result,"trial_baseline_mismatch"));}
 {Soc s;Bus b;Storage st;b.b=TRIAL_BEFORE;assert(s.enqueueTrial(0));step(s,b,st);b.b[8]^=1;finish(s,b,st);
  assert(!b.writes&&!st.pending&&!std::strcmp(s.result,"configuration_changed"));}
 {Soc s;Bus b;Storage st;b.b=TRIAL_BEFORE;b.apply=false;b.ack=0;assert(s.enqueueTrial(0));finish(s,b,st);
  assert(s.locked()&&st.pending&&b.writes==1);}
 std::cout<<"Protocol / SOC safety tests passed\n";
}

