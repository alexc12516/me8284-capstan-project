#include "Arduino.h"
#include "Wire.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"
/*
In Arduino IDE, ensure that the libraries above are installed 

SPI Pins:
https://docs.arduino.cc/language-reference/en/functions/communication/SPI/


For an Arduino Mega
50 = cipo = miso
51 = copi = mosi
52 = clk = sck
53 = cs = ncs

For an Arduino Uno

12 = cipo = miso
11 = copi = mosi
13 = clk = sck
10 - cs = ncs

NOTE: even though the CS/nCS pin is listed as 53 and 10 for the Arduino Mega and Uno respectively, you can choose any digital pin you want. 
The listed pins are just the default ones of the respective microcontroller. 
*/
// if using an Arduino Mega:
#define SENSOR1_CS 53 // some digital pin that you're using as the nCS pin

// if using an Arduino Uno
//#define SENSOR1_CS 10
MagneticSensorAS5048A sensor1(SENSOR1_CS);



void setup() {
    sensor1.init();
    Serial.begin(9600);
}
//MagneticSensorAS5048A sensor1(SENSOR1_CS, true, mySPISettings);



void loop() {
  // read the value from the sensor:
  

   // update the sensor (only needed if using the sensor without a motor)
    sensor1.update();

    // get the angle, in radians, including full rotations
    float a1 = sensor1.getAngle();
    Serial.println(a1);
    // get the velocity, in rad/s - note: you have to call getAngle() on a regular basis for it to work
    float v1 = sensor1.getVelocity();
    //Serial.print(" ");
    //Serial.println(v1);
    // get the angle, in radians, no full rotations
    float a2 = sensor1.getCurrentAngle();

    // get the raw 14 bit value
    uint16_t raw = sensor1.readRawAngle();

    // read the CORDIC magnitude value, a measure of the magnet field strength
    float m1 = sensor1.readMagnitude();
    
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
