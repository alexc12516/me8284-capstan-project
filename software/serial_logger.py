# Record the CSV stream from firmware/HapticSpring to a file (needs pyserial).
import argparse
import pathlib
import time

import serial

HEADER = "t_ms,raw,theta_h_rad,x_mm,F_N,duty,loop_us"


def main():
    ap = argparse.ArgumentParser(description="Record HapticSpring serial data to CSV.")
    ap.add_argument("--port", required=True, help="serial port, e.g. /dev/ttyACM0 or COM3")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--out", required=True, help="CSV file to write")
    ap.add_argument("--send", action="append", default=[], help="command to send after connecting (repeatable)")
    ap.add_argument("--echo", type=int, default=0, help="print every Nth row to the terminal (0 = off)")
    ap.add_argument("--duration", type=float, default=0, help="stop after this many seconds (0 = until Ctrl+C)")
    args = ap.parse_args()

    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)

    with serial.Serial(args.port, args.baud, timeout=1) as ser, open(out, "w") as f:
        time.sleep(2.0)  # opening the port resets the Arduino
        ser.reset_input_buffer()
        for c in args.send:
            ser.write((c + "\n").encode())
            time.sleep(0.2)
        f.write(HEADER + "\n")
        n, t0 = 0, time.time()
        try:
            while not args.duration or time.time() - t0 < args.duration:
                line = ser.readline().decode(errors="ignore").strip()
                if not line or line == HEADER:
                    continue
                if line.startswith("#"):  # firmware status message, not data
                    print(line)
                    continue
                if line.count(",") != HEADER.count(","):  # partial line at start-up
                    continue
                f.write(line + "\n")
                n += 1
                if args.echo and n % args.echo == 0:  # live view for screen recording
                    print(line)
                elif not args.echo and n % 500 == 0:
                    print(f"{n} samples")
        except KeyboardInterrupt:
            pass
        finally:
            ser.write(b"O\n")  # leave the motor off
    print(f"saved {n} samples to {out}")


if __name__ == "__main__":
    main()
