#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <MPU6050_light.h>

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// MPU6050 setup
MPU6050 mpu(Wire);

// Ultrasonic sensor pins
#define TRIG_PIN 2
#define ECHO_PIN 3

// Button pin
#define BUTTON_PIN 15

// Standard angles for rounding (in degrees)
const int standardAngles[] = {0, 30, 45, 60, 90};
const int numStandardAngles = 5;

// Variables
bool freeze = false;           // toggle state for distance
float frozenDistance = 0;      // stored frozen distance
float levelOffset = 0.0;       // calibration offset

void setup() {
  Serial.begin(9600);

  // I2C for Raspberry Pi Pico
  Wire.setSDA(0);
  Wire.setSCL(1);
  Wire.begin();

  // OLED initialization
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 allocation failed");
    while (true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.display();

  // MPU6050 initialization
  byte status = mpu.begin();
  if (status != 0) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("MPU6050 NOT FOUND");
    display.display();
    while (true);
  }

  display.clearDisplay();
  display.println("Calibrating...");
  display.display();
  mpu.calcOffsets(true);
  delay(500);

  // Level calibration
  display.clearDisplay();
  display.println("Hold LEVEL 3s...");
  display.display();
  delay(3000);

  float sum = 0;
  for (int i = 0; i < 50; i++) {
    mpu.update();
    float angle = atan2(mpu.getAccX(), mpu.getAccZ()) * 90.0 / M_PI;
    sum += angle;
    delay(10);
  }
  levelOffset = sum / 50.0;

  // Ultrasonic setup
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Button setup
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Ready!");
  display.display();
  delay(1000);
}

float getElevationAngle() {
  mpu.update();
  float accX = mpu.getAccY();
  float accZ = mpu.getAccZ();

  float angleRad = atan2(accX, accZ);
  float angleDeg = angleRad * 180.0 / 1.25 + 6.5;

  if (angleDeg > 90) angleDeg = 90;
  if (angleDeg < -90) angleDeg = -90;

  return angleDeg - levelOffset;
}

int roundToStandard(float angle) {
  bool isNegative = angle < 0;
  float absAngle = abs(angle);

  int closest = standardAngles[0];
  float minDiff = abs(absAngle - closest);

  for (int i = 1; i < numStandardAngles; i++) {
    float diff = abs(absAngle - standardAngles[i]);
    if (diff < minDiff) {
      minDiff = diff;
      closest = standardAngles[i];
    }
  }
  return isNegative ? -closest : closest;
}

float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;

  return (duration * 0.0343) / 2.0;
}

void displayData(int roundedAngle, float distance) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Maria's Public School");

  display.setTextSize(2);
  display.setCursor(0, 16);
  display.print("Ang: ");
  display.print(roundedAngle);

  display.setTextSize(1);
  display.setCursor(90, 14);
  display.print(" ");
  display.println("o");

  display.setTextSize(2);
  display.setCursor(0, 42);
  display.print(distance, 1);
  display.println("cm");

  display.display();
}

void loop() {
  static bool lastButtonState = HIGH;
  bool buttonState = digitalRead(BUTTON_PIN);

  if (lastButtonState == HIGH && buttonState == LOW) {
    freeze = !freeze;
    if (freeze) frozenDistance = getDistance();
    delay(200);
  }
  lastButtonState = buttonState;

  float distance = freeze ? frozenDistance : getDistance();
  float angle = getElevationAngle();
  int roundedAngle = roundToStandard(angle);

  displayData(roundedAngle, distance);

  Serial.print("Angle: ");
  Serial.print(roundedAngle);
  Serial.print(" | Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(200);
}
