// Telegram-бот (Bot API через HTTPS, ArduinoJson 6.x). Работает, когда есть подключение к домашней сети.
// Свой небольшой клиент вместо библиотеки CTBot: она проверяет сервер по зашитому сертификату, который
// Telegram сменил, — и соединение не устанавливалось. Здесь сертификат проверяется встроенным набором
// корневых сертификатов ESP32 (как и при обновлении с GitHub), поэтому смена цепочки у Telegram не страшна.
// Команды:
//   /start, /help — список команд
//   /status       — время, ближайший полив, работающая помпа, сеть
//   /schedule     — расписание всех помп (или /schedule 3 — только помпы 3)
//   /version      — версия прошивки и наличие новой на GitHub
//   /update       — установить новую прошивку
// Уведомления (новая прошивка и т.п.) уходят в чат, который последним писал боту (запоминается во флеше).
// Если в secrets.h задан TG_ALLOWED_CHAT_ID, бот отвечает только этому чату.
//
// Запросы к Telegram блокируют loop() на время TLS-соединения, поэтому бот молчит,
// пока работает помпа (иначе полив затянулся бы на эти секунды).

#define TG_NVS_NAMESPACE "plantstation"

bool TG_Bot_Connected = false;
int64_t TG_LastUpdateId = 0;  // последнее обработанное сообщение (getUpdates offset)
int64_t TG_NotifyChat = 0;  // 0 — боту ещё никто не писал
String TG_Outbox = "";      // уведомления, ждущие отправки

const unsigned long TG_POLL_PERIOD = 3000UL;    // опрос новых сообщений
const unsigned long TG_RETRY_PERIOD = 30000UL;  // повтор подключения при ошибке

const char* const TG_DAYS[7] = { "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс" };

static bool TG_Configured() { return strlen(TG_TOKEN) > 0; }

static String TG_Hm(uint16_t minute) {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02u:%02u", minute / 60, minute % 60);
  return String(buf);
}

String TGBot_StatusText() {
  String s = "🌱 PlantStation · " + Time_Format("%H:%M %d.%m.%Y") + "\n";
  if (Pump_Running >= 0)
    s += "💧 Сейчас поливает помпа " + String(Pump_Running + 1) + ", осталось " + String(Pump_SecondsLeft()) + " с\n";
  NextWatering n = Schedule_Next();
  if (!Time_Valid) s += "Время не установлено — полив по расписанию не работает\n";
  else if (!n.valid) s += "Расписание пустое\n";
  else {
    String when = n.dayOffset == 0 ? "сегодня" : n.dayOffset == 1 ? "завтра" : TG_DAYS[n.day];
    s += "Следующий полив: помпа " + String(n.pump + 1) + ", " + when + " в " + TG_Hm(n.minute) +
         ", " + String(n.durationS) + " с\n";
  }
  s += "Точка доступа: " AP_SSID " (" + AP_IP() + ")\n";
  s += "Домашняя сеть: " + STA_IP() + "\n";
  s += "Прошивка v" FW_VERSION;
  return s;
}

// Расписание одной помпы одной строкой-блоком; пустая строка — расписания нет
static String TG_PumpSchedule(uint8_t p) {
  String s;
  for (uint8_t d = 0; d < DAYS_IN_WEEK; d++) {
    if (Schedule[p].count[d] == 0) continue;
    s += "  " + String(TG_DAYS[d]) + ": ";
    for (uint8_t i = 0; i < Schedule[p].count[d]; i++) {
      if (i) s += ", ";
      s += TG_Hm(Schedule[p].times[d][i].minute) + " (" + String(Schedule[p].times[d][i].durationS) + " с)";
    }
    s += "\n";
  }
  return s;
}

String TGBot_ScheduleText(int onlyPump) {  // onlyPump: 0 — все, 1..PUMP_COUNT — одна
  String s;
  for (uint8_t p = 0; p < PUMP_COUNT; p++) {
    if (onlyPump && p != onlyPump - 1) continue;
    String body = TG_PumpSchedule(p);
    if (body.length() == 0 && !onlyPump) continue;
    s += "Помпа " + String(p + 1) + ":\n" + (body.length() ? body : String("  расписания нет\n"));
  }
  if (s.length() == 0) s = "Расписание пустое. Настройте его на http://" HOSTNAME ".local";
  return s;
}

static void TGBot_LoadChat() {
  static bool loaded = false;
  if (loaded) return;
  loaded = true;
  Preferences prefs;
  if (prefs.begin(TG_NVS_NAMESPACE, true)) {
    TG_NotifyChat = prefs.getLong64("tgChat", 0);
    prefs.end();
  }
  if (TG_ALLOWED_CHAT_ID != 0) TG_NotifyChat = TG_ALLOWED_CHAT_ID;
}

// Поставить уведомление в очередь: уйдёт, как только бот будет на связи
void TGBot_Notify(const String& text) {
  if (!TG_Configured()) return;
  if (TG_Outbox.length()) TG_Outbox += "\n\n";
  TG_Outbox += text;
}

// ---------------------------------------------------------------------------
// Bot API: запрос POST https://api.telegram.org/bot<TOKEN>/<method> с JSON-телом.
// Возвращает HTTP-код (200 — успех, 401 — неверный токен, <0 — нет соединения), ответ — в body.
// ---------------------------------------------------------------------------
static int TG_Request(const char* method, const String& json, String& body) {
  static NetworkClientSecure client;
  static bool clientReady = false;
  if (!clientReady) {
    client.useBuiltinCACertBundle();
    clientReady = true;
  }
  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(true);  // соединение с сервером переиспользуется между опросами — меньше TLS-рукопожатий
  if (!http.begin(client, String("https://api.telegram.org/bot") + TG_TOKEN + "/" + method)) return -1;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  body = code > 0 ? http.getString() : String();
  http.end();
  return code;
}

static bool TG_SendMessage(int64_t chat, const String& text) {
  DynamicJsonDocument doc(text.length() + 128);  // ArduinoJson экранирует кавычки и переводы строк в тексте
  doc["chat_id"] = chat;
  doc["text"] = text;
  String json, body;
  serializeJson(doc, json);
  int code = TG_Request("sendMessage", json, body);
  if (code != 200) Serial.printf("Telegram sendMessage: HTTP %d\n", code);
  return code == 200;
}

// Следующее непрочитанное сообщение. false — сообщений нет или ошибка (тогда TG_Bot_Connected = false)
static bool TG_GetMessage(int64_t& chat, String& text) {
  String body;
  int code = TG_Request("getUpdates",
                        "{\"offset\":" + String((long long)(TG_LastUpdateId + 1)) +
                          ",\"limit\":1,\"timeout\":0,\"allowed_updates\":[\"message\"]}", body);
  if (code != 200) {
    Serial.printf("Telegram getUpdates: HTTP %d\n", code);
    TG_Bot_Connected = false;
    return false;
  }
  StaticJsonDocument<128> filter;
  filter["result"][0]["update_id"] = true;
  filter["result"][0]["message"]["chat"]["id"] = true;
  filter["result"][0]["message"]["text"] = true;
  DynamicJsonDocument doc(2048);
  if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) return false;
  JsonObject u = doc["result"][0];
  if (u.isNull()) return false;
  TG_LastUpdateId = u["update_id"].as<long long>();
  chat = u["message"]["chat"]["id"].as<long long>();
  text = u["message"]["text"] | "";
  return text.length() > 0;  // фото, стикеры и т.п. пропускаем
}

// Проверка токена и связи. Заодно пропускает сообщения, пришедшие пока контроллер был выключен,
// чтобы после перезагрузки не выполнить заново старую команду (например, /update).
static bool TG_Connect() {
  String body;
  int code = TG_Request("getMe", "{}", body);
  if (code == 401 || code == 404) {
    Serial.println("Telegram: неверный токен TG_TOKEN в secrets.h, retry in 30 s");
    return false;
  }
  if (code != 200) {
    Serial.printf("Can't reach Telegram (HTTP %d), retry in 30 s\n", code);
    return false;
  }
  if (TG_Request("getUpdates", "{\"offset\":-1,\"limit\":1,\"timeout\":0}", body) == 200) {
    StaticJsonDocument<64> filter;
    filter["result"][0]["update_id"] = true;
    StaticJsonDocument<256> doc;
    if (!deserializeJson(doc, body, DeserializationOption::Filter(filter)) && !doc["result"][0].isNull())
      TG_LastUpdateId = doc["result"][0]["update_id"].as<long long>();
  }
  Serial.println("Telegram bot connected");
  return true;
}

// Отправить очередь сейчас (если бот на связи и чат известен)
void TGBot_Flush() {
  TGBot_LoadChat();
  if (!TG_Bot_Connected || TG_NotifyChat == 0 || TG_Outbox.length() == 0) return;
  if (TG_SendMessage(TG_NotifyChat, TG_Outbox)) TG_Outbox = "";
}

void TGBot_Handle() {
  static unsigned long lastAction = 0;
  if (!TG_Configured() || !STA_Connected() || !Pumps_Idle()) return;

  unsigned long period = TG_Bot_Connected ? TG_POLL_PERIOD : TG_RETRY_PERIOD;
  if (lastAction != 0 && millis() - lastAction < period) return;
  lastAction = millis();

  if (!TG_Bot_Connected) {
    TG_Bot_Connected = TG_Connect();
    return;
  }

  TGBot_ReadMessages();
  TGBot_Flush();
}

String TGBot_VersionText() {
  String s = "Прошивка PlantStation v" FW_VERSION;
  if (FW_LatestVersion.length()) s += "\nДоступна v" + FW_LatestVersion + " — /update, чтобы установить";
  else s += "\nЭто последняя версия";
  return s;
}

void TGBot_ReadMessages() {
  int64_t chat;
  String text;
  if (!TG_GetMessage(chat, text)) return;

  if (TG_ALLOWED_CHAT_ID != 0 && chat != TG_ALLOWED_CHAT_ID) {
    Serial.printf("Telegram: ignored message from chat %lld\n", (long long)chat);
    return;
  }

  // запоминаем, кому слать уведомления
  TGBot_LoadChat();
  if (chat != TG_NotifyChat) {
    TG_NotifyChat = chat;
    Preferences prefs;
    if (prefs.begin(TG_NVS_NAMESPACE, false)) {
      prefs.putLong64("tgChat", TG_NotifyChat);
      prefs.end();
    }
  }

  text.trim();
  String reply;
  if (text == "/status" || text.equalsIgnoreCase("Status")) {
    reply = TGBot_StatusText();
  } else if (text.startsWith("/schedule")) {
    int p = text.substring(9).toInt();
    if (p < 0 || p > PUMP_COUNT) p = 0;
    reply = TGBot_ScheduleText(p);
  } else if (text == "/start" || text == "/help") {
    reply = "Привет! Я PlantStation 🌱\n"
            "/status — время и ближайший полив\n"
            "/schedule — расписание всех помп (/schedule 3 — только третьей)\n"
            "/version — версия прошивки\n"
            "/update — установить новую прошивку";
  } else if (text == "/version") {
    FWUpdate_Check();  // свежая информация с GitHub
    reply = TGBot_VersionText();
  } else if (text == "/update") {
    if (FW_LatestVersion.length() == 0) FWUpdate_Check();
    if (FWUpdate_Request()) reply = "";  // ответит сама установка: «⏳ Устанавливаю…»
    else if (FW_State == "installing") reply = "Установка уже идёт";
    else reply = "Новой прошивки нет, установлена последняя: v" FW_VERSION;
  } else {
    reply = "Не знаю такой команды. /help — список команд";
  }
  if (reply.length()) TG_SendMessage(chat, reply);
}
