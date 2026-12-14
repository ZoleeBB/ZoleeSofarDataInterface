#pragma once
#include <cstdint>
// Before commissioning, the only possible RTU traffic is the authenticated,
// manually requested pair captured from the factory logger.
constexpr bool knownProbe(uint8_t fc,uint16_t start,uint16_t count){
 return fc==3&&((start==0x0440&&count==29)||(start==0x1044&&count==19));
}
constexpr bool readAllowed(bool commissioned,bool probing,uint8_t fc,uint16_t start,uint16_t count){
 if(probing)return knownProbe(fc,start,count);
 return commissioned&&(fc==3||fc==4)&&count>=1&&count<=125&&uint32_t(start)+count<=65536;
}
