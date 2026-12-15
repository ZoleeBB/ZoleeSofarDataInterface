#pragma once
#include <cstdint>
namespace z {
struct RGB {uint8_t r,g,b;};
constexpr bool operator==(RGB a,RGB b){return a.r==b.r&&a.g==b.g&&a.b==b.b;}
enum class Activity:uint8_t {None,Read,Write};
struct LedInputs {
 bool fault=false, provisioning=false, wifi=false, updating=false, locked=false;
 bool uart=false, healthy=false, commissioned=false, attempted=false, error=false;
 Activity activity=Activity::None;
};
// Dim deliberately: respect the USB power budget and prevent distracting glare.
constexpr RGB ledColor(LedInputs s,uint32_t now){
 constexpr RGB off{0,0,0}, red{32,0,0}, green{0,24,0}, blue{0,0,32},
  amber{30,12,0}, cyan{0,23,23}, violet{23,0,28}, white{16,16,16};
 if(s.fault)return now%400<200?red:white;
 if(s.provisioning)return now%1600<800?cyan:off;
 if(!s.wifi)return now%1000<180|| (now%1000>=350&&now%1000<530)?red:off;
 if(s.updating)return white;
 if(s.locked)return now%1400<700?red:amber;
 if(!s.uart)return now%400<200?red:off;
 if(s.activity==Activity::Write)return violet;
 if(s.activity==Activity::Read)return blue;
 if(s.error||(s.attempted&&!s.healthy))return now%1000<500?amber:off;
 if(!s.commissioned||!s.healthy)return now%2000<220?amber:off;
 return green;
}
}
