String CommandFromPC;


void setup() {
  // put your setup code here, to run once:

  CommandFromPC = "";
  Serial.begin(9600);
}

void loop() {
  // put your main code here, to run repeatedly:

  if ( Serial.available() > 0)
  {
    CommandFromPC = Serial.readStringUntil('\n');
    if(CommandFromPC == "HELLO Arduino"){
      Serial.println("what is Thy Bidding My Master");
    }
  }

}
