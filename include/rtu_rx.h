#pragma once
#include "protocol.h"
namespace z {
// USB transfers may split a Modbus RTU frame at arbitrary byte boundaries.
// Do not use UART inter-character timing to infer the frame length.
class RtuRx {
 uint8_t* buf;
 uint8_t unit,fc;
 uint16_t count;
public:
 size_t n=0,expected=0;
 bool invalid=false;
 RtuRx(uint8_t* out,uint8_t u,uint8_t f,uint16_t c):buf(out),unit(u),fc(f),count(c){}
 void push(uint8_t b){
  if(invalid)return;
  if(n>=256||(expected&&n>=expected)){invalid=true;return;}
  buf[n++]=b;
  if(n==1&&b!=unit)invalid=true;
  if(n==2){
   if(b==(fc|0x80))expected=5;
   else if(b!=fc)invalid=true;
   else if(fc==3||fc==4)expected=2*size_t(count)+5;
   else if(fc==6||fc==16)expected=8;
   else invalid=true;
   if(expected>256)invalid=true;
  }
  if(n==3&&(fc==3||fc==4)&&buf[1]==fc&&b!=2*count)invalid=true;
 }
 bool complete()const{return !invalid&&expected&&n==expected;}
 bool valid()const{return complete()&&crcOk(buf,n);}
};
}
