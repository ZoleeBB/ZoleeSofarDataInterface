#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_system.h>
#include <cstring>
struct Settings {
 uint32_t magic=0x5a444932;
 char ssid[33]{},pass[65]{},token[65]{},ip[16]{},clients[3][16]{},updateHost[16]{},updateKey[65]{},ntp[16]{};
 uint16_t updatePort=8080;
 uint8_t uart=0,writes=0,autoUpdate=0,contrast=64;
};
inline bool textFits(const String& s,size_t max){return s.length()<=max && s.length()==strlen(s.c_str());}
template<size_t N> bool copyField(char (&dst)[N],const String& s){if(!textFits(s,N-1))return false;memset(dst,0,N);memcpy(dst,s.c_str(),s.length());return true;}
inline bool privateIP(IPAddress a){return a[0]==10||(a[0]==172&&a[1]>=16&&a[1]<=31)||(a[0]==192&&a[1]==168);}
inline bool localIP(const char* s,IPAddress &a){return a.fromString(s)&&privateIP(a)&&a[3]!=0&&a[3]!=255;}
inline bool hexString(const char* s,size_t n){if(strlen(s)!=n)return false;for(size_t i=0;i<n;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;return true;}
inline String randomToken(){const char* h="0123456789abcdef";String s;for(int i=0;i<32;i++){uint8_t b=esp_random()&255;s+=h[b>>4];s+=h[b&15];}return s;}
inline bool validSettings(const Settings& c){
 if(c.magic!=0x5a444932||!memchr(c.ssid,0,sizeof c.ssid)||!memchr(c.pass,0,sizeof c.pass)||!memchr(c.token,0,sizeof c.token)||!memchr(c.ip,0,sizeof c.ip)||!memchr(c.updateHost,0,sizeof c.updateHost)||!memchr(c.updateKey,0,sizeof c.updateKey)||!memchr(c.ntp,0,sizeof c.ntp))return false;
 if(!*c.ssid||!hexString(c.token,64)||c.uart>1||c.writes>1||c.autoUpdate>1||c.writes>c.uart||!c.updatePort)return false;
 IPAddress a;if(*c.ip&&!localIP(c.ip,a))return false;
 for(auto &s:c.clients)if(!memchr(s,0,sizeof s)||(*s&&!localIP(s,a)))return false;
 if(*c.updateHost&&!localIP(c.updateHost,a))return false;
 if(*c.ntp&&!localIP(c.ntp,a))return false;
 if(*c.updateKey&&!hexString(c.updateKey,64))return false;
 if(c.autoUpdate&&(!*c.updateHost||!*c.updateKey||!*c.ntp))return false;
 return true;
}
inline bool saveSettings(Preferences& p,const Settings& c){if(!validSettings(c)||p.putBytes("config",&c,sizeof c)!=sizeof c)return false;Settings check{};return p.getBytes("config",&check,sizeof check)==sizeof check&&memcmp(&c,&check,sizeof c)==0;}
