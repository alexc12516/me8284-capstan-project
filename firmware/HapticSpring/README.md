# HapticSpring

Haptic rendering firmware for the capstan Hapkit: virtual spring F = -K·x with stiffness set over serial
(low/high stiffness demos), two encoders and a load cell logged as CSV (force vs. displacement data).

Hardware is the same as in `../TwoEncoderTester` and `../CapstanProportionalControl_TopEncoder`:
Arduino Mega 2560, two AS5048A encoders on SPI (motor shaft CS pin 53, sector pivot "top" CS pin 48),
DRV8833 H-bridge with IN1 on pin 9 and IN2 on pin 10, HX711 load cell with DAT on pin 2 and CLK on pin 3.
All pins, dimensions and limits are in `config.h`.

## Libraries
Arduino IDE -> Library Manager: **Simple FOC** and **SimpleFOCDrivers**.

## Settings in `config.h`
| Constant | Meaning | Status |
|---|---|---|
| `CONTROL_ENCODER_TOP` | controller uses the top (pivot) encoder instead of the motor encoder | `false` (motor encoder: finer resolution) |
| `TOP_DIR` | sign of the top encoder so it reads the same direction as the motor encoder | `-1`, to verify: `x_mm` and `x_top_mm` must have the same sign |
| `R_CAPSTAN`, `R_SECTOR`, `L_HANDLE` | capstan, sector and handle radii [m] | 4.75 mm (drive wheel diameter 9.5 mm; ruler checks gave 4.15-4.8 mm), 75 mm, 88.9 mm |
| `TAU_MAX` | motor torque at full duty [N m] | 0.007, rough load-cell check at the handle top (4xAA); max force about 1.5 N |
| `MOTOR_DIR` | +1 or -1 | `-1`, direction confirmed by Thomas |
| `DUTY_MIN` | smallest duty that moves the motor | 120/255 at 31 kHz PWM (was 100/255 at 490 Hz; 150/255 caused chatter at the dead-band edge) |
| `DUTY_EPS` | commands below this are zero | 0.05 |

## First power-up, in this order
1. Hold the handle, power the motor supply, open Serial Monitor at **250000**.
   The motor starts **off**; rows of CSV data should scroll.
2. Move the handle by hand: `x_mm` and `x_top_mm` must change smoothly, with the same sign and similar size.
3. Centre the handle and send `Z` (sets x = 0).
4. Move the handle to a positive `x_mm` and send `K50` then `S`:
   the handle must be pulled **back** to centre. If it is pushed away, send `O`,
   flip `MOTOR_DIR` in `config.h` and re-upload.
5. Change stiffness on the fly: `K50` (low) and `K150` (high). If the handle buzzes, lower K.
   `loop_us` should stay near 1000.

## Commands
`O` motor off · `Z` zero encoders and load cell · `S` spring on · `K<k>` stiffness N/m

## CSV columns
`t_ms, x_mm, x_top_mm, F_N, duty, load_g, loop_us`

| Column | Meaning |
|---|---|
| `t_ms` | time since start [ms] |
| `x_mm` | handle-top position from the motor encoder through the capstan ratio [mm] |
| `x_top_mm` | handle-top position from the top encoder on the pivot [mm] |
| `F_N` | commanded handle force after the ±`F_LIMIT` clamp [N] |
| `duty` | motor command before the friction lift, -1..1 |
| `load_g` | load cell reading in grams (Adafruit_HX711, channel A gain 128), zeroed at power-up and by `Z` (about 80 Hz, held between samples) |
| `loop_us` | longest control period since the previous row [µs] |

`Z` zeros both encoders and the load cell. `x_mm / x_top_mm` gives the real capstan ratio
relative to `R_CAPSTAN / R_SECTOR`; a ratio that drifts under load means the cable slips.
Load-cell scale `LOAD_COUNTS_PER_G` = -1057 counts/g from a 218 g hanging weight, which agrees with the earlier
50-528 g calibration (`analysis/data/loadcell_cal_static.csv`, about 1064 counts/g). The 420 in `firmware/HX711_loadCellTest`
reads 2.5 times high. Needs the Adafruit HX711 library.

## Recording data
```
pip install -r software/requirements.txt
python software/serial_logger.py --port /dev/ttyACM0 --out analysis/data/my_log.csv --send Z --send K100 --send S
python analysis/plot_log.py analysis/data/my_log.csv
```
Close the Arduino Serial Monitor first: only one program can use the port.

## Analysis
`python analysis/capstan_transmission.py analysis/data/capstan_sweeps.csv` compares the two encoders
(smoothness, and measured vs theoretical capstan ratio for slip).
`python analysis/force_displacement.py analysis/data/probe_k50.csv analysis/data/probe_k100.csv analysis/data/probe_k150.csv`
plots load-cell force against handle displacement with the commanded K line.

## Demo
- Low stiffness: [low_stiffness.mp4](https://drive.google.com/file/d/1Mpf91EUKHSbMYSQ2WmQKyBAEalHxFLyu/view)
- High stiffness: [high_stiffness.mp4](https://drive.google.com/file/d/1IxSDgtHpLmfoldXSvjEd7levTMaf0ED9/view)

[demo/spring_demo_with_logs.mp4](demo/spring_demo_with_logs.mp4): virtual spring (K = 100 N/m) on the device,
iPhone camera on the left and the live Serial Monitor log on the right (14 s).
