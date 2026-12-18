#pragma once
#include <cstdint>
#include <string_view>
#include <array>
namespace ghota {
constexpr std::string_view repo="ZoleeBB/ZoleeSofarDataInterface";
inline bool version(std::string_view s,std::array<uint32_t,3>& v){
 if(s.empty()||s.front()!='v')return false;
 s.remove_prefix(1);
 for(unsigned i=0;i<3;i++){
  const auto pos=s.find('.');
  if((i<2&&pos==s.npos)||(i==2&&pos!=s.npos))return false;
  const auto part=s.substr(0,pos);
  if(part.empty()||part.size()>6||(part.size()>1&&part.front()=='0'))return false;
  uint32_t n=0;
  for(char c:part){if(c<'0'||c>'9')return false;n=n*10+unsigned(c-'0');}
  v[i]=n;
  if(i<2)s.remove_prefix(pos+1);
 }
 return true;
}
inline bool allowedURL(std::string_view u){
 constexpr std::string_view prefix="https://";
 if(u.size()>4096||u.substr(0,prefix.size())!=prefix)return false;
 u.remove_prefix(prefix.size());
 const auto end=u.find('/');
 if(end==u.npos)return false;
 const auto host=u.substr(0,end);
 if(host!="api.github.com"&&host!="github.com"&&host!="release-assets.githubusercontent.com"&&host!="objects.githubusercontent.com")return false;
 for(char c:u)if(static_cast<unsigned char>(c)<=32||c=='\\'||c=='#'||static_cast<unsigned char>(c)>=127)return false;
 return true;
}
inline char hexLower(char c){return c>='A'&&c<='F'?char(c-'A'+'a'):c;}
inline bool hash(std::string_view h,char (&out)[65]){
 if(h.size()!=64)return false;
 for(unsigned i=0;i<64;i++){
  const char c=hexLower(h[i]);if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
  out[i]=c;
 }
 out[64]=0;return true;
}
inline bool checksum(std::string_view data,std::string_view name,char (&out)[65]){
 bool found=false;
 while(!data.empty()){
  auto split=data.find('\n');auto line=data.substr(0,split);
  if(!line.empty()&&line.back()=='\r')line.remove_suffix(1);
  if(line.size()>=66&&line[64]==' '&&(line[65]==' '||line[65]=='*')&&line.substr(66)==name){
   if(found||!hash(line.substr(0,64),out))return false;
   found=true;
  }
  if(split==data.npos)break;
  data.remove_prefix(split+1);
 }
 return found;
}
}
