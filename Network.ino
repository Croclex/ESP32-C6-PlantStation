// Wi-Fi: собственная точка доступа (всегда) + подключение к домашней сети (если задана).
// mDNS (plantstation.local), DNS-ответ для того же имени в AP и OTA из Arduino IDE.

// Данные домашней сети вводятся на веб-панели (значок Wi-Fi в шапке) и хранятся в NVS.
// Пока их там нет, используются STA_SSID / STA_PASSWORD из secrets.h. «Забыть сеть» сохраняет
// пустое имя — тогда контроллер работает только как точка доступа (secrets.h уже не используется).
#define WIFI_NVS_NAMESPACE "plantstation"

DNSServer DnsServer;
bool OTA_InProgress = false;
bool STA_WasConnected = false;
String Sta_Ssid, Sta_Pass;
bool Sta_FromNvs = false;          // данные взяты из NVS (введены на панели), а не из secrets.h
bool Wifi_ApplyPending = false;    // новые данные сохранены — переподключиться из loop()
unsigned long Wifi_ScanPausedAt = 0;  // когда остановили попытки подключения ради поиска (0 — не останавливали)
volatile uint8_t Sta_FailReason = 0;  // почему не подключились: 0 — нет данных, 1 — сеть не найдена, 2 — неверный пароль

// Состояние для веб-панели: "ok" | "connecting" | "nossid" | "fail" | "none"
const char* Wifi_StateCode() {
  if (!STA_Configured()) return "none";
  if (WiFi.status() == WL_CONNECTED) return "ok";
  if (Sta_FailReason == 1) return "nossid";
  if (Sta_FailReason == 2) return "fail";
  return "connecting";
}

static void Wifi_OnEvent(arduino_event_id_t event, arduino_event_info_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) Sta_FailReason = 0;
  if (event != ARDUINO_EVENT_WIFI_STA_DISCONNECTED) return;
  uint8_t r = info.wifi_sta_disconnected.reason;
  if (r == WIFI_REASON_NO_AP_FOUND || r == WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY) Sta_FailReason = 1;
  else if (r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_AUTH_EXPIRE || r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
           r == WIFI_REASON_HANDSHAKE_TIMEOUT) Sta_FailReason = 2;
}

bool STA_Configured() { return Sta_Ssid.length() > 0; }
bool STA_Connected() { return STA_Configured() && WiFi.status() == WL_CONNECTED; }
String AP_IP() { return WiFi.softAPIP().toString(); }
String STA_IP() { return STA_Connected() ? WiFi.localIP().toString() : String(""); }

static void Wifi_LoadCredentials() {
  Sta_Ssid = STA_SSID;
  Sta_Pass = STA_PASSWORD;
  Sta_FromNvs = false;
  Preferences prefs;
  if (prefs.begin(WIFI_NVS_NAMESPACE, true)) {
    if (prefs.isKey("staSsid")) {
      Sta_Ssid = prefs.getString("staSsid", "");
      Sta_Pass = prefs.getString("staPass", "");
      Sta_FromNvs = true;
    }
    prefs.end();
  }
}

// Сохранить данные домашней сети (пустой пароль — открытая сеть, пустое имя — забыть сеть).
// Переподключение — из loop(),
// чтобы HTTP-ответ успел уйти: при подключении к роутеру точка доступа может сменить канал.
bool Wifi_SaveCredentials(const String& ssid, const String& pass) {
  Preferences prefs;
  if (!prefs.begin(WIFI_NVS_NAMESPACE, false)) return false;
  prefs.putString("staSsid", ssid);
  prefs.putString("staPass", pass);
  bool ok = prefs.isKey("staSsid") && prefs.getString("staSsid", "") == ssid;
  prefs.end();
  if (!ok) return false;
  Sta_Ssid = ssid;
  Sta_Pass = pass;
  Sta_FromNvs = true;
  Wifi_ApplyPending = true;
  Serial.println(ssid.length() ? "Home Wi-Fi saved: \"" + ssid + "\"" : String("Home Wi-Fi forgotten"));
  return true;
}

static void Wifi_ApplyCredentials() {
  Wifi_ScanPausedAt = 0;
  WiFi.disconnect();
  Sta_FailReason = 0;
  STA_WasConnected = false;
  if (STA_Configured()) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);  // после смены режима — снова без энергосбережения (см. Network_Start)
    WiFi.setAutoReconnect(true);
    WiFi.begin(Sta_Ssid.c_str(), Sta_Pass.c_str());
  } else {
    WiFi.mode(WIFI_AP);
  }
}

void Network_Start() {
  Wifi_LoadCredentials();
  WiFi.onEvent(Wifi_OnEvent);
  WiFi.persistent(false);
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(STA_Configured() ? WIFI_AP_STA : WIFI_AP);
  // Энергосбережение радио выключено. По умолчанию ядро включает его (WIFI_PS_MIN_MODEM): радио дремлет
  // между маяками роутера, ответы приходят с задержками в сотни миллисекунд, а длинные загрузки
  // (прошивка с GitHub) рвутся. Контроллер питается от сети, экономить незачем.
  WiFi.setSleep(false);
  // IPv6 (локальный адрес fe80::…) — ради быстрого http://plantstation.local. Браузер спрашивает у mDNS сразу
  // IPv4- и IPv6-адрес и ждёт оба ответа; без IPv6 контроллер на второй вопрос молчит, и поиск висит ~5 секунд.
  WiFi.enableIPv6();
  WiFi.softAPenableIPv6();
  WiFi.softAP(AP_SSID, Ap_Pass.c_str());
  Serial.printf("AP \"%s\" started, IP %s\n", AP_SSID, AP_IP().c_str());

  // Ответ на plantstation.local для клиентов точки доступа, не умеющих mDNS
  DnsServer.start(53, String(HOSTNAME) + ".local", WiFi.softAPIP());

  if (STA_Configured()) {
    WiFi.setAutoReconnect(true);
    WiFi.begin(Sta_Ssid.c_str(), Sta_Pass.c_str());  // без ожидания — подключение идёт в фоне
  }

  OTA_Start();  // запускает и mDNS с именем HOSTNAME
  MDNS.addService("http", "tcp", 80);
}

// Поиск сетей. Пока контроллер безуспешно подключается к домашней сети (например, сменили пароль),
// радиомодуль занят попытками и поиск сразу падает. Поэтому на время поиска попытки останавливаем,
// а после — возобновляем. Возвращает false, если поиск не удалось запустить.

bool Wifi_StartScan() {
  if (STA_Configured() && WiFi.status() != WL_CONNECTED) {
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();  // прекратить попытки; точка доступа продолжает работать
    Wifi_ScanPausedAt = millis();
  }
  WiFi.scanDelete();
  if (WiFi.scanNetworks(true) != WIFI_SCAN_FAILED) return true;
  delay(100);  // одна повторная попытка
  return WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
}

void Network_Handle() {
  ArduinoOTA.handle();
  DnsServer.processNextRequest();

  if (Ap_ApplyPending) {  // новый пароль точки доступа — через полсекунды после ответа странице
    static unsigned long apSavedAt = 0;
    if (apSavedAt == 0) apSavedAt = millis();
    if (millis() - apSavedAt >= 500) {
      apSavedAt = 0;
      Ap_ApplyPending = false;
      WiFi.softAP(AP_SSID, Ap_Pass.c_str());
      Serial.println("AP restarted with new password");
    }
  }

  if (Wifi_ApplyPending) {
    static unsigned long savedAt = 0;
    if (savedAt == 0) savedAt = millis();
    if (millis() - savedAt < 500) return;  // дать HTTP-ответу уйти
    savedAt = 0;
    Wifi_ApplyPending = false;
    Wifi_ApplyCredentials();
  }

  if (!STA_Configured()) return;

  // Поиск закончился (или завис) — возобновляем попытки подключения к домашней сети
  if (Wifi_ScanPausedAt) {
    unsigned long since = millis() - Wifi_ScanPausedAt;
    if ((since > 3000 && WiFi.scanComplete() != WIFI_SCAN_RUNNING) || since > 25000) {
      Wifi_ScanPausedAt = 0;
      WiFi.setAutoReconnect(true);
      WiFi.begin(Sta_Ssid.c_str(), Sta_Pass.c_str());
    }
    return;
  }

  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !STA_WasConnected) {
    Serial.printf("Connected to \"%s\", IP %s\n", Sta_Ssid.c_str(), WiFi.localIP().toString().c_str());
    NTP_Start();  // при каждом (пере)подключении — свежее время из интернета
  }
  if (!connected && STA_WasConnected) Serial.println("Home Wi-Fi lost");
  STA_WasConnected = connected;

  // Страховка, если автопереподключение не справилось
  static unsigned long lastTry = 0;
  if (!connected && millis() - lastTry > STA_RETRY_PERIOD && WiFi.scanComplete() != WIFI_SCAN_RUNNING &&
      !Wifi_ApplyPending) {
    lastTry = millis();
    WiFi.disconnect();
    WiFi.begin(Sta_Ssid.c_str(), Sta_Pass.c_str());
  }
}

void OTA_Start() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);

  ArduinoOTA
    .onStart([]() {
      OTA_InProgress = true;
      Pumps_StopAll();  // никакого полива во время прошивки
      Display_ShowMessage("OTA update", "starting...");
      LED_Installing();
      Serial.println(ArduinoOTA.getCommand() == U_FLASH ? "OTA: sketch" : "OTA: filesystem");
    })
    .onEnd([]() {
      Display_ShowMessage("OTA update", "done, rebooting");
      Serial.println("\nOTA: done");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      static uint8_t lastPct = 255;
      uint8_t pct = total ? (uint8_t)(progress * 100ULL / total) : 0;
      LED_Installing();
      if (pct != lastPct) {
        lastPct = pct;
        Serial.printf("OTA: %u%%\r", pct);
        Display_ShowMessage("OTA update", String(pct) + " %");
      }
    })
    .onError([](ota_error_t error) {
      OTA_InProgress = false;
      const char* msg = error == OTA_AUTH_ERROR      ? "auth failed"
                        : error == OTA_BEGIN_ERROR   ? "begin failed"
                        : error == OTA_CONNECT_ERROR ? "connect failed"
                        : error == OTA_RECEIVE_ERROR ? "receive failed"
                        : error == OTA_END_ERROR     ? "end failed"
                                                     : "unknown error";
      Serial.printf("OTA error: %s\n", msg);
      Display_ShowMessage("OTA error", msg);
    });

  ArduinoOTA.begin();
}
