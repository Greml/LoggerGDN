# Logger S3 v8 — Инструкция по подключению и эксплуатации

## Что изменилось по сравнению с предыдущей версией

| Что | Было | Стало |
|-----|------|-------|
| TFT MISO | GPIO 13 | **GPIO 37** |
| TFT MOSI | GPIO 11 | **GPIO 41** |
| TFT SCK | GPIO 14 | **GPIO 40** |
| TFT CS | GPIO 3 | **GPIO 1** |
| TFT DC | GPIO 4 | **GPIO 42** |
| TFT RST | GPIO 5 | **GPIO 2** |
| Touch CS | GPIO 2 | **GPIO 39** |
| SD/USB CS | GPIO 8 | **GPIO 38 (SD)** / GPIO 12 VBUS (USB) |
| RTC SDA | GPIO 17 | GPIO 17 *(без изменений)* |
| RTC SCL | GPIO 18 | GPIO 18 *(без изменений)* |
| Тач оси | перепутаны | **исправлены** (swap X↔Y) |
| Запись | SD | **USB флешка (USB OTG Host)** |
| Экран Battery | нет | **добавлен** |

---

## Схема подключения

### TFT ILI9341 + Touch XPT2046 (общий SPI)

```
Модуль TFT/Touch        ESP32-S3
─────────────────────────────────
VCC           →   3.3V
GND           →   GND
CS  (TFT_CS)  →   GPIO 1
RST           →   GPIO 2
DC / A0       →   GPIO 42
MOSI / SDI    →   GPIO 41
SCK / CLK     →   GPIO 40
LED           →   3.3V или через 100Ом
MISO / SDO    →   GPIO 37

T_CS          →   GPIO 39
T_IRQ         →   не подключать
T_MOSI/T_DIN  →   GPIO 41  (общий с TFT)
T_MISO/T_DO   →   GPIO 37  (общий с TFT)
T_CLK         →   GPIO 40  (общий с TFT)
```

### DS18B20 (температурный датчик)

```
DS18B20         ESP32-S3
─────────────────────────
VCC  →  3.3V
GND  →  GND
DQ   →  GPIO 10 + резистор 4.7 кОм к 3.3V
```

### DS3231 RTC (реальное время)

```
DS3231          ESP32-S3
─────────────────────────
VCC  →  3.3V
GND  →  GND
SDA  →  GPIO 17
SCL  →  GPIO 18
```

> I2C адрес DS3231: 0x68

### USB флешка (USB Host OTG)

```
USB Type-A       ESP32-S3
─────────────────────────────────────────
D-           →   GPIO 19
D+           →   GPIO 20
VBUS (+5V)   →   через транзистор/P-MOS;
                 затвор управляется GPIO 12
GND          →   GND
```

**Схема управления VBUS:**
```
3.3V ──[10к]──┬── Затвор N-MOS
              │
GPIO 12 ──────┘
              Сток N-MOS → Затвор P-MOS (MOSFET уровня 5В)
              Источник P-MOS → VBUS USB (5В из USB-питания)
              Сток P-MOS → VBUS разъёма флешки
```

> Проще использовать готовый модуль USB Power Switch (например, TPS2552).
> GPIO12 HIGH = флешка получает питание, GPIO12 LOW = флешка отключена.

**Важно по USB Host MSC:**
Встроенная реализация работает как **запасной вариант через SD на GPIO38**.
Для полноценного USB Host:
1. Добавить в `lib_deps`: `espressif/usb_host_msc`
2. В `storage_usb.cpp` раскомментировать секцию MSC
3. Подробнее: https://danielmangum.com/posts/usb-otg-esp32s3/

### Аккумулятор 3.7V Li-Ion + зарядка TP4056

```
TP4056          ESP32-S3
─────────────────────────
OUT+  →  VIN платы / DC-DC 3.3V
OUT-  →  GND

Делитель VBAT:  R1=220кОм, R2=100кОм
  BAT+ ──[R1]──┬── GPIO 7
               └──[R2]── GND

Делитель VEXT (вход зарядника):
  VEXT ──[R1=100к]──┬── GPIO 8
                    └──[R2=33к]── GND
```

**Расчёт реального напряжения:**
- VBAT = ADC × 3.3V / 4095 × (220k+100k)/100k = ADC × **3.2**
- VEXT = ADC × 3.3V / 4095 × (100k+33k)/33k = ADC × **4.03**

**Экран Battery** (Settings → Controller → Battery) показывает:
- Напряжение аккумулятора (В)
- Уровень заряда (%)
- Напряжение внешнего питания (В)
- Статус: CHARGING / ON BATTERY

---

## Установка и прошивка

1. Открыть VS Code с расширением PlatformIO.
2. **File → Open Folder** → выбрать папку `logger_v8`.
3. Дождаться установки библиотек из `lib_deps`.
4. Подключить ESP32-S3 по USB.
5. **PlatformIO → Upload** (или `Ctrl+Alt+U`).
6. **PlatformIO → Monitor** (115200 бод) для просмотра Serial.

---

## Калибровка тачскрина

Если точки на экране не совпадают с реальными нажатиями — подберите значения в `src/menu.cpp`:

```cpp
static int _tx_min = 300, _tx_max = 3800;
static int _ty_min = 300, _ty_max = 3800;
```

**Процедура:**
1. Залить прошивку.
2. Открыть Serial Monitor (115200).
3. При касании углов экрана смотреть вывод `[TOUCH]` (если добавить логирование).
4. Подставить реальные min/max.

---

## Навигация по меню

```
Main menu
├── Record          — запись температур на USB/SD
└── Settings        — требует PIN (по умолчанию 0000)
    ├── Controller
    │   ├── Date/Time   — установка времени RTC
    │   ├── Change PIN
    │   ├── Wi-Fi
    │   └── Battery     — ← НОВЫЙ ЭКРАН
    ├── Cables          — обучение и управление кабелями
    └── Calibration     — тонкая подстройка датчиков
```

---

## Веб-интерфейс

ESP32-S3 создаёт WiFi точку доступа:
- **SSID**: LoggerS3
- **Пароль**: 12345678
- **URL**: http://192.168.4.1

Доступные страницы:
| URL | Описание |
|-----|----------|
| `/` | Главная: статус, дата, VBAT |
| `/record` | Запись температур |
| `/settings` | Настройки |
| `/battery` | Аккумулятор (VBAT, VEXT, %) |
| `/settime` | Установка RTC |
| `/sensors` | JSON список датчиков |

---

## Формат CSV на флешке

Файлы: `/logs/YYYY-MM-DD.csv`

```
recId,date,time,cableId,cableName,sensorId,rom,calibCode,tempC,vbat
1,2026-03-16,21:30:00,1,Cable001,1,28FF1234...,0,23.45,3.87
```

---

## Зависимости (lib_deps)

| Библиотека | Назначение |
|-----------|-----------|
| TFT_eSPI | Дисплей ILI9341 |
| OneWire | 1-Wire шина |
| DallasTemperature | DS18B20 |
| ArduinoJson | JSON (кабели) |
| RTClib (Adafruit) | DS3231 RTC |
