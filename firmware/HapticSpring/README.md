# HapticSpring

Haptic rendering firmware for the capstan Hapkit: virtual spring, virtual wall,
open-loop sine excitation (for Bode plots) and CSV logging over serial.

Hardware is the same as in `../EncoderTester_FOC`, `../Hbridge_example` and
`../CapstanProportionalControl`: Arduino Mega 2560, AS5048A on the motor shaft
(SPI, CS pin 53), DRV8833 H-bridge with IN1 on pin 9 and IN2 on pin 10. All pins, dimensions
and limits are in `config.h`.

## Libraries
Arduino IDE -> Library Manager: **Simple FOC** and **SimpleFOCDrivers**.

## Values to fill in `config.h`
| Constant | Meaning | Status |
|---|---|---|
| `ENCODER_ON_MOTOR` | encoder on motor shaft (`true`) or handle pivot (`false`) | `true`, as in CapstanProportionalControl |
| `R_CAPSTAN`, `R_SECTOR`, `L_HANDLE` | capstan, sector and handle radii [m] | 4.15 mm effective (scale check; Leo measured 9.5 mm), 75 mm, 88.9 mm |
| `TAU_MAX` | motor torque at full duty [N m] | 0.01, uncalibrated; K values are commanded, not true N/m |
| `MOTOR_DIR` | +1 or -1 | `-1`, direction confirmed by Thomas |
| `DUTY_MIN` | smallest duty that moves the motor | 100/255 (150/255 caused chatter at the dead-band edge) |
| `DUTY_EPS` | commands below this are zero | 0.05 |
| `K_WALL_DEFAULT` | wall stiffness [N/m] | 70 (300 and 100 buzzed) |

## First power-up, in this order
1. Hold the handle, power the motor supply, open Serial Monitor at **115200**.
   The motor starts **off**; rows of CSV data should scroll.
2. Move the handle by hand: `x_mm` must change smoothly and in the right direction.
3. Send `L` to pause logging if it is hard to read, `L` again to resume.
4. Centre the handle and send `Z` (sets x = 0).
5. Send `D0.1`: the motor pushes gently one way. Send `O` to stop.
   Move the handle to a positive `x_mm` and send `K50` then `S`:
   the handle must be pulled **back** to centre. If it is pushed away, send `O`,
   flip `MOTOR_DIR` in `config.h` and re-upload.
6. Raise stiffness gradually (`K100`, `K200`, ...). If the handle buzzes, back off
   or add damping (`B0.2`). `loop_us` should stay near 1000.

## Commands
`O` off · `Z` zero · `S` spring · `W` wall · `K<k>` stiffness N/m · `B<b>` damping N s/m ·
`E<f>,<U>` sine excitation (Hz, duty 0-1) · `D<u>` constant duty -1..1 · `L` logging on/off

## CSV columns
`t_ms, raw, theta_h_rad, x_mm, F_N, duty, loop_us`: time, raw encoder count, handle angle,
handle position, commanded force, duty cycle, measured loop period.

## Recording data
```
pip install -r software/requirements.txt
python software/serial_logger.py --port /dev/ttyACM0 --out analysis/data/spring_k100.csv --send Z --send K100 --send S
python analysis/plot_log.py analysis/data/spring_k100.csv
```
Close the Arduino Serial Monitor first: only one program can use the port.

## Model vs experiment
`python analysis/compare_model.py analysis/data/spring_k100.csv` fits a plant model to the
recorded spring releases and plots model vs measured handle position.

## Demo
[demo/spring_demo_with_logs.mp4](demo/spring_demo_with_logs.mp4): virtual spring (K = 100 N/m) on the device,
iPhone camera on the left and the live Serial Monitor log on the right (14 s).
