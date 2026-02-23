#include <Wire.h>

#define MPU9250_ADDR 0x68
#define PWR_MGMT_1    0x6B
#define ACCEL_XOUT_H  0x3B
#define TEMP_OUT_H    0x41
#define GYRO_XOUT_H   0x43
#define WHO_AM_I      0x75

struct Vector3 {
  float x, y, z;
};

Vector3 accelBias = {0, 0, 0};
Vector3 gyroBias  = {0, 0, 0};

void setup() {
  Wire.begin();
  Serial.begin(115200);
  delay(1000);

  writeRegister(PWR_MGMT_1, 0x00); // Wake up sensor

  uint8_t who = readRegister(WHO_AM_I);
  if (who != 0x71 && who != 0x68) {
    Serial.println("Error: MPU not detected");
    while (1);
  }

  calibrateMPU(500);
}

void loop() {
  Vector3 accel, gyro;
  float temp;
  readMPUData(accel, gyro, temp);

  // Apply calibration
  accel.x -= accelBias.x;
  accel.y -= accelBias.y;
  accel.z -= accelBias.z;
  gyro.x  -= gyroBias.x;
  gyro.y  -= gyroBias.y;
  gyro.z  -= gyroBias.z;

  // Convert to real units
  float ax_g = accel.x / 16384.0;  // g
  float ay_g = accel.y / 16384.0;
  float az_g = accel.z / 16384.0;
  float gx_dps = gyro.x / 131.0;   // deg/sec
  float gy_dps = gyro.y / 131.0;
  float gz_dps = gyro.z / 131.0;

  // Send in CSV format: ax,ay,az,gx,gy,gz,temp
  Serial.print(ax_g, 4); Serial.print(",");
  Serial.print(ay_g, 4); Serial.print(",");
  Serial.print(az_g, 4); Serial.print(",");
  Serial.print(gx_dps, 4); Serial.print(",");
  Serial.print(gy_dps, 4); Serial.print(",");
  Serial.print(gz_dps, 4); Serial.print(",");
  Serial.println(temp, 2);

  delay(50); // ~20Hz update
}


void calibrateMPU(int samples) {
  Vector3 accelSum = {0, 0, 0};
  Vector3 gyroSum  = {0, 0, 0};

  for (int i = 0; i < samples; i++) {
    Vector3 accel, gyro;
    float temp;
    readMPUData(accel, gyro, temp);

    accelSum.x += accel.x;
    accelSum.y += accel.y;
    accelSum.z += accel.z - 16384.0; // remove 1g
    gyroSum.x  += gyro.x;
    gyroSum.y  += gyro.y;
    gyroSum.z  += gyro.z;

    delay(5);
  }

  accelBias.x = accelSum.x / samples;
  accelBias.y = accelSum.y / samples;
  accelBias.z = accelSum.z / samples;
  gyroBias.x  = gyroSum.x / samples;
  gyroBias.y  = gyroSum.y / samples;
  gyroBias.z  = gyroSum.z / samples;
}

void readMPUData(Vector3 &accel, Vector3 &gyro, float &temp) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(ACCEL_XOUT_H);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDR, 14);

  if (Wire.available() == 14) {
    accel.x = (Wire.read() << 8 | Wire.read());
    accel.y = (Wire.read() << 8 | Wire.read());
    accel.z = (Wire.read() << 8 | Wire.read());

    int16_t tempRaw = (Wire.read() << 8 | Wire.read());
    temp = tempRaw / 340.0 + 36.53;

    gyro.x = (Wire.read() << 8 | Wire.read());
    gyro.y = (Wire.read() << 8 | Wire.read());
    gyro.z = (Wire.read() << 8 | Wire.read());
  }
}

uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU9250_ADDR, 1);
  return Wire.available() ? Wire.read() : 0xFF;
}

void writeRegister(uint8_t reg, uint8_t data) {
  Wire.beginTransmission(MPU9250_ADDR);
  Wire.write(reg);
  Wire.write(data);
  Wire.endTransmission();
}
