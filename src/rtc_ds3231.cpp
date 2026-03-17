#include "rtc_ds3231.h"
#include "config.h"
#include <Wire.h>
#include <RTClib.h>
static RTC_DS3231 _rtc;
static bool _ok=false;
void rtc_init(){
    Wire.begin(RTC_SDA,RTC_SCL);
    _ok=_rtc.begin(&Wire);
    if(_ok&&_rtc.lostPower()) _rtc.adjust(DateTime(F(__DATE__),F(__TIME__)));
    Serial.printf("[RTC] %s\n",_ok?"OK":"NOT FOUND");
}
bool rtc_ok(){ return _ok; }
RtcTime rtc_now(){
    RtcTime t{2026,1,1,0,0,0}; if(!_ok) return t;
    DateTime n=_rtc.now();
    t.year=n.year();t.month=n.month();t.day=n.day();
    t.hour=n.hour();t.minute=n.minute();t.second=n.second();
    return t;
}
void rtc_set(const RtcTime& t){ if(_ok) _rtc.adjust(DateTime(t.year,t.month,t.day,t.hour,t.minute,t.second)); }
