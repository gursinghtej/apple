#include <Wire.h>

#define MPU9250_ADDR 0x68

// MPU9250 Registers
#define PWR_MGMT_1   0x6B
#define ACCEL_XOUT_H 0x3B
#define TEMP_OUT_H   0x41
#define GYRO_XOUT_H  0x43
#define WHO_AM_I     0x75

void setup() {
  Wire.begin(); // SDA=21, SCL=22 for ESP32
  Serial.begin(115200);
  delay(1000);

  // Wake up MPU9250
  writeRegister(PWR_MGMT_1, 0x00);  // Clear sleep bit

  // Check WHO_AM_I
  uint8_t who = readRegister(WHO_AM_I);
  Serial.print("WHO_AM_I: 0x");
  Serial.println(who, HEX);
  if (who != 0x71 && who != 0x68) {
    Serial.println("Unexpected device ID. Check your MPU model.");
  }
}

void loop() {
  int16_t ax = read16(ACCEL_XOUT_H);
  int16_t ay = read16(ACCEL_XOUT_H + 2);
  int16_t az = read16(ACCEL_XOUT_H + 4);

  int16_t tempRaw = read16(TEMP_OUT_H);

  int16_t gx = read16(GYRO_XOUT_H);
  int16_t gy = read16(GYRO_XOUT_H + 2);
  int16_t gz = read16(GYRO_XOUT_H + 4);

  Serial.println("=============");
  Serial.print("Accel (X,Y,Z): ");
  Serial.print(ax); Serial.print(", ");
  Serial.print(ay); Serial.print(", ");
  Serial.println(az);

  Serial.print("Temp: ");
  Serial.println(tempRaw / 340.0 + 36.53);  // °C

  Serial.print("Gyro (X,Y,Z): ");
  Serial.print(gx); Serial.print(", ");
  Serial.print(gy); Serial.print(", ");
  Serial.println(gz);

  delay(1000);
}

int16_t read16(uint8_t reg) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDR, 2);
  int16_t value = 0;
  if (Wire.available() == 2) {
    value = Wire.read() << 8 | Wire.read();
  }
  return value;
}

uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDR, 1);
  if (Wire.available()) return Wire.read();
  return 0xFF;
}

void writeRegister(uint8_t reg, uint8_t data) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(reg);
  Wire.write(data);
  Wire.endTransmission();
}
