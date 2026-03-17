#include "sysinfo.h"
#include "config.h"
#include "rtc_ds3231.h"
#include "storage_usb.h"
static SysInfo _s;
static float _read_v(uint8_t pin, float r1, float r2) {
    uint32_t sum=0;
    for(int i=0;i<16;i++) sum+=analogRead(pin);
    float vadc=(sum/16.0f)/4095.0f*ADC_VREF;
    return vadc*((r1+r2)/r2);
}
void sysinfo_init(){ memset(&_s,0,sizeof(_s)); strlcpy(_s.dateStr,"2026-01-01",12); strlcpy(_s.timeStr,"00:00:00",10); }
void sysinfo_update(){
    RtcTime t=rtc_now();
    snprintf(_s.dateStr,sizeof(_s.dateStr),"%04d-%02d-%02d",t.year,t.month,t.day);
    snprintf(_s.timeStr,sizeof(_s.timeStr),"%02d:%02d:%02d",t.hour,t.minute,t.second);
    _s.rtcOk=rtc_ok(); _s.sdMounted=storage_usb_is_mounted();
    _s.vbat=_read_v(PIN_VBAT_ADC,VBAT_R1,VBAT_R2);
    _s.vext=_read_v(PIN_VEXT_ADC,VEXT_R1,VEXT_R2);
    float v=_s.vbat;
    if(v>=BAT_FULL_V)      _s.batPct=100;
    else if(v<=BAT_EMPTY_V)_s.batPct=0;
    else _s.batPct=(uint8_t)((v-BAT_EMPTY_V)/(BAT_FULL_V-BAT_EMPTY_V)*100.0f);
    _s.charging=(_s.vext>4.0f);
}
const SysInfo& sysinfo_get(){ return _s; }
