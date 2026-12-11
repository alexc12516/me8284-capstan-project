# Capstan transmission from the two encoders: smoothness plot and slip (theory vs measured ratio) plot.
import argparse
import pathlib

import matplotlib.pyplot as plt
import numpy as np

L_HANDLE = 88.9  # mm, pivot to handle top (same as config.h)


def save(fig, path):
    path = pathlib.Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(path, dpi=200)
    print(f"plot saved to {path}")


def main():
    ap = argparse.ArgumentParser(description="Capstan smoothness and slip from a two-encoder HapticSpring log.")
    ap.add_argument("csv", nargs="?", default="analysis/data/capstan_sweeps.csv")
    ap.add_argument("--r-capstan", type=float, default=4.75, help="capstan radius for the theory line [mm]")
    ap.add_argument("--r-logged", type=float, default=4.75, help="R_CAPSTAN the firmware used when the log was recorded [mm]")
    ap.add_argument("--r-sector", type=float, default=75.0, help="sector radius [mm]")
    ap.add_argument("--fit-max", type=float, default=20.0, help="fit the ratio only within this handle range [mm]")
    ap.add_argument("--out-smooth", default="analysis/figures/capstan_smoothness.png")
    ap.add_argument("--out-slip", default="analysis/figures/capstan_slip.png")
    args = ap.parse_args()

    d = np.genfromtxt(args.csv, delimiter=",", names=True)[1:]  # first row can be a partial line
    t = (d["t_ms"] - d["t_ms"][0]) / 1000.0
    n_th = args.r_sector / args.r_capstan
    th_bot = np.degrees(d["x_mm"] / L_HANDLE * args.r_sector / args.r_logged)  # bottom (motor) shaft rotation
    th_top = np.degrees(d["x_top_mm"] / L_HANDLE)     # top (sector) rotation
    th_bot_s = th_bot / n_th                          # bottom rotation mapped to the sector by theory

    # Graph 1: both encoders on the sector scale over time, and their difference
    fig, (a1, a2) = plt.subplots(2, 1, figsize=(9, 5.5), sharex=True, gridspec_kw={"height_ratios": [2, 1]})
    a1.plot(t, th_top, lw=1, label="top encoder")
    a1.plot(t, th_bot_s, lw=1, label=f"bottom encoder / {n_th:.1f}")
    a1.set_ylabel("Sector rotation (deg)")
    a1.legend(fontsize=8)
    diff = th_top - th_bot_s
    a2.plot(t, diff, lw=0.8, color="tab:red")
    a2.axhline(0, color="k", lw=0.8)
    a2.set_xlabel("Time (s)")
    a2.set_ylabel("Top - bottom (deg)")
    print(f"difference: std {np.std(diff):.2f} deg, range {diff.min():.2f}..{diff.max():.2f} deg, start {diff[:50].mean():.2f}, end {diff[-50:].mean():.2f} deg")
    fig.suptitle("Capstan smoothness: top vs bottom encoder")
    fig.tight_layout()
    save(fig, args.out_smooth)

    # Graph 2: top vs bottom rotation, theoretical line vs measured fit per side
    fig, ax = plt.subplots(figsize=(6.5, 5))
    ax.plot(th_bot, th_top, ".", ms=1.5, color="0.6", label="measured")
    lim = np.array([th_bot.min(), th_bot.max()])
    ax.plot(lim, lim / n_th, "k--", lw=1.2, label=f"theory: slope {args.r_capstan:g}/{args.r_sector:g} = 1/{n_th:.1f}")
    in_range = np.abs(d["x_mm"]) <= args.fit_max  # same range for every log, top encoder error grows with angle
    for m, lab, c in [((th_bot > 20) & in_range, "+", "tab:blue"), ((th_bot < -20) & in_range, "-", "tab:orange")]:
        k = np.polyfit(th_bot[m], th_top[m], 1)[0]
        xs = np.array([0, lim[1] if lab == "+" else lim[0]])
        ax.plot(xs, k * xs, color=c, lw=1.5, label=f"measured {lab} side: 1/{1 / k:.1f} ({(k * n_th - 1) * 100:+.0f} %)")
        print(f"{lab} side: measured ratio {1 / k:.2f}, theory {n_th:.2f}")
    ax.set_xlabel("Bottom (motor) rotation (deg)")
    ax.set_ylabel("Top (sector) rotation (deg)")
    ax.legend(fontsize=8)
    ax.set_title("Capstan slip: theoretical vs measured ratio")
    fig.tight_layout()
    save(fig, args.out_slip)


if __name__ == "__main__":
    main()
