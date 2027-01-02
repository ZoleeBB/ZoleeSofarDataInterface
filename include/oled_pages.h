#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "modules.h"
#include "oled_panel.h"
#include "oled_page_policy.h"

namespace z {
enum class OledPageKind {Pack,Minimum,Module,ModuleCount,Inverter,Wifi,System};
struct OledPage {OledPageKind kind; uint8_t module=0;};
constexpr uint8_t oledModulePages(uint8_t expected,bool countFault){
 return moduleCountAllowed(expected)&&!countFault?expected:0;
}
constexpr uint8_t oledPageCount(uint8_t expected,bool countFault){
 return 5+(moduleCountAllowed(expected)&&expected?1+oledModulePages(expected,countFault):0);
}
inline OledPage oledPageAt(uint8_t page,uint8_t expected,bool countFault){
 if(page==0)return {OledPageKind::Pack};
 if(page==1)return {OledPageKind::Minimum};
 page-=2;
 if(moduleCountAllowed(expected)&&expected){
  const uint8_t n=oledModulePages(expected,countFault);
  if(page<n)return {OledPageKind::Module,page};
  page-=n;
  if(page==0)return {OledPageKind::ModuleCount};
  --page;
 }
 if(page==0)return {OledPageKind::Inverter};
 if(page==1)return {OledPageKind::Wifi};
 return {OledPageKind::System};
}
// Advance only on a render, not at an absolute uptime boundary. No catch-up
// jumps after a long bus operation; unsigned subtraction handles millis wrap.
struct OledPageCycle {
 uint32_t since=0;uint8_t index=0,count=0,seconds=0;
 void reset(){*this=OledPageCycle{};}
 uint8_t tick(uint32_t now,uint8_t pages,uint8_t interval){
  if(!pages)pages=1;
  if(!validPageSeconds(interval))interval=OLED_PAGE_DEFAULT;
  if(count!=pages||seconds!=interval){count=pages;seconds=interval;since=now;index=0;}
  else if(uint32_t(now-since)>=uint32_t(seconds)*1000){since=now;index=uint8_t((index+1)%count);}
  return index;
 }
};

// 5x7 Hungarian uppercase glyphs (row masks, bit 4 = leftmost).
// Accents are part of the glyph, including double acute Ő and Ű.
inline const uint8_t* hungarianGlyph(uint16_t c){
 static constexpr uint8_t A[]={2,4,14,17,31,17,17};
 static constexpr uint8_t E[]={2,4,31,16,30,16,31};
 static constexpr uint8_t I[]={2,4,14,4,4,4,14};
 static constexpr uint8_t O[]={2,4,14,17,17,17,14};
 static constexpr uint8_t OO[]={10,0,14,17,17,17,14};
 static constexpr uint8_t OOO[]={5,10,14,17,17,17,14};
 static constexpr uint8_t U[]={2,4,17,17,17,17,14};
 static constexpr uint8_t UU[]={10,0,17,17,17,17,14};
 static constexpr uint8_t UUU[]={5,10,17,17,17,17,14};
 switch(c){case 0xc1:return A;case 0xc9:return E;case 0xcd:return I;
  case 0xd3:return O;case 0xd6:return OO;case 0x150:return OOO;
  case 0xda:return U;case 0xdc:return UU;case 0x170:return UUU;
  default:return nullptr;}
}
inline uint16_t oledChar(const char*& p){
 const uint8_t c=uint8_t(*p++);
 if(c<128)return c;
 if((c&0xe0)==0xc0&&(*p&0xc0)==0x80){const uint16_t v=(uint16_t(c&31)<<6)|(uint8_t(*p++)&63);return v;}
 if((c&0xf0)==0xe0){for(unsigned i=0;i<2&&(*p&0xc0)==0x80;++i)++p;}
 else if((c&0xf8)==0xf0){for(unsigned i=0;i<3&&(*p&0xc0)==0x80;++i)++p;}
 return '?';
}
inline unsigned oledTextLength(const char* p){
 unsigned n=0;while(*p){oledChar(p);++n;}return n;
}
template<class G> void oledText(G& g,int x,int y,const char* s,uint8_t sx=1,uint8_t sy=1){
 while(*s&&x+6*sx<=128){
  const uint16_t c=oledChar(s);
  if(const auto* glyph=hungarianGlyph(c)){
   for(int row=0;row<7;++row)for(int col=0;col<5;++col)
    if(glyph[row]&(16>>col))g.fillRect(x+col*sx,y+row*sy,sx,sy,OLED_WHITE);
  }else g.drawChar(x,y,c<128?uint8_t(c):uint8_t('?'),OLED_WHITE,0,sx,sy);
  x+=6*sx;
 }
}
template<class G> void oledCentered(G& g,int y,const char* s,uint8_t sx=1,uint8_t sy=1,int left=0,int width=128){
 // Fit all supplied fixed labels and numeric values; truncate only oversized
 // external strings at the screen boundary (SSID in setup).
 const unsigned len=oledTextLength(s);
 if(len*6*sx>unsigned(width))sx=1;
 const int textWidth=int(len*6*sx);
 const int x=left+(textWidth<width?(width-textWidth)/2:0);
 oledText(g,x,y,s,sx,sy);
}
template<class G> void oledHeader(G& g,const char* title){
 oledCentered(g,1,title);g.drawFastHLine(0,10,128,OLED_WHITE);
}
template<class G> void oledFooter(G& g,uint8_t page,uint8_t total,const char* hint=""){
 char buf[12];std::snprintf(buf,sizeof buf,"%u/%u",unsigned(page)+1,unsigned(total));
 oledText(g,0,56,hint);
 oledText(g,128-int(oledTextLength(buf)*6),56,buf);
}
template<class G> void oledAlertIcon(G& g,int x,int y){
 g.drawTriangle(x+13,y,x,y+25,x+26,y+25,OLED_WHITE);
 g.drawTriangle(x+13,y+2,x+2,y+24,x+24,y+24,OLED_WHITE);
 g.fillRect(x+12,y+7,3,10,OLED_WHITE);g.fillRect(x+12,y+20,3,3,OLED_WHITE);
}
template<class G> void oledAlert(G& g,const char* top,const char* bottom,const char* detail=""){
 oledAlertIcon(g,4,17);
 oledCentered(g,15,top,2,2,32,96);oledCentered(g,32,bottom,2,2,32,96);
 oledCentered(g,48,detail);
}
inline bool validOledSoc(int n){return n>=0&&n<=100;}
template<class G> void oledBatteryBar(G& g,int n,bool limit){
 if(!validOledSoc(n))return;
 g.drawRect(10,47,104,8,OLED_WHITE);g.fillRect(114,49,3,4,OLED_WHITE);
 if(limit){const int x=11+(101*n)/100;g.drawFastVLine(x,45,11,OLED_WHITE);}
 else if(n)g.fillRect(11,48,(102*n+99)/100,6,OLED_WHITE);
}
template<class G> void oledPercent(G& g,int n){
 char b[8];std::snprintf(b,sizeof b,"%d%%",n);oledCentered(g,13,b,4,4);
}
template<class G> void oledModuleBattery(G& g,int n){
 g.drawRect(9,19,30,33,OLED_WHITE);g.fillRect(19,15,10,4,OLED_WHITE);
 if(n>0){const int h=(29*n+99)/100;g.fillRect(12,50-h,24,h,OLED_WHITE);}
 char b[8];std::snprintf(b,sizeof b,"%d%%",n);oledCentered(g,23,b,3,3,43,85);
}
template<class G> void oledWifiIcon(G& g,int rssi){
 // Four signal bars; the numerical RSSI is the actual measurement.
 const int bars=rssi>=-55?4:rssi>=-65?3:rssi>=-75?2:1;
 for(int i=0;i<4;++i){
  if(i<bars)g.fillRect(5+i*7,40-(i+1)*5,5,(i+1)*5,OLED_WHITE);
  else g.drawRect(5+i*7,40-(i+1)*5,5,(i+1)*5,OLED_WHITE);
 }
}
enum class OledWrite {Locked,Busy,Enabled,ReadOnly};
enum class OledUpdate {Current,Checking,Installed,Error,Unknown};
struct OledSnapshot {
 int pack=-1,minimum=-1,moduleSoc=-1,rssi=0;
 int32_t active=-1,total=-1;
 uint8_t expected=0;
 bool countsFresh=false,countFault=false,scanning=false,moduleBlocked=false;
 bool wifi=false,uart=false,link=false;
 OledWrite write=OledWrite::ReadOnly;
 OledUpdate update=OledUpdate::Unknown;
 uint32_t uptime=0;
 const char* ip="";
 const char* version="";
};
template<class G> void renderOledPage(G& g,OledPage p,uint8_t index,uint8_t count,const OledSnapshot& s){
 char b[32];const char* hint="";
 switch(p.kind){
  case OledPageKind::Pack:
   oledHeader(g,"AKKU PACK TÖLTÖTTSÉG");
   if(validOledSoc(s.pack)){oledPercent(g,s.pack);oledBatteryBar(g,s.pack,false);}
   else oledAlert(g,"NINCS","ADAT","AKKU PACK");
   break;
  case OledPageKind::Minimum:
   oledHeader(g,"MINIMUM SOC");
   if(validOledSoc(s.minimum)){oledPercent(g,s.minimum);oledBatteryBar(g,s.minimum,true);hint="KISÜTÉSI HATÁR";}
   else oledAlert(g,"NINCS","ADAT","KISÜTÉSI HATÁR");
   break;
  case OledPageKind::Module:
   std::snprintf(b,sizeof b,"AKKU MODUL %u",unsigned(p.module)+1);oledHeader(g,b);
   if(validOledSoc(s.moduleSoc))oledModuleBattery(g,s.moduleSoc);
   else if(s.moduleBlocked)oledAlert(g,"ÍRÁS","TILTVA","MODUL NEM OLVASHATÓ");
   else if(s.scanning||!s.countsFresh)oledAlert(g,"VÁR","ADATRA","MODUL OLVASÁSA");
   else oledAlert(g,"NINCS","ADAT","MODUL NEM OLVASHATÓ");
   break;
  case OledPageKind::ModuleCount:
   oledHeader(g,"AKKU MODULOK");
   if(!s.countsFresh)oledAlert(g,"NINCS","ADAT","MODULSZÁM");
   else {
    std::snprintf(b,sizeof b,"%ld/%u",long(s.active),unsigned(s.expected));
    if(s.countFault){
     oledAlertIcon(g,4,16);
     oledCentered(g,17,b,2,2,32,96);
     oledCentered(g,35,"ELTÉRÉS",2,2,32,96);
    }else{
     oledCentered(g,14,b,3,3);
     oledCentered(g,40,"RENDBEN",2,1);
    }
    std::snprintf(b,sizeof b,"ÖSSZES: %ld",long(s.total));oledCentered(g,48,b);
   }
   break;
  case OledPageKind::Inverter:
   oledHeader(g,"INVERTER");
   if(!s.uart)oledAlert(g,"SOROS","HIBA","CH343P");
   else if(!s.link)oledAlert(g,"NINCS","ADAT","INVERTER OFFLINE");
   else if(s.write==OledWrite::Locked)oledAlert(g,"ÍRÁS","ZÁROLVA","INVERTER ONLINE");
   else{
    g.drawCircle(23,28,12,OLED_WHITE);g.drawLine(16,28,21,33,OLED_WHITE);g.drawLine(21,33,30,23,OLED_WHITE);
    oledCentered(g,21,"ONLINE",2,2,38,90);
    oledCentered(g,48,s.write==OledWrite::Busy?"FOLYAMATBAN":s.write==OledWrite::Enabled?"ÍRÁS ENGEDÉLYEZVE":"CSAK OLVASÁS");
   }
   break;
  case OledPageKind::Wifi:
   oledHeader(g,"WI-FI");
   if(!s.wifi)oledAlert(g,"NINCS","WI-FI","ÚJRACSATLAKOZÁS");
   else{
    oledWifiIcon(g,s.rssi);std::snprintf(b,sizeof b,"%d dBm",s.rssi);oledCentered(g,23,b,2,2,37,91);
    oledCentered(g,40,s.ip,1,2);
   }
   break;
  case OledPageKind::System:
   oledHeader(g,"ZOLEE SOFAR GATEWAY");
   if(s.update==OledUpdate::Error){oledAlert(g,"OTA","HIBA","NÉZD MEG A NAPLÓT");break;}
   std::snprintf(b,sizeof b,"v%s",s.version);oledCentered(g,13,b,3,3);
   if(s.uptime>=86400)std::snprintf(b,sizeof b,"ÜZEMIDŐ %luN %luÓ",(unsigned long)(s.uptime/86400),(unsigned long)(s.uptime/3600%24));
   else std::snprintf(b,sizeof b,"ÜZEMIDŐ %luÓ %luP",(unsigned long)(s.uptime/3600),(unsigned long)(s.uptime/60%60));
   oledCentered(g,39,b);
   oledCentered(g,48,s.update==OledUpdate::Current?"NAPRAKÉSZ":s.update==OledUpdate::Checking?"FRISSÍTÉS KERESÉSE":s.update==OledUpdate::Installed?"TELEPÍTVE":s.update==OledUpdate::Error?"! FRISSÍTÉSI HIBA":"FRISSÍTÉS: NINCS ADAT");
   break;
 }
 oledFooter(g,index,count,hint);
}
template<class G> void renderOledSetup(G& g,const char* ssid,bool trying){
 oledHeader(g,"WI-FI BEÁLLÍTÁS");
 oledCentered(g,14,ssid);
 oledCentered(g,27,"192.168.4.1",1,2);
 oledCentered(g,49,trying?"CSATLAKOZÁS...":"NYISD MEG BÖNGÉSZŐBEN");
}
template<class G> void renderOledConfigFault(G& g){
 oledHeader(g,"ZOLEE SOFAR GATEWAY");oledAlert(g,"KONFIG","HIBA","USB SZERVIZ");
}
}
