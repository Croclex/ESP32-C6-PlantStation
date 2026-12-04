// Обновление прошивки с GitHub Releases («спросить перед установкой»).
//
// Как выпустить новую версию:
//   1. Увеличьте FW_VERSION в config.h (например "1.0.1").
//   2. Arduino IDE: Sketch -> Export Compiled Binary. В папке build/... появится PlantStation.ino.bin.
//   3. На GitHub в репозитории GH_REPO: Releases -> Draft a new release, тег "v1.0.1",
//      прикрепите файл PlantStation.ino.bin -> Publish release.
// Контроллер проверяет последний релиз сразу после подключения к домашней сети (через пару секунд,
// когда сеть «устоится»), дальше — раз в 6 часов. Не удалось (нет интернета) — повтор через минуту.
// Нашёл версию новее — сообщает в Telegram и на веб-панели; ставит только после /update или кнопки «Установить».
//
// Репозиторий должен быть публичным. Сертификаты GitHub проверяются встроенным набором корневых сертификатов.
// Проверки и установка не запускаются, пока работает помпа: сетевые запросы блокируют loop().

#define FW_NVS_NAMESPACE "plantstation"

const unsigned long FW_CHECK_PERIOD = 6UL * 3600UL * 1000UL;  // 6 часов
const unsigned long FW_CONNECT_DELAY = 3000UL;                // первая проверка — через 3 с после подключения к Wi-Fi
const unsigned long FW_RETRY_PERIOD = 60000UL;                // проверка не удалась — повтор через минуту
const int FW_INSTALL_ATTEMPTS = 3;                            // загрузка оборвалась (слабый Wi-Fi) — сколько раз пробовать

String FW_LatestVersion = "";  // версия новее текущей, найденная на GitHub; "" — обновлений нет
String FW_LatestUrl = "";      // ссылка на .bin этой версии
String FW_State = "";          // "" | "installing" | "failed" — для веб-панели
bool FW_InstallRequested = false;  // установку запускаем из loop(), а не из обработчика запроса
volatile bool FW_CheckRequested = false;  // задача Telegram-бота просит loop() проверить GitHub
volatile bool FW_CheckDone = false;

static bool FW_RepoConfigured() {
  return strlen(GH_REPO) > 0 && strstr(GH_REPO, "your-login") == nullptr;
}

// "v1.2.3" / "1.2.3" -> сравнение по числам. >0 — a новее b
static int FW_Compare(const String& a, const String& b) {
  int va[3] = { 0, 0, 0 }, vb[3] = { 0, 0, 0 };
  const char* sa = a.c_str();
  const char* sb = b.c_str();
  if (*sa == 'v' || *sa == 'V') sa++;
  if (*sb == 'v' || *sb == 'V') sb++;
  sscanf(sa, "%d.%d.%d", &va[0], &va[1], &va[2]);
  sscanf(sb, "%d.%d.%d", &vb[0], &vb[1], &vb[2]);
  for (int i = 0; i < 3; i++)
    if (va[i] != vb[i]) return va[i] - vb[i];
  return 0;
}

static String FW_StripV(const String& tag) {
  return (tag.startsWith("v") || tag.startsWith("V")) ? tag.substring(1) : tag;
}

void FWUpdate_Start() {
  // Если перед перезагрузкой ставили новую версию — сообщим в Telegram, получилось ли
  Preferences prefs;
  if (prefs.begin(FW_NVS_NAMESPACE, false)) {
    String pending = prefs.getString("fwPending", "");
    if (pending.length()) {
      prefs.remove("fwPending");
      TGBot_Notify(pending == FW_VERSION ? String("✅ Прошивка PlantStation обновлена до v" FW_VERSION)
                                         : "⚠️ Обновление до v" + pending + " не применилось, работает v" FW_VERSION);
    }
    prefs.end();
  }
  Serial.println("Firmware v" FW_VERSION);
  if (!FW_RepoConfigured()) Serial.println("Firmware update: set GH_REPO in secrets.h to enable");
}

// Запрос последнего релиза. true — запрос удался (обновление может и не найтись)
bool FWUpdate_Check() {
  if (!FW_RepoConfigured() || !STA_Connected()) return false;

  NetworkClientSecure client;
  client.useBuiltinCACertBundle();  // встроенный набор корневых сертификатов
  HTTPClient http;
  http.setUserAgent("PlantStation");  // GitHub API без User-Agent отвечает 403
  http.setTimeout(10000);
  if (!http.begin(client, "https://api.github.com/repos/" GH_REPO "/releases/latest")) return false;
  http.addHeader("Accept", "application/vnd.github+json");
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("Firmware check: HTTP %d\n", code);
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();

  // из ответа (десятки КБ) берём только тег и файлы релиза
  StaticJsonDocument<128> filter;
  filter["tag_name"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["browser_download_url"] = true;
  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, body, DeserializationOption::Filter(filter))) {
    Serial.println("Firmware check: bad JSON");
    return false;
  }

  String tag = doc["tag_name"] | "";
  String url = "";
  for (JsonObject a : doc["assets"].as<JsonArray>()) {
    String name = a["name"] | "";
    // прошивка приложения, а не полный образ / загрузчик / таблица разделов
    if (name.endsWith(".bin") && name.indexOf("merged") < 0 && name.indexOf("bootloader") < 0 && name.indexOf("partitions") < 0) {
      url = a["browser_download_url"] | "";
      break;
    }
  }

  if (tag.length() && url.length() && FW_Compare(tag, FW_VERSION) > 0) {
    String ver = FW_StripV(tag);
    if (ver != FW_LatestVersion) {  // сообщаем об одной версии один раз
      FW_LatestVersion = ver;
      FW_LatestUrl = url;
      Serial.println("Firmware update available: v" + ver);
      TGBot_Notify("🆕 Доступна прошивка PlantStation v" + ver + " (сейчас v" FW_VERSION ").\n/update — установить");
    }
  } else {
    FW_LatestVersion = "";
    FW_LatestUrl = "";
  }
  return true;
}

static volatile int FW_Done = 0, FW_Total = 0;  // прогресс загрузки, байт — для текста ошибки

// Понятный текст ошибки установки. Своя расшифровка, потому что httpUpdate.getLastErrorString() почти
// всегда пишет «Update error: Aborted»: после сбоя ядро вызывает Update.abort(), и тот затирает настоящую причину.
static String FW_ErrorText(int code) {
  if (code < 0) return httpUpdate.getLastErrorString();  // ошибки HTTP (нет связи, 404 и т.п.) так не затираются
  String progress = FW_Total > 0 ? " (скачано " + String(FW_Done / 1024) + " из " + String(FW_Total / 1024) + " КБ)" : String("");
  switch (code) {
    case UPDATE_ERROR_STREAM:       return "загрузка оборвалась: данные перестали приходить" + progress;
    case UPDATE_ERROR_WRITE:        return "ошибка записи во флеш" + progress;
    case UPDATE_ERROR_ERASE:        return "ошибка стирания флеша";
    case UPDATE_ERROR_READ:         return "ошибка чтения флеша";
    case UPDATE_ERROR_SPACE:        return "прошивка не помещается в раздел";
    case UPDATE_ERROR_SIZE:         return "неверный размер файла";
    case UPDATE_ERROR_MAGIC_BYTE:   return "файл не похож на прошивку ESP32";
    case UPDATE_ERROR_ACTIVATE:     return "не удалось переключиться на новую прошивку";
    case UPDATE_ERROR_NO_PARTITION: return "нет раздела для обновления (нужна схема разделов с OTA)";
    case UPDATE_ERROR_ABORT:        return "загрузка прервана" + progress;
    default:                        return "ошибка обновления " + String(code) + progress;
  }
}

// Скачивает и ставит FW_LatestUrl; при успехе контроллер перезагружается (возврата нет)
void FWUpdate_Install() {
  if (FW_LatestUrl.length() == 0) return;
  FW_State = "installing";
  OTA_InProgress = true;  // планировщик и дисплей на паузе
  Pumps_StopAll();        // никакого полива во время прошивки
  Serial.println("Firmware update: installing v" + FW_LatestVersion);
  Display_ShowMessage("Firmware update", "v" + FW_LatestVersion + "...");
  LED_Installing();
  TGBot_Notify("⏳ Устанавливаю прошивку v" + FW_LatestVersion + ", PlantStation перезагрузится");
  TGBot_Flush();  // сообщение — до начала загрузки: после неё сразу перезагрузка

  Preferences prefs;
  if (prefs.begin(FW_NVS_NAMESPACE, false)) {
    prefs.putString("fwPending", FW_LatestVersion);
    prefs.end();
  }

  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);  // github.com -> release-assets.githubusercontent.com
  httpUpdate.rebootOnUpdate(true);
  httpUpdate.onProgress([](int done, int total) {
    int pct = total > 0 ? done * 100 / total : 0;
    if (FW_Total == 0 || pct / 10 != FW_Done * 10 / FW_Total) {
      Serial.printf("Firmware update: %d%%\n", pct);
      Display_ShowMessage("Firmware update", String(pct) + " %");
    }
    FW_Done = done;
    FW_Total = total;
    LED_Installing();
  });

  // При слабом Wi-Fi загрузка 1,5 МБ может оборваться посередине — тогда пробуем ещё раз (каждый раз с начала)
  String err;
  for (int attempt = 1; attempt <= FW_INSTALL_ATTEMPTS; attempt++) {
    FW_Done = FW_Total = 0;
    NetworkClientSecure client;
    client.useBuiltinCACertBundle();
    t_httpUpdate_return r = httpUpdate.update(client, FW_LatestUrl);  // при успехе перезагрузка, сюда не вернёмся
    if (r == HTTP_UPDATE_NO_UPDATES) { err = "no update"; break; }
    int code = httpUpdate.getLastError();
    err = FW_ErrorText(code);
    Serial.printf("Firmware update: attempt %d/%d failed: %s\n", attempt, FW_INSTALL_ATTEMPTS, err.c_str());
    // повторять имеет смысл только обрыв связи; ошибка записи во флеш или неверный файл повтором не лечатся
    bool network = code < 0 || code == UPDATE_ERROR_STREAM;
    if (!network || attempt == FW_INSTALL_ATTEMPTS) break;
    Display_ShowMessage("Update: retry", String(attempt + 1) + " / " + String(FW_INSTALL_ATTEMPTS));
    delay(3000);
  }

  // сюда попадаем только при ошибке
  if (prefs.begin(FW_NVS_NAMESPACE, false)) {
    prefs.remove("fwPending");
    prefs.end();
  }
  OTA_InProgress = false;
  FW_State = "failed";
  Serial.println("Firmware update failed: " + err);
  Display_ShowMessage("Update failed", "see Telegram/panel");
  TGBot_Notify("❌ Не удалось установить v" + FW_LatestVersion + ": " + err);
}

// Вызывать в loop()
void FWUpdate_Handle() {
  static unsigned long lastCheck = 0;
  static bool lastOk = false;            // последняя проверка удалась
  if (!Pumps_Idle()) return;  // дождёмся конца полива: проверка на секунду-две задерживает loop()
  if (FW_CheckRequested) {      // /version или /update из Telegram — проверка здесь, в loop()
    FW_CheckRequested = false;
    lastOk = FWUpdate_Check();
    lastCheck = millis();
    FW_CheckDone = true;
  }
  if (FW_InstallRequested) {
    FW_InstallRequested = false;
    FWUpdate_Install();
    return;
  }
  static unsigned long connectedAt = 0;  // когда подключились к домашней сети (0 — не подключены)
  if (!STA_Connected()) {
    connectedAt = 0;
    return;
  }
  if (connectedAt == 0) connectedAt = millis();
  if (millis() - connectedAt < FW_CONNECT_DELAY) return;  // дать сети пару секунд (DHCP, DNS)
  if (!Time_Valid) return;  // без верного времени сертификат GitHub не проверить — ждём NTP
  bool due = lastCheck == 0 || millis() - lastCheck >= (lastOk ? FW_CHECK_PERIOD : FW_RETRY_PERIOD);
  if (!due) return;
  lastCheck = millis();
  lastOk = FWUpdate_Check();
}

// Для задачи Telegram-бота: попросить loop() проверить GitHub и дождаться результата (до 20 с).
// Так FW_LatestVersion меняется только в loop() — его без гонок читают дисплей и веб-панель.
void FWUpdate_CheckFromTask() {
  FW_CheckDone = false;
  FW_CheckRequested = true;
  for (int i = 0; i < 200 && !FW_CheckDone; i++) vTaskDelay(pdMS_TO_TICKS(100));
}

// Запрос установки (Telegram /update или кнопка на панели). false — ставить нечего
bool FWUpdate_Request() {
  if (FW_LatestVersion.length() == 0 || FW_State == "installing") return false;
  FW_InstallRequested = true;  // FW_State меняет только loop() (в FWUpdate_Install) — его читают дисплей и панель
  return true;
}
