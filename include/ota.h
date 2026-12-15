#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <esp_ota_ops.h>
#include <mbedtls/md.h>
#include <mbedtls/sha256.h>
#include "settings.h"
#include <limits.h>
#include "version.h"
#include "board_profile.h"
#include "image_profile_match.h"
inline String hexBytes(const unsigned char* b,size_t n){const char* h="0123456789abcdef";String s;s.reserve(2*n);for(size_t i=0;i<n;i++){s+=h[b[i]>>4];s+=h[b[i]&15];}return s;}
inline bool sameSecret(const String& a,const String& b){if(a.length()!=b.length())return false;unsigned d=0;for(size_t i=0;i<a.length();i++)d|=a[i]^b[i];return d==0;}
inline bool number(const String& s,uint32_t& v){if(!s.length()||s.length()>10)return false;v=0;for(size_t i=0;i<s.length();i++){if(s[i]<'0'||s[i]>'9'||v>(UINT32_MAX-unsigned(s[i]-'0'))/10)return false;v=v*10+unsigned(s[i]-'0');}return true;}
struct Manifest {uint32_t build=0,size=0;String sha;};
// Manifest is authenticated BEFORE download. HMAC key is 64 lowercase hex characters, used as ASCII bytes.
inline bool parseManifest(String data,const char* key,Manifest& m){
 if(!hexString(key,64)||data.length()>256||!data.endsWith("\n"))return false;
 String l[5];int start=0;for(int i=0;i<5;i++){int e=data.indexOf('\n',start);if(e<0)return false;l[i]=data.substring(start,e);start=e+1;}
 if(start!=int(data.length())||l[0]!="ZSDI1"||!number(l[1],m.build)||!number(l[2],m.size)||!m.size||!hexString(l[3].c_str(),64)||!hexString(l[4].c_str(),64))return false;
 String payload=l[0]+"\n"+l[1]+"\n"+l[2]+"\n"+l[3]+"\n";unsigned char out[32];
 if(mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),reinterpret_cast<const unsigned char*>(key),strlen(key),reinterpret_cast<const unsigned char*>(payload.c_str()),payload.length(),out)!=0)return false;
 m.sha=l[3];return sameSecret(hexBytes(out,32),l[4]);
}
class ImageWriter {
 const esp_partition_t* part=nullptr;esp_ota_handle_t handle=0;mbedtls_sha256_context sha{};
 bool active=false;size_t expected=0,received=0;
 ImageProfileMatch<sizeof IMAGE_PROFILE> profile{IMAGE_PROFILE};
public:
 ImageWriter(){mbedtls_sha256_init(&sha);}
 ~ImageWriter(){abort();mbedtls_sha256_free(&sha);}
 bool busy()const{return active;}
 void abort(){if(active){esp_ota_abort(handle);active=false;}}
 bool begin(size_t bytes){
  if(active)return false;part=esp_ota_get_next_update_partition(nullptr);
  if(!part||bytes<1024||bytes>part->size)return false;
  if(esp_ota_begin(part,bytes,&handle)!=ESP_OK)return false;
  active=true;received=0;expected=bytes;profile.reset();
  if(mbedtls_sha256_starts_ret(&sha,0)){abort();return false;}return true;
 }
 bool write(const uint8_t* b,size_t n){if(!active||n>expected-received||esp_ota_write(handle,b,n)!=ESP_OK||mbedtls_sha256_update_ret(&sha,b,n)){abort();return false;}profile.feed(b,n);received+=n;return true;}
 bool finish(const String& wanted){
  unsigned char digest[32];
  if(!active||!profile.found()||received!=expected||mbedtls_sha256_finish_ret(&sha,digest)||!sameSecret(hexBytes(digest,32),wanted)){abort();return false;}
  active=false;if(esp_ota_end(handle)!=ESP_OK)return false;
  return esp_ota_set_boot_partition(part)==ESP_OK;
 }
};
inline String baseURL(const Settings& c){return String("http://")+c.updateHost+":"+String(c.updatePort);}
inline bool beginLocalGet(HTTPClient& h,WiFiClient& conn,const String& url){
 h.setConnectTimeout(3000);h.setTimeout(3000);h.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);h.useHTTP10(true);return h.begin(conn,url)&&h.GET()==200;
}
// Fixed paths, explicit content length, no redirects or unbounded getString.
inline String downloadUpdate(const Settings& c,bool& reboot){
 reboot=false;Manifest m;WiFiClient conn;HTTPClient h;
 auto url=baseURL(c);
#if defined(ZSDI_BOARD_N16R8)
 url+="/n16r8";
#endif
 if(!beginLocalGet(h,conn,url+"/manifest.txt"))return "manifest HTTP hiba";
 int len=h.getSize();if(len<1||len>256){h.end();return "manifest merethiba";}
 char manifest[257];size_t n=h.getStream().readBytes(manifest,len);h.end();
 if(n!=size_t(len))return "manifest megszakadt";manifest[n]=0;
 if(strlen(manifest)!=n||!parseManifest(String(manifest),c.updateKey,m))return "manifest hitelesitesi hiba";
 if(m.build<=FW_BUILD)return "Nincs ujabb verzio";
 ImageWriter w;if(!beginLocalGet(h,conn,url+"/firmware.bin"))return "firmware HTTP hiba";
 if(h.getSize()!=int(m.size)||!w.begin(m.size)){h.end();return "firmware merethiba vagy nincs OTA hely";}
 uint8_t b[1024];uint32_t left=m.size;auto& stream=h.getStream();
 while(left){size_t want=left>sizeof b?sizeof b:left;size_t got=stream.readBytes(b,want);if(got!=want||!w.write(b,got)){h.end();return "firmware letoltes megszakadt";}left-=got;delay(1);}
 h.end();if(!w.finish(m.sha))return "firmware ellenorzes sikertelen";reboot=true;return "Frissites telepitve, ujraindulas";
}
