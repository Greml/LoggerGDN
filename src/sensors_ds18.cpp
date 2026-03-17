#include "sensors_ds18.h"
#include "config.h"
#include <OneWire.h>
#include <DallasTemperature.h>
static OneWire ow(PIN_ONEWIRE);
static DallasTemperature dt(&ow);
static SensorInfo _sens[MAX_SENSORS];
static float _baseline[MAX_SENSORS];
static uint16_t _cnt=0;
void sensors_init(uint8_t pin){dt.begin();}
void sensors_scan(){
    _cnt=0; dt.begin();
    uint8_t n=dt.getDeviceCount(); if(n>MAX_SENSORS) n=MAX_SENSORS;
    for(uint8_t i=0;i<n;i++){
        DeviceAddress a; if(!dt.getAddress(a,i)) continue;
        memcpy(_sens[_cnt].rom,a,8);
        _sens[_cnt].sensorId=_cnt+1; _sens[_cnt].calibCode=0; _sens[_cnt].lastTemp=0;
        _cnt++;
    }
    Serial.printf("[DS18] Found %u\n",_cnt);
}
void sensors_read_all(){
    dt.requestTemperatures();
    for(uint16_t i=0;i<_cnt;i++){
        float r=dt.getTempC(_sens[i].rom);
        _sens[i].lastTemp=r+(_sens[i].calibCode*0.1f);
    }
}
void sensors_snapshot_baseline(){
    sensors_read_all();
    for(uint16_t i=0;i<_cnt;i++) _baseline[i]=_sens[i].lastTemp;
}
bool sensors_is_hot_new(uint16_t idx, float thr){ return idx<_cnt&&(_sens[idx].lastTemp-_baseline[idx])>thr; }
uint16_t sensors_get_count(){return _cnt;}
SensorInfo* sensors_get(uint16_t idx){return idx<_cnt?&_sens[idx]:nullptr;}
int sensors_find_hottest(){
    if(!_cnt) return -1; int h=0;
    for(uint16_t i=1;i<_cnt;i++) if(_sens[i].lastTemp>_sens[h].lastTemp) h=i;
    return h;
}
int sensors_find_hottest_new(){
    float best=-999; int bidx=-1;
    for(uint16_t i=0;i<_cnt;i++){float d=_sens[i].lastTemp-_baseline[i];if(d>best){best=d;bidx=(int)i;}}
    return (best>1.5f)?bidx:-1;
}
String sensors_rom_to_str(const uint8_t rom[8]){
    char buf[17]; for(int i=0;i<8;i++) sprintf(buf+2*i,"%02X",rom[i]); buf[16]=0; return String(buf);
}
void sensors_set_config(const uint8_t rom[8],uint8_t id,int8_t cal){
    for(uint16_t i=0;i<_cnt;i++) if(memcmp(_sens[i].rom,rom,8)==0){_sens[i].sensorId=id;_sens[i].calibCode=cal;return;}
}
