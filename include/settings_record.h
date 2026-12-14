#pragma once
#include <cstdint>
#include <type_traits>

// The old NVS blob layout (v2 through v4). Do not alter these fields.
struct SettingsV4 {
 uint32_t magic=0x5a444934;
 char ssid[33]{},pass[65]{},token[65]{},ip[16]{},clients[3][16]{},updateHost[16]{},updateKey[65]{},ntp[16]{};
 uint16_t updatePort=8080;
 uint8_t uart=0,writes=0,autoUpdate=0,contrast=64;
};
constexpr uint32_t SETTINGS_MAGIC=0x5a444935;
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
struct Settings:SettingsV4 {
 UartProfile serial{};
 Settings(){magic=SETTINGS_MAGIC;}
};
static_assert(std::is_trivially_copyable<Settings>::value,"NVS record must be trivially copyable");
static_assert(sizeof(SettingsV4)==336,"Legacy NVS record layout");
static_assert(sizeof(Settings)>sizeof(SettingsV4),"Old and new NVS records must have distinct sizes");

// Never carry approval over from a previous transport/profile. Keep other settings.
inline bool migrateSettings(const SettingsV4& old,Settings& out){
 if(old.magic!=0x5a444932&&old.magic!=0x5a444933&&old.magic!=0x5a444934)return false;
 Settings next{};
 static_cast<SettingsV4&>(next)=old;
 next.magic=SETTINGS_MAGIC;
 next.uart=next.writes=0;
 out=next;
 return true;
}
inline bool changeProfile(Settings& next,const UartProfile& profile){
 if(!validProfile(profile))return false;
 next.serial=profile;
 next.uart=next.writes=0;
 return true;
}
