// Расписание поливов: хранение в NVS (Preferences), проверка по часам, очередь помп.
// У каждого времени полива своя длительность. Помпы работают строго по одной —
// меньше нагрузка на блок питания.

#define SCHEDULE_NVS_NAMESPACE "plantstation"
#define SCHEDULE_NVS_KEY "sched"
#define SCHEDULE_VERSION 1  // формат блоба; при изменении PumpSchedule увеличить — старые данные будут сброшены

PumpSchedule Schedule[PUMP_COUNT];

// ---------------------------------------------------------------------------
// Хранение
// ---------------------------------------------------------------------------
struct ScheduleBlob {
  uint16_t version;
  PumpSchedule pumps[PUMP_COUNT];
};

void Schedule_Clear() {
  memset(Schedule, 0, sizeof(Schedule));
}

uint16_t Schedule_ClampDuration(long s) {
  return (uint16_t)constrain(s, 1L, (long)PUMP_MAX_DURATION_S);
}

// Приводит расписание к корректному виду: границы, сортировка, без дублей по времени
void Schedule_Normalize(PumpSchedule& s) {
  for (uint8_t d = 0; d < DAYS_IN_WEEK; d++) {
    WateringTime* w = s.times[d];
    uint8_t n = 0;
    uint8_t cnt = min<uint8_t>(s.count[d], MAX_TIMES_PER_DAY);
    for (uint8_t i = 0; i < cnt; i++)
      if (w[i].minute < 1440) {
        w[n] = w[i];
        w[n].durationS = Schedule_ClampDuration(w[n].durationS);
        n++;
      }
    // сортировка вставками по времени
    for (uint8_t i = 1; i < n; i++) {
      WateringTime v = w[i];
      int8_t j = i - 1;
      while (j >= 0 && w[j].minute > v.minute) { w[j + 1] = w[j]; j--; }
      w[j + 1] = v;
    }
    // одно и то же время дважды — оставляем последнее
    uint8_t u = 0;
    for (uint8_t i = 0; i < n; i++) {
      if (u > 0 && w[u - 1].minute == w[i].minute) w[u - 1] = w[i];
      else w[u++] = w[i];
    }
    s.count[d] = u;
    for (uint8_t i = u; i < MAX_TIMES_PER_DAY; i++) w[i] = { 0, 0 };
  }
}

bool Schedule_Load() {
  Schedule_Clear();
  Preferences prefs;
  if (!prefs.begin(SCHEDULE_NVS_NAMESPACE, true)) {
    Serial.println("Schedule: NVS empty, using defaults");
    return false;
  }
  ScheduleBlob* blob = new ScheduleBlob;
  bool ok = prefs.getBytesLength(SCHEDULE_NVS_KEY) == sizeof(ScheduleBlob) &&
            prefs.getBytes(SCHEDULE_NVS_KEY, blob, sizeof(ScheduleBlob)) == sizeof(ScheduleBlob) &&
            blob->version == SCHEDULE_VERSION;
  if (ok) memcpy(Schedule, blob->pumps, sizeof(Schedule));
  delete blob;
  prefs.end();

  if (ok) for (uint8_t p = 0; p < PUMP_COUNT; p++) Schedule_Normalize(Schedule[p]);
  else Schedule_Clear();
  Serial.println(ok ? "Schedule loaded from NVS" : "Schedule: no saved data, using defaults");
  return ok;
}

bool Schedule_Save(const PumpSchedule* pumps) {
  ScheduleBlob* blob = new ScheduleBlob;
  blob->version = SCHEDULE_VERSION;
  memcpy(blob->pumps, pumps, sizeof(blob->pumps));
  Preferences prefs;
  bool ok = prefs.begin(SCHEDULE_NVS_NAMESPACE, false) &&
            prefs.putBytes(SCHEDULE_NVS_KEY, blob, sizeof(ScheduleBlob)) == sizeof(ScheduleBlob);
  prefs.end();
  delete blob;
  Serial.println(ok ? "Schedule saved to NVS" : "Schedule: NVS write FAILED");
  return ok;
}

// ---------------------------------------------------------------------------
// Ближайший полив
// ---------------------------------------------------------------------------
NextWatering Schedule_Next() {
  NextWatering next = { false, 0, 0, 0, 0, 0 };
  struct tm t;
  if (!Time_Now(t)) return next;
  uint8_t today = Time_Weekday(t);
  int nowMin = t.tm_hour * 60 + t.tm_min;

  for (uint8_t off = 0; off <= DAYS_IN_WEEK; off++) {  // off = 7 — тот же день через неделю
    uint8_t d = (today + off) % DAYS_IN_WEEK;
    int best = 24 * 60;
    for (uint8_t p = 0; p < PUMP_COUNT; p++) {
      for (uint8_t i = 0; i < Schedule[p].count[d]; i++) {
        const WateringTime& w = Schedule[p].times[d][i];
        if (off == 0 && w.minute <= nowMin) continue;
        if (w.minute < best) { best = w.minute; next.pump = p; next.durationS = w.durationS; }
        break;  // времена отсортированы — первое подходящее и есть минимальное для помпы
      }
    }
    if (best < 24 * 60) {
      next.valid = true;
      next.day = d;
      next.dayOffset = off;
      next.minute = best;
      return next;
    }
  }
  return next;
}

// ---------------------------------------------------------------------------
// Планировщик: раз в минуту проверяет, кому пора поливать
// ---------------------------------------------------------------------------
static void Scheduler_CheckMinute(uint8_t day, uint16_t minute) {
  for (uint8_t p = 0; p < PUMP_COUNT; p++)
    for (uint8_t i = 0; i < Schedule[p].count[day]; i++) {
      const WateringTime& w = Schedule[p].times[day][i];
      if (w.minute == minute) {
        Serial.printf("Schedule: pump %u at %02u:%02u for %u s\n", p + 1, minute / 60, minute % 60, w.durationS);
        Pumps_Enqueue(p, w.durationS);
      }
    }
}

void Scheduler_Handle() {
  static int32_t lastKey = -1;  // минута недели, уже проверенная
  struct tm t;
  if (!Time_Now(t)) return;
  int32_t key = Time_Weekday(t) * 1440 + t.tm_hour * 60 + t.tm_min;
  const int32_t WEEK = DAYS_IN_WEEK * 1440;

  if (lastKey < 0) { lastKey = key; return; }  // после старта не поливаем «задним числом»
  if (key == lastKey) return;

  int32_t diff = (key - lastKey + WEEK) % WEEK;
  if (diff > WEEK / 2) return;  // часы ушли назад — ждём, пока догонят (без двойного полива)
  if (diff > 5) diff = 1;       // большой скачок вперёд (синхронизация) — только текущая минута

  for (int32_t k = diff - 1; k >= 0; k--) {
    int32_t m = (key - k + WEEK) % WEEK;
    Scheduler_CheckMinute(m / 1440, m % 1440);
  }
  lastKey = key;
}

// ---------------------------------------------------------------------------
// Помпы
// ---------------------------------------------------------------------------
struct PumpJob {
  uint8_t pump;
  uint16_t durationS;
};
#define PUMP_QUEUE_SIZE 32
PumpJob PumpQueue[PUMP_QUEUE_SIZE];
uint8_t PumpQueueHead = 0, PumpQueueLen = 0;
int8_t Pump_Running = -1;  // номер работающей помпы или -1
unsigned long Pump_StartedAt = 0, Pump_StoppedAt = 0, Pump_RunMs = 0;

void Pumps_Start() {
  for (uint8_t p = 0; p < PUMP_COUNT; p++) {
    digitalWrite(PUMP_PINS[p], !PUMP_ACTIVE_LEVEL);
    pinMode(PUMP_PINS[p], OUTPUT);
    digitalWrite(PUMP_PINS[p], !PUMP_ACTIVE_LEVEL);
  }
}

void Pumps_StopAll() {
  for (uint8_t p = 0; p < PUMP_COUNT; p++) digitalWrite(PUMP_PINS[p], !PUMP_ACTIVE_LEVEL);
  Pump_Running = -1;
  PumpQueueLen = 0;
}

void Pumps_Enqueue(uint8_t p, uint16_t durationS) {
  if (p >= PUMP_COUNT || Pump_Running == p) return;
  for (uint8_t i = 0; i < PumpQueueLen; i++)
    if (PumpQueue[(PumpQueueHead + i) % PUMP_QUEUE_SIZE].pump == p) return;  // уже в очереди
  if (PumpQueueLen >= PUMP_QUEUE_SIZE) return;
  PumpQueue[(PumpQueueHead + PumpQueueLen) % PUMP_QUEUE_SIZE] = { p, Schedule_ClampDuration(durationS) };
  PumpQueueLen++;
}

void Pumps_Handle() {
  if (OTA_InProgress) return;

  if (Pump_Running >= 0) {
    if (millis() - Pump_StartedAt >= Pump_RunMs) {
      digitalWrite(PUMP_PINS[Pump_Running], !PUMP_ACTIVE_LEVEL);
      Serial.printf("Pump %d OFF\n", Pump_Running + 1);
      Pump_Running = -1;
      Pump_StoppedAt = millis();
    }
    return;
  }

  if (PumpQueueLen == 0 || millis() - Pump_StoppedAt < PUMP_PAUSE_MS) return;
  PumpJob job = PumpQueue[PumpQueueHead];
  PumpQueueHead = (PumpQueueHead + 1) % PUMP_QUEUE_SIZE;
  PumpQueueLen--;

  Pump_Running = job.pump;
  Pump_RunMs = (unsigned long)job.durationS * 1000UL;
  Pump_StartedAt = millis();
  digitalWrite(PUMP_PINS[job.pump], PUMP_ACTIVE_LEVEL);
  Serial.printf("Pump %u ON for %u s\n", job.pump + 1, job.durationS);
}

// Ни одна помпа не работает и очередь пуста — можно делать долгие (блокирующие) сетевые запросы
bool Pumps_Idle() {
  return Pump_Running < 0 && PumpQueueLen == 0 && !OTA_InProgress;
}

// Сколько секунд осталось работать текущей помпе
uint16_t Pump_SecondsLeft() {
  if (Pump_Running < 0) return 0;
  unsigned long elapsed = millis() - Pump_StartedAt;
  return elapsed >= Pump_RunMs ? 0 : (Pump_RunMs - elapsed + 999) / 1000;
}
