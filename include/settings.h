#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_system.h>
#include <cstring>
#include "settings_record.h"
#include "network_policy.h"
inline bool textFits(const String& s,size_t max){return s.length()<=max && s.length()==strlen(s.c_str());}
template<size_t N> bool copyField(char (&dst)[N],const String& s){if(!textFits(s,N-1))return false;memset(dst,0,N);memcpy(dst,s.c_str(),s.length());return true;}
inline uint32_t networkValue(IPAddress a){return uint32_t(a[0])<<24|uint32_t(a[1])<<16|uint32_t(a[2])<<8|uint32_t(a[3]);}
inline bool privateIP(IPAddress a){return net::privateIP(networkValue(a));}
inline bool localIP(const char* s,IPAddress &a){uint32_t v;return net::parse(s,v)&&a.fromString(s)&&privateIP(a);}
inline bool hexString(const char* s,size_t n){if(strlen(s)!=n)return false;for(size_t i=0;i<n;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;return true;}
inline String randomToken(){const char* h="0123456789abcdef";String s;for(int i=0;i<32;i++){uint8_t b=esp_random()&255;s+=h[b>>4];s+=h[b&15];}return s;}
inline bool validSettings(const Settings& c){
 if(c.magic!=SETTINGS_MAGIC||!validProfile(c.serial)||!memchr(c.ssid,0,sizeof c.ssid)||!memchr(c.pass,0,sizeof c.pass)||!memchr(c.token,0,sizeof c.token)||!memchr(c.ip,0,sizeof c.ip)||!memchr(c.updateHost,0,sizeof c.updateHost)||!memchr(c.updateKey,0,sizeof c.updateKey)||!memchr(c.ntp,0,sizeof c.ntp)||!memchr(c.gateway,0,sizeof c.gateway)||!memchr(c.dns,0,sizeof c.dns)||!memchr(c.netmask,0,sizeof c.netmask))return false;
 if(!*c.ssid||!hexString(c.token,64)||c.uart>1||c.writes>1||c.autoUpdate>1||c.flip>1||c.clockAuto>1||c.rawClient>3||!validDisplaySetting(c)||c.reserved6||!z::moduleCountAllowed(c.expectedModules)||c.reserved7[0]||c.reserved7[1]||c.reserved7[2]||(c.rawClient&&!c.clients[c.rawClient-1][0]))return false;
 IPAddress a;if(!net::validNetwork(c.ip,c.netmask,c.gateway,c.dns))return false;
 for(auto &s:c.clients)if(!memchr(s,0,sizeof s)||(*s&&!localIP(s,a)))return false;
 if(*c.ntp&&!localIP(c.ntp,a))return false;
 if(*c.ip){
  uint32_t base,mask;net::parse(c.ip,base);net::parse(c.netmask,mask);
  for(const char* field:{c.ntp,c.clients[0],c.clients[1],c.clients[2]}){
   uint32_t v;if(*field&&(!net::parse(field,v)||!net::sameLAN(base,v,mask)))return false;
  }
 }
 if(c.autoUpdate&&(!*c.ntp||(*c.ip&&(!*c.gateway||!*c.dns))))return false;
 return true;
}
inline bool saveSettings(Preferences& p,const Settings& c){if(!validSettings(c)||p.putBytes("config",&c,sizeof c)!=sizeof c)return false;Settings check{};return p.getBytes("config",&check,sizeof check)==sizeof check&&memcmp(&c,&check,sizeof c)==0;}

