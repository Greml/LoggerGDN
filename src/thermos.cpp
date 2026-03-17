#include "thermos.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <algorithm>
static std::vector<Cable> _cables;
static String _path(uint16_t id){ char b[24]; snprintf(b,sizeof(b),"/cables/c%04u.json",id); return String(b); }
void thermos_load(){
    _cables.clear(); LittleFS.mkdir("/cables");
    File dir=LittleFS.open("/cables"); if(!dir||!dir.isDirectory()) return;
    File f=dir.openNextFile();
    while(f){
        if(!f.isDirectory()){
            StaticJsonDocument<4096> doc;
            if(!deserializeJson(doc,f)){
                Cable c; c.cableId=doc["id"].as<uint16_t>(); c.sensorCount=doc["cnt"].as<uint8_t>();
                strlcpy(c.name,doc["name"]|"?",sizeof(c.name));
                for(JsonObject s:doc["s"].as<JsonArray>()){
                    SensorEntry e; const char* rs=s["r"]|"";
                    for(int i=0;i<8;i++){char b[3]={rs[i*2],rs[i*2+1],0};e.rom[i]=(uint8_t)strtol(b,nullptr,16);}
                    e.localId=s["id"].as<uint8_t>(); e.calibCode=s["cal"].as<int8_t>(); c.sensors.push_back(e);
                }
                _cables.push_back(c);
            }
        }
        f=dir.openNextFile();
    }
    Serial.printf("[THM] Loaded %d cables\n",(int)_cables.size());
}
int thermos_count() { return (int)_cables.size(); }
Cable* thermos_get(int idx) { return (idx>=0&&idx<(int)_cables.size())?&_cables[idx]:nullptr; }
Cable* thermos_find_by_id(uint16_t id){ for(auto& c:_cables) if(c.cableId==id) return &c; return nullptr; }
void thermos_save_cable(const Cable& c){
    LittleFS.mkdir("/cables");
    StaticJsonDocument<4096> doc;
    doc["id"]=c.cableId; doc["cnt"]=c.sensorCount; doc["name"]=c.name;
    JsonArray arr=doc.createNestedArray("s");
    for(auto& e:c.sensors){
        JsonObject o=arr.createNestedObject(); char buf[17];
        for(int i=0;i<8;i++) sprintf(buf+2*i,"%02X",e.rom[i]); buf[16]=0;
        o["r"]=buf; o["id"]=e.localId; o["cal"]=e.calibCode;
    }
    File f=LittleFS.open(_path(c.cableId),FILE_WRITE);
    if(f){serializeJson(doc,f);f.close();}
    for(auto& x:_cables) if(x.cableId==c.cableId){x=c;return;}
    _cables.push_back(c);
}
void thermos_delete_cable(uint16_t id){
    LittleFS.remove(_path(id));
    _cables.erase(std::remove_if(_cables.begin(),_cables.end(),[id](const Cable& c){return c.cableId==id;}),_cables.end());
}
uint16_t thermos_next_free_id(){ uint16_t id=1; while(thermos_find_by_id(id)) id++; return id; }
