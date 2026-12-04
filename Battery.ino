// Аккумулятор (площадки B+ / B− на ESP32-C6 Super Mini) и питание от USB.
// На плате нет цепи измерения — нужны два внешних делителя напряжения пополам (резисторы 100–220 кОм):
//   B+  ──[R]──┬── BAT_ADC_PIN (GPIO4) ──[R]── GND     — напряжение аккумулятора -> проценты
//   5V  ──[R]──┬── USB_ADC_PIN (GPIO5) ──[R]── GND     — есть ли питание от USB (значок молнии)
// Нет делителя или аккумулятора — значок батареи не показывается.
//
// Проценты — по таблице разряда Li-Ion. Во время полива напряжение проседает, поэтому
// пока работает помпа, измерения не обновляются. При зарядке напряжение на B+ выше «честного»,
// и проценты немного завышены — заряд в этот момент показывается для ориентира.

#define BAT_SAMPLE_PERIOD 1000UL   // измерение раз в секунду
#define BAT_LOW_PERCENT 15         // ниже — уведомление в Telegram (если не от USB)
#define BAT_LOW_REARM_PERCENT 25   // повторное уведомление — только после подзарядки выше этого

volatile bool Bat_Present = false;   // аккумулятор подключён (делитель есть, напряжение правдоподобное)
volatile bool Bat_Usb = false;       // есть питание от USB
volatile bool Bat_Charging = false;  // USB есть, аккумулятор ещё не полный
volatile uint8_t Bat_Percent = 0;    // 0..100
volatile uint16_t Bat_Mv = 0;        // напряжение аккумулятора, мВ

static float Bat_FilteredMv = 0;     // сглаженное напряжение (0 — ещё не мерили)

// Напряжение на пине × коэффициент делителя, мВ. spread — разброс между замерами (мВ):
// у «висящего» входа без делителя и у пустого разъёма с работающей зарядкой он большой.
static uint32_t Bat_ReadMv(int pin, uint32_t& spread) {
  uint32_t sum = 0, lo = UINT32_MAX, hi = 0;
  for (uint8_t i = 0; i < 16; i++) {
    uint32_t v = analogReadMilliVolts(pin);
    sum += v;
    lo = min(lo, v);
    hi = max(hi, v);
  }
  spread = (hi - lo) * BAT_DIVIDER;
  return sum / 16 * BAT_DIVIDER;
}

// Li-Ion: напряжение покоя -> проценты (между точками — линейно)
static uint8_t Bat_MvToPercent(float mv) {
  static const uint16_t MV[] = { 3300, 3500, 3600, 3700, 3800, 3900, 4000, 4100, 4200 };
  static const uint8_t PCT[] = { 0, 5, 12, 28, 45, 62, 78, 90, 100 };
  if (mv <= MV[0]) return 0;
  for (uint8_t i = 1; i < 9; i++)
    if (mv < MV[i]) return PCT[i - 1] + (PCT[i] - PCT[i - 1]) * (mv - MV[i - 1]) / (MV[i] - MV[i - 1]);
  return 100;
}

void Battery_Start() {
  if (BAT_ADC_PIN < 0) return;
  analogReadResolution(12);
  analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);  // до ~3,1 В на входе
  if (USB_ADC_PIN >= 0) analogSetPinAttenuation(USB_ADC_PIN, ADC_11db);
}

// Вызывать в loop()
void Battery_Handle() {
  if (BAT_ADC_PIN < 0) return;
  static unsigned long last = 0;
  if (millis() - last < BAT_SAMPLE_PERIOD) return;
  last = millis();

  uint32_t spread = 0;
  if (USB_ADC_PIN >= 0) Bat_Usb = Bat_ReadMv(USB_ADC_PIN, spread) > 4400;  // аккумулятор даёт максимум 4,2 В

  if (Pump_Running >= 0) return;  // под нагрузкой напряжение проседает — не мерим
  uint32_t mv = Bat_ReadMv(BAT_ADC_PIN, spread);
  bool plausible = mv >= 3000 && mv <= 4400 && spread < 250;
  if (!plausible) {
    Bat_Present = false;
    Bat_FilteredMv = 0;
    Bat_Charging = false;
    return;
  }
  Bat_FilteredMv = Bat_FilteredMv == 0 ? mv : Bat_FilteredMv * 0.9f + mv * 0.1f;  // плавно, без скачков значка
  Bat_Present = true;
  Bat_Mv = (uint16_t)Bat_FilteredMv;
  Bat_Percent = Bat_MvToPercent(Bat_FilteredMv);
  Bat_Charging = Bat_Usb && Bat_FilteredMv < 4150;

  // Разряжается без USB — предупредить один раз; снова — только после подзарядки
  static bool lowSent = false;
  if (!Bat_Usb && Bat_Percent <= BAT_LOW_PERCENT && !lowSent) {
    lowSent = true;
    TGBot_Notify("🪫 Аккумулятор PlantStation разряжен: " + String(Bat_Percent) + "% (" +
                 String(Bat_Mv / 1000.0, 2) + " В). Подключите питание.");
  }
  if (Bat_Usb || Bat_Percent >= BAT_LOW_REARM_PERCENT) lowSent = false;
}

// Строка для Telegram /status; пусто — аккумулятора нет
String Battery_StatusText() {
  if (!Bat_Present) return "";
  String s = (Bat_Percent <= BAT_LOW_PERCENT ? "🪫" : "🔋") + String(" Аккумулятор: ") + String(Bat_Percent) + "%";
  if (Bat_Charging) s += ", заряжается";
  else if (Bat_Usb) s += ", заряжен, питание от USB";
  else s += ", питание от аккумулятора";
  return s;
}
