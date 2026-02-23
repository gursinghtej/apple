#include "BluetoothSerial.h"
#include <MPU9250_asukiaaa.h>
#include <PID_v1.h>
#include <Wire.h>

BluetoothSerial BTSerial;
MPU9250_asukiaaa sensor;

const uint8_t ESC_PINS[4] = {27, 14, 13, 12};  // Front-Left, Front-Right, Back-Left, Back-Right
const uint8_t ESC_CHANNELS[4] = {0, 1, 2, 3};

#define LED_PIN           4
#define ESC_FREQUENCY    50
#define ESC_RESOLUTION   16
#define ESC_MIN_PULSE  1000
#define ESC_MAX_PULSE  2000
#define ESC_ARM_PULSE 1000
#define SDA_PIN         21
#define SCL_PIN         22

// Flight modes
enum FlightMode {
  FLIGHT_MANUAL = 0,
  FLIGHT_STABILIZE = 1
};

// Global state
bool escArmed = false;
bool motorsSpinning = false;
int baseThrottle = 0;
unsigned long lastCmdMs = 0;
FlightMode currentMode = FLIGHT_STABILIZE;

// IMU variables
float roll, pitch, yaw;
float rollRate, pitchRate, yawRate;

// PID control
double rollSetpoint = 0, pitchSetpoint = 0, yawSetpoint = 0;
double rollInput, pitchInput, yawInput;
double rollOutput, pitchOutput, yawOutput;

// PID gains (tune these)
double rollKp = 4.0, rollKi = 0.02, rollKd = 0.0;
double pitchKp = 4.0, pitchKi = 0.02, pitchKd = 0.0;
double yawKp = 2.0, yawKi = 0.01, yawKd = 0.0;

PID rollPID(&rollInput, &rollOutput, &rollSetpoint, rollKp, rollKi, rollKd, DIRECT);
PID pitchPID(&pitchInput, &pitchOutput, &pitchSetpoint, pitchKp, pitchKi, pitchKd, DIRECT);
PID yawPID(&yawInput, &yawOutput, &yawSetpoint, yawKp, yawKi, yawKd, DIRECT);

// Motor outputs
int motor[4] = {0, 0, 0, 0};

inline void attachPwm(uint8_t pin, uint8_t ch, uint32_t freq, uint8_t resBits)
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

void writeMotorPulses()
{
  for (uint8_t i = 0; i < 4; ++i) {
    int pulse = constrain(motor[i], ESC_MIN_PULSE, ESC_MAX_PULSE);
    writePwm(ESC_PINS[i], ESC_CHANNELS[i], pulseToDuty(pulse));
  }
}

bool initMPU9250()
{
  Wire.begin(SDA_PIN, SCL_PIN);
  sensor.setWire(&Wire);
  sensor.beginAccel();
  sensor.beginGyro();
  sensor.beginMag();

  uint8_t sensorId;
  if (sensor.readId(&sensorId) != 0) {
    BTSerial.println("ERR: Cannot read MPU9250 ID");
    return false;
  }

  BTSerial.printf("MPU9250 ID: 0x%02X\n", sensorId);

  if (sensor.accelUpdate() != 0 || sensor.gyroUpdate() != 0) {
    BTSerial.println("ERR: Cannot read from MPU9250");
    return false;
  }

  BTSerial.println("MPU9250 initialized successfully");
  return true;
}

void readIMU()
{
  if (sensor.accelUpdate() == 0) {
    roll = atan2(sensor.accelY(), sensor.accelZ()) * 180.0 / PI;
    pitch = atan(-sensor.accelX() / sqrt(sensor.accelY() * sensor.accelY() + sensor.accelZ() * sensor.accelZ())) * 180.0 / PI;
  }

  if (sensor.gyroUpdate() == 0) {
    rollRate = sensor.gyroX();
    pitchRate = sensor.gyroY();
    yawRate = sensor.gyroZ();
  }

  if (sensor.magUpdate() == 0) {
    yaw = atan2(sensor.magY(), sensor.magX()) * 180.0 / PI;
  }
}

void calculatePID()
{
  rollInput = roll;
  pitchInput = pitch;
  yawInput = yawRate;

  rollPID.Compute();
  pitchPID.Compute();
  yawPID.Compute();
}

void mixMotors()
{
  if (!escArmed || baseThrottle == 0) {
    for (int i = 0; i < 4; i++) motor[i] = ESC_MIN_PULSE;
    writeMotorPulses();
    return;
  }

  int throttle = map(baseThrottle, 0, 100, ESC_MIN_PULSE, ESC_MAX_PULSE);

  if (currentMode == FLIGHT_MANUAL) {
    for (int i = 0; i < 4; i++) motor[i] = throttle;
  } else {
    motor[0] = throttle - rollOutput + pitchOutput + yawOutput; // FL
    motor[1] = throttle + rollOutput + pitchOutput - yawOutput; // FR
    motor[2] = throttle - rollOutput - pitchOutput - yawOutput; // BL
    motor[3] = throttle + rollOutput - pitchOutput + yawOutput; // BR

    for (int i = 0; i < 4; i++) {
      motor[i] = constrain(motor[i], ESC_MIN_PULSE, ESC_MAX_PULSE);
    }
  }

  writeMotorPulses();
}

void setThrottle(int pct)
{
  if (!escArmed) {
    BTSerial.println("ERR: ESCs not armed.");
    return;
  }

  pct = constrain(pct, 0, 100);
  baseThrottle = pct;
  motorsSpinning = (pct > 0);
  digitalWrite(LED_PIN, motorsSpinning ? HIGH : LOW);
  BTSerial.printf("Throttle: %d %% (Mode: %s)\n", pct, currentMode == FLIGHT_MANUAL ? "MANUAL" : "STABILIZE");
}

void armEscs()
{
  if (escArmed) {
    BTSerial.println("Already armed.");
    return;
  }

  BTSerial.println("Arming ESCs … listen for the beeps.");
  writePulseAll(ESC_ARM_PULSE);
  delay(3000);
  escArmed = true;

  rollPID.SetMode(AUTOMATIC);
  pitchPID.SetMode(AUTOMATIC);
  yawPID.SetMode(AUTOMATIC);

  BTSerial.println("ESCs ARMED. Throttle set to 0 %.");
}

void disarmEscs()
{
  if (!escArmed) {
    BTSerial.println("Already disarmed.");
    return;
  }

  setThrottle(0);
  delay(100);
  writePulseAll(ESC_MIN_PULSE);
  escArmed = false;
  motorsSpinning = false;
  digitalWrite(LED_PIN, LOW);

  rollPID.SetMode(MANUAL);
  pitchPID.SetMode(MANUAL);
  yawPID.SetMode(MANUAL);

  BTSerial.println("ESCs DISARMED.");
}

void estop()
{
  BTSerial.println("!!! EMERGENCY STOP !!!");
  setThrottle(0);
  mixMotors(); // Force motors off
}

void runSingleMotor(uint8_t index) {
  if (!escArmed) {
    BTSerial.println("ERR: ESCs not armed.");
    return;
  }
  if (index >= 4) {
    BTSerial.println("ERR: Invalid motor index.");
    return;
  }

  currentMode = FLIGHT_MANUAL;
  for (uint8_t i = 0; i < 4; ++i) motor[i] = ESC_MIN_PULSE;

  motor[index] = map(50, 0, 100, ESC_MIN_PULSE, ESC_MAX_PULSE);
  writeMotorPulses();

  digitalWrite(LED_PIN, HIGH);
  motorsSpinning = true;
  BTSerial.printf("Motor %d running at 50%% throttle.\n", index);
}

void printStatus()
{
  BTSerial.printf("Roll: %.1f°, Pitch: %.1f°, Yaw: %.1f°\n", roll, pitch, yaw);
  BTSerial.printf("Motors: [%d, %d, %d, %d]\n", motor[0], motor[1], motor[2], motor[3]);
  BTSerial.printf("Mode: %s, Throttle: %d%%\n", currentMode == FLIGHT_MANUAL ? "MANUAL" : "STABILIZE", baseThrottle);
}

void switchMode(FlightMode mode) {
  currentMode = mode;
  if (escArmed) {
    rollPID.SetMode(mode == FLIGHT_STABILIZE ? AUTOMATIC : MANUAL);
    pitchPID.SetMode(mode == FLIGHT_STABILIZE ? AUTOMATIC : MANUAL);
    yawPID.SetMode(mode == FLIGHT_STABILIZE ? AUTOMATIC : MANUAL);
  }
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
    setThrottle(constrain(baseThrottle + 5, 0, 100));
  } else if (cmd.equals("-")) {
    setThrottle(constrain(baseThrottle - 5, 0, 100));
  } else if (cmd.startsWith("t ")) {
    int val = cmd.substring(2).toInt();
    setThrottle(val);
  } else if (cmd.startsWith("m")) {
    int motorIdx = cmd.substring(1).toInt();
    if (motorIdx >= 0 && motorIdx < 4) {
      runSingleMotor(motorIdx);
    } else {
      BTSerial.println("Invalid motor index. Use m0 to m3.");
    }
  } else if (cmd.equalsIgnoreCase("manual")) {
    switchMode(FLIGHT_MANUAL);
    BTSerial.println("Switched to MANUAL mode");
  } else if (cmd.equalsIgnoreCase("stabilize")) {
    switchMode(FLIGHT_STABILIZE);
    BTSerial.println("Switched to STABILIZE mode");
  } else if (cmd.equalsIgnoreCase("status")) {
    printStatus();
  } else if (cmd.startsWith("pid ")) {
    int space1 = cmd.indexOf(' ', 4);
    int space2 = cmd.indexOf(' ', space1 + 1);
    int space3 = cmd.indexOf(' ', space2 + 1);

    if (space1 > 0 && space2 > 0 && space3 > 0) {
      String axis = cmd.substring(4, space1);
      double kp = cmd.substring(space1 + 1, space2).toDouble();
      double ki = cmd.substring(space2 + 1, space3).toDouble();
      double kd = cmd.substring(space3 + 1).toDouble();

      if (axis.equalsIgnoreCase("roll")) {
        rollPID.SetTunings(kp, ki, kd);
      } else if (axis.equalsIgnoreCase("pitch")) {
        pitchPID.SetTunings(kp, ki, kd);
      } else if (axis.equalsIgnoreCase("yaw")) {
        yawPID.SetTunings(kp, ki, kd);
      }

      BTSerial.printf("%s PID: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", axis.c_str(), kp, ki, kd);
    }
  } else {
    BTSerial.println("Unknown command.");
  }

  lastCmdMs = millis();
}

void setup()
{
  BTSerial.begin("ESP32-Drone");
  pinMode(LED_PIN, OUTPUT);

  for (uint8_t i = 0; i < 4; ++i) {
    attachPwm(ESC_PINS[i], ESC_CHANNELS[i], ESC_FREQUENCY, ESC_RESOLUTION);
    writePwm(ESC_PINS[i], ESC_CHANNELS[i], pulseToDuty(ESC_MIN_PULSE));
  }

  if (!initMPU9250()) {
    BTSerial.println("Failed to initialize MPU9250! Check wiring.");
    while (1) {
      digitalWrite(LED_PIN, HIGH);
      delay(200);
      digitalWrite(LED_PIN, LOW);
      delay(200);
    }
  }

  rollPID.SetOutputLimits(-500, 500);
  pitchPID.SetOutputLimits(-500, 500);
  yawPID.SetOutputLimits(-500, 500);
  rollPID.SetSampleTime(10);
  pitchPID.SetSampleTime(10);
  yawPID.SetSampleTime(10);

  BTSerial.println("\n=== ESP32 Drone Flight Controller ===");
  BTSerial.println("Commands:");
  BTSerial.println("  arm         → arm ESCs");
  BTSerial.println("  disarm      → disarm ESCs");
  BTSerial.println("  estop       → emergency stop");
  BTSerial.println("  t XX        → throttle XX %");
  BTSerial.println("  + / -       → throttle up/down by 5%");
  BTSerial.println("  m0 to m3    → run specific motor at 50%");
  BTSerial.println("  manual      → switch to manual mode");
  BTSerial.println("  stabilize   → switch to stabilize mode");
  BTSerial.println("  status      → show drone status");
  BTSerial.println("  pid roll 4.0 0.02 0.0 → tune PID values");
}

void loop()
{
  handleBluetoothCommand();

  readIMU();

  if (escArmed && currentMode == FLIGHT_STABILIZE) {
    calculatePID();
  }

  mixMotors();

  if (motorsSpinning && (millis() - lastCmdMs > 10000UL)) {
    BTSerial.println("Safety timeout – motors off.");
    estop();
  }

  static bool ledState = false;
  if (escArmed && !motorsSpinning && millis() % 500 < 50) {
    digitalWrite(LED_PIN, ledState = !ledState);
  }

  delay(10); // 100Hz loop
}