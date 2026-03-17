#pragma once
#include <TFT_eSPI.h>
extern TFT_eSPI tft;
inline void logo_draw(){
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_CYAN,TFT_BLACK); tft.setTextSize(3);
    tft.setCursor(40,80); tft.print("Logger S3");
    tft.setTextColor(TFT_DARKGREY,TFT_BLACK); tft.setTextSize(1);
    tft.setCursor(80,120); tft.print("v8.0 2026");
}
