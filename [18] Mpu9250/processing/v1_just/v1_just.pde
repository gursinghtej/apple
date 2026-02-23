import processing.serial.*;

Serial myPort;
String[] data;
float ax, ay, az, gx, gy, gz, temp;

void setup() {
  size(600, 400, P3D);
  printArray(Serial.list());
  myPort = new Serial(this, Serial.list()[0], 115200); // Change [0] if needed
  myPort.bufferUntil('\n');
}

void draw() {
  background(0);
  fill(255);
  textSize(16);
text("Accel: " + nf(ax,1,4) + ", " + nf(ay,1,4) + ", " + nf(az,1,4), 20, 30);
text("Gyro : " + nf(gx,1,4) + ", " + nf(gy,1,4) + ", " + nf(gz,1,4), 20, 60);

  text("Temp : " + nf(temp,1,2) + " °C", 20, 90);

  // Simple 3D box rotation using gyro data
  pushMatrix();
  translate(width/2, height/2);
  rotateX(radians(gx/100));
  rotateY(radians(gy/100));
  rotateZ(radians(gz/100));
  fill(0, 255, 0);
  box(100);
  popMatrix();
}

void serialEvent(Serial myPort) {
  String inString = myPort.readStringUntil('\n');
  if (inString != null) {
    inString = trim(inString);
    data = split(inString, ',');
    if (data.length == 7) {
      ax = float(data[0]);
      ay = float(data[1]);
      az = float(data[2]);
      gx = float(data[3]);
      gy = float(data[4]);
      gz = float(data[5]);
      temp = float(data[6]);
    }
  }
}
