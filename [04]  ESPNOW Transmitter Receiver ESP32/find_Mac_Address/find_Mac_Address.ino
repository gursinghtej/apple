#include "WiFi.h"

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_MODE_STA);       // Set Wi-Fi to station mode
  delay(100);                     // Let Wi-Fi subsystem initialize   -- earlier without it was not giving result
  Serial.println(WiFi.macAddress());  // Now get MAC
}

void loop() {
  // Nothing here
}




//68:25:DD:FD:4D:4C
// this is result mac address of my one of esp32 

/*
The function WiFi.macAddress() relies on the WiFi driver being initialized and active in Station mode. Even though WiFi.mode(WIFI_STA) sets the mode, the internal system sometimes needs a small amount of time to apply it and bring up the interface.

Without the delay, the code may try to get the MAC address before the Wi-Fi hardware is ready, leading to:

Empty output (e.g., 00:00:00:00:00:00)

Nothing printed

Intermittent behavior depending on system speed

*/