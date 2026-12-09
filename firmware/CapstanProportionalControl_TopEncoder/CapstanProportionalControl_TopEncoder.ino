#include "Arduino.h"
#include "Wire.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"

#define input1 9
#define input2 10
#define SENSOR1_CS 48 // this is the pin of the top encoder
MagneticSensorAS5048A motorSensor(SENSOR1_CS);
float gain = 750.0;
int outputPWM = 0;
float zeroTolerance = 0.1;
/*
assume the capstan starts off in its zero position - lever arm is straight up
need to make a mark at that point and then all angle positions are measured relative to that point

we'll run this thing without the batteries at first just to make sure that the motor spin is in the correct direction
*/
float zeroAngle;
float currentAngleAbs;
float angularDisp;
void setup() {
  // put your setup code here, to run once:
  motorSensor.init();
  Serial.begin(115200);
  Serial.println("Ensure the paddle is perfectly vertical.");
  analogWrite(input1, 0);
  analogWrite(input2, 0);
  delay(3000);
  Serial.println("Zeroing...");

  motorSensor.update();
  // need to initialize the "zero point" 
  zeroAngle = motorSensor.getAngle();
  // all measurements will be made relative to this zero position
  Serial.println("Angular Disp | Output PWM | Motor Spin Direction");
}

void loop() {
  // put your main code here, to run repeatedly:
  motorSensor.update();
  // first find the angle of the paddle 
  currentAngleAbs = motorSensor.getAngle();
  angularDisp = currentAngleAbs - zeroAngle; // this is the adjusted angle of the motor - the angular displacement from the zero point

  // now tell the motor what to do based on the current angle - in this case, we just want to make the motor push it back
  Serial.print(angularDisp);
  Serial.print(" ");
  outputPWM = int(gain * abs(angularDisp));
  // may need to use a saturation function or something to meet the pwm - high is 255, low is 80
  outputPWM = constrain(outputPWM, 150, 255);
  Serial.print(outputPWM);
  Serial.print(" ");
  

// the angularDisp if statements have been reversed to accomodate the rotation of the paddle rather than the motor
  if (angularDisp > zeroTolerance){
    analogWrite(input2, outputPWM);
    analogWrite(input1, 0);
    Serial.print("Motor CW ");
    Serial.println("Paddle CCW");
    

  }
  else if (angularDisp < -1*zeroTolerance){
    analogWrite(input2, 0);
    analogWrite(input1, outputPWM);
    Serial.print("Motor CCW ");

    Serial.println("Paddle CW");
  }
  else{
    analogWrite(input1, 0);
    analogWrite(input2, 0);
    Serial.println("No Movement");
  }
  


}
