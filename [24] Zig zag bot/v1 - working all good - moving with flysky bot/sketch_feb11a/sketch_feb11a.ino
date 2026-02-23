#define ENA 5
#define ENB 6
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

#define CH2 3   // Forward / Backward
#define CH4 11  // Left / Right

int throttle;
int steering;

int speedVal = 180;   // motor speed (0–255)

void setup()
{
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(CH2, INPUT);
  pinMode(CH4, INPUT);

  Serial.begin(9600);
}

void loop()
{
  throttle = pulseIn(CH2, HIGH);
  steering = pulseIn(CH4, HIGH);

  Serial.print("Throttle: ");
  Serial.print(throttle);
  Serial.print("  Steering: ");
  Serial.println(steering);

  // STOP zone
  if(throttle > 1400 && throttle < 1600 &&
     steering > 1400 && steering < 1600)
  {
    stopMotors();
  }

  // FORWARD
  else if(throttle >= 1600)
  {
    forward();
  }

  // BACKWARD
  else if(throttle <= 1400)
  {
    backward();
  }

  // RIGHT
  else if(steering >= 1600)
  {
    left();
  }

  // LEFT
  else if(steering <= 1400)
  {
    right();
  }
}

// FUNCTIONS

void forward()
{
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward()
{
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void right()
{
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void left()
{
  analogWrite(ENA, speedVal);
  analogWrite(ENB, speedVal);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void stopMotors()
{
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}