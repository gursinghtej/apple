/*
 *  ▄▀▄ ESP32 Quad‑ESC Bench Controller (Serial Control) ▄▀▄
 *  Drives 4× A2212/30 A ESCs via Serial Monitor.
 *  Pins: 27, 14, 13, 12
 *  IR removed. Use Serial commands to control ESCs.
 */

const uint8_t ESC_PINS[4] = {27, 14, 13, 12};
const uint8_t ESC_CHANNELS[4] = {0, 1, 2, 3};

#define LED_PIN           4
#define ESC_FREQUENCY    50
#define ESC_RESOLUTION   16
#define ESC_MIN_PULSE  1000
#define ESC_MAX_PULSE  2000
#define ESC_ARM_PULSE 1000

bool escArmed = false;
bool motorsSpinning = false;
int throttlePct = 0;
unsigned long lastCmdMs = 0;

/* ───────────────────────────── */
inline void attachPwm(uint8_t pin, uint8_t ch,
                      uint32_t freq, uint8_t resBits)
{
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3,0,0)
  ledcAttach(pin, freq, resBits);
#else
  ledcSetup(ch, freq, resBits);
  ledcAttachPin(pin, ch);
#endif
}

inline void writePwm(uint8_t pin, uint8_t ch, uint32_t duty)
{
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3,0,0)
  ledcWrite(pin, duty);
#else
  ledcWrite(ch,  duty);
#endif
}

constexpr uint32_t dutyMax() { return (1UL << ESC_RESOLUTION) - 1; }

inline uint32_t pulseToDuty(uint32_t us)
{
  return (us * dutyMax()) / 20000;
}

void writePulseAll(uint32_t pulse)
{
  for (uint8_t i = 0; i < 4; ++i)
    writePwm(ESC_PINS[i], ESC_CHANNELS[i], pulseToDuty(pulse));
}

void setThrottle(int pct)
{
  if (!escArmed) {
    Serial.println("ERR: ESCs not armed.");
    return;
  }
  pct = constrain(pct, 0, 100);
  throttlePct = pct;
  writePulseAll(map(pct, 0, 100, ESC_MIN_PULSE, ESC_MAX_PULSE));
  motorsSpinning = (pct > 0);
  digitalWrite(LED_PIN, motorsSpinning ? HIGH : LOW);
  Serial.printf("Throttle: %d %%\n", pct);
}

void armEscs()
{
  if (escArmed) { Serial.println("Already armed."); return; }
  Serial.println("Arming ESCs … listen for the beeps.");
  writePulseAll(ESC_ARM_PULSE);
  delay(3000);
  escArmed = true;
  Serial.println("ESCs ARMED. Throttle set to 0 %.");
}

void disarmEscs()
{
  if (!escArmed) { Serial.println("Already disarmed."); return; }
  setThrottle(0);
  delay(100);
  writePulseAll(ESC_MIN_PULSE);
  escArmed = false;
  motorsSpinning = false;
  digitalWrite(LED_PIN, LOW);
  Serial.println("ESCs DISARMED.");
}

void estop()
{
  Serial.println("!!! EMERGENCY STOP !!!");
  setThrottle(0);
}

void handleSerialCommand()
{
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd.equalsIgnoreCase("arm")) {
    armEscs();
  } else if (cmd.equalsIgnoreCase("disarm")) {
    disarmEscs();
  } else if (cmd.equalsIgnoreCase("stop") || cmd.equalsIgnoreCase("estop")) {
    estop();
  } else if (cmd.equals("+")) {
    setThrottle(constrain(throttlePct + 5, 0, 100));
  } else if (cmd.equals("-")) {
    setThrottle(constrain(throttlePct - 5, 0, 100));
  } else if (cmd.startsWith("t ")) {
    int val = cmd.substring(2).toInt();
    setThrottle(val);
  } else {
    Serial.println("Unknown command.");
  }

  lastCmdMs = millis();
}

void setup()
{
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  for (uint8_t i = 0; i < 4; ++i) {
    attachPwm(ESC_PINS[i], ESC_CHANNELS[i], ESC_FREQUENCY, ESC_RESOLUTION);
    writePwm(ESC_PINS[i], ESC_CHANNELS[i], pulseToDuty(ESC_MIN_PULSE));
  }

  Serial.println("\n=== Quad‑ESC Serial Controller ===");
  Serial.println("Commands:");
  Serial.println("  arm        → arm ESCs");
  Serial.println("  disarm     → disarm ESCs");
  Serial.println("  estop      → emergency stop");
  Serial.println("  t XX       → throttle XX %");
  Serial.println("  + / -      → throttle up/down by 5%");
}

void loop()
{
  handleSerialCommand();

  if (motorsSpinning && millis() - lastCmdMs > 10000) {
    Serial.println("Safety timeout – motors off.");
    estop();
  }

  static bool ledState = false;
  if (escArmed && !motorsSpinning && millis() % 500 < 50) {
    digitalWrite(LED_PIN, ledState = !ledState);
  }
}
