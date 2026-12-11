// HapticSpring: virtual spring/wall, sine excitation, two encoders + load cell, CSV logging; settings in config.h, usage in README.md.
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

enum Mode { MODE_OFF, MODE_SPRING, MODE_WALL, MODE_EXCITE, MODE_DUTY };
Mode mode = MODE_OFF;

float k_spring = K_SPRING_DEFAULT;
float b_damp   = B_DAMP_DEFAULT;
float x_rest   = 0.0f;      // spring rest position x0 [m]
float theta0_m = 0.0f;      // motor encoder angle at the zero position [rad]
float theta0_t = 0.0f;      // top encoder angle at the zero position [rad]
long  load_raw = 0, load_tare = 0;  // HX711 counts, last reading and zero
float exc_f    = 1.0f;      // excitation frequency [Hz]
float exc_U    = 0.0f;      // excitation amplitude (duty, 0..1)
float duty_test = 0.0f;
float duty_min  = DUTY_MIN;  // friction lift, tunable with M<0..255>
bool  logging  = true;

float x_prev = 0.0f, v_filt = 0.0f;
unsigned long t_next = 0, t_start = 0, t_exc0 = 0, loop_us = 0, loop_max = 0;
unsigned int  log_count = 0;
long    log_val[7];
uint8_t log_field = 7;     // next CSV field to print, 7 = row done
unsigned long t_sense_max = 0, t_load_max = 0, t_ctrl_max = 0, t_log_max = 0;  // slowest stage times [us], shown by 'T'
char  cmd[24];
uint8_t cmd_len = 0;

// Drive the DRV8833 with duty u in [-1, 1], lifting non-zero commands past the dead zone.
void setDuty(float u) {
  u = constrain(u * MOTOR_DIR, -1.0f, 1.0f);
  float mag = fabs(u);
  mag = (mag < DUTY_EPS) ? 0.0f : duty_min + (1.0f - duty_min) * mag;
  int pwm = (int)(constrain(mag, 0.0f, 1.0f) * 255.0f + 0.5f);
  if (u >= 0) { analogWrite(PIN_MOTOR_IN1, pwm); analogWrite(PIN_MOTOR_IN2, 0); }
  else        { analogWrite(PIN_MOTOR_IN1, 0);   analogWrite(PIN_MOTOR_IN2, pwm); }
}

// Handle angle from the motor encoder [rad]; getAngle() already counts full turns (eqs. 1-2).
float handleAngleMotor() { return (R_CAPSTAN / R_SECTOR) * (encMotor.getAngle() - theta0_m); }

// Handle angle from the top encoder on the pivot [rad] (eq. 3).
float handleAngleTop() { return TOP_DIR * (encTop.getAngle() - theta0_t); }

// Read the HX711 only when a sample is ready (about 80 Hz) so the loop never waits; channel A, gain 128.
void readLoadCell() {
  if (!hx711.isBusy()) load_raw = hx711.readChannelRaw(CHAN_A_GAIN_128);
}

// Zero both encoders and the load cell at the current position.
void zeroAll() {
  encMotor.update(); encTop.update();
  theta0_m = encMotor.getAngle();
  theta0_t = encTop.getAngle();
  load_tare = load_raw;
}

// Handle force [N] -> motor torque through the capstan (eq. 6) -> duty cycle.
float forceToDuty(float force) {
  force = constrain(force, -F_LIMIT, F_LIMIT);
  float tau = (R_CAPSTAN / R_SECTOR) * L_HANDLE * force;
  return tau / TAU_MAX;
}

// Apply one serial command (see README.md for the list).
void handleCommand(const char *c) {
  float v = atof(c + 1);
  switch (toupper(c[0])) {
    case 'O': mode = MODE_OFF; setDuty(0); break;
    case 'Z': zeroAll(); x_rest = 0; x_prev = 0; v_filt = 0; break;
    case 'S': mode = MODE_SPRING; break;
    case 'W': mode = MODE_WALL; break;
    case 'K': if (v > 0) k_spring = v; break;
    case 'B': if (v >= 0) b_damp = v; break;
    case 'D': duty_test = constrain(v, -1.0f, 1.0f); mode = MODE_DUTY; break;
    case 'M': duty_min = constrain(v, 0.0f, 255.0f) / 255.0f; break;
    case 'L': logging = !logging; break;
    case 'T':
      Serial.print(F("# max us: encoders=")); Serial.print(t_sense_max);
      Serial.print(F(" loadcell=")); Serial.print(t_load_max);
      Serial.print(F(" control=")); Serial.print(t_ctrl_max);
      Serial.print(F(" log=")); Serial.println(t_log_max);
      t_sense_max = t_load_max = t_ctrl_max = t_log_max = 0;
      return;
    case 'E': {
      const char *comma = strchr(c, ',');
      exc_f = v;
      exc_U = comma ? constrain(atof(comma + 1), 0.0f, 1.0f) : 0.2f;
      t_exc0 = micros();
      mode = MODE_EXCITE;
      break;
    }
  }
  Serial.print(F("# mode=")); Serial.print(mode);
  Serial.print(F(" k=")); Serial.print(k_spring);
  Serial.print(F(" b=")); Serial.print(b_damp);
  Serial.print(F(" dmin=")); Serial.print(lround(duty_min * 255.0f));
  Serial.print(F(" f=")); Serial.print(exc_f);
  Serial.print(F(" U=")); Serial.println(exc_U);
}

// Write v/1000 with exactly 3 decimals; ltoa is much faster than Print's number formatting.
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

// Write a plain integer quickly.
void printLong(long v) {
  char buf[12];
  ltoa(v, buf, 10);
  Serial.write(buf, strlen(buf));
}

// Collect serial characters into a command line.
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
  TCCR2B = (TCCR2B & 0b11111000) | 0x01;  // Timer2 prescaler 1: 31 kHz PWM on pins 9 and 10, above hearing
  setDuty(0);
  hx711.begin();
  Serial.begin(SERIAL_BAUD);
  encMotor.init();
  encTop.init();
  for (uint8_t t = 0; t < 6; t++) load_raw = hx711.readChannelRaw(CHAN_A_GAIN_128);  // toss first readings, last one is the tare
  zeroAll();                        // power-up position is x = 0 until 'Z'
  Serial.println(F("# HapticSpring ready. Motor OFF. Centre the handle, send Z, then S."));
  Serial.println(F("t_ms,x_mm,x_top_mm,F_N,duty,load_g,loop_us"));
  t_start = micros();
  t_next  = t_start + LOOP_PERIOD_US;
}

void loop() {
  readSerial();

  // Fixed-rate loop: wait for the next period boundary.
  unsigned long now = micros();
  if ((long)(now - t_next) < 0) return;
  loop_us = now - (t_next - LOOP_PERIOD_US);       // measured period
  if (loop_us > loop_max) loop_max = loop_us;      // longest period since the last log row
  t_next += LOOP_PERIOD_US;
  if ((long)(now - t_next) > (long)LOOP_PERIOD_US) t_next = now + LOOP_PERIOD_US; // overrun: resync

  // 1) Sense
  unsigned long ts = micros();
  encMotor.update();
  encTop.update();
  unsigned long tl = micros();
  readLoadCell();
  unsigned long tc = micros();
  t_sense_max = max(t_sense_max, tl - ts);
  t_load_max  = max(t_load_max, tc - tl);
  float x_m = L_HANDLE * handleAngleMotor();        // eq. (4), motor encoder
  float x_t = L_HANDLE * handleAngleTop();          // eq. (4), top encoder
  float x = CONTROL_ENCODER_TOP ? x_t : x_m;        // position used by the controller
  float dt = LOOP_PERIOD_US * 1e-6f;
  v_filt = (1.0f - VEL_FILTER_ALPHA) * v_filt + VEL_FILTER_ALPHA * (x - x_prev) / dt;
  x_prev = x;

  // 2) Render
  float force = 0.0f, u = 0.0f;
  switch (mode) {
    case MODE_SPRING:
      force = -k_spring * (x - x_rest) - b_damp * v_filt;   // eq. (5)
      u = forceToDuty(force);
      break;
    case MODE_WALL:
      if (x > X_WALL_DEFAULT) force = -K_WALL_DEFAULT * (x - X_WALL_DEFAULT) - b_damp * v_filt;
      u = forceToDuty(force);
      break;
    case MODE_EXCITE: {
      float t = (micros() - t_exc0) * 1e-6f;
      u = exc_U * sin(2.0f * PI * exc_f * t);       // u(t) = U sin(2 pi f t)
      break;
    }
    case MODE_DUTY:
      u = duty_test;
      break;
    default:
      u = 0.0f;
  }

  // 3) Actuate
  force = constrain(force, -F_LIMIT, F_LIMIT);      // log the force actually commanded
  setDuty(u);

  unsigned long tg = micros();
  t_ctrl_max = max(t_ctrl_max, tg - tc);

  // 4) Log: snapshot every LOG_DECIMATION cycles, then print one field per cycle so no cycle runs long
  if (logging && ++log_count >= LOG_DECIMATION) {
    log_count = 0;
    log_val[0] = (now - t_start) / 1000UL;
    log_val[1] = lround(x_m * 1e6f);               // fixed point, printed as mm with 3 decimals
    log_val[2] = lround(x_t * 1e6f);
    log_val[3] = lround(force * 1000.0f);
    log_val[4] = lround(constrain(u, -1.0f, 1.0f) * 1000.0f);
    log_val[5] = lround((load_raw - load_tare) * 1000.0f / LOAD_COUNTS_PER_G);  // measured load, printed as grams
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
  t_log_max = max(t_log_max, micros() - tg);
}
