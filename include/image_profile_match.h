#pragma once
#include <cstddef>
#include <cstdint>
// Streaming match of the fixed unique ASCII marker (starts with Z, no other Z).
// This is an accidental cross-install guard, not a signature; OTA hash/HMAC still required.
template<size_t N> class ImageProfileMatch {
 const char (&marker)[N];
 size_t position=0;
 bool matched=false;
public:
 explicit ImageProfileMatch(const char (&value)[N]):marker(value){}
 void reset(){position=0;matched=false;}
 void feed(const uint8_t* b,size_t n){
  for(size_t i=0;i<n&&!matched;++i){
   const char c=static_cast<char>(b[i]);
   if(c==marker[position]){if(++position==N-1)matched=true;}
   else position=c==marker[0]?1:0;
  }
 }
 bool found()const{return matched;}
};
