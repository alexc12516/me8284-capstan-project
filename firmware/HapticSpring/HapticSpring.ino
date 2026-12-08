// HapticSpring: virtual spring/wall, sine excitation and CSV logging; settings in config.h, usage in README.md.
#include "Arduino.h"
#include "SPI.h"
#include <SimpleFOC.h>
#include <SimpleFOCDrivers.h>
#include "encoders/as5048a/MagneticSensorAS5048A.h"
#include "config.h"

MagneticSensorAS5048A encoder(PIN_ENCODER_CS);

enum Mode { MODE_OFF, MODE_SPRING, MODE_WALL, MODE_EXCITE, MODE_DUTY };
Mode mode = MODE_OFF;

float k_spring = K_SPRING_DEFAULT;
float b_damp   = B_DAMP_DEFAULT;
float x_rest   = 0.0f;      // spring rest position x0 [m]
float theta0   = 0.0f;      // sensor angle at the zero position [rad]
float exc_f    = 1.0f;      // excitation frequency [Hz]
float exc_U    = 0.0f;      // excitation amplitude (duty, 0..1)
float duty_test = 0.0f;
bool  logging  = true;

float x_prev = 0.0f, v_filt = 0.0f;
unsigned long t_next = 0, t_start = 0, t_exc0 = 0, loop_us = 0;
unsigned int  log_count = 0;
char  cmd[24];
uint8_t cmd_len = 0;

// Drive the DRV8833 with duty u in [-1, 1], lifting non-zero commands past the dead zone.
void setDuty(float u) {
  u = constrain(u * MOTOR_DIR, -1.0f, 1.0f);
  float mag = fabs(u);
  mag = (mag < DUTY_EPS) ? 0.0f : DUTY_MIN + (1.0f - DUTY_MIN) * mag;
  int pwm = (int)(constrain(mag, 0.0f, 1.0f) * 255.0f + 0.5f);
  if (u >= 0) { analogWrite(PIN_MOTOR_IN1, pwm); analogWrite(PIN_MOTOR_IN2, 0); }
  else        { analogWrite(PIN_MOTOR_IN1, 0);   analogWrite(PIN_MOTOR_IN2, pwm); }
}

// Handle angle [rad]; SimpleFOC's getAngle() already counts full turns (eq. 1).
float handleAngle() {
  float theta = encoder.getAngle() - theta0;
#if ENCODER_ON_MOTOR
  return (R_CAPSTAN / R_SECTOR) * theta;   // eq. (2)
#else
  return theta;                            // eq. (3)
#endif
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
    case 'Z': encoder.update(); theta0 = encoder.getAngle(); x_rest = 0; x_prev = 0; v_filt = 0; break;
    case 'S': mode = MODE_SPRING; break;
    case 'W': mode = MODE_WALL; break;
    case 'K': if (v > 0) k_spring = v; break;
    case 'B': if (v >= 0) b_damp = v; break;
    case 'D': duty_test = constrain(v, -1.0f, 1.0f); mode = MODE_DUTY; break;
    case 'L': logging = !logging; break;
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
  Serial.print(F(" f=")); Serial.print(exc_f);
  Serial.print(F(" U=")); Serial.println(exc_U);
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
  setDuty(0);
  Serial.begin(SERIAL_BAUD);
  encoder.init();
  encoder.update();
  theta0 = encoder.getAngle();      // power-up position is x = 0 until 'Z'
  Serial.println(F("# HapticSpring ready. Motor OFF. Centre the handle, send Z, then S."));
  Serial.println(F("t_ms,raw,theta_h_rad,x_mm,F_N,duty,loop_us"));
  t_start = micros();
  t_next  = t_start + LOOP_PERIOD_US;
}

void loop() {
  readSerial();

  // Fixed-rate loop: wait for the next period boundary.
  unsigned long now = micros();
  if ((long)(now - t_next) < 0) return;
  loop_us = now - (t_next - LOOP_PERIOD_US);       // measured period
  t_next += LOOP_PERIOD_US;
  if ((long)(now - t_next) > (long)LOOP_PERIOD_US) t_next = now + LOOP_PERIOD_US; // overrun: resync

  // 1) Sense
  encoder.update();
  float theta_h = handleAngle();
  float x = L_HANDLE * theta_h;                     // eq. (4)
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
  setDuty(u);

  // 4) Log every LOG_DECIMATION cycles
  if (logging && ++log_count >= LOG_DECIMATION) {
    log_count = 0;
    Serial.print((now - t_start) / 1000UL); Serial.print(',');
    Serial.print(encoder.readRawAngle());   Serial.print(',');
    Serial.print(theta_h, 5);               Serial.print(',');
    Serial.print(x * 1000.0f, 3);           Serial.print(',');
    Serial.print(force, 3);                 Serial.print(',');
    Serial.print(u, 3);                     Serial.print(',');
    Serial.println(loop_us);
  }
}
