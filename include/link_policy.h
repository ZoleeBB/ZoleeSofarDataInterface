#pragma once
#include <cstdint>
// Poll battery configuration only once per minute; allow an additional 15 s
// for normal bus, network and operation delays before marking readings stale.
constexpr uint32_t BATTERY_POLL_MS=60000, BATTERY_FRESH_MS=75000, LINK_FRESH_MS=75000;
constexpr bool readAllowed(uint8_t fc,uint16_t start,uint16_t count){
 return (fc==3||fc==4)&&count>=1&&count<=125&&uint32_t(start)+count<=65536;
}
