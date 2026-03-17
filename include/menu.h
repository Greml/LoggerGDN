#pragma once
#include <Arduino.h>
enum UiState {
    UI_SPLASH, UI_MAIN, UI_REC_WAIT, UI_REC_READY, UI_PASS_REQ,
    UI_SETTINGS_MENU, UI_CTRL_MENU, UI_SET_DATETIME, UI_SET_PIN,
    UI_SET_WIFI, UI_CABLES_MENU, UI_CABLE_LEARN, UI_CABLE_LEARN_CONFIRM,
    UI_CAL_MENU, UI_CAL_SENSOR,
    UI_BATTERY    // экран аккумулятора
};
extern UiState uiState;
void menu_init();
void menu_loop();
void setState(UiState s, int param = 0);
void redrawScreen();
