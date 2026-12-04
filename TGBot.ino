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
// Токен и разрешённый чат задаются на веб-панели (Настройки → Telegram-бот), по умолчанию — из secrets.h.
// Если разрешённый чат задан (не 0), бот отвечает только ему.
//
// Бот работает в отдельной задаче FreeRTOS: HTTPS-запрос к Telegram длится до нескольких секунд,
// и в loop() он подвешивал бы кнопку, дисплей, веб-панель и отсчёт полива. Пока задача ждёт ответа
// сервера, loop() работает дальше. Общие данные: очередь уведомлений — под мьютексом; проверку
// GitHub (/version, /update) задача не делает сама, а просит loop() и ждёт результата.

#define TG_NVS_NAMESPACE "plantstation"

volatile bool TG_Bot_Connected = false;
SemaphoreHandle_t TG_OutboxMutex = nullptr;  // очередь уведомлений пополняет loop(), отправляет задача бота
SemaphoreHandle_t TG_NetMutex = nullptr;     // соединение с Telegram — одно на обе задачи
SemaphoreHandle_t TG_FlushMutex = nullptr;   // отправка очереди — по одному: иначе loop() и задача бота шлют её дважды

static void TG_InitSync() {
  if (!TG_OutboxMutex) TG_OutboxMutex = xSemaphoreCreateMutex();
  if (!TG_NetMutex) TG_NetMutex = xSemaphoreCreateMutex();
  if (!TG_FlushMutex) TG_FlushMutex = xSemaphoreCreateMutex();
}
int64_t TG_LastUpdateId = 0;  // последнее обработанное сообщение (getUpdates offset)
int64_t TG_NotifyChat = 0;  // 0 — боту ещё никто не писал
String TG_Outbox = "";      // уведомления, ждущие отправки

const unsigned long TG_POLL_PERIOD = 300UL;     // пауза между длинными опросами
const int TG_LONG_POLL_S = 10;                  // getUpdates держит запрос до 10 с и отвечает сразу, как придёт сообщение
const unsigned long TG_RETRY_PERIOD = 30000UL;  // повтор подключения при ошибке

const char* const TG_DAYS[7] = { "Пн", "Вт", "Ср", "Чт", "Пт", "Сб", "Вс" };

// Токен и чат, с которыми работает задача бота. Веб-панель меняет Tg_Token/Tg_AllowedChat (Settings.ino)
// под TG_CfgMutex и поднимает TG_CfgChanged — задача сама забирает новые значения перед запросом.
SemaphoreHandle_t TG_CfgMutex = nullptr;
volatile bool TG_CfgChanged = false;
volatile bool TG_HasToken = false;
String TG_ActiveToken;
int64_t TG_ActiveAllowed = 0;
// Состояние для веб-панели: 0 — выключен, 1 — подключается, 2 — на связи, 3 — неверный токен, 4 — нет связи
volatile uint8_t TG_Status = 0;
char TG_BotName[40] = "";

static bool TG_Configured() { return TG_HasToken; }

// Вызывается из Settings_SetTelegram (loop) после сохранения нового токена/чата
void TGBot_ApplySettings() {
  if (!TG_CfgMutex) TG_CfgMutex = xSemaphoreCreateMutex();
  xSemaphoreTake(TG_CfgMutex, portMAX_DELAY);
  TG_CfgChanged = true;
  xSemaphoreGive(TG_CfgMutex);
  TG_HasToken = Tg_Token.length() > 0;
  TG_Status = TG_HasToken ? 1 : 0;
  TG_BotName[0] = 0;
}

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
  String bat = Battery_StatusText();
  if (bat.length()) s += bat + "\n";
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
  if (Tg_AllowedChat != 0) TG_NotifyChat = Tg_AllowedChat;
}

// Поставить уведомление в очередь: уйдёт, как только бот будет на связи
void TGBot_Notify(const String& text) {
  if (!TG_Configured()) return;
  TG_InitSync();
  xSemaphoreTake(TG_OutboxMutex, portMAX_DELAY);
  if (TG_Outbox.length()) TG_Outbox += "\n\n";
  TG_Outbox += text;
  xSemaphoreGive(TG_OutboxMutex);
}

// ---------------------------------------------------------------------------
// Bot API: запрос POST https://api.telegram.org/bot<TOKEN>/<method> с JSON-телом.
// Возвращает HTTP-код (200 — успех, 401 — неверный токен, <0 — нет соединения), ответ — в body.
// ---------------------------------------------------------------------------
static int TG_Request(const char* method, const String& json, String& body) {
  TG_InitSync();
  xSemaphoreTake(TG_NetMutex, portMAX_DELAY);
  int code = -1;
  {
  static NetworkClientSecure client;
  static bool clientReady = false;
  if (!clientReady) {
    client.useBuiltinCACertBundle();
    clientReady = true;
  }
  HTTPClient http;
  http.setTimeout((TG_LONG_POLL_S + 6) * 1000);  // дольше длинного опроса
  http.setReuse(true);  // соединение с сервером переиспользуется между опросами — меньше TLS-рукопожатий
  if (http.begin(client, String("https://api.telegram.org/bot") + TG_ActiveToken + "/" + method)) {
    http.addHeader("Content-Type", "application/json");
    code = http.POST(json);
    body = code > 0 ? http.getString() : String();
    http.end();
  }
  }
  xSemaphoreGive(TG_NetMutex);
  return code;
}

// Отправить сообщение. true — Telegram его получил (или, скорее всего, получил).
// Ответ «соединение оборвалось» / «не дождались ответа» приходит, когда запрос уже целиком ушёл на сервер:
// сообщение почти наверняка доставлено, и повтор дал бы в чате дубль. Такие отправки считаем удачными.
static bool TG_SendMessage(int64_t chat, const String& text) {
  DynamicJsonDocument doc(text.length() + 128);  // ArduinoJson экранирует кавычки и переводы строк в тексте
  doc["chat_id"] = chat;
  doc["text"] = text;
  String json, body;
  serializeJson(doc, json);
  int code = TG_Request("sendMessage", json, body);
  if (code == 200) return true;
  Serial.printf("Telegram sendMessage: HTTP %d\n", code);
  return code == HTTPC_ERROR_CONNECTION_LOST || code == HTTPC_ERROR_READ_TIMEOUT;
}

// Следующее непрочитанное сообщение. false — сообщений нет или ошибка (тогда TG_Bot_Connected = false)
static bool TG_GetMessage(int64_t& chat, String& text) {
  String body;
  int code = TG_Request("getUpdates",
                        "{\"offset\":" + String((long long)(TG_LastUpdateId + 1)) +
                          ",\"limit\":1,\"timeout\":" + String(TG_LONG_POLL_S) +
                          ",\"allowed_updates\":[\"message\"]}", body);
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
    Serial.println("Telegram: неверный токен, retry in 30 s");
    TG_Status = 3;
    return false;
  }
  if (code != 200) {
    Serial.printf("Can't reach Telegram (HTTP %d), retry in 30 s\n", code);
    TG_Status = 4;
    return false;
  }
  {  // имя бота — для статуса на веб-панели
    StaticJsonDocument<64> filter;
    filter["result"]["username"] = true;
    StaticJsonDocument<256> me;
    if (!deserializeJson(me, body, DeserializationOption::Filter(filter)))
      strlcpy(TG_BotName, me["result"]["username"] | "", sizeof(TG_BotName));
  }
  if (TG_Request("getUpdates", "{\"offset\":-1,\"limit\":1,\"timeout\":0}", body) == 200) {
    StaticJsonDocument<64> filter;
    filter["result"][0]["update_id"] = true;
    StaticJsonDocument<256> doc;
    if (!deserializeJson(doc, body, DeserializationOption::Filter(filter)) && !doc["result"][0].isNull())
      TG_LastUpdateId = doc["result"][0]["update_id"].as<long long>();
  }
  Serial.printf("Telegram bot @%s connected\n", TG_BotName);
  TG_Status = 2;
  return true;
}

// Отправить очередь сейчас (если бот на связи и чат известен). Можно звать из любой задачи.
void TGBot_Flush() {
  TGBot_LoadChat();
  TG_InitSync();
  if (!TG_Bot_Connected || TG_NotifyChat == 0) return;
  // Flush зовут и задача бота, и loop() (перед установкой прошивки). Без этого мьютекса оба
  // успевали скопировать одну и ту же очередь и отправить её дважды.
  xSemaphoreTake(TG_FlushMutex, portMAX_DELAY);
  xSemaphoreTake(TG_OutboxMutex, portMAX_DELAY);
  String text = TG_Outbox;  // копия: пока идёт отправка, loop() может дописать новые уведомления
  xSemaphoreGive(TG_OutboxMutex);
  if (text.length() && TG_SendMessage(TG_NotifyChat, text)) {
    xSemaphoreTake(TG_OutboxMutex, portMAX_DELAY);
    TG_Outbox = TG_Outbox.substring(text.length());  // убрать отправленное, дописанное оставить
    if (TG_Outbox.startsWith("\n\n")) TG_Outbox = TG_Outbox.substring(2);
    xSemaphoreGive(TG_OutboxMutex);
  }
  xSemaphoreGive(TG_FlushMutex);
}

// Задача бота: длинный опрос Telegram (ожидание ответа не грузит процессор и не требует новых
// TLS-рукопожатий каждые несколько секунд), при ошибке — повтор через TG_RETRY_PERIOD
static void TGBot_Task(void*) {
  unsigned long lastAction = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(200));
    if (TG_CfgChanged) {  // на панели сменили токен или чат — переподключаемся с новыми
      xSemaphoreTake(TG_CfgMutex, portMAX_DELAY);
      TG_ActiveToken = Tg_Token;
      TG_ActiveAllowed = Tg_AllowedChat;
      TG_CfgChanged = false;
      xSemaphoreGive(TG_CfgMutex);
      TG_Bot_Connected = false;
      TG_LastUpdateId = 0;
      lastAction = 0;
      if (TG_ActiveAllowed != 0) TG_NotifyChat = TG_ActiveAllowed;
    }
    if (!TG_Configured() || !STA_Connected() || OTA_InProgress) continue;
    unsigned long period = TG_Bot_Connected ? TG_POLL_PERIOD : TG_RETRY_PERIOD;
    if (lastAction != 0 && millis() - lastAction < period) continue;
    lastAction = millis();

    if (!TG_Bot_Connected) {
      if (TG_Status != 3 && TG_Status != 4) TG_Status = 1;
      TG_Bot_Connected = TG_Connect();
      continue;
    }
    TGBot_ReadMessages();
    TGBot_Flush();
  }
}

// Запуск задачи бота (из setup). Стек побольше — TLS-рукопожатие требовательно к памяти.
// Приоритет 0 (ниже loop() с приоритетом 1): бот получает процессор только в паузах loop(),
// поэтому даже тяжёлое TLS-рукопожатие не задерживает кнопку и дисплей.
void TGBot_Start() {
  TG_InitSync();
  if (!TG_CfgMutex) TG_CfgMutex = xSemaphoreCreateMutex();
  TG_ActiveToken = Tg_Token;
  TG_ActiveAllowed = Tg_AllowedChat;
  TG_HasToken = Tg_Token.length() > 0;
  TG_Status = TG_HasToken ? 1 : 0;
  xTaskCreate(TGBot_Task, "tgbot", 16384, nullptr, tskIDLE_PRIORITY, nullptr);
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

  if (TG_ActiveAllowed != 0 && chat != TG_ActiveAllowed) {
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
            "/schedule — расписание всех помп\n"
            "/schedule 3 — только третьей\n"
            "/version — версия прошивки\n"
            "/update — установить новую прошивку";
  } else if (text == "/version") {
    FWUpdate_CheckFromTask();  // свежая информация с GitHub (проверку выполняет loop)
    reply = TGBot_VersionText();
  } else if (text == "/update") {
    if (FW_LatestVersion.length() == 0) FWUpdate_CheckFromTask();
    if (FWUpdate_Request()) reply = "";  // ответит сама установка: «⏳ Устанавливаю…»
    else if (FW_State == "installing") reply = "Установка уже идёт";
    else reply = "Новой прошивки нет, установлена последняя: v" FW_VERSION;
  } else {
    reply = "Не знаю такой команды. /help — список команд";
  }
  if (reply.length()) TG_SendMessage(chat, reply);
}
