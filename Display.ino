// OLED SSD1306 128x64 (I2C) и сенсорная кнопка TTP223.
// Экраны по кругу (касание — следующий экран, после последнего — снова первый):
//   0 — текущее время
//   1 — ближайший полив и помпа
//   2 — данные точки доступа: SSID, пароль, IP, plantstation.local
//   3 — обновление прошивки (только когда на GitHub найдена новая версия):
//       удержание кнопки FW_HOLD_MS (7 с) с заполняющимся прогресс-баром — установка.
//       На этом экране короткое касание листает дальше при отпускании (чтобы отличить от удержания).
//
// Сверху на каждом экране — строка состояния (y 0..9):
//   центр  — работающая помпа «P3 8s», иначе время (на экране часов — пусто);
//   справа — значки, прижаты к правому краю: домашний Wi-Fi (столбики уровня сигнала
//            или «x», если подключения нет), правее — стрелка в лоток, если есть новая прошивка,
//            с краю — батарея на 4 деления (с молнией при зарядке), если аккумулятор подключён.

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool Display_Ok = false;
uint8_t Display_Screen = 0;
const uint8_t DISPLAY_SCREEN_UPDATE = 3;
unsigned long Button_HoldMs = 0;  // сколько держат кнопку на экране обновления (0 — не держат)

// Экран обновления есть в карусели, только пока есть что ставить
static uint8_t Display_ScreenCount() { return FW_LatestVersion.length() ? 4 : 3; }
static bool Display_OnUpdateScreen() { return Display_Screen == DISPLAY_SCREEN_UPDATE; }
bool Display_Dirty = true;

const char* const WEEKDAY_SHORT[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };

void Display_Start() {
  Display_Ok = display.begin(SSD1306_SWITCHCAPVCC, SSD1306_ADDRESS);
  Serial.println(Display_Ok ? "SSD1306 connected" : "SSD1306 NOT found");
  if (!Display_Ok) return;
  display.setRotation(Disp_Rotation);
  display.setTextColor(SSD1306_WHITE);
  display.cp437(true);
  Display_ShowMessage("PlantStation", "starting...");
}

// Текст по центру по горизонтали
static void Display_Center(const String& text, int16_t y, uint8_t size) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(max(0, (128 - (int)w) / 2), y);
  display.print(text);
}

// ---------------------------------------------------------------------------
// Строка состояния
// ---------------------------------------------------------------------------
static const uint8_t ICON_UPDATE[] PROGMEM = {  // стрелка вниз в лоток — есть новая прошивка
  0b00011000, 0b00011000, 0b00011000, 0b01111110, 0b00111100, 0b00011000, 0b10000001, 0b11111111 };
// Wi-Fi: 4 столбика (11 px), заполнено по уровню сигнала; нет связи — пустые столбики и «x» (18 px).
// Display_WifiIconWidth() — ширина значка, Display_WifiIcon(x0) — рисует его от левого края x0
static uint8_t Display_WifiIconWidth() { return STA_Connected() ? 11 : 18; }
static void Display_WifiIcon(int16_t x0) {
  uint8_t bars = 0;
  if (STA_Connected()) {
    int rssi = WiFi.RSSI();
    bars = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
  }
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t h = 2 + i * 2;
    int16_t x = x0 + i * 3;
    if (i < bars) display.fillRect(x, 8 - h, 2, h, SSD1306_WHITE);
    else display.drawFastHLine(x, 7, 2, SSD1306_WHITE);  // пустой столбик — только основание
  }
  if (!bars) {
    display.drawLine(x0 + 13, 1, x0 + 17, 5, SSD1306_WHITE);
    display.drawLine(x0 + 13, 5, x0 + 17, 1, SSD1306_WHITE);
  }
}

static const uint8_t ICON_BOLT[] PROGMEM = {  // молния 5×8 — идёт зарядка
  0b00011000, 0b00110000, 0b01100000, 0b11111000, 0b00110000, 0b01100000, 0b11000000, 0b10000000 };
// Батарея как на телефоне: корпус 15×8 с «пипкой» справа, внутри до 4 делений; при зарядке слева молния.
// Рисует, прижав к правому краю right; возвращает левый край нарисованного.
static int16_t Display_BatteryIcon(int16_t right) {
  int16_t x = right - 17;
  display.drawRect(x, 0, 15, 8, SSD1306_WHITE);
  display.fillRect(x + 15, 2, 2, 4, SSD1306_WHITE);
  uint8_t bars = (Bat_Percent + 12) / 25;  // 0..4, округление: 13–37% — одно деление и т.д.
  if (bars == 0 && Bat_Percent > 0) bars = 1;
  for (uint8_t i = 0; i < bars && i < 4; i++) display.fillRect(x + 2 + i * 3, 2, 2, 4, SSD1306_WHITE);
  if (Bat_Charging) {
    x -= 7;
    display.drawBitmap(x, 0, ICON_BOLT, 5, 8, SSD1306_WHITE);
  }
  return x;
}

static void Display_StatusBar() {
  // значки справа налево: батарея (если есть), стрелка обновления (если есть), затем Wi-Fi
  int16_t x = 128;
  if (Bat_Present) x = Display_BatteryIcon(x) - 4;
  if (FW_LatestVersion.length()) {
    x -= 8;
    display.drawBitmap(x, 0, ICON_UPDATE, 8, 8, SSD1306_WHITE);
    x -= 4;  // зазор между значками
  }
  x -= Display_WifiIconWidth();
  Display_WifiIcon(x);

  // текст — по центру; если значков много и они наезжают на центр — прижимаем текст к левому краю
  String mid;
  if (Pump_Running >= 0) mid = "P" + String(Pump_Running + 1) + " " + String(Pump_SecondsLeft()) + "s";
  else if (Display_Screen != 0 && Time_Valid) mid = Time_Format("%H:%M");
  if (mid.length()) {
    int16_t w = mid.length() * 6;  // шрифт 6×8
    display.setTextSize(1);
    display.setCursor((128 + w) / 2 + 3 > x ? 0 : (128 - w) / 2, 0);
    display.print(mid);
  }

  display.drawFastHLine(0, 9, 128, SSD1306_WHITE);
}

// Точки-индикатор номера экрана внизу
static void Display_PageDots() {
  uint8_t n = Display_ScreenCount();
  for (uint8_t i = 0; i < n; i++) {
    int16_t x = 64 - (n - 1) * 4 + i * 8;
    if (i == Display_Screen) display.fillCircle(x, 61, 2, SSD1306_WHITE);
    else display.drawCircle(x, 61, 2, SSD1306_WHITE);
  }
}

// Сообщение поверх всего (OTA, старт)
void Display_ShowMessage(const String& title, const String& text) {
  if (!Display_Ok) return;
  display.clearDisplay();
  Display_Center(title, 14, 1);
  Display_Center(text, 32, 1);
  display.display();
}

static void Display_ScreenTime() {
  struct tm t;
  if (Time_Now(t)) {
    char hm[6], date[20];
    snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
    strftime(date, sizeof(date), "%d.%m.%Y", &t);
    Display_Center(hm, 15, 3);
    Display_Center(String(WEEKDAY_SHORT[Time_Weekday(t)]) + "  " + date, 45, 1);
  } else {
    Display_Center("--:--", 15, 3);
    Display_Center("time not set", 45, 1);
  }
  // работающая помпа видна в строке состояния
}

static void Display_ScreenNext() {
  Display_Center("Next watering", 12, 1);
  NextWatering n = Schedule_Next();
  if (Pump_Running >= 0) {
    Display_Center("Pump " + String(Pump_Running + 1), 22, 2);
    Display_Center("watering, " + String(Pump_SecondsLeft()) + " s left", 42, 1);
  } else if (!Time_Valid) {
    Display_Center("--:--", 22, 2);
    Display_Center("time not set", 42, 1);
  } else if (!n.valid) {
    Display_Center("--:--", 22, 2);
    Display_Center("no schedule", 42, 1);
  } else {
    char hm[6];
    snprintf(hm, sizeof(hm), "%02d:%02d", n.minute / 60, n.minute % 60);
    Display_Center(hm, 22, 2);
    String when = n.dayOffset == 0 ? "today" : n.dayOffset == 1 ? "tomorrow" : WEEKDAY_SHORT[n.day];
    Display_Center("Pump " + String(n.pump + 1) + ", " + when, 40, 1);
    Display_Center("for " + String(n.durationS) + " s", 49, 1);  // до точек внизу (y 59) остаётся зазор
  }
}

static void Display_ScreenAccessPoint() {
  display.setTextSize(1);
  display.setCursor(0, 13);
  display.print("SSID: ");
  display.print(AP_SSID);
  display.setCursor(0, 23);
  display.print("Pass: ");
  display.print(Ap_Pass);
  display.setCursor(0, 33);
  display.print("IP:   ");
  display.print(AP_IP());
  display.setCursor(0, 43);
  display.print(HOSTNAME ".local");
}

static void Display_ScreenUpdate() {
  Display_Center("Firmware update", 12, 1);
  Display_Center("v" + FW_LatestVersion, 22, 2);
  if (FW_InstallRequested || FW_State == "installing") {
    Display_Center(Pumps_Idle() ? "starting..." : "after watering...", 44, 1);
  } else if (!STA_Connected()) {
    Display_Center("now v" FW_VERSION, 40, 1);
    Display_Center("no Wi-Fi", 49, 1);
  } else if (Button_HoldMs >= BUTTON_TAP_MS) {
    // держат кнопку: обратный отсчёт и заполняющийся прогресс-бар
    unsigned long left = (FW_HOLD_MS - min(Button_HoldMs, (unsigned long)FW_HOLD_MS) + 999) / 1000;
    Display_Center("keep holding " + String(left) + " s", 40, 1);
    display.drawRect(14, 50, 100, 7, SSD1306_WHITE);
    int16_t w = (int32_t)96 * min(Button_HoldMs, (unsigned long)FW_HOLD_MS) / FW_HOLD_MS;
    display.fillRect(16, 52, w, 3, SSD1306_WHITE);
  } else {
    Display_Center(FW_State == "failed" ? "last try failed" : "now v" FW_VERSION, 40, 1);
    Display_Center("hold button " + String(FW_HOLD_MS / 1000) + " s", 49, 1);
  }
}

void Display_Handle() {
  if (!Display_Ok || OTA_InProgress) return;
  static unsigned long lastDraw = 0;
  if (Display_Screen >= Display_ScreenCount()) Display_Screen = 0;  // обновление пропало — экрана больше нет
  unsigned long period = Button_HoldMs >= BUTTON_TAP_MS ? 80 : 500;  // прогресс-бар — плавно
  if (!Display_Dirty && millis() - lastDraw < period) return;
  lastDraw = millis();
  Display_Dirty = false;

  display.clearDisplay();
  switch (Display_Screen) {
    case 0: Display_ScreenTime(); break;
    case 1: Display_ScreenNext(); break;
    case 2: Display_ScreenAccessPoint(); break;
    case 3: Display_ScreenUpdate(); break;
  }
  Display_StatusBar();
  Display_PageDots();
  display.display();
}

// Поворот изменили на панели
void Display_ApplyRotation() {
  if (!Display_Ok) return;
  display.setRotation(Disp_Rotation);
  Display_Dirty = true;
}

void Display_NextScreen() {
  Display_Screen = (Display_Screen + 1) % Display_ScreenCount();  // карусель
  Display_Dirty = true;
}

// ---------------------------------------------------------------------------
// Сенсорная кнопка
// ---------------------------------------------------------------------------
void Button_Start() {
  pinMode(TOUCH_PIN, INPUT);
}

// Обычные экраны: касание листает сразу. Экран обновления: короткое касание листает при отпускании,
// удержание FW_HOLD_MS запускает установку (отпустили раньше — отмена).
void Button_Handle() {
  static bool stable = false, lastRead = false;
  static unsigned long changedAt = 0, pressedAt = 0;
  static bool holdArmed = false;        // касание началось на экране обновления — удержание считается
  static bool startedOnUpdate = false;  // на каком экране началось касание (а не на каком закончилось)
  bool pressed = digitalRead(TOUCH_PIN) == TOUCH_ACTIVE_LEVEL;
  if (pressed != lastRead) { lastRead = pressed; changedAt = millis(); }

  if (pressed != stable && millis() - changedAt >= 30) {
    stable = pressed;
    if (stable) {
      pressedAt = millis();
      startedOnUpdate = Display_OnUpdateScreen();
      holdArmed = startedOnUpdate && STA_Connected() && !FW_InstallRequested && FW_State != "installing";
      if (!startedOnUpdate) Display_NextScreen();  // обычные экраны листаются в момент касания
    } else {
      // Экран обновления листается при отпускании — только если касание на нём и началось.
      // Иначе касание на 3-м экране сразу открывало 4-й, а отпускание тут же уводило на 1-й.
      if (startedOnUpdate && Display_OnUpdateScreen() && millis() - pressedAt < BUTTON_TAP_MS) Display_NextScreen();
      startedOnUpdate = false;
      holdArmed = false;
      Button_HoldMs = 0;  // отпустили раньше 7 с — установка отменена
      Display_Dirty = true;
    }
  }

  if (stable && holdArmed) {
    Button_HoldMs = millis() - pressedAt;
    if (Button_HoldMs >= FW_HOLD_MS) {
      holdArmed = false;
      Button_HoldMs = 0;
      Serial.println("Firmware update: confirmed by button hold");
      FWUpdate_Request();  // установка начнётся из FWUpdate_Handle(), когда помпы не работают
      Display_Dirty = true;
    }
  }
}
