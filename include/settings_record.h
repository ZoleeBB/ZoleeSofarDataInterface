#pragma once
#include <cstdint>
#include <type_traits>
#include "modules.h"
#include "oled_page_policy.h"

// The old NVS blob layout (v2 through v4). Do not alter these fields.
struct SettingsV4 {
 uint32_t magic=0x5a444934;
 char ssid[33]{},pass[65]{},token[65]{},ip[16]{},clients[3][16]{},updateHost[16]{},updateKey[65]{},ntp[16]{};
 uint16_t updatePort=8080;
 uint8_t uart=0,writes=0,autoUpdate=0,contrast=64;
};
constexpr uint32_t SETTINGS_V5_MAGIC=0x5a444935;
constexpr uint32_t SETTINGS_V6_MAGIC=0x5a444936;
constexpr uint32_t SETTINGS_V7_MAGIC=0x5a444937;
constexpr uint32_t SETTINGS_V8_MAGIC=0x5a444938;
constexpr uint32_t SETTINGS_V9_MAGIC=0x5a444939;
constexpr uint32_t SETTINGS_MAGIC=0x5a44493a;
constexpr bool supportedBaud(uint32_t baud){
 return baud==4800||baud==9600||baud==19200||baud==38400||baud==57600||baud==115200;
}
constexpr bool supportedStop(uint32_t stop){return stop==10||stop==15||stop==20;}
struct UartProfile {
 uint32_t baud=115200;
 uint8_t stop=15; // tenths: 10=1, 15=1.5, 20=2; 8 data bits, no parity.
 uint8_t reserved[3]{};
};
constexpr bool validProfile(const UartProfile& p){
 return supportedBaud(p.baud)&&supportedStop(p.stop)&&!p.reserved[0]&&!p.reserved[1]&&!p.reserved[2];
}
constexpr bool sameProfile(const UartProfile& a,const UartProfile& b){
 return a.baud==b.baud&&a.stop==b.stop;
}
constexpr const char* stopLabel(uint8_t stop){
 return stop==10?"8N1":stop==15?"8N1.5":stop==20?"8N2":"invalid";
}
// Preserve OTA compatibility with 0.4.x, including the admin token and allowed IPs.
struct SettingsV5:SettingsV4 { UartProfile serial{}; SettingsV5(){magic=SETTINGS_V5_MAGIC;} };
struct SettingsV6:SettingsV5 {
 uint8_t flip=0,clockAuto=0,rawClient=0,reserved6=0;
 SettingsV6(){magic=SETTINGS_V6_MAGIC;uart=1;writes=1;}
};
struct SettingsV7:SettingsV6 {
 char gateway[16]{},dns[16]{},netmask[16]="255.255.255.0";
 SettingsV7(){magic=SETTINGS_V7_MAGIC;}
};
struct SettingsV8:SettingsV7 {
 uint8_t expectedModules=0,reserved7[3]{};
 SettingsV8(){magic=SETTINGS_V8_MAGIC;}
};
struct SettingsV9:SettingsV8 {
 uint8_t displayEnabled=1,reserved8[3]{};
 SettingsV9(){magic=SETTINGS_V9_MAGIC;}
};
struct Settings:SettingsV9 {
 uint8_t displayPageSeconds=z::OLED_PAGE_DEFAULT,reserved9[3]{};
 Settings(){magic=SETTINGS_MAGIC;}
};
inline bool validDisplaySetting(const Settings& c){
 return c.displayEnabled<=1&&!c.reserved8[0]&&!c.reserved8[1]&&!c.reserved8[2]&&z::validPageSeconds(c.displayPageSeconds)&&!c.reserved9[0]&&!c.reserved9[1]&&!c.reserved9[2];
}
static_assert(std::is_trivially_copyable<Settings>::value,"NVS record must be trivially copyable");
static_assert(sizeof(SettingsV4)==336&&sizeof(SettingsV5)==344&&sizeof(SettingsV6)==348&&sizeof(SettingsV7)==396&&sizeof(SettingsV8)==400&&sizeof(SettingsV9)==404&&sizeof(Settings)==408,"NVS ABI");
inline void retireLocalUpdate(Settings& next){
 next.autoUpdate=0;
 for(auto& c:next.updateHost)c=0;
 for(auto& c:next.updateKey)c=0;
 next.updatePort=8080;
}
inline bool migrateSettings(const SettingsV9& old,Settings& out){
 if(old.magic!=SETTINGS_V9_MAGIC||!validProfile(old.serial)||old.displayEnabled>1||old.reserved8[0]||old.reserved8[1]||old.reserved8[2])return false;
 Settings next{};static_cast<SettingsV9&>(next)=old;next.magic=SETTINGS_MAGIC;
 out=next;return true;
}
inline bool migrateSettings(const SettingsV8& old,Settings& out){
 if(old.magic!=SETTINGS_V8_MAGIC||!validProfile(old.serial))return false;
 Settings next{};static_cast<SettingsV8&>(next)=old;next.magic=SETTINGS_MAGIC;
 // Existing users retain the previous enabled-by-default OLED behavior.
 out=next;return true;
}
inline bool migrateSettings(const SettingsV7& old,Settings& out){
 if(old.magic!=SETTINGS_V7_MAGIC||!validProfile(old.serial))return false;
 Settings next{};static_cast<SettingsV7&>(next)=old;next.magic=SETTINGS_MAGIC;
 // Explicitly disabled on migration, so old Loxone module-selector jobs
 // can be retired before the embedded monitor takes ownership.
 out=next;return true;
}
inline bool migrateSettings(const SettingsV6& old,Settings& out){
 if(old.magic!=SETTINGS_V6_MAGIC||!validProfile(old.serial))return false;
 Settings next{};static_cast<SettingsV6&>(next)=old;next.magic=SETTINGS_MAGIC;
 retireLocalUpdate(next);out=next;return true;
}
inline bool migrateSettings(const SettingsV4& old,Settings& out){
 if(old.magic!=0x5a444932&&old.magic!=0x5a444933&&old.magic!=0x5a444934)return false;
 Settings next{};
 static_cast<SettingsV4&>(next)=old;
 next.magic=SETTINGS_MAGIC;next.uart=1;next.writes=0;
 retireLocalUpdate(next);out=next;return true;
}
inline bool migrateSettings(const SettingsV5& old,Settings& out,bool n16r8){
 if(old.magic!=SETTINGS_V5_MAGIC||!validProfile(old.serial))return false;
 Settings next{};static_cast<SettingsV5&>(next)=old;
 next.magic=SETTINGS_MAGIC;next.uart=1;
 // The actual N16R8 commissioning succeeded at this exact serial profile.
 next.writes=n16r8&&old.uart&&old.serial.baud==115200&&old.serial.stop==15;
 retireLocalUpdate(next);out=next;return true;
}
inline bool changeProfile(Settings& next,const UartProfile& profile){
 if(!validProfile(profile))return false;
 next.serial=profile;
 return true;
}
