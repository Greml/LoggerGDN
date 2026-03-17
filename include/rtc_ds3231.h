#pragma once
#include <Arduino.h>
struct RtcTime { int year,month,day,hour,minute,second; };
void rtc_init();
bool rtc_ok();
RtcTime rtc_now();
void rtc_set(const RtcTime& t);
