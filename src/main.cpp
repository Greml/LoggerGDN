#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <TFT_eSPI.h>

#include "config.h"
#include "logo.h"
#include "rtc_ds3231.h"
#include "sensors_ds18.h"
#include "thermos.h"
#include "storage_internal.h"
#include "storage_usb.h"
#include "sysinfo.h"
#include "menu.h"
#include "web_api.h"

TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("[BOOT] Logger S3 v9");

  // АЦП для батареи
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  // Общая SPI-шина для TFT и тачскрина
  SPI.begin(PIN_TFT_SCLK, PIN_TFT_MISO, PIN_TFT_MOSI, PIN_TFT_CS);

  // TFT
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  logo_draw();
  delay(1500);

  // Внутреннее хранилище (LittleFS)
  storage_internal_init();

  // RTC
  rtc_init();

  // Датчики DS18B20
  sensors_init(PIN_ONEWIRE);
  sensors_scan();

  // Кабели
  thermos_load();

  // USB / SD логгер
 // storage_usb_init();

  // Системная информация
  sysinfo_init();
  sysinfo_update();

  // WiFi AP
  String ssid, pass;
  storage_internal_load_wifi(ssid, pass);
  WiFi.softAP(ssid.c_str(), pass.c_str());
  Serial.print("[WIFI] AP IP: ");
  Serial.println(WiFi.softAPIP());

  // Web API
  web_api_init();

  // Меню
  menu_init();
  setState(UI_MAIN);

  Serial.println("[BOOT] Ready");
}

void loop() {
  web_api_loop();
  menu_loop();
}
