// Встроенный RGB-светодиод платы (WS2812 на GPIO8) — индикатор состояния.
// Показывает одно, самое важное состояние (по убыванию важности):
//   фиолетовый, частое мигание — ставится прошивка (с GitHub или из Arduino IDE), питание не отключать
//   красный, мигание           — время неизвестно (нет DS3231 и не было NTP): полив по расписанию не идёт
//   зелёный яркий, мигание     — идёт полив
//   жёлтый, медленное мигание  — домашняя сеть задана, но подключиться не удаётся
//   голубой, медленное мигание — на GitHub есть новая прошивка (/update или кнопка «Установить»)
//   зелёный тусклый, горит     — всё в порядке
// Без индикатора светодиод мог гореть случайным цветом (чаще белым): при старте платы GPIO8
// участвует в выборе режима загрузки, и светодиод принимал скачки уровня за команду.

static const LedColor LED_OFF    = { 0, 0, 0 };
static const LedColor LED_VIOLET = { 160, 0, 255 };
static const LedColor LED_RED    = { 255, 0, 0 };
static const LedColor LED_YELLOW = { 255, 150, 0 };
static const LedColor LED_CYAN   = { 0, 200, 255 };
static const LedColor LED_GREEN  = { 0, 255, 40 };

static LedColor LED_Current = { 1, 1, 1 };  // не совпадает ни с одним цветом — первая запись пройдёт всегда

// Записать цвет с яркостью bright (0..255); одинаковое повторно не шлём
static void LED_Write(const LedColor& c, uint8_t bright = LED_BRIGHTNESS) {
  LedColor v = { (uint8_t)(c.r * bright / 255), (uint8_t)(c.g * bright / 255), (uint8_t)(c.b * bright / 255) };
  if (v.r == LED_Current.r && v.g == LED_Current.g && v.b == LED_Current.b) return;
  LED_Current = v;
  rgbLedWrite(RGB_BUILTIN, v.r, v.g, v.b);
}

// on мс горит, затем off мс не горит
static void LED_Blink(const LedColor& c, unsigned long onMs, unsigned long offMs, uint8_t bright = LED_BRIGHTNESS) {
  LED_Write(millis() % (onMs + offMs) < onMs ? c : LED_OFF, bright);
}

void LED_Start() {
  LED_Write(LED_OFF);  // погасить случайный цвет, оставшийся после включения
}

// Во время установки прошивки loop() стоит — зовётся из колбэков прогресса загрузки
void LED_Installing() {
  LED_Blink(LED_VIOLET, 150, 150);
}

// Вызывать в loop()
void LED_Handle() {
  if (OTA_InProgress) LED_Installing();
  else if (!Time_Valid) LED_Blink(LED_RED, 500, 500);
  else if (Pump_Running >= 0) LED_Blink(LED_GREEN, 250, 250, LED_BRIGHTNESS_HIGH);
  else if (STA_Configured() && !STA_Connected()) LED_Blink(LED_YELLOW, 1000, 1000);
  else if (FW_LatestVersion.length()) LED_Blink(LED_CYAN, 1000, 1000);
  else LED_Write(LED_GREEN, LED_BRIGHTNESS_LOW);
}
