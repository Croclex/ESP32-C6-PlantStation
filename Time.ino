// Часы реального времени DS3231 (I2C 0x68) + синхронизация с NTP через домашнюю сеть.
// В DS3231 хранится МЕСТНОЕ время (часовой пояс Tz_Posix — настройка на панели, по умолчанию TIMEZONE). Системные часы ESP32 выставляются из DS3231
// при старте и подстраиваются раз в час; NTP раз в сутки обновляет и системные часы, и DS3231.

#define DS3231_ADDRESS 0x68

bool RTC_Ok = false;
bool NTP_Started = false;
volatile bool NTP_TimeReceived = false;  // выставляется из задачи SNTP
bool Time_Valid = false;                 // системные часы содержат достоверное время

static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

static uint8_t RTC_ReadRegister(uint8_t reg) {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) return 0;
  if (Wire.requestFrom((uint8_t)DS3231_ADDRESS, (uint8_t)1) != 1) return 0;
  return Wire.read();
}

static void RTC_WriteRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

void Time_Start() {
  setenv("TZ", Tz_Posix.c_str(), 1);
  tzset();

  Wire.beginTransmission(DS3231_ADDRESS);
  RTC_Ok = (Wire.endTransmission() == 0);
  Serial.println(RTC_Ok ? "DS3231 connected" : "DS3231 NOT found");
  if (RTC_Ok) {
    RTC_WriteRegister(0x0E, 0x1C);  // осциллятор вкл., выход SQW выкл., будильники выкл.
    if (RTC_ReadRegister(0x0F) & 0x80) Serial.println("DS3231 lost power — time is invalid until NTP sync");
  }
  RTC_ToSystem();
}

// false — DS3231 недоступен или время в нём недостоверно (флаг OSF: часы останавливались)
bool RTC_Read(struct tm& t) {
  if (!RTC_Ok) return false;
  if (RTC_ReadRegister(0x0F) & 0x80) return false;
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)DS3231_ADDRESS, (uint8_t)7) != 7) return false;

  uint8_t r[7];
  for (uint8_t i = 0; i < 7; i++) r[i] = Wire.read();
  memset(&t, 0, sizeof(t));
  t.tm_sec = bcd2dec(r[0] & 0x7F);
  t.tm_min = bcd2dec(r[1] & 0x7F);
  t.tm_hour = bcd2dec(r[2] & 0x3F);  // 24-часовой режим
  t.tm_wday = (r[3] & 0x07) - 1;     // DS3231: 1..7, tm: 0..6
  t.tm_mday = bcd2dec(r[4] & 0x3F);
  t.tm_mon = bcd2dec(r[5] & 0x1F) - 1;
  t.tm_year = bcd2dec(r[6]) + 100;   // 2000..2099
  t.tm_isdst = -1;
  return t.tm_mon >= 0 && t.tm_mon < 12 && t.tm_mday >= 1;
}

void RTC_Write(const struct tm& t) {
  if (!RTC_Ok) return;
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x00);
  Wire.write(dec2bcd(t.tm_sec));
  Wire.write(dec2bcd(t.tm_min));
  Wire.write(dec2bcd(t.tm_hour));
  Wire.write(dec2bcd(t.tm_wday + 1));
  Wire.write(dec2bcd(t.tm_mday));
  Wire.write(dec2bcd(t.tm_mon + 1));
  Wire.write(dec2bcd(t.tm_year - 100));
  Wire.endTransmission();
  RTC_WriteRegister(0x0F, RTC_ReadRegister(0x0F) & ~0x80);  // сброс флага OSF
}

// DS3231 -> системные часы ESP32
bool RTC_ToSystem() {
  struct tm t;
  if (!RTC_Read(t)) return false;
  time_t epoch = mktime(&t);  // местное время -> UTC с учётом часового пояса
  struct timeval tv = { epoch, 0 };
  settimeofday(&tv, nullptr);
  Time_Valid = true;
  return true;
}

// Установить время вручную (например, из браузера), UTC-секунды
void Time_SetEpoch(time_t epoch) {
  struct timeval tv = { epoch, 0 };
  settimeofday(&tv, nullptr);
  Time_Valid = true;
  struct tm now;
  localtime_r(&epoch, &now);
  RTC_Write(now);
  Serial.println("Time set manually: " + Time_Format("%H:%M:%S %d.%m.%Y"));
}

static void NTP_SyncCallback(struct timeval* tv) {
  NTP_TimeReceived = true;
}

// Вызывается при каждом подключении к домашней сети. Дальше SNTP сам
// повторяет синхронизацию раз в NTP_SYNC_PERIOD (24 часа).
void NTP_Start() {
  if (!NTP_Started) {
    sntp_set_time_sync_notification_cb(NTP_SyncCallback);
    sntp_set_sync_interval(NTP_SYNC_PERIOD);
    NTP_Started = true;
  }
  configTzTime(Tz_Posix.c_str(), NTP_SERVER);  // (пере)запускает SNTP — запрос времени сразу
  Serial.println("NTP sync requested");
}

// Сменили часовой пояс на панели: системные часы идут в UTC и не меняются, а местное время
// в DS3231 переписываем под новый пояс (иначе после перезагрузки время сдвинется).
void Time_ApplyTimezone() {
  setenv("TZ", Tz_Posix.c_str(), 1);
  tzset();
  struct tm now;
  if (Time_Now(now)) RTC_Write(now);
}

void Time_Handle() {
  // Пришло время из интернета -> записываем в DS3231
  if (NTP_TimeReceived) {
    NTP_TimeReceived = false;
    Time_Valid = true;
    struct tm now;
    if (Time_Now(now)) {
      RTC_Write(now);
      Serial.println("NTP sync OK, DS3231 updated: " + Time_Format("%H:%M:%S %d.%m.%Y"));
    }
  }

  // Внутренние часы ESP32 уплывают — раз в час подстраиваем по DS3231
  static unsigned long lastRtcSync = millis();
  if (millis() - lastRtcSync >= RTC_TO_SYSTEM_PERIOD) {
    lastRtcSync = millis();
    RTC_ToSystem();
  }
}

// Текущее местное время. false — время ещё неизвестно (нет DS3231 и не было NTP).
bool Time_Now(struct tm& t) {
  if (!Time_Valid) return false;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return t.tm_year >= 124;  // >= 2024
}

String Time_Format(const char* fmt) {
  struct tm t;
  if (!Time_Now(t)) return "--:--";
  char buf[32];
  strftime(buf, sizeof(buf), fmt, &t);
  return String(buf);
}

// День недели: 0 = понедельник … 6 = воскресенье
uint8_t Time_Weekday(const struct tm& t) { return (t.tm_wday + 6) % 7; }
