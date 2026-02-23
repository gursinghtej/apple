#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

void setup() {
  Serial.begin(115200);         // For Serial Monitor
  SerialBT.begin("ESP32_Bridge"); // Bluetooth device name
  Serial.println("Bluetooth started. Connect with phone.");
}

void loop() {
  // From Serial Monitor → to Phone
  if (Serial.available()) {
    char ch = Serial.read();
    SerialBT.write(ch);
  }

  // From Phone → to Serial Monitor
  if (SerialBT.available()) {
    char ch = SerialBT.read();
    Serial.write(ch);
  }
}
