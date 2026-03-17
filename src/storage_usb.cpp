#include "storage_usb.h"
#include "config.h"
#include <SD.h>

// Сейчас: запасной вариант через SD на GPIO38
// Когда будет USB Host MSC — заменить на esp_vfs_fat + usb_host_msc
// Подробнее: https://danielmangum.com/posts/usb-otg-esp32s3/

#define SD_CS_FALLBACK 38

static bool _ok=false;
static File _log;
static uint32_t _nextId=1;

bool storage_usb_init(){
    pinMode(PIN_USB_VBUS,OUTPUT);
    digitalWrite(PIN_USB_VBUS,HIGH);
    delay(500);
    // TODO: USB Host MSC init here
    if(!_ok){
        Serial.println("[USB] Fallback to SD GPIO38");
        if(SD.begin(SD_CS_FALLBACK)){
            _ok=true; Serial.println("[SD] OK");
            File f=SD.open("/last_id.txt",FILE_READ);
            if(f){_nextId=(uint32_t)f.parseInt();if(!_nextId)_nextId=1;f.close();}
        } else Serial.println("[SD] NOT FOUND");
    }
    return _ok;
}
void storage_usb_deinit(){ if(_log)_log.close(); _ok=false; digitalWrite(PIN_USB_VBUS,LOW); }
bool storage_usb_is_mounted(){ return _ok; }
bool storage_usb_open_log(const char* ds){
    if(!_ok) return false;
    char p[48]; snprintf(p,sizeof(p),"/logs/%s.csv",ds);
    SD.mkdir("/logs"); _log=SD.open(p,FILE_APPEND); return (bool)_log;
}
void storage_usb_append_line(const char* l){ if(_ok&&_log)_log.print(l); }
void storage_usb_flush(){ if(_ok&&_log)_log.flush(); }
uint32_t storage_usb_next_record_id(){ return _nextId; }
void storage_usb_save_record_id(uint32_t id){
    _nextId=id; if(!_ok) return;
    File f=SD.open("/last_id.txt",FILE_WRITE); if(f){f.println(id);f.close();}
}
