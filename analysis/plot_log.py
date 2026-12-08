# Plot duty, position and force vs. time from a serial_logger.py CSV.
import argparse
import pathlib

import matplotlib.pyplot as plt
import numpy as np


def main():
    ap = argparse.ArgumentParser(description="Plot a HapticSpring CSV log.")
    ap.add_argument("csv")
    ap.add_argument("--out", help="image to save (default: analysis/figures/<csv name>.png)")
    args = ap.parse_args()

    d = np.genfromtxt(args.csv, delimiter=",", names=True)
    t = (d["t_ms"] - d["t_ms"][0]) / 1000.0
    print(f"{len(t)} samples, {t[-1]:.1f} s")
    print(f"loop period: mean {d['loop_us'].mean():.0f} us, max {d['loop_us'].max():.0f} us")

    fig, ax = plt.subplots(3, 1, sharex=True, figsize=(6, 6))
    ax[0].plot(t, d["duty"])
    ax[0].set_ylabel("Duty cycle (-)")
    ax[1].plot(t, d["x_mm"])
    ax[1].set_ylabel("Handle position (mm)")
    ax[2].plot(t, d["F_N"])
    ax[2].set_ylabel("Commanded force (N)")
    ax[2].set_xlabel("Time (s)")
    fig.tight_layout()

    out = pathlib.Path(args.out) if args.out else pathlib.Path("analysis/figures") / (pathlib.Path(args.csv).stem + ".png")
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=150)
    print(f"plot saved to {out}")


if __name__ == "__main__":
    main()
