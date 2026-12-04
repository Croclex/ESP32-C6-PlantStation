// HTTP-сервер контрольной панели.
//   GET  /               — HTML-страница (web_page.h)
//   GET  /api/state      — время, ближайший полив, работающая помпа, сеть
//   GET  /api/schedule   — расписание из NVS
//   POST /api/schedule   — сохранить расписание; в ответ — расписание, заново прочитанное из NVS
//   POST /api/time       — выставить часы (UTC-секунды из браузера), если время неизвестно
//   POST /api/fw/install — установить найденную на GitHub прошивку (см. FW_Update.ino)
//   GET  /api/settings   — настройки (без секретов: токен и пароль точки не отдаются)
//   POST /api/settings   — изменить: tz, apPass, rot, tgToken (+ tgChat), tgChat, tgOff=1
//   GET  /api/wifi/scan  — сети вокруг (?start=1 запускает поиск, дальше опрос до готовности)
//   POST /api/wifi       — сохранить домашнюю сеть (форма: ssid, pass; пустой pass — открытая сеть)
//                          или forget=1 — забыть сеть (контроллер остаётся только точкой доступа)
//
// Формат тела POST /api/schedule (простой текст, без JSON-библиотек), по строке на помпу,
// 7 полей через "|" (пн … вс), в каждом — поливы через запятую: <минуты_от_полуночи>:<секунды>
//   пример: 540:10,900:15||540:20||||1200:5
//   (пн 09:00 на 10 с и 15:00 на 15 с, ср 09:00 на 20 с, вс 20:00 на 5 с)
//
// В JSON-ответе days — 7 массивов пар [минуты, секунды].

#include "web_page.h"

WebServer Server(80);

static String ScheduleToJson() {
  String s;
  s.reserve(2048);
  s += F("{\"maxPerDay\":");
  s += MAX_TIMES_PER_DAY;
  s += F(",\"maxDuration\":");
  s += PUMP_MAX_DURATION_S;
  s += F(",\"defDuration\":");
  s += PUMP_DEFAULT_DURATION_S;
  s += F(",\"pumps\":[");
  for (uint8_t p = 0; p < PUMP_COUNT; p++) {
    if (p) s += ',';
    s += F("{\"days\":[");
    for (uint8_t d = 0; d < DAYS_IN_WEEK; d++) {
      if (d) s += ',';
      s += '[';
      for (uint8_t i = 0; i < Schedule[p].count[d]; i++) {
        if (i) s += ',';
        s += '[';
        s += Schedule[p].times[d][i].minute;
        s += ',';
        s += Schedule[p].times[d][i].durationS;
        s += ']';
      }
      s += ']';
    }
    s += F("]}");
  }
  s += F("]}");
  return s;
}

static String JsonEscape(const String& in) {
  String out;
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if ((uint8_t)c >= 0x20) out += c;
  }
  return out;
}

static void SendNoCache(int code, const char* type, const String& body) {
  Server.sendHeader("Cache-Control", "no-store");
  Server.send(code, type, body);
}

static void HandleRoot() {
  Server.sendHeader("Cache-Control", "no-cache");
  Server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
}

static void HandleState() {
  struct tm t;
  bool valid = Time_Now(t);
  NextWatering next = Schedule_Next();

  String s;
  s.reserve(320);
  s += F("{\"timeValid\":");
  s += valid ? F("true") : F("false");
  if (valid) {
    // местное время контроллера строкой — браузер показывает его как есть
    char buf[24];
    strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &t);
    s += F(",\"local\":\"");
    s += buf;
    s += '"';
  }
  s += F(",\"next\":");
  if (next.valid) {
    s += F("{\"pump\":");
    s += next.pump + 1;
    s += F(",\"minute\":");
    s += next.minute;
    s += F(",\"day\":");
    s += next.day;
    s += F(",\"dayOffset\":");
    s += next.dayOffset;
    s += F(",\"dur\":");
    s += next.durationS;
    s += '}';
  } else {
    s += F("null");
  }
  s += F(",\"running\":");
  s += Pump_Running >= 0 ? Pump_Running + 1 : 0;
  s += F(",\"left\":");
  s += Pump_SecondsLeft();
  s += F(",\"ap\":{\"ssid\":\"");
  s += JsonEscape(AP_SSID);
  s += F("\",\"ip\":\"");
  s += AP_IP();
  s += F("\"},\"sta\":\"");
  s += STA_IP();
  s += F("\",\"wifi\":{\"ssid\":\"");
  s += JsonEscape(Sta_Ssid);
  s += F("\",\"st\":\"");
  s += Wifi_StateCode();
  s += F("\",\"conn\":");
  s += STA_Connected() ? F("true") : F("false");
  s += F(",\"rssi\":");
  s += STA_Connected() ? WiFi.RSSI() : 0;
  s += F(",\"panel\":");
  s += Sta_FromNvs ? F("true") : F("false");
  s += F("},\"tg\":{\"st\":");
  s += TG_Status;
  s += F(",\"bot\":\"");
  s += JsonEscape(String(TG_BotName));
  s += F("\"},\"fw\":{\"v\":\"" FW_VERSION "\",\"new\":\"");
  s += JsonEscape(FW_LatestVersion);
  s += F("\",\"st\":\"");
  s += FW_State;
  s += F("\"},\"bat\":{\"on\":");
  s += Bat_Present ? F("true") : F("false");
  s += F(",\"p\":");
  s += Bat_Percent;
  s += F(",\"chg\":");
  s += Bat_Charging ? F("true") : F("false");
  s += F(",\"usb\":");
  s += Bat_Usb ? F("true") : F("false");
  s += F(",\"mv\":");
  s += Bat_Mv;
  s += F("}}");
  SendNoCache(200, "application/json", s);
}

static void HandleGetSchedule() {
  SendNoCache(200, "application/json", ScheduleToJson());
}

// Разбор текстового расписания во временный буфер; при ошибке старое не трогаем
static bool ParseSchedule(const String& body, PumpSchedule* out) {
  memset(out, 0, sizeof(PumpSchedule) * PUMP_COUNT);
  int pos = 0;
  for (uint8_t p = 0; p < PUMP_COUNT; p++) {
    int eol = body.indexOf('\n', pos);
    if (eol < 0) eol = body.length();
    if (pos > (int)body.length()) return false;
    String line = body.substring(pos, eol);
    line.trim();
    pos = eol + 1;

    int start = 0;
    for (uint8_t d = 0; d < DAYS_IN_WEEK; d++) {
      int end = line.indexOf('|', start);
      if (end < 0) {
        if (d != DAYS_IN_WEEK - 1) return false;
        end = line.length();
      }
      String field = line.substring(start, end);
      start = end + 1;
      int fpos = 0;
      while (fpos < (int)field.length()) {
        int comma = field.indexOf(',', fpos);
        if (comma < 0) comma = field.length();
        String item = field.substring(fpos, comma);
        fpos = comma + 1;
        item.trim();
        if (item.length() == 0) continue;
        int colon = item.indexOf(':');
        if (colon <= 0) return false;
        String mStr = item.substring(0, colon);
        long m = mStr.toInt();
        long dur = item.substring(colon + 1).toInt();
        if (m < 0 || m >= 1440 || (m == 0 && mStr != "0")) return false;
        if (dur < 1 || dur > PUMP_MAX_DURATION_S) return false;
        if (out[p].count[d] >= MAX_TIMES_PER_DAY) return false;
        out[p].times[d][out[p].count[d]++] = { (uint16_t)m, (uint16_t)dur };
      }
    }
    Schedule_Normalize(out[p]);
  }
  return true;
}

static void HandlePostSchedule() {
  if (!Server.hasArg("plain")) { SendNoCache(400, "text/plain", "empty body"); return; }
  PumpSchedule* parsed = new PumpSchedule[PUMP_COUNT];
  bool ok = ParseSchedule(Server.arg("plain"), parsed);
  if (ok) ok = Schedule_Save(parsed);
  delete[] parsed;
  if (!ok) { SendNoCache(400, "text/plain", "invalid schedule or NVS error"); return; }

  Schedule_Load();  // в ответ — именно то, что теперь лежит в энергонезависимой памяти
  SendNoCache(200, "application/json", ScheduleToJson());
}

static void HandlePostTime() {
  long long epoch = atoll(Server.arg("plain").c_str());
  if (epoch < 1704067200LL) { SendNoCache(400, "text/plain", "bad time"); return; }  // < 2024
  if (Time_Valid) { SendNoCache(200, "text/plain", "already set"); return; }
  Time_SetEpoch((time_t)epoch);
  SendNoCache(200, "text/plain", "ok");
}

// Поиск сетей идёт в фоне (несколько секунд), страница опрашивает результат
static void HandleWifiScan() {
  if (Server.hasArg("start")) {
    if (Wifi_StartScan()) SendNoCache(200, "application/json", "{\"scanning\":true}");  // асинхронно
    else SendNoCache(200, "application/json", "{\"nets\":[],\"error\":true}");
    return;
  }
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) { SendNoCache(200, "application/json", "{\"scanning\":true}"); return; }
  if (n < 0) { SendNoCache(200, "application/json", "{\"nets\":[],\"error\":true}"); return; }

  // одна запись на имя сети (самый сильный сигнал), по убыванию сигнала, без скрытых
  String s = F("{\"nets\":[");
  bool used[64] = { false };
  int count = min(n, 64), added = 0;
  for (int k = 0; k < count && added < 20; k++) {
    int best = -1;
    for (int i = 0; i < count; i++)
      if (!used[i] && (best < 0 || WiFi.RSSI(i) > WiFi.RSSI(best))) best = i;
    if (best < 0) break;
    used[best] = true;
    String name = WiFi.SSID(best);
    if (name.length() == 0) continue;
    bool dup = false;
    for (int i = 0; i < count && !dup; i++)
      if (used[i] && i != best && WiFi.SSID(i) == name && WiFi.RSSI(i) >= WiFi.RSSI(best)) dup = true;
    if (dup) continue;
    if (added++) s += ',';
    s += F("{\"s\":\"");
    s += JsonEscape(name);
    s += F("\",\"r\":");
    s += WiFi.RSSI(best);
    s += F(",\"l\":");
    s += WiFi.encryptionType(best) == WIFI_AUTH_OPEN ? 0 : 1;
    s += '}';
  }
  s += F("]}");
  WiFi.scanDelete();
  SendNoCache(200, "application/json", s);
}

static void HandleWifiSave() {
  if (Server.hasArg("forget")) {
    if (Wifi_SaveCredentials("", "")) SendNoCache(200, "text/plain", "ok");
    else SendNoCache(500, "text/plain", "NVS error");
    return;
  }
  String ssid = Server.arg("ssid");
  String pass = Server.arg("pass");
  ssid.trim();
  if (ssid.length() == 0 || ssid.length() > 32 || pass.length() > 63 || (pass.length() > 0 && pass.length() < 8)) {
    SendNoCache(400, "text/plain", "bad ssid or password");
    return;
  }
  if (!Wifi_SaveCredentials(ssid, pass)) { SendNoCache(500, "text/plain", "NVS error"); return; }
  SendNoCache(200, "text/plain", "ok");
}

static String SettingsToJson() {
  String s = F("{\"tz\":\"");
  s += JsonEscape(Tz_Posix);
  s += F("\",\"rot\":");
  s += Disp_Rotation;
  s += F(",\"ap\":{\"ssid\":\"");
  s += JsonEscape(AP_SSID);
  s += F("\"},\"tg\":{\"token\":");
  s += Tg_Token.length() ? F("true") : F("false");
  s += F(",\"chat\":\"");
  s += String((long long)Tg_AllowedChat);
  s += F("\",\"st\":");
  s += TG_Status;
  s += F(",\"bot\":\"");
  s += JsonEscape(String(TG_BotName));
  s += F("\"}}");
  return s;
}

static void HandleGetSettings() {
  SendNoCache(200, "application/json", SettingsToJson());
}

// Меняет только переданные поля. В ответ — актуальные настройки.
static void HandlePostSettings() {
  bool ok = true;
  String err;
  if (Server.hasArg("tz")) {
    String tz = Server.arg("tz");
    tz.trim();
    if (!Settings_SetTimezone(tz)) { ok = false; err = "bad timezone"; }
  }
  if (ok && Server.hasArg("rot")) {
    if (!Settings_SetRotation((uint8_t)Server.arg("rot").toInt())) { ok = false; err = "bad rotation"; }
  }
  if (ok && Server.hasArg("apPass")) {
    if (!Settings_SetApPassword(Server.arg("apPass"))) { ok = false; err = "AP password: 8-63 characters"; }
  }
  if (ok && (Server.hasArg("tgToken") || Server.hasArg("tgChat") || Server.hasArg("tgOff"))) {
    String token = Server.hasArg("tgOff") ? String("") : Server.arg("tgToken");
    token.trim();
    if (!Server.hasArg("tgOff") && token.length() == 0) token = Tg_Token;  // поле пустое — токен не меняем
    String chatStr = Server.arg("tgChat");
    chatStr.trim();
    int64_t chat = Server.hasArg("tgChat") ? (int64_t)strtoll(chatStr.c_str(), nullptr, 10) : Tg_AllowedChat;
    bool tokenOk = token.length() == 0 || (token.indexOf(':') > 0 && token.length() >= 30 && token.length() <= 64);
    if (!tokenOk) { ok = false; err = "bad token"; }
    else if (!Settings_SetTelegram(token, chat)) { ok = false; err = "NVS error"; }
  }
  if (!ok) { SendNoCache(400, "text/plain", err); return; }
  SendNoCache(200, "application/json", SettingsToJson());
}

static void HandleFwInstall() {
  if (FWUpdate_Request()) SendNoCache(200, "text/plain", "installing");
  else SendNoCache(409, "text/plain", FW_State == "installing" ? "already installing" : "no update");
}

void WebPanel_Start() {
  Server.on("/", HTTP_GET, HandleRoot);
  Server.on("/api/state", HTTP_GET, HandleState);
  Server.on("/api/schedule", HTTP_GET, HandleGetSchedule);
  Server.on("/api/schedule", HTTP_POST, HandlePostSchedule);
  Server.on("/api/time", HTTP_POST, HandlePostTime);
  Server.on("/api/fw/install", HTTP_POST, HandleFwInstall);
  Server.on("/api/wifi/scan", HTTP_GET, HandleWifiScan);
  Server.on("/api/wifi", HTTP_POST, HandleWifiSave);
  Server.on("/api/settings", HTTP_GET, HandleGetSettings);
  Server.on("/api/settings", HTTP_POST, HandlePostSettings);
  Server.onNotFound([]() {  // любые другие адреса ведут на панель
    Server.sendHeader("Location", "/");
    Server.send(302, "text/plain", "");
  });
  Server.begin();
  Serial.println("Web panel: http://" HOSTNAME ".local/");
}

void WebPanel_Handle() {
  Server.handleClient();
}
