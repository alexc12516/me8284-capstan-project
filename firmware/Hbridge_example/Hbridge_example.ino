#define input1 9
#define input2 10

/*
This works with the DRV8833 H bridge
Connect your external power source to VCC and GND on the h bridge
connect two motor wires to out1 and out2
connect pin 9 to in1
connect pin 10 to in2

to control:
set both input pins to analog output - pwm
both pins to 0 - no movement
pin1 at 5V, pin2 at 0 - motor spins one direction - control speed with pwm on pin1
pin1 at 0, pin2 at 5V - motor spins in other direction - control speed with pwm on pin2


*/

void setup() {
  // put your setup code here, to run once:
  pinMode(input1, OUTPUT);
  pinMode(input2, OUTPUT);
  Serial.begin(9600);

}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.println("Full speed one way!");
  analogWrite(input1, 255);
  analogWrite(input2, 0);
  delay(2000);
  Serial.println("Stop 1");
  analogWrite(input1, 0);
  analogWrite(input2, 0);
  delay(2000);
  Serial.println("Full speed other way!");
  analogWrite(input1, 0);
  analogWrite(input2, 255);
  delay(2000);
  Serial.println("Stop 2");
  analogWrite(input1, 0);
  analogWrite(input2, 0);
  delay(2000);
  Serial.println("Half speed one way!");
  analogWrite(input1, 127);
  analogWrite(input2, 0);
  delay(2000);
  Serial.println("Stop 3");
  analogWrite(input1, 0);
  analogWrite(input2, 0);
  delay(2000);
  Serial.println("Half speed other way!");
  analogWrite(input1, 0);
  analogWrite(input2, 127);
  delay(2000);
  Serial.println("Stop 4");
  analogWrite(input1, 0);
  analogWrite(input2, 0);
  delay(2000);



}
