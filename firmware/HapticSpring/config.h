// All hardware-dependent settings for HapticSpring.
#pragma once

#define PIN_ENCODER_CS   53   // AS5048A chip
#define PIN_MOTOR_IN1    9    // DRV8833 IN1
#define PIN_MOTOR_IN2    10   // DRV8833 IN2

#define ENCODER_ON_MOTOR true   // true: encoder on motor shaft, false: on handle pivot

// Geometry 
const float R_CAPSTAN = 0.00415f;    // effective capstan radius r_c [m], from scale check (Leo: 9.5 mm)
const float R_SECTOR  = 0.075f;      // sector pulley radius r_s [m]
const float L_HANDLE  = 0.0889f;     // handle radius l_h, pivot to top of sector [m]

const float TAU_MAX   = 0.01f;           // motor torque at full duty [N m], PLACEHOLDER until calibrated
const int   MOTOR_DIR = -1;              // IN1 pushes back for positive angle
const float DUTY_MIN  = 100.0f / 255.0f; // smallest duty that moves the loaded device
const float DUTY_EPS  = 0.05f;           // commands below this are zero, to avoid chatter
const float F_LIMIT   = 3.0f;            // force limit [N]

const unsigned long LOOP_PERIOD_US = 1000;  // 1 kHz target loop (f_s)
const unsigned int  LOG_DECIMATION = 10;    // log every 10th cycle -> 100 Hz
const long          SERIAL_BAUD    = 115200;

const float K_SPRING_DEFAULT = 100.0f;   // virtual spring stiffness k [N/m]
const float K_WALL_DEFAULT   = 70.0f;   // virtual wall stiffness k_w [N/m]
const float X_WALL_DEFAULT   = 0.010f;   // wall position x_w [m]
const float B_DAMP_DEFAULT   = 0.0f;     // optional virtual damping b [N s/m]
const float VEL_FILTER_ALPHA = 0.1f;     // low-pass weight for the velocity estimate
