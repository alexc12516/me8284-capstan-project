#include "Arduino.h"
#include "Wire.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"

/*
bottom encoder - 
if I'm looking at the paddle
if I move the handle to the right(CW)
then the motor moves CCW
and the angular dipslacement from the bottom encoder is negative
and the angular velocity is negative 

conversely, if I move the handle to the left (CW)
the motor moves CW
and the angular displacement from the bottom encoder is positive
and the angular velocity is positive

so the angular velocity is calculated as ((position now) - (position before)) / time

and we are calculating the displacement error as position now - setpoint position
the derivative term should add power when the velocity is away from the setpoint, and should reduce power when the velocity is towards the setpoint
*/
#define input1 9
#define input2 10
#define SENSOR1_CS 53
MagneticSensorAS5048A motorSensor(SENSOR1_CS);
float gain_P = 75.0;
float gain_D = 10.0;
int outputPWM = 0;
float rawOutput;
float zeroTolerance = 1.0;
/*
assume the capstan starts off in its zero position - lever arm is straight up
need to make a mark at that point and then all angle positions are measured relative to that point

we'll run this thing without the batteries at first just to make sure that the motor spin is in the correct direction
*/
float zeroAngle;
float currentAngleAbs;
float angularDisp;
float angularVelocity;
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
  //Serial.println("Angular Disp | Output PWM | Motor Spin Direction");
}

void loop() {
  // put your main code here, to run repeatedly:
  motorSensor.update();
  // first find the angle of the paddle 
  currentAngleAbs = motorSensor.getAngle();
  angularDisp = currentAngleAbs - zeroAngle; // this is the adjusted angle of the motor - the angular displacement from the zero point
  //angularDisp should be positive when motor is rotated CW
  // negative when rotated CCW

  angularVelocity = motorSensor.getVelocity();
  // now tell the motor what to do based on the current angle - in this case, we just want to make the motor push it back
  // when motor is rotated CW, angular velocity should be positive

  Serial.print(angularDisp);
  Serial.print(" ");
  Serial.print(angularVelocity);
  rawOutput = gain_P * angularDisp + gain_D * angularVelocity; 
  Serial.print("  ");
  Serial.print(rawOutput);
  Serial.print("   ");

  outputPWM = int(abs(rawOutput));
  // may need to use a saturation function or something to meet the pwm - high is 255, low is 80
  outputPWM = constrain(outputPWM, 150, 255);
  Serial.print(outputPWM);
  Serial.print(" ");
  
  // we'll still implement our deadband here
  if (angularDisp > zeroTolerance || angularDisp < -1*zeroTolerance){
    if (rawOutput > 0.0){
      analogWrite(input1, outputPWM);
      analogWrite(input2, 0);
      Serial.println("CCW");
    } else if (rawOutput < 0.0){
      analogWrite(input1, 0);
      analogWrite(input2, outputPWM);
      Serial.println("CW");
    } else{
      analogWrite(input1, 0);
      analogWrite(input2, 0);
      Serial.println("No Movement");

    }


  } else{
    analogWrite(input1, 0);
    analogWrite(input2, 0);
    Serial.println("No Movement");

  }

/*
  if (angularDisp > zeroTolerance){
    analogWrite(input1, outputPWM);
    analogWrite(input2, 0);
    Serial.println("CCW");

  }
  else if (angularDisp < -1*zeroTolerance){
    analogWrite(input1, 0);
    analogWrite(input2, outputPWM);
    Serial.println("CW");
  }
  else{
    analogWrite(input1, 0);
    analogWrite(input2, 0);
    Serial.println("No Movement");
  }
  */


}
