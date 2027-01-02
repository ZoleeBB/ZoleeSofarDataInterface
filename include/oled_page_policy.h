#pragma once
#include <cstdint>
namespace z {
constexpr uint8_t OLED_PAGE_DEFAULT=10, OLED_PAGE_MIN=3, OLED_PAGE_MAX=60;
constexpr bool validPageSeconds(uint32_t n){return n>=OLED_PAGE_MIN&&n<=OLED_PAGE_MAX;}
}
