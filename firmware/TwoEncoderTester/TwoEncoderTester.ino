#include "Arduino.h"
#include "Wire.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"
/*
In Arduino IDE, ensure that the libraries above are installed 
https://docs.arduino.cc/language-reference/en/functions/communication/SPI/


For an Arduino Mega
50 = cipo = miso
51 = copi = mosi
52 = sck = sck
53 = ncs

both encoders share cipo, copi, and sck pins
*/
#define SENSOR1_CS 53 // some digital pin that you're using as the nCS pin
#define SENSOR2_CS 48 // 2nd encoder
MagneticSensorAS5048A sensor1(SENSOR1_CS);
MagneticSensorAS5048A sensor2(SENSOR2_CS);


float zeroAngle1;
float zeroAngle2;
void setup() {
    sensor1.init();
    sensor2.init();
    Serial.begin(115200);
    sensor1.update();
    sensor2.update();
  // need to initialize the "zero point" 
    zeroAngle1 = sensor1.getAngle();
    zeroAngle2 = sensor2.getAngle();
}
//MagneticSensorAS5048A sensor1(SENSOR1_CS, true, mySPISettings);



void loop() {
  // read the value from the sensor:
  

   // update the sensor (only needed if using the sensor without a motor)
    sensor1.update();
    sensor2.update();
    // get the angle, in radians, including full rotations
    float a1 = sensor1.getAngle();
    float a2 = sensor2.getAngle();
    Serial.print(a1);
    Serial.print("    ");
    Serial.print(a2);
    Serial.print("    ");
    Serial.print(a1-zeroAngle1);
    Serial.print("    ");
    Serial.println(a2-zeroAngle2);

    // get the velocity, in rad/s - note: you have to call getAngle() on a regular basis for it to work
    //float v1 = sensor1.getVelocity();
    //Serial.print(" ");
    //Serial.println(v1);
    // get the angle, in radians, no full rotations
    //float a2 = sensor1.getCurrentAngle();

    // get the raw 14 bit value
    //uint16_t raw = sensor1.readRawAngle();

    // read the CORDIC magnitude value, a measure of the magnet field strength
    //float m1 = sensor1.readMagnitude();
    
    // check for errors
    /*
    if (sensor1.isErrorFlag()) {
        AS5048Error error = sensor1.clearErrorFlag();
        if (error.parityError) { // also error.framingError, error.commandInvalid
            pass;        
        }
    }
    */
    // get diagnostics
    AS5048Diagnostics diagnostics = sensor1.readDiagnostics();
    
}
