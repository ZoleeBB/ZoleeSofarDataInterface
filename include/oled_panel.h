#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace z {
constexpr uint32_t OLED_CLOCK_HZ=100000;
constexpr uint32_t OLED_START_MS=2000, OLED_RETRY_MS=5000, OLED_REFRESH_MS=1000;
constexpr size_t OLED_FRAME_BYTES=128*64/8, OLED_CHUNK_BYTES=32;
constexpr uint8_t OLED_WHITE=1;

// Wire endTransmission codes and the two local bus lifecycle errors.
// Keep the numeric code separate for existing API clients.
inline const char* oledErrorText(uint8_t code){
 switch(code){
  case 0:return "Nincs hiba";
  case 1:return "Túl hosszú adatcsomag (I2C puffer)";
  case 2:return "A kijelző nem válaszol a címzésre (NACK)";
  case 3:return "A kijelző nem nyugtázza az adatot (NACK)";
  case 4:return "Egyéb I2C kommunikációs hiba";
  case 5:return "I2C kommunikációs időtúllépés";
  case 254:return "Az I2C busz lezárása sikertelen";
  case 255:return "Az I2C busz inicializálása sikertelen";
  default:return "Ismeretlen I2C hibakód";
 }
}

// SSD1306 horizontal addressing: one byte contains eight vertical pixels.
struct OledFrame {
 uint8_t bytes[OLED_FRAME_BYTES]{};
 void clear(){std::memset(bytes,0,sizeof bytes);}
 void pixel(int16_t x,int16_t y,uint8_t rotation,uint16_t color){
  rotation&=3;
  if(x<0||y<0||x>=(rotation&1?64:128)||y>=(rotation&1?128:64))return;
  const int16_t ox=x,oy=y;
  switch(rotation){
   case 1:x=127-oy;y=ox;break;
   case 2:x=127-ox;y=63-oy;break;
   case 3:x=oy;y=63-ox;break;
   default:break;
  }
  uint8_t& b=bytes[size_t(y/8)*128+size_t(x)];
  const uint8_t mask=uint8_t(1u<<(y&7));
  if(color==0)b&=uint8_t(~mask);
  else if(color==1)b|=mask;
  else if(color==2)b^=mask;
 }
};

enum class OledStage { Disabled, Wait, Address, Data, Enable, Refresh };
struct OledService {
 OledStage stage=OledStage::Disabled;
 bool ready=false;
 uint32_t attempts=0,errors=0;
 uint8_t lastError=0;
 uint32_t due=0;
 size_t offset=0;

 void disable(){ready=false;stage=OledStage::Disabled;offset=0;}
 void start(uint32_t now){stage=OledStage::Wait;due=now+OLED_START_MS;}
 const char* status()const{
  if(stage==OledStage::Disabled)return "disabled";
  if(ready)return "ready";
  return stage==OledStage::Wait&&errors?"retry":"starting";
 }
 void fail(uint32_t now,uint8_t error){
  ready=false;++errors;lastError=error;stage=OledStage::Wait;due=now+OLED_RETRY_MS;offset=0;
 }
 static bool reached(uint32_t now,uint32_t deadline){return int32_t(now-deadline)>=0;}

 // Bus begin/send return 0 on success; each tick attempts at most one I2C
 // transfer. Render is called once before a complete frame is transmitted.
 template<class Bus,class Render>
 void tick(uint32_t now,Bus& bus,OledFrame& frame,uint8_t contrast,Render render){
  uint8_t error=0;
  switch(stage){
   case OledStage::Disabled:return;
   case OledStage::Wait:{
    if(!reached(now,due))return;
    ++attempts;
    if((error=bus.begin())!=0){fail(now,error);return;}
    // SSD1306 128x64, internal charge pump, horizontal addressing.
    // Keep display OFF until all 1024 bytes of the first frame have arrived.
    const uint8_t init[]={0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0x00,0x40,
      0x8D,0x14,0x20,0x00,0xA1,0xC8,0xDA,0x12,0x81,contrast,
      0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0x2E};
    if((error=bus.send(0x00,init,sizeof init))!=0){fail(now,error);return;}
    stage=OledStage::Address;return;
   }
   case OledStage::Refresh:
    if(!reached(now,due))return;
    stage=OledStage::Address;
    [[fallthrough]];
   case OledStage::Address:{
    render();
    const uint8_t addr[]={0x21,0x00,0x7F,0x22,0x00,0x07};
    if((error=bus.send(0x00,addr,sizeof addr))!=0){fail(now,error);return;}
    offset=0;stage=OledStage::Data;return;
   }
   case OledStage::Data:{
    if((error=bus.send(0x40,frame.bytes+offset,OLED_CHUNK_BYTES))!=0){fail(now,error);return;}
    offset+=OLED_CHUNK_BYTES;
    if(offset==OLED_FRAME_BYTES){
     if(ready){stage=OledStage::Refresh;due=now+OLED_REFRESH_MS;}
     else stage=OledStage::Enable;
    }
    return;
   }
   case OledStage::Enable:{
    const uint8_t on=0xAF;
    if((error=bus.send(0x00,&on,1))!=0){fail(now,error);return;}
    ready=true;stage=OledStage::Refresh;due=now+OLED_REFRESH_MS;return;
   }
  }
 }
};
static_assert(OLED_FRAME_BYTES%OLED_CHUNK_BYTES==0);
}
