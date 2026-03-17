#pragma once
#include <Arduino.h>
struct SensorInfo { uint8_t rom[8]; uint16_t sensorId; int8_t calibCode; float lastTemp; };
void sensors_init(uint8_t pin);
void sensors_scan();
void sensors_read_all();
uint16_t sensors_get_count();
SensorInfo* sensors_get(uint16_t idx);
int sensors_find_hottest();
int sensors_find_hottest_new();
String sensors_rom_to_str(const uint8_t rom[8]);
void sensors_set_config(const uint8_t rom[8], uint8_t id, int8_t cal);
void sensors_snapshot_baseline();
bool sensors_is_hot_new(uint16_t idx, float threshold=1.5f);
