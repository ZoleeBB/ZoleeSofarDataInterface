#include "version.h"
#include <cassert>
#include <cstring>
#include "board_profile.h"
#include "image_profile_match.h"
#include "led_status.h"
int main(){
#if defined(ZSDI_BOARD_N16R8)
 static_assert(RTU_PORT==0&&RTU_TX_PIN==43&&RTU_RX_PIN==44&&STATUS_RGB_PIN==48);
#else
 static_assert(RTU_PORT==1&&RTU_TX_PIN==1&&RTU_RX_PIN==2);
#endif
 static_assert(SDA_PIN==5&&SCL_PIN==6);
 using namespace z;
 LedInputs s{};s.wifi=s.uart=s.healthy=s.commissioned=true;
 assert((ledColor(s,0)==RGB{0,24,0}));
 s.activity=Activity::Read;assert((ledColor(s,0)==RGB{0,0,32}));
 s.activity=Activity::Write;assert((ledColor(s,0)==RGB{23,0,28}));
 s.wifi=false;assert((ledColor(s,0)==RGB{32,0,0}));assert((ledColor(s,250)==RGB{0,0,0}));
 s.provisioning=true;assert((ledColor(s,0)==RGB{0,23,23}));
 s.provisioning=false;s.wifi=true;s.activity=Activity::None;s.error=true;
 assert((ledColor(s,0)==RGB{30,12,0}));
 s.error=false;s.updating=true;assert((ledColor(s,0)==RGB{16,16,16}));
 s.updating=false;s.locked=true;assert((ledColor(s,100)==RGB{32,0,0}));
 ImageProfileMatch<sizeof IMAGE_PROFILE> match(IMAGE_PROFILE);
 const char* wrong=RTU_PORT==0?"ZSDI_HW_PROFILE=xiao-esp32s3;":"ZSDI_HW_PROFILE=n16r8;";
 match.feed(reinterpret_cast<const uint8_t*>(wrong),strlen(wrong));assert(!match.found());
 for(size_t split=0;split<sizeof IMAGE_PROFILE-1;++split){
  match.reset();match.feed(reinterpret_cast<const uint8_t*>(IMAGE_PROFILE),split);assert(!match.found());
  match.feed(reinterpret_cast<const uint8_t*>(IMAGE_PROFILE+split),sizeof IMAGE_PROFILE-1-split);assert(match.found());
 }
 match.reset();assert(!match.found());
}

#if defined(ZSDI_BOARD_N16R8)
static_assert(RTU_WRITE_TRIAL&&!RTU_WRITE_TESTED,"Only the bounded N16R8 write trial is compiled in");
#else
static_assert(!RTU_WRITE_TRIAL&&!RTU_WRITE_TESTED,"XIAO must remain read-only");
#endif
