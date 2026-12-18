#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_client.h>
#include <cJSON.h>
#include <memory>
#include <strings.h>
#include "ota_policy.h"
#include "github_roots.h"
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include "settings.h"
#include <limits.h>
#include "version.h"
#include "board_profile.h"
#include "image_profile_match.h"
inline String hexBytes(const unsigned char* b,size_t n){const char* h="0123456789abcdef";String s;s.reserve(2*n);for(size_t i=0;i<n;i++){s+=h[b[i]>>4];s+=h[b[i]&15];}return s;}
inline bool sameSecret(const String& a,const String& b){if(a.length()!=b.length())return false;unsigned d=0;for(size_t i=0;i<a.length();i++)d|=a[i]^b[i];return d==0;}
inline bool number(const String& s,uint32_t& v){if(!s.length()||s.length()>10)return false;v=0;for(size_t i=0;i<s.length();i++){if(s[i]<'0'||s[i]>'9'||v>(UINT32_MAX-unsigned(s[i]-'0'))/10)return false;v=v*10+unsigned(s[i]-'0');}return true;}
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

// TLS verification includes the hostname, certificate chain and SNTP-set system time.
// Every redirect is checked BEFORE a connection is opened; no credentials are sent.
class GitHubGet {
 esp_http_client_handle_t h=nullptr;
 String location;
 bool badLocation=false;
 uint32_t start;
 static esp_err_t event(esp_http_client_event_t* e){
  auto& self=*static_cast<GitHubGet*>(e->user_data);
  if(e->event_id==HTTP_EVENT_ON_HEADER&&e->header_key&&e->header_value&&!strcasecmp(e->header_key,"Location")){
   if(self.location.length()||strlen(e->header_value)>4096)self.badLocation=true;
   else self.location=e->header_value;
  }
  return ESP_OK;
 }
 void close(){if(h){esp_http_client_close(h);esp_http_client_cleanup(h);h=nullptr;}}
 bool expired()const{return uint32_t(millis()-start)>120000;}
public:
 explicit GitHubGet(uint32_t begin):start(begin){}
 ~GitHubGet(){close();}
 GitHubGet(const GitHubGet&)=delete;
 GitHubGet& operator=(const GitHubGet&)=delete;
 bool open(String url,bool api=false){
  for(unsigned i=0;i<5;i++){
   close();location="";badLocation=false;
   if(expired()||!ghota::allowedURL(url.c_str()))return false;
   esp_http_client_config_t config{};
   config.url=url.c_str();config.cert_pem=GITHUB_ROOTS;
   config.timeout_ms=10000;config.disable_auto_redirect=true;
   config.event_handler=event;config.user_data=this;
   config.buffer_size=8192;config.buffer_size_tx=6144;config.user_agent="ZoleeSofarDataInterface";
   h=esp_http_client_init(&config);if(!h)return false;
   if(esp_http_client_set_header(h,"Accept-Encoding","identity")!=ESP_OK||
      esp_http_client_set_header(h,"Accept",api?"application/vnd.github+json":"application/octet-stream")!=ESP_OK||
      esp_http_client_open(h,0)!=ESP_OK||esp_http_client_fetch_headers(h)<0)return false;
   const int status=esp_http_client_get_status_code(h);
   if(status==200)return true;
   if((status!=301&&status!=302&&status!=303&&status!=307&&status!=308)||badLocation||!location.length())return false;
   url=location;
  }
  return false;
 }
 int64_t length()const{return esp_http_client_is_chunked_response(h)?-1:esp_http_client_get_content_length(h);}
 int read(char* b,size_t n){if(expired())return -1;return esp_http_client_read(h,b,n);}
 bool complete()const{return !expired()&&esp_http_client_is_complete_data_received(h);}
 bool text(String& out,size_t cap){
  const int64_t len=length();if(len>int64_t(cap)||len==0)return false;
  out="";if(len>0&&!out.reserve(size_t(len)))return false;
  char b[1024];
  for(;;){
   const int n=read(b,sizeof b);if(n<0)return false;if(!n)break;
   if(size_t(n)>cap-out.length()||memchr(b,0,n)||!out.concat(b,unsigned(n)))return false;
   delay(1);
  }
  return complete()&&out.length()>0&&(len<0||out.length()==size_t(len));
 }
};
struct GitHubAsset{String url;uint32_t size=0;String digest;};
inline const char* jsonString(const cJSON* obj,const char* key){
 const auto* v=cJSON_GetObjectItemCaseSensitive(obj,key);
 return cJSON_IsString(v)&&v->valuestring?v->valuestring:"";
}
inline bool selectAsset(const cJSON* assets,const String& tag,const String& name,size_t max,GitHubAsset& out){
 if(!cJSON_IsArray(assets))return false;
 const String expected=String("https://github.com/")+ghota::repo.data()+"/releases/download/"+tag+"/"+name;
 cJSON* a=nullptr;bool found=false;
 cJSON_ArrayForEach(a,assets){
  if(name!=jsonString(a,"name"))continue;
  const auto* sz=cJSON_GetObjectItemCaseSensitive(a,"size");
  const auto* digest=cJSON_GetObjectItemCaseSensitive(a,"digest");
  if(found||strcmp(jsonString(a,"state"),"uploaded")||expected!=jsonString(a,"browser_download_url")||
     !cJSON_IsNumber(sz)||sz->valuedouble<1||sz->valuedouble>double(max)||
     sz->valuedouble!=double(uint32_t(sz->valuedouble)))return false;
  out.url=expected;out.size=uint32_t(sz->valuedouble);
  if(digest&&!cJSON_IsNull(digest)){
   const char* d=jsonString(a,"digest");char parsed[65];
   if(strncmp(d,"sha256:",7)||!ghota::hash(d+7,parsed))return false;
   out.digest=parsed;
  }
  found=true;
 }
 return found;
}
inline String downloadUpdate(bool& reboot){
 reboot=false;const uint32_t start=millis();
 String tag,name;GitHubAsset firmware,sums;
 {
  String data;
  {
   GitHubGet get(start);
   if(!get.open("https://api.github.com/repos/ZoleeBB/ZoleeSofarDataInterface/releases/latest",true)||!get.text(data,65536))
    return "GitHub API / HTTPS hiba";
  }
  std::unique_ptr<cJSON,decltype(&cJSON_Delete)> meta(cJSON_ParseWithOpts(data.c_str(),nullptr,true),cJSON_Delete);
  if(!meta||!cJSON_IsObject(meta.get())||!cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(meta.get(),"draft"))||
     !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(meta.get(),"prerelease")))return "GitHub kiadas ervenytelen";
  tag=jsonString(meta.get(),"tag_name");
  std::array<uint32_t,3> remote{},current{};
  const String currentTag=String("v")+FW_VERSION;
  if(!ghota::version(tag.c_str(),remote)||!ghota::version(currentTag.c_str(),current))return "GitHub verzio ervenytelen";
  if(remote<=current)return "Nincs ujabb verzio";
  name=String("ZoleeSofarDataInterface-")+tag+"-n16r8-ota.bin";
  const auto* part=esp_ota_get_next_update_partition(nullptr);
  const auto* assets=cJSON_GetObjectItemCaseSensitive(meta.get(),"assets");
  if(!part||!selectAsset(assets,tag,name,part->size,firmware)||firmware.size<1024||
     !selectAsset(assets,tag,"SHA256SUMS.txt",16384,sums))return "GitHub kiadas hianyos vagy hibas";
 }
 char expected[65];
 {
  String checksums;GitHubGet get(start);
  if(!get.open(sums.url)||!get.text(checksums,16384)||checksums.length()!=sums.size||
     !ghota::checksum(checksums.c_str(),name.c_str(),expected))return "GitHub SHA256SUMS hiba";
  if(sums.digest.length()){
   unsigned char d[32];
   if(mbedtls_sha256_ret(reinterpret_cast<const unsigned char*>(checksums.c_str()),checksums.length(),d,0)!=0||
      !sameSecret(hexBytes(d,32),sums.digest))return "GitHub SHA256SUMS ellenorzes sikertelen";
  }
 }
 if(firmware.digest.length()&&!sameSecret(firmware.digest,String(expected)))return "GitHub SHA256 elteres";
 GitHubGet get(start);ImageWriter w;
 if(!get.open(firmware.url)||(get.length()!=-1&&get.length()!=int64_t(firmware.size))||!w.begin(firmware.size))
  return "GitHub firmware letoltes / merethiba";
 char b[2048];size_t left=firmware.size;
 while(left){
  const int n=get.read(b,left>sizeof b?sizeof b:left);
  if(n<=0||!w.write(reinterpret_cast<const uint8_t*>(b),size_t(n)))return "GitHub firmware letoltes megszakadt";
  left-=size_t(n);delay(1);
 }
 if(get.length()==-1){char extra;if(get.read(&extra,1)!=0)return "GitHub firmware merethiba";}
 if(!get.complete()||!w.finish(String(expected)))return "GitHub firmware ellenorzes sikertelen";
 reboot=true;return "Frissites telepitve, ujraindulas";
}
