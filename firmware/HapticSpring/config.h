// All hardware-dependent settings for HapticSpring.
#pragma once

#define PIN_ENCODER_MOTOR_CS 53   // AS5048A on the motor shaft
#define PIN_ENCODER_TOP_CS   48   // AS5048A on the sector/handle pivot (top)
#define PIN_MOTOR_IN1        9    // DRV8833 IN1
#define PIN_MOTOR_IN2        10   // DRV8833 IN2
#define PIN_LOAD_DAT         2    // HX711 DAT (DOUT)
#define PIN_LOAD_CLK         3    // HX711 CLK (SCK)
const float LOAD_COUNTS_PER_G = -1057.0f;  // hanging 218 g read 230400 counts, 2026-12-11 (matches 1064 from 50-528 g); minus so a hanging weight reads positive

#define CONTROL_ENCODER_TOP  false  // false: motor encoder (finer, matches ruler), true: top encoder (reads 4-10 % high, shifts with pivot play)
const int TOP_DIR = -1;             // sign so the top encoder reads the same direction as the motor encoder; verify

// Geometry
const float R_CAPSTAN = 0.00475f;    // capstan radius r_c [m]: drive wheel diameter 9.5 mm (Leo); ruler checks gave 4.15-4.8 mm
const float R_SECTOR  = 0.075f;      // sector pulley radius r_s [m]
const float L_HANDLE  = 0.0889f;     // handle radius l_h, pivot to top of sector [m]

const float TAU_MAX   = 0.007f;          // motor torque at full duty [N m], from load cell at handle top, 2026-12-10 (4xAA, ~1.5 N max)
const int   MOTOR_DIR = -1;              // IN1 pushes back for positive angle
const float DUTY_MIN  = 120.0f / 255.0f; // smallest duty that moves the loaded device at 31 kHz PWM (D0.15 test, 2026-12-11)
const float DUTY_EPS  = 0.05f;           // commands below this are zero, to avoid chatter
const float F_LIMIT   = 3.0f;            // force limit [N]

const unsigned long LOOP_PERIOD_US = 1000;  // 1 kHz target loop (f_s)
const unsigned int  LOG_DECIMATION = 10;    // log every 10th cycle -> 100 Hz
const long          SERIAL_BAUD    = 250000; // fast enough that logging does not stall the loop

const float K_SPRING_DEFAULT = 100.0f;   // virtual spring stiffness k [N/m]
const float K_WALL_DEFAULT   = 70.0f;    // virtual wall stiffness k_w [N/m]
const float X_WALL_DEFAULT   = 0.010f;   // wall position x_w [m]
const float B_DAMP_DEFAULT   = 0.0f;     // optional virtual damping b [N s/m]
const float VEL_FILTER_ALPHA = 0.1f;     // low-pass weight for the velocity estimate
