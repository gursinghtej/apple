#include <ESP32Servo.h>

#define ESC_PIN 2        // GPIO pin connected to ESC signal wire
#define POT_PIN 34       // Analog pin for potentiometer (optional)
#define MIN_PULSE_WIDTH 1000  // Minimum pulse width (1 ms, off)
#define MAX_PULSE_WIDTH 2000  // Maximum pulse width (2 ms, full throttle)

Servo esc;  // Create a Servo object to control the ESC

void setup() {
  Serial.begin(115200);
  
  // Attach the ESC to the specified pin
  esc.attach(ESC_PIN, MIN_PULSE_WIDTH, MAX_PULSE_WIDTH);
  
  // Arm the ESC by sending the minimum throttle signal
 // Serial.println("Arming ESC...");
  esc.write(500);  // Send 1000 µs pulse (minimum throttle)
  delay(5000);               // Wait 5 seconds for arming
 // Serial.println("ESC armed!");
}

void loop() {
  // Option 1: Control speed with a potentiometer
  int potValue = analogRead(POT_PIN);  // Read potentiometer (0-4095)
 int pulseWidth = map(potValue, 0, 4095, 500, MAX_PULSE_WIDTH);  // Map to 1000-2000 µs
  esc.write(pulseWidth);  // Send PWM signal to ESC
  Serial.print("Pulse Width: ");
  Serial.println(pulseWidth);
  
  // Option 2: Test with fixed speeds (uncomment to use)
  /*
  Serial.println("Testing low speed...");
  esc.write(1200);  // Low speed
  delay(3000);
  Serial.println("Testing medium speed...");
  esc.write(1500);  // Medium speed
  delay(3000);
  Serial.println("Testing high speed...");
  esc.write(1800);  // High speed
  delay(3000);
  */
  
  delay(100);  // Small delay for stability
}