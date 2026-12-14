#pragma once
#include <cstdint>
// Deliberately only the exact two observed factory logger requests.
constexpr bool fieldReadAllowed(uint8_t fc,uint16_t start,uint16_t count){
 return fc==3&&((start==0x0440&&count==29)||(start==0x1044&&count==19));
}
