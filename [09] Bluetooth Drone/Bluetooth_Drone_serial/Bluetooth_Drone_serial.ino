#include "BluetoothSerial.h"
BluetoothSerial BTSerial;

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
  ledcWrite(ch, duty);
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
    BTSerial.println("ERR: ESCs not armed.");
    return;
  }
  pct = constrain(pct, 0, 100);
  throttlePct = pct;
  writePulseAll(map(pct, 0, 100, ESC_MIN_PULSE, ESC_MAX_PULSE));
  motorsSpinning = (pct > 0);
  digitalWrite(LED_PIN, motorsSpinning ? HIGH : LOW);
  BTSerial.printf("Throttle: %d %%\n", pct);
}

void armEscs()
{
  if (escArmed) { BTSerial.println("Already armed."); return; }
  BTSerial.println("Arming ESCs … listen for the beeps.");
  writePulseAll(ESC_ARM_PULSE);
  delay(3000);
  escArmed = true;
  BTSerial.println("ESCs ARMED. Throttle set to 0 %.");
}

void disarmEscs()
{
  if (!escArmed) { BTSerial.println("Already disarmed."); return; }
  setThrottle(0);
  delay(100);
  writePulseAll(ESC_MIN_PULSE);
  escArmed = false;
  motorsSpinning = false;
  digitalWrite(LED_PIN, LOW);
  BTSerial.println("ESCs DISARMED.");
}

void estop()
{
  BTSerial.println("!!! EMERGENCY STOP !!!");
  setThrottle(0);
}

void handleBluetoothCommand()
{
  if (!BTSerial.available()) return;

  String cmd = BTSerial.readStringUntil('\n');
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
    BTSerial.println("Unknown command.");
  }

  lastCmdMs = millis();
}

void setup()
{
  BTSerial.begin("ESP32-ESC");  // You can name your Bluetooth device here
  pinMode(LED_PIN, OUTPUT);

  for (uint8_t i = 0; i < 4; ++i) {
    attachPwm(ESC_PINS[i], ESC_CHANNELS[i], ESC_FREQUENCY, ESC_RESOLUTION);
    writePwm(ESC_PINS[i], ESC_CHANNELS[i], pulseToDuty(ESC_MIN_PULSE));
  }

  BTSerial.println("\n=== Quad‑ESC Bluetooth Controller ===");
  BTSerial.println("Commands:");
  BTSerial.println("  arm        → arm ESCs");
  BTSerial.println("  disarm     → disarm ESCs");
  BTSerial.println("  estop      → emergency stop");
  BTSerial.println("  t XX       → throttle XX %");
  BTSerial.println("  + / -      → throttle up/down by 5%");
}

void loop()
{
  handleBluetoothCommand();

  if (motorsSpinning && millis() - lastCmdMs > 10000) {
    BTSerial.println("Safety timeout – motors off.");
    estop();
  }

  static bool ledState = false;
  if (escArmed && !motorsSpinning && millis() % 500 < 50) {
    digitalWrite(LED_PIN, ledState = !ledState);
  }
}
