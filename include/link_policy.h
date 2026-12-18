#pragma once
#include <cstdint>
constexpr bool readAllowed(uint8_t fc,uint16_t start,uint16_t count){
 return (fc==3||fc==4)&&count>=1&&count<=125&&uint32_t(start)+count<=65536;
}
