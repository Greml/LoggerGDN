#pragma once
#include <Arduino.h>
void storage_internal_init();
void storage_internal_save_pin(const char* pin);
String storage_internal_load_pin();
void storage_internal_save_wifi(const char* ssid,const char* pass);
void storage_internal_load_wifi(String& ssid,String& pass);
