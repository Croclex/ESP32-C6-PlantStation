// ============================================================================
//  PlantStation — контроллер полива на ESP32-C6
//
//  • 10 помп по недельному расписанию (хранится в NVS, переживает отключение питания)
//  • DS3231 — часы реального времени; синхронизация с NTP при подключении
//    к домашней сети и далее раз в сутки
//  • Точка доступа + веб-панель http://plantstation.local (или http://192.168.4.1)
//  • OTA-прошивка из Arduino IDE (сетевой порт "plantstation")
//  • OLED SSD1306 128x64 с тремя экранами, листаются сенсорной кнопкой
//  • Telegram-бот (статус, расписание, версия) и обновление прошивки с GitHub Releases
//
//  Библиотеки (Менеджер библиотек): Adafruit SSD1306, Adafruit GFX Library
//  (Adafruit BusIO подтянется автоматически), ArduinoJson 6.x.
//  Остальное входит в ядро esp32.
//
//  ВАЖНО: Tools -> Partition Scheme -> "Minimal SPIFFS (1.9MB APP with OTA)" —
//  со стандартной схемой прошивка с Telegram и TLS не помещается.
//
//  Файлы скетча:
//    config.h      — пины и константы
//    secrets.h     — пароли (AP, домашняя сеть, OTA)
//    web_page.h    — HTML контрольной панели
//    Network.ino   — Wi-Fi AP/STA, mDNS, OTA
//    Time.ino      — DS3231 + NTP
//    Schedule.ino  — расписание, NVS, очередь помп
//    WebPanel.ino  — HTTP-сервер и API
//    Display.ino   — экраны OLED и сенсорная кнопка
//    TGBot.ino     — Telegram-бот
//    FW_Update.ino — обновление прошивки с GitHub Releases
//    Settings.ino  — настройки с панели: часовой пояс, пароль точки, поворот дисплея, Telegram
//    LED.ino       — встроенный RGB-светодиод как индикатор состояния
//    Battery.ino   — заряд аккумулятора и питание от USB
// ============================================================================

#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <ArduinoOTA.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <time.h>
#include <sys/time.h>
#include <esp_sntp.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <ArduinoJson.h>

#include "config.h"
#include "secrets.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nPlantStation starting");

  Pumps_Start();  // первым делом — все помпы выключены
  LED_Start();    // погасить случайный цвет светодиода после включения
  Settings_Load();  // часовой пояс, пароль точки, поворот дисплея, Telegram (NVS)

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(400000);

  Display_Start();
  Button_Start();
  Battery_Start();     // измерение аккумулятора и USB
  Time_Start();        // DS3231 -> системные часы
  Schedule_Load();     // расписание из NVS
  Network_Start();     // AP + STA + mDNS + OTA
  WebPanel_Start();
  TGBot_Start();       // Telegram-бот — в своей задаче, не тормозит loop()
  FWUpdate_Start();    // итог прошлого обновления -> в Telegram (бот уже знает токен)

  Serial.println("Ready");
}

void loop() {
  Network_Handle();    // OTA, DNS, переподключение к домашней сети
  WebPanel_Handle();
  Time_Handle();       // NTP -> DS3231, DS3231 -> системные часы
  Scheduler_Handle();  // запуск поливов по расписанию
  Pumps_Handle();      // очередь помп
  FWUpdate_Handle();   // проверка/установка прошивки с GitHub
  Button_Handle();
  Battery_Handle();    // заряд аккумулятора, уведомление о разряде
  Display_Handle();
  LED_Handle();        // светодиод-индикатор состояния
  delay(2);
}
