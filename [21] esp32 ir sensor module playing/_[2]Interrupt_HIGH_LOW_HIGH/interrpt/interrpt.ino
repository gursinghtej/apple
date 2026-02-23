#define IR_PIN 4      // IR sensor pin
#define LED_PIN 2     // LED pin
//#define COUNT_PIN 2   // Assuming output pin is for the LED

volatile bool lastState = HIGH;
volatile bool sawHigh = false;

volatile bool objectDetected = false;  // shared flag between ISR and main code
volatile int count = 0;                // shared count variable
unsigned long lastPrint = 0;           // To print count every 5 seconds
unsigned long timeSinceLastUpdate = 0; // To update object detection timing

// This function runs automatically when the IR sensor changes state
void IRAM_ATTR handleIRChange() {
  int currentState = digitalRead(IR_PIN);

  if(lastState == HIGH && currentState == LOW) {
    sawHigh = true;
  }
  else if(lastState == LOW && currentState == HIGH) {
    if(sawHigh) {
      count++;
      objectDetected = true;  // Object detected when count increments
      sawHigh = false;
    }
  }

  lastState = currentState;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(IR_PIN, INPUT);

  // Attach interrupt to the IR sensor pin (handleIRChange function triggers on any change in state)
  attachInterrupt(digitalPinToInterrupt(IR_PIN), handleIRChange, CHANGE);

  Serial.println("Interrupt demo with object count ready!");
}

void loop() {
  // Update LED state based on object detection
  if (objectDetected) {
    digitalWrite(LED_PIN, HIGH);  // Turn LED on if object is detected
    objectDetected = false;  // Reset object detection flag after LED is triggered
  } else {
    digitalWrite(LED_PIN, LOW);  // Turn LED off otherwise
  }

  // Optional: Print current count every 5 seconds
  if (millis() - lastPrint >= 5000) {
    Serial.print("Counts: ");
    Serial.println(count);
    lastPrint = millis();
  }
}
