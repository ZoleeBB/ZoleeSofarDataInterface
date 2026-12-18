#pragma once
#include "protocol.h"
namespace z {
constexpr uint16_t RTC_READ=0x042C,RTC_WRITE=0x1004,RTC_CONTROL=0x100A;
using ClockValues=std::array<uint16_t,6>;
inline bool leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
inline uint32_t wallSeconds(const ClockValues& v){
 unsigned y=v[0]<100?2000+v[0]:v[0],m=v[1],d=v[2];
 if(y<2000||y>2099||m<1||m>12||d<1||v[3]>23||v[4]>59||v[5]>59)return 0;
 const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 if(d>days[m-1]+unsigned(m==2&&leap(y)))return 0;
 uint32_t n=0;for(unsigned i=2000;i<y;i++)n+=365+leap(i);
 for(unsigned i=1;i<m;i++)n+=days[i-1]+unsigned(i==2&&leap(y));
 return 86400u*n+86400u*(d-1)+3600u*v[3]+60u*v[4]+v[5]+1;
}
inline int64_t drift(uint32_t local,uint32_t remote){return int64_t(local)-int64_t(remote);}
inline bool nearClock(uint32_t local,uint32_t remote,int limit){return local&&remote&&drift(local,remote)>=-limit&&drift(local,remote)<=limit;}
inline bool progressing(uint32_t first,uint32_t second){return first&&second>first&&second-first<=30;}
}
