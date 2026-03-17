#pragma once
#include <Arduino.h>
#include <vector>
struct SensorEntry { uint8_t rom[8]; uint8_t localId; int8_t calibCode; };
struct Cable { uint16_t cableId; char name[24]; uint8_t sensorCount; std::vector<SensorEntry> sensors; };
void thermos_load();
int thermos_count();
Cable* thermos_get(int idx);
Cable* thermos_find_by_id(uint16_t id);
void thermos_save_cable(const Cable& c);
void thermos_delete_cable(uint16_t id);
uint16_t thermos_next_free_id();
