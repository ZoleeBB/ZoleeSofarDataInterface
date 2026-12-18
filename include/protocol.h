#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <algorithm>
namespace z {
constexpr uint16_t START=0x1044, DOD=0x104D, EOD=0x104E, CTRL=0x1053;
constexpr size_t N=19, DI=DOD-START, EI=EOD-START, CI=CTRL-START;
using Block=std::array<uint16_t,N>;
inline uint16_t be(const uint8_t* p) {return uint16_t(p[0])<<8|p[1];}
inline void put(uint8_t* p,uint16_t v){p[0]=v>>8;p[1]=v;}
inline uint16_t crc(const uint8_t* p,size_t n){
 uint16_t c=0xffff; while(n--){c^=*p++; for(int i=0;i<8;i++) c=c&1?(c>>1)^0xa001:c>>1;} return c;
}
inline size_t appendCrc(uint8_t* p,size_t n){auto c=crc(p,n);p[n]=c;p[n+1]=c>>8;return n+2;}
inline bool crcOk(const uint8_t* p,size_t n){return n>=4 && crc(p,n)==0;}
enum class Error:uint8_t {OK=0,Function=1,Address=2,Value=3,Failure=4,Busy=6,Path=10,Timeout=11};
struct Request {uint16_t tid, start, count;uint8_t unit,fc;};
inline Error parse(const uint8_t* b,size_t n,Request &r,uint8_t unit){
 if(n<8 || be(b+2)!=0 || be(b+4)<2 || n!=size_t(be(b+4))+6)return Error::Value;
 r={be(b),0,0,b[6],b[7]};
 if(r.unit!=unit)return Error::Path;
 if(r.fc!=3 && r.fc!=4)return Error::Function;
 if(n!=12)return Error::Value;
 r.start=be(b+8);r.count=be(b+10);
 if(r.count<1 || r.count>125)return Error::Value;
 if(uint32_t(r.start)+r.count>65536)return Error::Address;
 return Error::OK;
}
inline size_t readFrame(uint8_t* out,uint8_t unit,uint8_t fc,uint16_t start,uint16_t count){
 out[0]=unit;out[1]=fc;put(out+2,start);put(out+4,count);return appendCrc(out,6);
}
inline bool readResponse(const uint8_t* p,size_t n,uint8_t unit,uint8_t fc,uint16_t count,uint16_t* out){
 if(n!=size_t(count)*2+5 || p[0]!=unit || p[1]!=fc || p[2]!=2*count || !crcOk(p,n))return false;
 for(size_t i=0;i<count;i++)out[i]=be(p+3+2*i);
 return true;
}
inline uint8_t exception(const uint8_t* p,size_t n,uint8_t unit,uint8_t fc){
 if(n==5 && p[0]==unit && p[1]==(fc|0x80) && crcOk(p,n) && p[2]>=1 && p[2]<=11)return p[2];
 return 0;
}
inline bool validBlock(const Block& b,uint16_t id){
 return b[0]==id && b[CI]==0 && b[DI]>=1 && b[DI]<=b[EI] && b[EI]<=90;
}
inline bool target(const Block& before,uint16_t id,int soc,Block& expected,Block& write){
 if(soc<10||soc>99||!validBlock(before,id)||100-soc>before[EI])return false;
 expected=before;expected[DI]=100-soc;write=expected;write[CI]=1;return true;
}
// Exact non-identifying block observed on the commissioned HYD 10KTL-3PH.
constexpr int TRIAL_MIN_SOC=55;
inline constexpr Block TRIAL_BEFORE{{0,1,11,5000,0,0,420,3500,3500,50,90,300,4500,0,5,0,2,3,32}};
static_assert(TRIAL_BEFORE[DI]==50&&TRIAL_BEFORE[CI]==0,"Trial baseline");
inline bool trialBaseline(const Block& b,uint16_t id){return id==0&&b==TRIAL_BEFORE;}
inline bool trialCommand(const Block& b,uint16_t id){
 Block expected{},command{};
 return id==0&&target(TRIAL_BEFORE,id,TRIAL_MIN_SOC,expected,command)&&b==command;
}
inline size_t writeFrame(uint8_t* out,uint8_t unit,const Block& b){
 out[0]=unit;out[1]=16;put(out+2,START);put(out+4,N);out[6]=2*N;
 for(size_t i=0;i<N;i++)put(out+7+2*i,b[i]);
 return appendCrc(out,7+2*N);
}
inline bool writeAck(const uint8_t* p,size_t n,uint8_t unit){
 return n==8 && p[0]==unit && p[1]==16 && be(p+2)==START && be(p+4)==N && crcOk(p,n);
}
// Only DOD and transient apply control may vary during verification.
inline bool compatible(const Block& b,const Block& before,const Block& expected){
 for(size_t i=0;i<N;i++)if(i!=DI&&i!=CI&&b[i]!=before[i])return false;
 return b[CI]<=1&&(b[DI]==before[DI]||b[DI]==expected[DI]);
}
inline bool socText(const char* s,int& n){
 if(!s||s[0]<'1'||s[0]>'9'||s[1]<'0'||s[1]>'9'||s[2]!='\0')return false;
 n=(s[0]-'0')*10+s[1]-'0';return true;
}
}
