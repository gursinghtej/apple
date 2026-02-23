#include <Wire.h>

#define MPU9250 0x68
#define PWR_MGMT_1 0x6B
#define ACCEL_XOUT_H 0x3B
#define WHO_AM_I 0x75

int16_t read16(uint8_t reg){
  Wire.beginTransmission(MPU9250);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250, (uint8_t)2);
  int16_t value = 0;
  if (Wire.available() == 2){
    value = (int16_t)(Wire.read() << 8 | Wire.read());
  }
  return value;
}

uint8_t readRegister(uint8_t reg){
  Wire.beginTransmission(MPU9250);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250, (uint8_t)1);
  if (Wire.available()) return Wire.read();
  return 0xFF;
}

void writeRegister(uint8_t reg, uint8_t data){
  Wire.beginTransmission(MPU9250);
  Wire.write(reg);
  Wire.write(data);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  delay(1000);

  writeRegister(PWR_MGMT_1, 0x00); // wake up

  uint8_t who = readRegister(WHO_AM_I);
  Serial.print("WHO_AM_I : 0x");
  Serial.println(who, HEX);

  if (who != 0x71 && who != 0x68){
    Serial.println("Unexpected device IO. Check your MPU Module");
  }

  delay(100);
}

void loop() {
  // read raw accelerometer (16-bit)
  int16_t ax_raw = read16(ACCEL_XOUT_H + 0);
  int16_t ay_raw = read16(ACCEL_XOUT_H + 2);
  int16_t az_raw = read16(ACCEL_XOUT_H + 4);

  // scale: default accel sensitivity is ±2g => 16384 LSB/g
  const float aScale = 16384.0;

  float ax = (float)ax_raw / aScale;
  float ay = (float)ay_raw / aScale;
  float az = (float)az_raw / aScale;

  // compute roll & pitch from accelerometer (in radians)
  // roll: rotation around X-axis; pitch: rotation around Y-axis
  float roll  = atan2(ay, az);
  float pitch = atan2(-ax, sqrt(ay*ay + az*az));

  // convert to degrees
  float rollDeg  = roll * 180.0 / PI;
  float pitchDeg = pitch * 180.0 / PI;

  // send as CSV: pitch,roll\n
  Serial.print(pitchDeg, 2);
  Serial.print(",");
  Serial.println(rollDeg, 2);

  delay(20); // 50 Hz
}
