#include "storage_internal.h"
#include "config.h"
#include <LittleFS.h>
void storage_internal_init(){ if(!LittleFS.begin(true)) Serial.println("[FS] FAIL"); else Serial.println("[FS] OK"); }
void storage_internal_save_pin(const char* p){ File f=LittleFS.open("/pin.txt",FILE_WRITE);if(f){f.print(p);f.close();} }
String storage_internal_load_pin(){
    File f=LittleFS.open("/pin.txt",FILE_READ); if(!f) return String(DEFAULT_PIN);
    String p=f.readString();f.close();p.trim(); return (p.length()==4)?p:String(DEFAULT_PIN);
}
void storage_internal_save_wifi(const char* s,const char* p){ File f=LittleFS.open("/wifi.txt",FILE_WRITE);if(f){f.printf("%s\n%s\n",s,p);f.close();} }
void storage_internal_load_wifi(String& s,String& p){
    File f=LittleFS.open("/wifi.txt",FILE_READ);
    if(!f){s=WIFI_SSID;p=WIFI_PASSWORD;return;}
    s=f.readStringUntil('\n');s.trim();p=f.readStringUntil('\n');p.trim();f.close();
    if(!s.length())s=WIFI_SSID;if(!p.length())p=WIFI_PASSWORD;
}
