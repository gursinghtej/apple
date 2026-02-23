String CommandFromPC;

const int irSensorPin = 8;  // IR sensor output connected to digital pin 8

void setup() {
  CommandFromPC = "";
  Serial.begin(9600);
  pinMode(irSensorPin, INPUT);  // Set IR sensor pin as input
}

void loop() {
  if (Serial.available() > 0) {
    CommandFromPC = Serial.readStringUntil('\n');

    if (CommandFromPC == "HELLO Arduino") {
      Serial.println("What is thy bidding, my master?");
      
    } else if (CommandFromPC == "CHECK OBSTACLE") {
      int sensorValue = digitalRead(irSensorPin);
      
      if (sensorValue == LOW) {
        Serial.println("Obstacle detected!");
      } else {
        Serial.println("No obstacle.");
      }
    }
  }
}
