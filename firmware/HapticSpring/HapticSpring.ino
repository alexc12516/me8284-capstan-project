// HapticSpring: virtual spring with adjustable stiffness, CSV logging of both encoders and the load cell.
#include "Arduino.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"
#include "Adafruit_HX711.h"
#include "config.h"

MagneticSensorAS5048A encMotor(PIN_ENCODER_MOTOR_CS);
MagneticSensorAS5048A encTop(PIN_ENCODER_TOP_CS);
Adafruit_HX711 hx711(PIN_LOAD_DAT, PIN_LOAD_CLK);

bool  spring_on = false;
float k_spring  = K_SPRING_DEFAULT;
float theta0_m  = 0.0f;
float theta0_t  = 0.0f;
long  load_raw = 0, load_tare = 0;

unsigned long t_next = 0, t_start = 0, loop_us = 0, loop_max = 0;
unsigned int  log_count = 0;
long    log_val[7];
uint8_t log_field = 7;
char  cmd[24];
uint8_t cmd_len = 0;

// Motor duty in [-1, 1], lifted past the dead zone.
void setDuty(float u) {
  u = constrain(u * MOTOR_DIR, -1.0f, 1.0f);
  float mag = fabs(u);
  mag = (mag < DUTY_EPS) ? 0.0f : DUTY_MIN + (1.0f - DUTY_MIN) * mag;
  int pwm = (int)(constrain(mag, 0.0f, 1.0f) * 255.0f + 0.5f);
  if (u >= 0) { analogWrite(PIN_MOTOR_IN1, pwm); analogWrite(PIN_MOTOR_IN2, 0); }
  else        { analogWrite(PIN_MOTOR_IN1, 0);   analogWrite(PIN_MOTOR_IN2, pwm); }
}

// Handle angle [rad] from the motor encoder.
float handleAngleMotor() { return (R_CAPSTAN / R_SECTOR) * (encMotor.getAngle() - theta0_m); }

// Handle angle [rad] from the top encoder.
float handleAngleTop() { return TOP_DIR * (encTop.getAngle() - theta0_t); }

// Non-blocking load cell read.
void readLoadCell() {
  if (!hx711.isBusy()) load_raw = hx711.readChannelRaw(CHAN_A_GAIN_128);
}

// Zero both encoders and the load cell.
void zeroAll() {
  encMotor.update(); encTop.update();
  theta0_m = encMotor.getAngle();
  theta0_t = encTop.getAngle();
  load_tare = load_raw;
}

// Handle force [N] to duty.
float forceToDuty(float force) {
  float tau = (R_CAPSTAN / R_SECTOR) * L_HANDLE * force;
  return tau / TAU_MAX;
}

// O off, Z zero, S spring on, K<k> stiffness [N/m].
void handleCommand(const char *c) {
  float v = atof(c + 1);
  switch (toupper(c[0])) {
    case 'O': spring_on = false; setDuty(0); break;
    case 'Z': zeroAll(); break;
    case 'S': spring_on = true; break;
    case 'K': if (v > 0) k_spring = v; break;
  }
  Serial.print(F("# spring=")); Serial.print(spring_on);
  Serial.print(F(" k=")); Serial.println(k_spring);
}

// Fast print of v/1000 with 3 decimals.
void printFixed3(long v) {
  char buf[16], *p = buf;
  if (v < 0) { *p++ = '-'; v = -v; }
  ldiv_t q = ldiv(v, 1000);
  ultoa(q.quot, p, 10);
  p += strlen(p);
  int f = q.rem;
  *p++ = '.';
  *p++ = '0' + f / 100;
  *p++ = '0' + (f / 10) % 10;
  *p++ = '0' + f % 10;
  *p = 0;
  Serial.write(buf, p - buf);
}

void printLong(long v) {
  char buf[12];
  ltoa(v, buf, 10);
  Serial.write(buf, strlen(buf));
}

void readSerial() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (cmd_len) { cmd[cmd_len] = 0; handleCommand(cmd); cmd_len = 0; }
    } else if (cmd_len < sizeof(cmd) - 1) {
      cmd[cmd_len++] = ch;
    }
  }
}

void setup() {
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  TCCR2B = (TCCR2B & 0b11111000) | 0x01;  // 31 kHz PWM
  setDuty(0);
  hx711.begin();
  Serial.begin(SERIAL_BAUD);
  encMotor.init();
  encTop.init();
  for (uint8_t t = 0; t < 6; t++) load_raw = hx711.readChannelRaw(CHAN_A_GAIN_128);  // settle the load cell
  zeroAll();
  Serial.println(F("# HapticSpring ready. Motor OFF. Centre the handle, send Z, then S."));
  Serial.println(F("t_ms,x_mm,x_top_mm,F_N,duty,load_g,loop_us"));
  t_start = micros();
  t_next  = t_start + LOOP_PERIOD_US;
}

void loop() {
  readSerial();

  // Fixed 1 kHz loop
  unsigned long now = micros();
  if ((long)(now - t_next) < 0) return;
  loop_us = now - (t_next - LOOP_PERIOD_US);
  if (loop_us > loop_max) loop_max = loop_us;
  t_next += LOOP_PERIOD_US;
  if ((long)(now - t_next) > (long)LOOP_PERIOD_US) t_next = now + LOOP_PERIOD_US;

  encMotor.update();
  encTop.update();
  readLoadCell();
  float x_m = L_HANDLE * handleAngleMotor();
  float x_t = L_HANDLE * handleAngleTop();
  float x = CONTROL_ENCODER_TOP ? x_t : x_m;

  // Spring F = -k x
  float force = spring_on ? constrain(-k_spring * x, -F_LIMIT, F_LIMIT) : 0.0f;
  float u = forceToDuty(force);

  setDuty(u);

  // Log at 100 Hz, one field per cycle
  if (++log_count >= LOG_DECIMATION) {
    log_count = 0;
    log_val[0] = (now - t_start) / 1000UL;
    log_val[1] = lround(x_m * 1e6f);
    log_val[2] = lround(x_t * 1e6f);
    log_val[3] = lround(force * 1000.0f);
    log_val[4] = lround(constrain(u, -1.0f, 1.0f) * 1000.0f);
    log_val[5] = lround((load_raw - load_tare) * 1000.0f / LOAD_COUNTS_PER_G);
    log_val[6] = loop_max;
    loop_max = 0;
    log_field = 0;
  }
  if (log_field < 7) {
    if (log_field >= 1 && log_field <= 5) printFixed3(log_val[log_field]);
    else printLong(log_val[log_field]);
    Serial.write(log_field < 6 ? ',' : '\n');
    log_field++;
  }
}
