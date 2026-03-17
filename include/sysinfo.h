#pragma once
#include <Arduino.h>
struct SysInfo {
    char    dateStr[12];
    char    timeStr[10];
    float   vbat;
    float   vext;
    uint8_t batPct;
    bool    charging;
    bool    sdMounted;
    bool    rtcOk;
};
void sysinfo_init();
void sysinfo_update();
const SysInfo& sysinfo_get();
