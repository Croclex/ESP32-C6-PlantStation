// Настройки, которые меняются на веб-панели (окно «Настройки») и хранятся в NVS:
// часовой пояс, пароль точки доступа, поворот дисплея, токен Telegram-бота и разрешённый чат.
// Пока их не меняли, действуют значения по умолчанию из config.h / secrets.h.
// (Домашний Wi-Fi хранится отдельно — см. Network.ino.)

#define SETTINGS_NVS_NAMESPACE "plantstation"

String Tz_Posix;          // POSIX TZ, например "<+04>-4" или "CET-1CEST,M3.5.0,M10.5.0/3"
String Ap_Pass;           // пароль точки доступа
uint8_t Disp_Rotation;    // 0 или 2 (180°)
String Tg_Token;          // токен бота; пусто — бот выключен
int64_t Tg_AllowedChat;   // 0 — отвечать всем
bool Ap_ApplyPending = false;  // новый пароль точки — применить из loop() после ответа странице

void Settings_Load() {
  Tz_Posix = TIMEZONE;
  Ap_Pass = AP_PASSWORD;
  Disp_Rotation = DISPLAY_ROTATION;
  Tg_Token = TG_TOKEN;
  Tg_AllowedChat = TG_ALLOWED_CHAT_ID;
  Preferences prefs;
  if (prefs.begin(SETTINGS_NVS_NAMESPACE, true)) {
    if (prefs.isKey("tz")) Tz_Posix = prefs.getString("tz", TIMEZONE);
    if (prefs.isKey("apPass")) Ap_Pass = prefs.getString("apPass", AP_PASSWORD);
    if (prefs.isKey("dispRot")) Disp_Rotation = prefs.getUChar("dispRot", DISPLAY_ROTATION);
    if (prefs.isKey("tgToken")) Tg_Token = prefs.getString("tgToken", "");
    if (prefs.isKey("tgAllow")) Tg_AllowedChat = prefs.getLong64("tgAllow", 0);
    prefs.end();
  }
  if (Disp_Rotation != 0 && Disp_Rotation != 2) Disp_Rotation = DISPLAY_ROTATION;
}

static bool Settings_Open(Preferences& prefs) {
  if (prefs.begin(SETTINGS_NVS_NAMESPACE, false)) return true;
  Serial.println("Settings: NVS open FAILED");
  return false;
}

// Часовой пояс: сразу меняет местное время. В DS3231 хранится местное время — перезаписываем его.
bool Settings_SetTimezone(const String& tz) {
  if (tz.length() == 0 || tz.length() > 48) return false;
  Preferences prefs;
  if (!Settings_Open(prefs)) return false;
  prefs.putString("tz", tz);
  prefs.end();
  Tz_Posix = tz;
  Time_ApplyTimezone();
  Serial.println("Timezone: " + tz);
  return true;
}

// Пароль точки доступа: 8–63 символа. Точка перезапускается из loop() через полсекунды,
// чтобы ответ странице успел уйти, — подключённые устройства при этом отключатся.
bool Settings_SetApPassword(const String& pass) {
  if (pass.length() < 8 || pass.length() > 63) return false;
  Preferences prefs;
  if (!Settings_Open(prefs)) return false;
  prefs.putString("apPass", pass);
  prefs.end();
  Ap_Pass = pass;
  Ap_ApplyPending = true;
  Serial.println("AP password changed");
  return true;
}

bool Settings_SetRotation(uint8_t rot) {
  if (rot != 0 && rot != 2) return false;
  Preferences prefs;
  if (!Settings_Open(prefs)) return false;
  prefs.putUChar("dispRot", rot);
  prefs.end();
  Disp_Rotation = rot;
  Display_ApplyRotation();
  return true;
}

// Токен (пустой — выключить бота) и разрешённый чат. Задача бота подхватит их сама.
bool Settings_SetTelegram(const String& token, int64_t allowedChat) {
  Preferences prefs;
  if (!Settings_Open(prefs)) return false;
  prefs.putString("tgToken", token);
  prefs.putLong64("tgAllow", allowedChat);
  prefs.end();
  if (!TG_CfgMutex) TG_CfgMutex = xSemaphoreCreateMutex();
  xSemaphoreTake(TG_CfgMutex, portMAX_DELAY);  // значения читает задача бота
  Tg_Token = token;
  Tg_AllowedChat = allowedChat;
  xSemaphoreGive(TG_CfgMutex);
  TGBot_ApplySettings();
  Serial.println(token.length() ? "Telegram settings changed" : "Telegram bot disabled");
  return true;
}
