# Record the HapticSpring CSV stream to a file.
import argparse
import pathlib
import time

import serial

HEADER = "t_ms,x_mm,x_top_mm,F_N,duty,load_g,loop_us"


def wait_for(ser, match, timeout):
    t_end = time.time() + timeout
    while time.time() < t_end:
        line = ser.readline().decode(errors="ignore").strip()
        if line and match(line):
            return line
    return None


def main():
    ap = argparse.ArgumentParser(description="Record HapticSpring serial data to CSV.")
    ap.add_argument("--port", required=True, help="serial port, e.g. /dev/ttyACM0 or COM3")
    ap.add_argument("--baud", type=int, default=250000)
    ap.add_argument("--out", required=True, help="CSV file to write")
    ap.add_argument("--send", action="append", default=[], help="command to send after connecting (repeatable)")
    ap.add_argument("--echo", type=int, default=0, help="print every Nth row to the terminal (0 = off)")
    ap.add_argument("--duration", type=float, default=0, help="stop after this many seconds (0 = until Ctrl+C)")
    args = ap.parse_args()

    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)

    with serial.Serial(args.port, args.baud, timeout=0.2) as ser, open(out, "w") as f:
        wait_for(ser, lambda l: l.startswith("# HapticSpring ready"), 8.0)
        for c in args.send:
            for attempt in range(3):
                ser.write((c + "\n").encode())
                ack = wait_for(ser, lambda l: l.startswith("# "), 1.0)
                if ack:
                    print(f"{c}: {ack}")
                    break
            else:
                print(f"WARNING: no reply to {c}")
        f.write(HEADER + "\n")
        n, t0 = 0, time.time()
        try:
            while not args.duration or time.time() - t0 < args.duration:
                line = ser.readline().decode(errors="ignore").strip()
                if not line or line == HEADER:
                    continue
                if line.startswith("#"):
                    print(line)
                    continue
                if line.count(",") != HEADER.count(","):
                    continue
                f.write(line + "\n")
                n += 1
                if args.echo and n % args.echo == 0:
                    print(line)
                elif not args.echo and n % 500 == 0:
                    print(f"{n} samples")
        except KeyboardInterrupt:
            pass
        finally:
            ser.write(b"O\n")  # motor off on exit
    print(f"saved {n} samples to {out}")


if __name__ == "__main__":
    main()
