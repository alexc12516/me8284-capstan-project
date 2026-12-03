This is test code for using the AS5048a encoder with an Arduino using the SPI pins.  The test code is written for the Arduino Mega2560 - 
I have included instructions for how to adapt this code for an Arduino Uno or other microcontrollers.

Wiring Instructions:

<img width="782" height="486" alt="AS5048a_Wiring" src="https://github.com/user-attachments/assets/9cf1c6f5-5748-4561-bb6d-5cb2297e7014" />

There are 8 connections on the SPI side of the AS5048a encoder board.  We will only be using the six connections in the middle (ignore the two GND pins on the far left and far right)

Arduino Mega2560 Wiring Diagram

<img width="673" height="912" alt="Screenshot 2026-12-03 120733" src="https://github.com/user-attachments/assets/49f16cc6-22f8-4241-aa5a-8213a25913e6" />
 

How to adapt code and wiring for the Arduino Uno:

Wiring diagram for the Arduino Uno:  

<img width="1102" height="717" alt="Screenshot 2026-12-03 123110" src="https://github.com/user-attachments/assets/1df5f35b-f557-4685-a81f-962460101f14" />

In the Arduino code, you will need to change the value of the nCS pin. 


This website lists the SPI pins (nCS, CLK, MOSI, and MISO pins) : https://docs.arduino.cc/language-reference/en/functions/communication/SPI/

Note: the SPI Pins website refers to the SPI pins by their alternate names - the table below shows how the names correspond with each other and their associated pins. 

| Encoder Pin Label | Corresponding SPI Pin Name | Arduino Mega2560 Pin | Arduino Uno Pin |
| --- | --- | --- | --- |
| nCS | CS | 53 (default value)* | 10 (default value)* | 
| CLK | SCK | 52 | 13 |
| MOSI | COPI | 51 | 11 |
| MISO | CIPO | 50 | 12|

*the pin can be redefined in the code if you wish

Code:

The code uses the SimpleFOC library for controlling the encoder.  The Github is linked below. 

SimpleFOC Github for AS5048a: https://github.com/simplefoc/Arduino-FOC-drivers/blob/master/src/encoders/as5048a/README.md






