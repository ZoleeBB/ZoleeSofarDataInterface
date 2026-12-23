#pragma once
#include <Adafruit_GFX.h>
#include "oled_panel.h"

// Retain Adafruit_GFX text and graphic primitives. The SSD1306 transport
// is separate so every command/data packet can be checked for I2C failure.
class OledGfx : public Adafruit_GFX {
public:
 z::OledFrame frame;
 OledGfx():Adafruit_GFX(128,64){}
 void drawPixel(int16_t x,int16_t y,uint16_t color) override{
  frame.pixel(x,y,getRotation(),color);
 }
 void clearDisplay(){frame.clear();}
};
