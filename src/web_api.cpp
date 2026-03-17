#include "web_api.h"
#include "config.h"
#include "sysinfo.h"
#include "storage_usb.h"
#include "storage_internal.h"
#include "sensors_ds18.h"
#include "thermos.h"
#include "rtc_ds3231.h"
#include <WebServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

static WebServer server(80);

static const char* HH =
"<!DOCTYPE html><html><head>"
"<meta charset='utf-8'>"
"<title>Logger S3</title>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<style>body{background:#111;color:#eee;font-family:sans-serif;max-width:600px;margin:auto;padding:10px}"
"a{color:#4af;text-decoration:none} .btn{display:block;padding:12px;margin:8px 0;background:#1a3a5c;border-radius:8px;text-align:center;font-size:1.1em}"
".ok{color:#4f4} .err{color:#f44} table{width:100%} td{padding:4px 8px;border-bottom:1px solid #333}"
"</style></head><body>"
"<h2>&#127777; Logger S3</h2>"
"<a href='/'>&#8617; Main</a><hr>";

static void handleRoot(){
    sysinfo_update();
    const SysInfo& s=sysinfo_get();
    String h=HH;
    h+="<table>";
    h+="<tr><td>RTC</td><td class='"; h+=s.rtcOk?"ok'>OK":"err'>NOT FOUND"; h+="</td></tr>";
    h+="<tr><td>USB/SD</td><td class='"; h+=s.sdMounted?"ok'>OK":"err'>NOT FOUND"; h+="</td></tr>";
    h+="<tr><td>Date</td><td>"; h+=s.dateStr; h+="</td></tr>";
    h+="<tr><td>Time</td><td>"; h+=s.timeStr; h+="</td></tr>";
    h+="<tr><td>VBAT</td><td>"; h+=String(s.vbat,2); h+=" V &nbsp; "; h+=s.batPct; h+="%</td></tr>";
    h+="<tr><td>VEXT</td><td>"; h+=String(s.vext,2); h+=" V &nbsp; "; h+=(s.charging?"&#9889; CHARGING":"on battery"); h+="</td></tr>";
    h+="</table>";
    h+="<a class='btn' href='/record'>&#9654; Record</a>";
    h+="<a class='btn' href='/settings'>&#9881; Settings</a>";
    h+="</body></html>";
    server.send(200,"text/html; charset=utf-8",h);
}

static void handleRecord(){
    sensors_scan(); sensors_read_all();
    uint16_t cnt=sensors_get_count();
    String h=HH; h+="<h3>Record</h3>";
    h+="<p>Sensors on bus: "; h+=cnt; h+="</p>";
    if(cnt==0){h+="<p>No sensors detected.</p>"; h+="</body></html>"; server.send(200,"text/html",h); return;}

    if(server.method()==HTTP_POST){
        sysinfo_update();
        if(!storage_usb_is_mounted()){h+="<p class='err'>USB/SD not mounted!</p></body></html>"; server.send(200,"text/html",h); return;}
        String cableIdStr=server.arg("cable");
        uint16_t cid=(uint16_t)cableIdStr.toInt();
        Cable* c=thermos_find_by_id(cid);
        storage_usb_open_log(sysinfo_get().dateStr);
        uint32_t recId=storage_usb_next_record_id();
        char line[220];
        for(uint16_t i=0;i<cnt;i++){
            SensorInfo* sn=sensors_get(i); if(!sn) continue;
            snprintf(line,sizeof(line),"%u,%s,%s,%u,%s,%u,%s,%d,%.2f,%.2f\n",
                recId,sysinfo_get().dateStr,sysinfo_get().timeStr,
                c?c->cableId:0u,c?c->name:"?",
                sn->sensorId,sensors_rom_to_str(sn->rom).c_str(),
                sn->calibCode,sn->lastTemp,sysinfo_get().vbat);
            storage_usb_append_line(line);
        }
        storage_usb_flush(); storage_usb_save_record_id(recId+1);
        h+="<p class='ok'>Record #"; h+=recId; h+=" saved!</p>";
        h+="</body></html>"; server.send(200,"text/html",h); return;
    }

    h+="<form method='POST'><label>Cable ID: <input name='cable' type='number' value='1'></label>";
    h+="<input class='btn' type='submit' value='WRITE'></form>";
    h+="<h4>Sensors:</h4><table><tr><th>#</th><th>ROM</th><th>Temp</th></tr>";
    for(uint16_t i=0;i<cnt;i++){
        SensorInfo* sn=sensors_get(i); if(!sn) continue;
        h+="<tr><td>"; h+=sn->sensorId;
        h+="</td><td style='font-size:0.8em'>"; h+=sensors_rom_to_str(sn->rom).c_str();
        h+="</td><td>"; h+=String(sn->lastTemp,2); h+="°C</td></tr>";
    }
    h+="</table></body></html>";
    server.send(200,"text/html",h);
}

static void handleSettings(){
    const SysInfo& s=sysinfo_get();
    String h=HH;
    h+="<h3>Settings</h3>";
    h+="<a class='btn' href='/settime'>&#128336; Date / Time</a>";
    h+="<a class='btn' href='/cables'>&#128268; Cables</a>";
    h+="<a class='btn' href='/battery'>&#128267; Battery</a>";
    h+="</body></html>";
    server.send(200,"text/html",h);
}

static void handleBattery(){
    sysinfo_update();
    const SysInfo& s=sysinfo_get();
    String h=HH;
    h+="<h3>Battery & Power</h3><table>";
    h+="<tr><td>VBAT</td><td>"; h+=String(s.vbat,2); h+=" V</td></tr>";
    h+="<tr><td>Charge</td><td>"; h+=s.batPct; h+="%</td></tr>";
    h+="<tr><td>VEXT</td><td>"; h+=String(s.vext,2); h+=" V</td></tr>";
    h+="<tr><td>Status</td><td class='"; h+=s.charging?"ok'>CHARGING &#9889;":"ok'>ON BATTERY"; h+="</td></tr>";
    h+="</table>";

    // Полоска заряда
    h+="<div style='background:#333;border-radius:8px;height:24px;margin:12px 0'>";
    const char* col=(s.batPct>50)?"#4f4":(s.batPct>20)?"#ff4":"#f44";
    h+="<div style='width:"; h+=s.batPct; h+="%;background:"; h+=col;
    h+=";height:24px;border-radius:8px;text-align:center;line-height:24px'>"; h+=s.batPct; h+="%</div></div>";
    h+="</body></html>";
    server.send(200,"text/html",h);
}

static void handleSetTime(){
    if(server.method()==HTTP_POST){
        RtcTime t;
        t.year  =server.arg("y").toInt();
        t.month =server.arg("mo").toInt();
        t.day   =server.arg("d").toInt();
        t.hour  =server.arg("h").toInt();
        t.minute=server.arg("mi").toInt();
        t.second=server.arg("s").toInt();
        rtc_set(t);
        server.sendHeader("Location","/settings"); server.send(302); return;
    }
    RtcTime rt=rtc_now();
    String h=HH;
    h+="<h3>Set Date/Time</h3><form method='POST'>";
    h+="<table>";
    h+="<tr><td>Year</td><td><input name='y' type='number' value='"+String(rt.year)+"'></td></tr>";
    h+="<tr><td>Month</td><td><input name='mo' type='number' min='1' max='12' value='"+String(rt.month)+"'></td></tr>";
    h+="<tr><td>Day</td><td><input name='d' type='number' min='1' max='31' value='"+String(rt.day)+"'></td></tr>";
    h+="<tr><td>Hour</td><td><input name='h' type='number' min='0' max='23' value='"+String(rt.hour)+"'></td></tr>";
    h+="<tr><td>Min</td><td><input name='mi' type='number' min='0' max='59' value='"+String(rt.minute)+"'></td></tr>";
    h+="<tr><td>Sec</td><td><input name='s' type='number' min='0' max='59' value='"+String(rt.second)+"'></td></tr>";
    h+="</table>";
    h+="<input class='btn' type='submit' value='Save'></form></body></html>";
    server.send(200,"text/html",h);
}

static void handleSensors(){
    sensors_scan(); sensors_read_all();
    DynamicJsonDocument doc(4096);
    JsonArray arr=doc.createNestedArray("sensors");
    for(uint16_t i=0;i<sensors_get_count();i++){
        SensorInfo* s=sensors_get(i); if(!s) continue;
        JsonObject o=arr.createNestedObject();
        o["id"]=s->sensorId; o["rom"]=sensors_rom_to_str(s->rom).c_str();
        o["calib"]=s->calibCode; o["tempC"]=s->lastTemp;
    }
    String out; serializeJson(doc,out);
    server.send(200,"application/json",out);
}

void web_api_init(){
    server.on("/",         HTTP_GET,  handleRoot);
    server.on("/record",   HTTP_GET,  handleRecord);
    server.on("/record",   HTTP_POST, handleRecord);
    server.on("/settings", HTTP_GET,  handleSettings);
    server.on("/battery",  HTTP_GET,  handleBattery);
    server.on("/settime",  HTTP_GET,  handleSetTime);
    server.on("/settime",  HTTP_POST, handleSetTime);
    server.on("/sensors",  HTTP_GET,  handleSensors);
    server.begin();
    Serial.println("[WEB] Server started");
}

void web_api_loop(){
    server.handleClient();
}
