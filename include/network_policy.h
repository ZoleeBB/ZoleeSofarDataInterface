#pragma once
#include <cstdint>
// IPv4 values are in network byte order, independently of platform endianness.
namespace net {
inline bool parse(const char* s,uint32_t& a){
 a=0;
 for(unsigned i=0;i<4;i++){
  unsigned n=0,d=0;
  while(*s>='0'&&*s<='9'){if(++d>3)return false;n=n*10+unsigned(*s++-'0');if(n>255)return false;}
  if(!d)return false;
  a=(a<<8)|n;
  if(i<3){if(*s++!='.')return false;}else if(*s)return false;
 }
 return true;
}
constexpr bool privateIP(uint32_t a){return (a>>24)==10||(a>>20)==0xac1||(a>>16)==0xc0a8;}
constexpr bool unicast(uint32_t a){return (a>>24)>0&&(a>>24)<224&&(a>>24)!=127;}
constexpr bool validMask(uint32_t m){
 const uint32_t hosts=~m;
 return m!=0&&hosts>=3&&(hosts&(hosts+1))==0;
}
constexpr bool host(uint32_t a,uint32_t m){return validMask(m)&&(a&~m)!=0&&(a&~m)!=~m;}
constexpr bool sameLAN(uint32_t a,uint32_t b,uint32_t m){
 return privateIP(a)&&privateIP(b)&&host(a,m)&&host(b,m)&&a!=b&&(a&m)==(b&m);
}
// An empty gateway/DNS pair is supported for a local-only static configuration.
inline bool validNetwork(const char* ip,const char* mask,const char* gateway,const char* dns){
 uint32_t a=0,m=0,g=0,d=0;
 if(!parse(mask,m)||!validMask(m))return false;
 if(!*ip)return !*gateway&&!*dns;
 if(!parse(ip,a)||!privateIP(a)||!host(a,m))return false;
 if(!*gateway&&!*dns)return true;
 return parse(gateway,g)&&sameLAN(a,g,m)&&parse(dns,d)&&unicast(d)&&d!=a;
}
}
