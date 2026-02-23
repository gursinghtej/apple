#define ENA 5
#define ENB 6
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

#define CH2 3
#define CH4 11

int throttle;
int steering;

int speedVal = 180;

int count = 0;
int mode = 0;

unsigned long lastChangeTime = 0;
const unsigned long interval = 15000; // 15 sec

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

  lastChangeTime = millis();
}

void loop()
{
  // Change mode every 15 seconds
  if(millis() - lastChangeTime >= interval)
  {
    count++;
    mode = count % 3;
    lastChangeTime = millis();

    Serial.print("MODE CHANGED TO: ");
    Serial.println(mode);
  }

  throttle = pulseIn(CH2, HIGH);
  steering = pulseIn(CH4, HIGH);

  Serial.print("Throttle: ");
  Serial.print(throttle);
  Serial.print(" Steering: ");
  Serial.print(steering);
  Serial.print(" Mode: ");
  Serial.println(mode);

  // Select control based on mode
  if(mode == 0)
  {
    normalControl();
  }
  else if(mode == 1)
  {
    swappedControl();
  }
  else if(mode == 2)
  {
    swappedControl1();
  }

  delay(50);
}

// MODE 0
void normalControl()
{
  if(throttle > 1400 && throttle < 1600 &&
     steering > 1400 && steering < 1600)
    stopMotors();

  else if(throttle >= 1600)
    forward();

  else if(throttle <= 1400)
    backward();

  else if(steering >= 1600)
    left();

  else if(steering <= 1400)
    right();
}

// MODE 1
void swappedControl()
{
  if(throttle > 1400 && throttle < 1600 &&
     steering > 1400 && steering < 1600)
    stopMotors();

  else if(throttle >= 1600)
    backward();

  else if(throttle <= 1400)
    forward();

  else if(steering >= 1600)
    right();

  else if(steering <= 1400)
    left();
}

// MODE 2
void swappedControl1()
{
  if(throttle > 1400 && throttle < 1600 &&
     steering > 1400 && steering < 1600)
    stopMotors();

  else if(throttle >= 1600)
    left();

  else if(throttle <= 1400)
    right();

  else if(steering >= 1600)
    forward();

  else if(steering <= 1400)
    backward();
}

// MOTOR FUNCTIONS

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