#include "menu.h"
#include "config.h"
#include "sensors_ds18.h"
#include "thermos.h"
#include "sysinfo.h"
#include "storage_usb.h"
#include "storage_internal.h"
#include "rtc_ds3231.h"
#include <TFT_eSPI.h>
#include <SPI.h>

extern TFT_eSPI tft;
UiState uiState = UI_SPLASH;
static int _stateParam = 0;

#define SW 320
#define SH 240
#define TH 22
#define SBY (SH-14)
#define BTN_X  60
#define BTN_W  200
#define BTN_H  40
#define BTN_G   7
#define BTN_Y0 38

/* =========================================================
   TOUCH — стандартный tft.getTouch()
   ========================================================= */
static bool _touch_get(uint16_t &tx, uint16_t &ty) {
  return tft.getTouch(&tx, &ty, 200);
}

/* =========================================================
   UI helpers
   ========================================================= */
struct Btn { int16_t x,y,w,h; };
static Btn B(int row){ return {BTN_X,(int16_t)(BTN_Y0+row*(BTN_H+BTN_G)),BTN_W,BTN_H}; }
static bool hit(const Btn& b,uint16_t x,uint16_t y){
  return x>=(uint16_t)(b.x-6)&&x<=(uint16_t)(b.x+b.w+6)&&y>=(uint16_t)(b.y-6)&&y<=(uint16_t)(b.y+b.h+6);
}
static void dbtn(const Btn& b,const char* lbl,uint16_t bc=TFT_NAVY,uint16_t tc=TFT_WHITE,uint16_t fr=TFT_CYAN,int ts=2){
  tft.fillRoundRect(b.x,b.y,b.w,b.h,6,bc);
  tft.drawRoundRect(b.x,b.y,b.w,b.h,6,fr);
  if(lbl&&lbl[0]){
    tft.setTextColor(tc,bc); tft.setTextSize(ts);
    int cw=ts*6; int16_t tx_=b.x+(b.w-(int16_t)strlen(lbl)*cw)/2;
    int16_t ty_=b.y+(b.h-ts*8)/2; if(tx_<b.x+2)tx_=b.x+2;
    tft.setCursor(tx_,ty_); tft.print(lbl);
  }
}
static void ttl(const char* t){
  tft.fillRect(0,0,SW,TH,TFT_DARKCYAN);
  tft.setTextColor(TFT_WHITE,TFT_DARKCYAN); tft.setTextSize(2);
  int16_t tx_=SW/2-(int16_t)strlen(t)*12/2; if(tx_<2)tx_=2;
  tft.setCursor(tx_,3); tft.print(t);
}
static void sbar(const char* m,uint16_t c=TFT_GREEN){
  tft.fillRect(0,SBY,SW,SH-SBY,TFT_BLACK);
  tft.setTextColor(c,TFT_BLACK); tft.setTextSize(1);
  tft.setCursor(3,SBY+3); tft.print(m);
}
static void dateRow(){
  sysinfo_update(); const SysInfo& s=sysinfo_get();
  tft.fillRect(0,TH,SW,12,TFT_BLACK);
  tft.setTextSize(1); tft.setTextColor(TFT_DARKGREY,TFT_BLACK);
  tft.setCursor(3,TH+2); tft.printf("%s %s",s.dateStr,s.timeStr);
  char vb[14]; snprintf(vb,sizeof(vb),"%.2fV %d%%",s.vbat,s.batPct);
  tft.setCursor(SW-(int16_t)strlen(vb)*6-3,TH+2); tft.print(vb);
}

/* =========================================================
   SCREENS
   ========================================================= */
static uint16_t _recCableId=0;

static void drawMain(){
  tft.fillScreen(TFT_BLACK); ttl("Main menu"); dateRow();
  dbtn(B(0),"Record",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN);
  dbtn(B(1),"Settings");
  const SysInfo& s=sysinfo_get();
  if(!s.sdMounted) sbar("USB/SD not found!",TFT_RED);
  else if(!s.rtcOk) sbar("RTC not found",TFT_YELLOW);
  else sbar("Ready  WiFi:LoggerS3",TFT_GREEN);
}

static void drawRecWait(){
  tft.fillScreen(TFT_BLACK); ttl("Record");
  tft.setTextSize(1); tft.setTextColor(TFT_YELLOW,TFT_BLACK);
  tft.setCursor(5,28); tft.print("Connect cable...");
  tft.setCursor(5,40); tft.printf("Sensors: %u",sensors_get_count());
  dbtn(B(3),"Back");
}

static void drawRecReady(){
  tft.fillScreen(TFT_BLACK); ttl("Record"); dateRow();
  Cable* c=thermos_find_by_id(_recCableId);
  tft.setTextSize(1); tft.setTextColor(TFT_WHITE,TFT_BLACK); tft.setCursor(5,34);
  if(c) tft.printf("Cable #%03u %s",c->cableId,c->name);
  else  tft.print("Cable: unknown");
  sensors_read_all(); tft.setTextColor(TFT_CYAN,TFT_BLACK); int y=46;
  for(uint16_t i=0;i<sensors_get_count()&&y<SBY-50;i++){
    SensorInfo* sn=sensors_get(i); if(!sn) continue;
    tft.setCursor(5,y); tft.printf("#%-2u %6.2fC",sn->sensorId,sn->lastTemp); y+=12;
  }
  dbtn(B(3),"WRITE",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN);
  Btn bBk={(int16_t)BTN_X,(int16_t)(BTN_Y0+4*(BTN_H+BTN_G)),BTN_W,30}; dbtn(bBk,"Back");
}

static void drawSettingsMenu(){
  tft.fillScreen(TFT_BLACK); ttl("Settings");
  dbtn(B(0),"Controller");
  dbtn(B(1),"Cables");
  dbtn(B(2),"Calibration");
  dbtn(B(3),"Back");
}

static void drawCtrlMenu(){
  tft.fillScreen(TFT_BLACK); ttl("Controller");
  dbtn(B(0),"Date / Time");
  dbtn(B(1),"Change PIN");
  dbtn(B(2),"Wi-Fi");
  dbtn(B(3),"Battery");
  Btn bBk={(int16_t)BTN_X,(int16_t)(BTN_Y0+4*(BTN_H+BTN_G)),BTN_W,36};
  dbtn(bBk,"Back");
}

/* ── Battery screen ── */
static void drawBattery(){
  tft.fillScreen(TFT_BLACK); ttl("Battery & Power");
  sysinfo_update(); const SysInfo& s=sysinfo_get();
  uint16_t col=(s.batPct>50)?TFT_GREEN:(s.batPct>20)?TFT_YELLOW:TFT_RED;
  tft.drawRect(5,TH+2,SW-10,18,TFT_WHITE);
  tft.fillRect(6,TH+3,(int)((SW-12)*s.batPct/100),16,col);
  tft.setTextSize(1); tft.setTextColor(TFT_WHITE,col);
  tft.setCursor(SW/2-12,TH+5); tft.printf("%d%%",s.batPct);

  tft.setTextSize(2); tft.setTextColor(TFT_CYAN,TFT_BLACK);
  tft.setCursor(5,TH+26); tft.printf("VBAT:  %.2f V",s.vbat);
  tft.setCursor(5,TH+46); tft.printf("VEXT:  %.2f V",s.vext);
  tft.setTextColor(s.charging?TFT_GREEN:TFT_YELLOW,TFT_BLACK);
  tft.setCursor(5,TH+68); tft.print(s.charging?"Status: CHARGING +":"Status: ON BATTERY");
  tft.setTextSize(1); tft.setTextColor(TFT_DARKGREY,TFT_BLACK);
  tft.setCursor(5,TH+94); tft.print("Charger: TP4056  Li-Ion 3.7V");
  tft.setCursor(5,TH+106); tft.printf("Full:%.1fV  Empty:%.1fV",BAT_FULL_V,BAT_EMPTY_V);
  dbtn(B(3),"Back");
}

/* ── DateTime ── */
static int _dtF[6]={2026,1,1,0,0,0},_dtCur=0;
static const char* _dtL[6]={"Year","Mon","Day","Hour","Min","Sec"};
static int _dtMn[6]={2024,1,1,0,0,0},_dtMx[6]={2035,12,31,23,59,59};

static void drawDateTime(){
  tft.fillScreen(TFT_BLACK); ttl("Date / Time");
  RtcTime rt=rtc_now();
  tft.setTextSize(1); tft.setTextColor(TFT_DARKGREY,TFT_BLACK); tft.setCursor(4,24);
  tft.printf("RTC: %04d-%02d-%02d %02d:%02d:%02d",rt.year,rt.month,rt.day,rt.hour,rt.minute,rt.second);
  int bw=76,bh=38,gap=4,sx=4,sy=36;
  for(int i=0;i<6;i++){
    int x=sx+(i%3)*(bw+gap),y=sy+(i/3)*(bh+gap);
    uint16_t bc=(i==_dtCur)?TFT_DARKGREEN:TFT_NAVY,fr=(i==_dtCur)?TFT_GREEN:TFT_CYAN;
    tft.fillRoundRect(x,y,bw,bh,5,bc); tft.drawRoundRect(x,y,bw,bh,5,fr);
    tft.setTextColor(TFT_DARKGREY,bc); tft.setTextSize(1); tft.setCursor(x+3,y+3); tft.print(_dtL[i]);
    tft.setTextColor(TFT_WHITE,bc); tft.setTextSize(2); tft.setCursor(x+6,y+14); tft.print(_dtF[i]);
  }
  int y2=sy+2*(bh+gap)+6;
  Btn bInc={4,(int16_t)y2,56,30}; Btn bDec={64,(int16_t)y2,56,30};
  Btn bPrev={124,(int16_t)y2,88,30}; Btn bNext={216,(int16_t)y2,100,30};
  Btn bSave={4,(int16_t)(y2+36),260,34}; Btn bBack={4,(int16_t)(y2+76),260,28};
  dbtn(bInc,"+",TFT_NAVY,TFT_WHITE,TFT_GREEN,2); dbtn(bDec,"-",TFT_NAVY,TFT_WHITE,TFT_RED,2);
  dbtn(bPrev,"< Prev",TFT_NAVY,TFT_WHITE,TFT_CYAN,1); dbtn(bNext,"Next >",TFT_NAVY,TFT_WHITE,TFT_CYAN,1);
  dbtn(bSave,"Save to RTC",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN,1);
  dbtn(bBack,"Back",TFT_NAVY,TFT_WHITE,TFT_CYAN,1);
}

/* ── PIN pad ── */
#define PP_Y0 46
#define PP_BH 40
#define PP_BW 76
#define PP_G   4

static char _pin[5];
static int  _pinPos=0;
static UiState _pinRet=UI_SETTINGS_MENU;
static int _pinRetP=0;

static void drawPinPad(){
  tft.fillScreen(TFT_BLACK); ttl("Enter PIN");
  tft.setTextSize(3); tft.setTextColor(TFT_WHITE,TFT_BLACK);
  int sx=(SW-4*18-3*6)/2; tft.setCursor(sx,TH+4);
  for(int i=0;i<4;i++) tft.print(_pinPos>i?'*':'-');
  const char* L[]={"1","2","3","4","5","6","7","8","9","<=","0","OK"};
  int gx=(SW-3*PP_BW-2*PP_G)/2;
  for(int r=0;r<4;r++) for(int c=0;c<3;c++){
    int idx=r*3+c;
    Btn b={(int16_t)(gx+c*(PP_BW+PP_G)),(int16_t)(PP_Y0+r*(PP_BH+PP_G)),(int16_t)PP_BW,(int16_t)PP_BH};
    dbtn(b,L[idx],(idx==11)?TFT_DARKGREEN:TFT_NAVY,TFT_WHITE,(idx==11)?TFT_GREEN:TFT_CYAN,2);
  }
  sbar("Default PIN: 0000");
}

static bool handlePin(uint16_t tx_,uint16_t ty_){
  const char* L[]={"1","2","3","4","5","6","7","8","9","<=","0","OK"};
  int gx=(SW-3*PP_BW-2*PP_G)/2;
  for(int r=0;r<4;r++) for(int c=0;c<3;c++){
    int idx=r*3+c;
    Btn b={(int16_t)(gx+c*(PP_BW+PP_G)),(int16_t)(PP_Y0+r*(PP_BH+PP_G)),(int16_t)PP_BW,(int16_t)PP_BH};
    if(!hit(b,tx_,ty_)) continue;
    if(idx==9){ if(_pinPos>0){_pinPos--;_pin[_pinPos]=' ';} }
    else if(idx==11){
      _pin[4]=0; String e=String(_pin).substring(0,4); String s=storage_internal_load_pin();
      if(e==s){ setState(_pinRet,_pinRetP); return true; }
      sbar("Wrong PIN!",TFT_RED);
      _pinPos=0; memcpy(_pin,"    ",4); drawPinPad(); return true;
    } else {
      char d=(idx<=8)?('1'+idx):(idx==10?'0':'0');
      if(_pinPos<4)_pin[_pinPos++]=d;
    }
    tft.setTextSize(3); tft.setTextColor(TFT_WHITE,TFT_BLACK);
    tft.setCursor((SW-4*18-3*6)/2,TH+4);
    for(int i=0;i<4;i++) tft.print(_pinPos>i?'*':'-');
    return true;
  }
  return false;
}

/* ── Cables ── */
static void drawCablesMenu(){
  tft.fillScreen(TFT_BLACK); ttl("Cables");
  tft.setTextSize(1); tft.setTextColor(TFT_DARKGREY,TFT_BLACK);
  tft.setCursor(5,24); tft.printf("Stored: %d",thermos_count());
  dbtn(B(0),"New cable",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN);
  for(int i=0;i<thermos_count()&&i<3;i++){
    Cable* c=thermos_get(i); if(!c) continue;
    char lbl[22]; snprintf(lbl,sizeof(lbl),"#%03u %s",c->cableId,c->name); dbtn(B(i+1),lbl);
  }
  Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36}; dbtn(bBk,"Back");
}

/* ── Learn ── */
static Cable _lCable;
static int   _lStep=0;

static void drawCableLearn(){
  tft.fillScreen(TFT_BLACK); ttl("Learn cable");
  uint16_t total=sensors_get_count(); int assigned=(int)_lCable.sensors.size();
  tft.setTextSize(1); tft.setTextColor(TFT_WHITE,TFT_BLACK);
  if(_lStep==0){
    tft.setCursor(5,26); tft.printf("Sensors:%u  Saved:%d",total,assigned);
    tft.setTextColor(TFT_YELLOW,TFT_BLACK); tft.setCursor(5,38);
    tft.printf("Heat sensor #%d then wait...",assigned+1);
    sensors_read_all(); int y=52;
    for(uint16_t i=0;i<total&&y<SBY-50;i++){
      SensorInfo* s=sensors_get(i); if(!s) continue;
      bool hot=sensors_is_hot_new(i);
      tft.setTextColor(hot?TFT_YELLOW:TFT_CYAN,TFT_BLACK);
      tft.setCursor(5,y); tft.printf("%s %.1fC",sensors_rom_to_str(s->rom).c_str(),s->lastTemp); y+=12;
    }
    Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36}; dbtn(bBk,"Cancel");
  } else {
    int hot=sensors_find_hottest_new();
    tft.setCursor(5,26); tft.print("Hottest detected:");
    if(hot>=0){
      SensorInfo* s=sensors_get(hot);
      tft.setCursor(5,40); tft.printf("ROM:%s",sensors_rom_to_str(s->rom).c_str());
      tft.setCursor(5,52); tft.printf("Temp:%.2fC",s->lastTemp);
      tft.setTextColor(TFT_YELLOW,TFT_BLACK); tft.setCursor(5,66);
      tft.printf("Assign as sensor #%d?",(int)_lCable.sensors.size()+1);
    }
    Btn bYes={(int16_t)BTN_X,(int16_t)(BTN_Y0+2*(BTN_H+BTN_G)),BTN_W,BTN_H};
    Btn bNo={(int16_t)BTN_X,(int16_t)(BTN_Y0+3*(BTN_H+BTN_G)),BTN_W,36};
    Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
    dbtn(bYes,"Yes, assign",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN);
    dbtn(bNo,"Skip");
    dbtn(bBk,"Cancel");
  }
}

/* ── Calibration ── */
static int _calC=0,_calS=0;

static void updateCalVal(){
  Cable* c=thermos_get(_calC); if(!c||_calS>=(int)c->sensors.size()) return;
  SensorEntry& e=c->sensors[_calS]; float t=0;
  for(uint16_t j=0;j<sensors_get_count();j++){
    SensorInfo* si=sensors_get(j); if(si&&memcmp(si->rom,e.rom,8)==0){t=si->lastTemp;break;}
  }
  tft.fillRect(5,56,SW-10,32,TFT_BLACK);
  tft.setTextSize(2); tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.setCursor(5,56); tft.printf("Trim:%d x0.1C",e.calibCode);
  tft.setCursor(5,74); tft.printf("Temp:%.2fC",t);
}

static void drawCalMenu(){
  tft.fillScreen(TFT_BLACK); ttl("Calibration");
  tft.setTextSize(1); tft.setTextColor(TFT_DARKGREY,TFT_BLACK); tft.setCursor(5,24); tft.print("Select cable:");
  for(int i=0;i<thermos_count()&&i<4;i++){
    Cable* c=thermos_get(i); if(!c) continue;
    char lbl[22]; snprintf(lbl,sizeof(lbl),"#%03u %s",c->cableId,c->name); dbtn(B(i),lbl);
  }
  Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36}; dbtn(bBk,"Back");
}

static void drawCalSensor(){
  tft.fillScreen(TFT_BLACK); ttl("Cal sensor");
  Cable* c=thermos_get(_calC); if(!c){setState(UI_CAL_MENU);return;}
  if(_calS>=(int)c->sensors.size()){setState(UI_CAL_MENU);return;}
  SensorEntry& e=c->sensors[_calS];
  tft.setTextSize(1); tft.setTextColor(TFT_CYAN,TFT_BLACK);
  tft.setCursor(5,24); tft.printf("Cable#%03u  Sensor %d/%d",c->cableId,_calS+1,(int)c->sensors.size());
  tft.setCursor(5,36); tft.printf("ROM:%s",sensors_rom_to_str(e.rom).c_str());
  updateCalVal();
  int y2=104;
  Btn bInc={5,(int16_t)y2,70,38}; Btn bDec={80,(int16_t)y2,70,38}; Btn bSave={155,(int16_t)y2,80,38};
  Btn bPrev={5,(int16_t)(y2+46),106,34}; Btn bNext={114,(int16_t)(y2+46),119,34};
  Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
  dbtn(bInc,"+",TFT_NAVY,TFT_WHITE,TFT_GREEN,2);
  dbtn(bDec,"-",TFT_NAVY,TFT_WHITE,TFT_RED,2);
  dbtn(bSave,"Save",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN,1);
  dbtn(bPrev,"< Sensor",TFT_NAVY,TFT_WHITE,TFT_CYAN,1);
  dbtn(bNext,"Sensor >",TFT_NAVY,TFT_WHITE,TFT_CYAN,1);
  dbtn(bBk,"Back",TFT_NAVY,TFT_WHITE,TFT_CYAN,1);
}

/* =========================================================
   DISPATCH
   ========================================================= */
void redrawScreen(){
  switch(uiState){
    case UI_MAIN:                drawMain();         break;
    case UI_REC_WAIT:            drawRecWait();      break;
    case UI_REC_READY:           drawRecReady();     break;
    case UI_PASS_REQ:            drawPinPad();       break;
    case UI_SETTINGS_MENU:       drawSettingsMenu(); break;
    case UI_CTRL_MENU:           drawCtrlMenu();     break;
    case UI_SET_DATETIME:        drawDateTime();     break;
    case UI_CABLES_MENU:         drawCablesMenu();   break;
    case UI_CABLE_LEARN:
    case UI_CABLE_LEARN_CONFIRM: drawCableLearn();   break;
    case UI_CAL_MENU:            drawCalMenu();      break;
    case UI_CAL_SENSOR:          drawCalSensor();    break;
    case UI_BATTERY:             drawBattery();      break;
    default: break;
  }
}

void setState(UiState s,int param){
  Serial.printf("[UI]->%d\n",(int)s);
  uiState=s; _stateParam=param;
  if(s==UI_REC_WAIT)    {sensors_scan();sensors_read_all();}
  if(s==UI_PASS_REQ)    {_pinPos=0;memcpy(_pin,"    ",4);}
  if(s==UI_SET_DATETIME){
    RtcTime rt=rtc_now();
    _dtF[0]=rt.year; _dtF[1]=rt.month; _dtF[2]=rt.day;
    _dtF[3]=rt.hour; _dtF[4]=rt.minute; _dtF[5]=rt.second; _dtCur=0;
  }
  if(s==UI_CABLE_LEARN){
    _lStep=0; _lCable.sensors.clear();
    sensors_scan(); sensors_snapshot_baseline();
  }
  if(s==UI_CAL_SENSOR){
    _calC=param; _calS=0; sensors_read_all();
  }
  redrawScreen();
}

void menu_init(){
  pinMode(PIN_TOUCH_CS,OUTPUT);
  digitalWrite(PIN_TOUCH_CS,HIGH);
}

/* =========================================================
   WRITE RECORD
   ========================================================= */
static void doWriteRecord(){
  sysinfo_update(); sensors_read_all();
  if(!storage_usb_is_mounted()){sbar("USB/SD not mounted!",TFT_RED);return;}
  Cable* c=thermos_find_by_id(_recCableId);
  storage_usb_open_log(sysinfo_get().dateStr);
  uint32_t recId=storage_usb_next_record_id();
  char line[220];
  for(uint16_t i=0;i<sensors_get_count();i++){
    SensorInfo* s=sensors_get(i); if(!s) continue;
    snprintf(line,sizeof(line),"%u,%s,%s,%u,%s,%u,%s,%d,%.2f,%.2f\n",
      recId,sysinfo_get().dateStr,sysinfo_get().timeStr,
      c?c->cableId:0u,c?c->name:"?",
      s->sensorId,sensors_rom_to_str(s->rom).c_str(),
      s->calibCode,s->lastTemp,sysinfo_get().vbat);
    storage_usb_append_line(line);
  }
  storage_usb_flush(); storage_usb_save_record_id(recId+1);
  char msg[32]; snprintf(msg,sizeof(msg),"Record #%u saved",recId);
  sbar(msg,TFT_GREEN); delay(800); drawRecReady();
}

/* =========================================================
   LOOP
   ========================================================= */
static unsigned long _tScan=0,_tCal=0,_tBat=0;

void menu_loop(){
  if(uiState==UI_BATTERY&&millis()-_tBat>3000){
    _tBat=millis(); drawBattery();
  }
  if(uiState==UI_REC_WAIT&&millis()-_tScan>2000){
    _tScan=millis(); sensors_scan(); sensors_read_all();
    uint16_t cnt=sensors_get_count();
    tft.setTextSize(1); tft.setTextColor(TFT_YELLOW,TFT_BLACK);
    tft.fillRect(5,40,SW-10,11,TFT_BLACK);
    tft.setCursor(5,40); tft.printf("Sensors:%u ",cnt);
    if(cnt>0){
      bool found=false;
      for(int j=0;j<thermos_count();j++){
        Cable* c=thermos_get(j); int m=0;
        for(uint16_t i=0;i<cnt;i++){
          SensorInfo* si=sensors_get(i);
          for(auto& e:c->sensors) if(memcmp(e.rom,si->rom,8)==0){m++;break;}
        }
        if(m>0&&m==(int)c->sensors.size()){
          _recCableId=c->cableId; setState(UI_REC_READY); found=true; return;
        }
      }
      if(!found){
        tft.setTextColor(TFT_ORANGE,TFT_BLACK);
        tft.fillRect(5,52,SW-10,11,TFT_BLACK);
        tft.setCursor(5,52); tft.print("Unknown! Learn new cable:");
        Btn bL={(int16_t)BTN_X,(int16_t)(BTN_Y0+2*(BTN_H+BTN_G)),BTN_W,BTN_H};
        dbtn(bL,"Learn new cable",TFT_DARKGREEN,TFT_WHITE,TFT_GREEN);
      }
    }
  }
  if((uiState==UI_CABLE_LEARN||uiState==UI_CABLE_LEARN_CONFIRM)&&_lStep==0&&millis()-_tScan>1500){
    _tScan=millis(); sensors_read_all();
    if(sensors_find_hottest_new()>=0){_lStep=1; drawCableLearn();}
  }
  if(uiState==UI_CAL_SENSOR&&millis()-_tCal>2000){
    _tCal=millis(); sensors_read_all(); updateCalVal();
  }

  static bool pressed=false; uint16_t tx,ty;
  bool now=_touch_get(tx,ty);
  if(!now){pressed=false;return;}
  if(pressed) return;
  pressed=true;
  if(uiState==UI_PASS_REQ){handlePin(tx,ty);return;}

  switch(uiState){
    case UI_MAIN:
      if(hit(B(0),tx,ty)) setState(UI_REC_WAIT);
      else if(hit(B(1),tx,ty)){_pinRet=UI_SETTINGS_MENU; setState(UI_PASS_REQ);}
      break;
    case UI_REC_WAIT:{
      if(hit(B(3),tx,ty)) setState(UI_MAIN);
      Btn bL={(int16_t)BTN_X,(int16_t)(BTN_Y0+2*(BTN_H+BTN_G)),BTN_W,BTN_H};
      if(hit(bL,tx,ty)) setState(UI_CABLE_LEARN);
    }break;
    case UI_REC_READY:{
      Btn bBk={(int16_t)BTN_X,(int16_t)(BTN_Y0+4*(BTN_H+BTN_G)),BTN_W,30};
      if(hit(B(3),tx,ty)) doWriteRecord();
      else if(hit(bBk,tx,ty)) setState(UI_REC_WAIT);
    }break;
    case UI_SETTINGS_MENU:
      if(hit(B(0),tx,ty)) setState(UI_CTRL_MENU);
      else if(hit(B(1),tx,ty)) setState(UI_CABLES_MENU);
      else if(hit(B(2),tx,ty)) setState(UI_CAL_MENU);
      else if(hit(B(3),tx,ty)) setState(UI_MAIN);
      break;
    case UI_CTRL_MENU:{
      Btn bBk={(int16_t)BTN_X,(int16_t)(BTN_Y0+4*(BTN_H+BTN_G)),BTN_W,36};
      if(hit(B(0),tx,ty)) setState(UI_SET_DATETIME);
      else if(hit(B(1),tx,ty)){_pinRet=UI_SET_PIN; setState(UI_PASS_REQ);}
      else if(hit(B(2),tx,ty)) setState(UI_SET_WIFI);
      else if(hit(B(3),tx,ty)) setState(UI_BATTERY);
      else if(hit(bBk,tx,ty))  setState(UI_SETTINGS_MENU);
    }break;
    case UI_BATTERY:
      if(hit(B(3),tx,ty)) setState(UI_CTRL_MENU);
      break;
    case UI_SET_DATETIME:{
      int sy=36,bh=38,gap=4,y2=sy+2*(bh+gap)+6;
      Btn bInc={4,(int16_t)y2,56,30}; Btn bDec={64,(int16_t)y2,56,30};
      Btn bPrev={124,(int16_t)y2,88,30}; Btn bNext={216,(int16_t)y2,100,30};
      Btn bSave={4,(int16_t)(y2+36),260,34}; Btn bBack={4,(int16_t)(y2+76),260,28};
      if(hit(bInc,tx,ty)){if(_dtF[_dtCur]<_dtMx[_dtCur])_dtF[_dtCur]++;drawDateTime();}
      else if(hit(bDec,tx,ty)){if(_dtF[_dtCur]>_dtMn[_dtCur])_dtF[_dtCur]--;drawDateTime();}
      else if(hit(bPrev,tx,ty)){if(_dtCur>0)_dtCur--;drawDateTime();}
      else if(hit(bNext,tx,ty)){if(_dtCur<5)_dtCur++;drawDateTime();}
      else if(hit(bSave,tx,ty)){
        RtcTime rt;
        rt.year=_dtF[0];rt.month=_dtF[1];rt.day=_dtF[2];
        rt.hour=_dtF[3];rt.minute=_dtF[4];rt.second=_dtF[5];
        rtc_set(rt); sbar("RTC updated",TFT_GREEN); drawDateTime();
      }
      else if(hit(bBack,tx,ty)) setState(UI_CTRL_MENU);
    }break;
    case UI_SET_PIN:{
      String np=String(_pin).substring(0,4);
      storage_internal_save_pin(np.c_str());
      sbar("PIN changed",TFT_GREEN);
      setState(UI_CTRL_MENU);
    }break;
    case UI_CABLES_MENU:{
      if(hit(B(0),tx,ty)) setState(UI_CABLE_LEARN);
      Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
      if(hit(bBk,tx,ty)) setState(UI_SETTINGS_MENU);
    }break;
    case UI_CABLE_LEARN:
    case UI_CABLE_LEARN_CONFIRM:{
      Btn bYes={(int16_t)BTN_X,(int16_t)(BTN_Y0+2*(BTN_H+BTN_G)),BTN_W,BTN_H};
      Btn bNo {(int16_t)BTN_X,(int16_t)(BTN_Y0+3*(BTN_H+BTN_G)),BTN_W,36};
      Btn bBk {(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
      if(_lStep==0){
        if(hit(bBk,tx,ty)) setState(UI_CABLES_MENU);
      } else{
        int hot=sensors_find_hottest_new();
        if(hit(bYes,tx,ty)&&hot>=0){
          SensorInfo* s=sensors_get(hot);
          SensorEntry e; memcpy(e.rom,s->rom,8);
          e.localId=(uint8_t)(_lCable.sensors.size()+1);
          e.calibCode=0;
          sensors_set_config(s->rom,e.localId,0);
          _lCable.sensors.push_back(e);
          if((int)_lCable.sensors.size()==(int)sensors_get_count()){
            _lCable.cableId=thermos_next_free_id();
            _lCable.sensorCount=(uint8_t)_lCable.sensors.size();
            snprintf(_lCable.name,sizeof(_lCable.name),"Cable%03u",_lCable.cableId);
            thermos_save_cable(_lCable);
            tft.fillScreen(TFT_BLACK);ttl("Saved!");
            tft.setTextSize(2);tft.setTextColor(TFT_GREEN,TFT_BLACK);
            char m[20];snprintf(m,sizeof(m),"Cable #%03u",_lCable.cableId);
            tft.setCursor(40,100);tft.print(m);
            tft.setCursor(40,124);tft.print("saved!");
            delay(2500);setState(UI_CABLES_MENU);
          } else{
            sbar("Saved! Heat next sensor",TFT_GREEN);
            sensors_snapshot_baseline();
            _lStep=0;drawCableLearn();
          }
        } else if(hit(bNo,tx,ty)){
          _lStep=0;sensors_snapshot_baseline();drawCableLearn();
        } else if(hit(bBk,tx,ty)) setState(UI_CABLES_MENU);
      }
    }break;
    case UI_CAL_MENU:{
      for(int i=0;i<thermos_count()&&i<4;i++)
        if(hit(B(i),tx,ty)){setState(UI_CAL_SENSOR,i);return;}
      Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
      if(hit(bBk,tx,ty)) setState(UI_SETTINGS_MENU);
    }break;
    case UI_CAL_SENSOR:{
      Cable* c=thermos_get(_calC); if(!c) break;
      int y2=104;
      Btn bInc={5,(int16_t)y2,70,38}; Btn bDec={80,(int16_t)y2,70,38}; Btn bSave={155,(int16_t)y2,80,38};
      Btn bPrev={5,(int16_t)(y2+46),106,34}; Btn bNext={114,(int16_t)(y2+46),119,34};
      Btn bBk={(int16_t)BTN_X,(int16_t)(SBY-44),BTN_W,36};
      if(hit(bInc,tx,ty)&&_calS<(int)c->sensors.size()&&c->sensors[_calS].calibCode<127){c->sensors[_calS].calibCode++;updateCalVal();}
      else if(hit(bDec,tx,ty)&&_calS<(int)c->sensors.size()&&c->sensors[_calS].calibCode>-127){c->sensors[_calS].calibCode--;updateCalVal();}
      else if(hit(bSave,tx,ty)&&_calS<(int)c->sensors.size()){
        auto& e=c->sensors[_calS];
        sensors_set_config(e.rom,e.localId,e.calibCode);
        thermos_save_cable(*c); sbar("Trim saved",TFT_GREEN);
      }
      else if(hit(bPrev,tx,ty)&&_calS>0){_calS--;drawCalSensor();}
      else if(hit(bNext,tx,ty)&&_calS<(int)c->sensors.size()-1){_calS++;drawCalSensor();}
      else if(hit(bBk,tx,ty)) setState(UI_CAL_MENU);
    }break;
    default:break;
  }
}
