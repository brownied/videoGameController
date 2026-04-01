#include <Mouse.h>
#include <Wire.h>
#include <Keyboard.h>

float RateRoll, RatePitch, RateYaw;
float lastRoll = 0, lastPitch = 0, lastYaw = 0;
float totalRoll = 0, totalPitch = 0, totalYaw = 0;
float cRoll = 0, cPitch = 0, cYaw = 0;
float moveX, moveY;
float start, finish, elapsed, dt;
float sensitivity = .3;
int numCalibrations;
int xVal, yVal;

int pin = 4;
int resetPin = 7;
int caliPin = 8;

bool pressed = false;
bool resetPressed = false;
bool caliPressed = false;
bool vertical = false;

#define gyroAddress 0x68

void gyro_signals(void){
  //Pull data
  Wire.beginTransmission(gyroAddress);
  Wire.write(0x43);
  Wire.endTransmission();
  Wire.requestFrom(gyroAddress, 6);

  int16_t GyroX = Wire.read() << 8 | Wire.read();
  int16_t GyroY = Wire.read() << 8 | Wire.read();
  int16_t GyroZ = Wire.read() << 8 | Wire.read();

  RatePitch= (float)GyroX / 65.5 ; //65.5 is the LSB sensitivity (?)
  RateRoll = (float)GyroY / 65.5;
  RateYaw = (float)GyroZ / 65.5;
}

void calibrateGyro(){
  cRoll = 0;
  cPitch = 0;
  cYaw = 0;
  Serial.println("Calibrating for 2 seconds, do not move MPU6050");
  for (numCalibrations = 0; numCalibrations < 2000; numCalibrations++ ){
    gyro_signals();
    cRoll += RateRoll;
    cYaw += RateYaw;
    cPitch += RatePitch;
    delay(1);
  }
  cRoll /= 2000;
  cYaw /= 2000;
  cPitch /= 2000;
  Serial.println("Calibration Finished!");
}

void setup() {
  // Keyboard.begin();
  Mouse.begin();
  Wire.setClock(400000);
  Wire.begin();
  delay(250);

  //Activate MPU 6050
  Wire.beginTransmission(gyroAddress);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission();

  //Set Low Pass Filter
  Wire.beginTransmission(gyroAddress);
  Wire.write(0x1A);
  Wire.write(0x05);
  Wire.endTransmission();

  //Set Full Scale Range
  Wire.beginTransmission(gyroAddress);
  Wire.write(0x1B);
  Wire.write(0x8);
  Wire.endTransmission();

  pinMode(pin, INPUT_PULLUP);
  pinMode(resetPin, INPUT_PULLUP);
  pinMode(caliPin, INPUT_PULLUP);
  Serial.begin(9600);

  
  calibrateGyro();
  
  
}

void loop() {

  /* Handle joystick inputs and map to keyboard */
  xVal = analogRead(A0);
  yVal = analogRead(A1);
  Keyboard.releaseAll();

  if (yVal < 500){
    Keyboard.press('w');
  }
  if (yVal > 600) {
    Keyboard.press('s');
  }
  if (xVal < 500){
    Keyboard.press('a');
  }
  if (xVal > 530){
    Keyboard.press('d');
  }

  /* Handle button clicks and map to mouse clicks */
  int buttonState = digitalRead(pin);
  int resetState = digitalRead(resetPin);
  int caliState = digitalRead(caliPin);

  // Main button
  if (buttonState == LOW && !pressed) {
    //Serial.println("Clicked!");
    Mouse.click(); // simulate mouse click
    pressed = true;
  }
  if (buttonState == HIGH) {
    //Mouse.release();
    pressed = false;
  }

  // Right click button, secondary button
  if (resetState == LOW && !resetPressed) {
    Serial.println("Reset Clicked!");
    Mouse.click(MOUSE_RIGHT); // Right click
    resetPressed = true;
  }
  if (resetState == HIGH) {
    resetPressed = false;
  }

  if (caliState == LOW && !caliPressed){
    calibrateGyro();
    caliPressed = true;
    delay(50);
  }

  if (caliState == HIGH){
    caliPressed = false;
  }

  /* Handle Gyro and cursor movement */
  gyro_signals();
  RatePitch -= cPitch; // Subtract calibrated value from raw value
  RateYaw -= cYaw;
  RateRoll -= cRoll;

  Serial.print("Roll rate [degrees / s] == ");
  Serial.print(RateRoll);
  Serial.print(" Pitch rate [degrees / s] == ");
  Serial.print(RatePitch);
  Serial.print(" Yaw rate [degrees / s] == ");
  Serial.println(RateYaw);

  //If bread board is vertical, values need to be swapped
  if (vertical) {
    moveX = RatePitch;
    moveY = RateYaw;
  }
  //If bread board is flat
  else{
    moveX = -RateYaw;
    moveY = RatePitch;
  }

  //Adjust movements based on sensitivity
  moveX *= sensitivity;
  moveY *= sensitivity;

  //Move the mouse
  Mouse.move(moveX, moveY);

  /*
  finish = millis();
  elapsed = finish - start;
  dt = elapsed/1000;

  totalPitch += .5 * (RatePitch + lastPitch) * dt;
  totalYaw += .5 * (RateYaw + lastYaw) * dt;
  totalRoll += .5 * (RateRoll + lastRoll) * dt;

  lastPitch = RatePitch;
  lastYaw = RateYaw;
  lastRoll = RateRoll;

  Serial.print("Roll degrees == ");
  Serial.print(totalRoll);
  Serial.print(" Pitch degrees == ");
  Serial.print(totalPitch);
  Serial.print(" Yaw degrees == ");
  Serial.println(totalYaw);
  */
}