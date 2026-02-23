
import processing.serial.*;

Serial myPort;
float pitch = 0;
float roll  = 0;
String buffer = "";

void setup() {
  size(700, 700, P3D);
  println(Serial.list());

  // Directly open COM9
  String portName = "COM9";
  println("Attempting to open port: " + portName);
  try {
    myPort = new Serial(this, portName, 115200);
    myPort.bufferUntil('\n');
  } catch (Exception e) {
    println("Failed to open " + portName + ". Check connection and port.");
    noLoop();
    return;
  }

  smooth();
}

void draw() {
  background(40);
  lights();
  translate(width / 2, height / 2, 0);

  float tPitch = radians(pitch);
  float tRoll = radians(roll);

  // Draw axes
  pushMatrix();
  strokeWeight(2);
  stroke(255, 0, 0); line(0, 0, 0, 120, 0, 0);  // x-axis
  stroke(0, 255, 0); line(0, 0, 0, 0, 120, 0);  // y-axis
  stroke(0, 0, 255); line(0, 0, 0, 0, 0, 120);  // z-axis
  popMatrix();

  // Rotate and draw cube
  pushMatrix();
  rotateX(-tRoll);  // roll around X (negated for alignment)
  rotateY(tPitch);  // pitch around Y
  fill(180);
  stroke(0);
  strokeWeight(1);
  box(200);

  // Orientation marker
  translate(0, 0, 101);
  fill(255, 0, 0);
  noStroke();
  sphere(10);
  popMatrix();

  // Display text
  hint(DISABLE_DEPTH_TEST);
  fill(255);
  textSize(14);
  textAlign(LEFT, TOP);
  text("Pitch: " + nf(pitch, 1, 2) + "°", 10, 10);
  text("Roll:  " + nf(roll, 1, 2) + "°", 10, 28);
  hint(ENABLE_DEPTH_TEST);
}

void serialEvent(Serial p) {
  String line = p.readStringUntil('\n');
  if (line == null) return;
  line = line.trim();
  if (line.length() == 0) return;

  String[] parts = split(line, ',');
  if (parts.length >= 2) {
    try {
      pitch = float(parts[0]);
      roll  = float(parts[1]);
    } catch (Exception e) {
      println("Parse error: '" + line + "'");
    }
  } else {
    try {
      roll = float(line);
    } catch (Exception e) {
      println("Unexpected serial line: " + line);
    }
  }
}
