#include <ESP32Servo.h>

#define ESC_PIN 2        // GPIO pin connected to ESC signal wire

#define MIN_PULSE_WIDTH 1000  // Minimum pulse width (1 ms, off)
#define MAX_PULSE_WIDTH 2000  // Maximum pulse width (2 ms, full throttle)

Servo esc;  // Create a Servo object to control the ESC

void setup() {
  Serial.begin(115200);
  
  // Attach the ESC to the specified pin
  esc.attach(ESC_PIN, MIN_PULSE_WIDTH, MAX_PULSE_WIDTH);
  
  // Arm the ESC by sending the minimum throttle signal
  Serial.println("Arming ESC...");
  esc.write(1500);  // Send 1000 µs pulse (minimum throttle)
  delay(5000);               // Wait 5 seconds for arming
  Serial.println("ESC armed!");
}

void loop() {

  esc.write(1000);  // Send PWM signal to ESC
  

  
  delay(10);  // Small delay for stability
}