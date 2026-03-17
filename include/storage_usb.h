#pragma once
#include <Arduino.h>
bool     storage_usb_init();
bool     storage_usb_is_mounted();
bool     storage_usb_open_log(const char* dateStr);
void     storage_usb_append_line(const char* line);
void     storage_usb_flush();
uint32_t storage_usb_next_record_id();
void     storage_usb_save_record_id(uint32_t id);
void     storage_usb_deinit();
