#pragma once
#include <Arduino.h>

// ===================== WiFi =====================
#define WIFI_SSID       "LoggerS3"
#define WIFI_PASSWORD   "12345678"

// ===================== Датчики =====================
#define PIN_ONEWIRE     0        // DS18B20 DQ

// ===================== SPI (TFT + Touch) =====================
// Общие пины SPI для дисплея и тачскрина
#define PIN_TFT_SCLK    40
#define PIN_TFT_MISO    37
#define PIN_TFT_MOSI    41
#define PIN_TFT_CS       1
#define PIN_TFT_DC      42
#define PIN_TFT_RST      2
#define PIN_TOUCH_CS    39        // T_CS XPT2046

// ===================== USB флешка (OTG / SD fallback) =====================
// GPIO12 включает питание VBUS для USB флешки или модуля SD
#define PIN_USB_VBUS    12        // HIGH = питание включено

// ===================== RTC DS3231 (I2C) =====================
#define RTC_SDA         17
#define RTC_SCL         18

// ===================== АКБ / Питание =====================
// VBAT делитель: R1=220k, R2=100k => Vmul = (R1+R2)/R2 = 3.2
#define PIN_VBAT_ADC     7
#define VBAT_R1     220000.0f
#define VBAT_R2     100000.0f

// VEXT (внешнее питание/зарядник): R1=100k, R2=33k => Vmul = 4.03
#define PIN_VEXT_ADC     8
#define VEXT_R1     100000.0f
#define VEXT_R2      33000.0f

#define ADC_VREF         3.3f

// Li-Ion пределы для расчёта %
#define BAT_FULL_V       4.2f
#define BAT_EMPTY_V      3.0f

// ===================== Прочее =====================
#define DEFAULT_PIN     "0000"
#define MAX_SENSORS     100
