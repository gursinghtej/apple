#include "BluetoothSerial.h"

BluetoothSerial BTSerial;

// Pin configuration
const uint8_t ESC_PIN = 27;
const uint8_t LED_PIN = 2;

// ESC configuration
const uint32_t ESC_MIN_PULSE = 1000;    // 1ms - minimum throttle
const uint32_t ESC_MAX_PULSE = 2000;    // 2ms - maximum throttle
const uint32_t ESC_ARM_PULSE = 1000;    // 1ms - arming signal

// State variables
bool escArmed = false;
bool motorSpinning = false;
int throttlePercentage = 0;
unsigned long lastCmdTime = 0;

void setup() {
  // Initialize Bluetooth
  BTSerial.begin("ESP32-ESC");
  
  // Initialize LED pin
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Initialize ESC pin with servo signal (50Hz, 1000-2000us pulse width)
  ledcAttach(ESC_PIN, 50, 16);  // 50Hz frequency, 16-bit resolution
  
  // Send initial safe signal
  writeMicroseconds(ESC_MIN_PULSE);
  
  // Print startup message
  BTSerial.println("\n=== Single Motor ESC Controller ===");
  BTSerial.println("Commands:");
  BTSerial.println("  arm        - arm ESC");
  BTSerial.println("  disarm     - disarm ESC");
  BTSerial.println("  stop       - emergency stop");
  BTSerial.println("  t XX       - set throttle to XX%");
  BTSerial.println("  +          - increase throttle by 5%");
  BTSerial.println("  -          - decrease throttle by 5%");
  BTSerial.println("\nReady for commands...");
}

void loop() {
  handleBluetoothCommand();
  
  // Safety timeout - stop motor after 10 seconds of no commands
  if (motorSpinning && (millis() - lastCmdTime > 10000)) {
    BTSerial.println("SAFETY: No command for 10s - stopping motor");
    emergencyStop();
  }
  
  // LED status indicator
  updateLED();
}

void writeMicroseconds(uint32_t microseconds) {
  // Convert microseconds to duty cycle for 20ms period (50Hz)
  uint32_t dutyCycle = (microseconds * 65535) / 20000;
  ledcWrite(ESC_PIN, dutyCycle);
}

void setThrottle(int percentage) {
  if (!escArmed) {
    BTSerial.println("ERROR: ESC not armed!");
    return;
  }
  
  // Constrain percentage to valid range
  percentage = constrain(percentage, 0, 100);
  throttlePercentage = percentage;
  
  // Map percentage to pulse width
  uint32_t pulseWidth = map(percentage, 0, 100, ESC_MIN_PULSE, ESC_MAX_PULSE);
  writeMicroseconds(pulseWidth);
  
  // Update motor state
  motorSpinning = (percentage > 0);
  
  BTSerial.printf("Throttle set to: %d%%\n", percentage);
}

void armESC() {
  if (escArmed) {
    BTSerial.println("ESC already armed");
    return;
  }
  
  BTSerial.println("Arming ESC...");
  
  // Send arming signal
  writeMicroseconds(ESC_ARM_PULSE);
  delay(3000);  // Wait for ESC to arm
  
  escArmed = true;
  BTSerial.println("ESC ARMED - Ready for throttle commands");
}

void disarmESC() {
  if (!escArmed) {
    BTSerial.println("ESC already disarmed");
    return;
  }
  
  BTSerial.println("Disarming ESC...");
  
  // Set throttle to zero first
  setThrottle(0);
  delay(100);
  
  // Send minimum pulse
  writeMicroseconds(ESC_MIN_PULSE);
  
  // Update state
  escArmed = false;
  motorSpinning = false;
  throttlePercentage = 0;
  
  BTSerial.println("ESC DISARMED");
}

void emergencyStop() {
  BTSerial.println("!!! EMERGENCY STOP !!!");
  writeMicroseconds(ESC_MIN_PULSE);
  motorSpinning = false;
  throttlePercentage = 0;
}

void handleBluetoothCommand() {
  if (!BTSerial.available()) return;
  
  String command = BTSerial.readStringUntil('\n');
  command.trim();
  command.toLowerCase();
  
  lastCmdTime = millis();
  
  if (command == "arm") {
    armESC();
  }
  else if (command == "disarm") {
    disarmESC();
  }
  else if (command == "stop" || command == "estop") {
    emergencyStop();
  }
  else if (command == "+") {
    setThrottle(throttlePercentage + 5);
  }
  else if (command == "-") {
    setThrottle(throttlePercentage - 5);
  }
  else if (command.startsWith("t ")) {
    int value = command.substring(2).toInt();
    if (value >= 0 && value <= 100) {
      setThrottle(value);
    } else {
      BTSerial.println("ERROR: Throttle must be 0-100%");
    }
  }
  else {
    BTSerial.println("ERROR: Unknown command");
    BTSerial.println("Type 'arm' to start, then use 't XX' for throttle");
  }
}

void updateLED() {
  static unsigned long lastLEDUpdate = 0;
  static bool ledState = false;
  
  if (motorSpinning) {
    // Solid on when motor running
    digitalWrite(LED_PIN, HIGH);
  }
  else if (escArmed) {
    // Slow blink when armed but not spinning
    if (millis() - lastLEDUpdate > 1000) {
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
      lastLEDUpdate = millis();
    }
  }
  else {
    // Off when disarmed
    digitalWrite(LED_PIN, LOW);
  }
}