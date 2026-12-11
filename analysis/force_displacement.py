# Force vs capstan (handle) displacement: load-cell force against x_mm, split into push-out and return, vs the commanded spring.
import argparse
import pathlib

import matplotlib.pyplot as plt
import numpy as np

G = 9.81


def load_force(d):
    # Measured force in N from either log format (load_g or load_N column).
    names = d.dtype.names
    if "load_g" in names:
        return d["load_g"] * G / 1000.0
    if "load_N" in names:
        return d["load_N"]
    raise SystemExit("log has no load_g or load_N column")


def binned(x, f, edges):
    # Mean force per displacement bin, bins with at least 5 samples.
    idx = np.digitize(x, edges)
    keep = [j for j in np.unique(idx) if (idx == j).sum() >= 5]
    return np.array([x[idx == j].mean() for j in keep]), np.array([f[idx == j].mean() for j in keep])


def main():
    ap = argparse.ArgumentParser(description="Plot load-cell force vs handle displacement for HapticSpring logs.")
    ap.add_argument("csv", nargs="+", help="one or more logs, e.g. probe_k50.csv probe_k100.csv")
    ap.add_argument("--label", nargs="*", default=[], help="legend label for each log (default: commanded K)")
    ap.add_argument("--bin", type=float, default=0.5, help="displacement bin for the mean curves [mm]")
    ap.add_argument("--out", default="analysis/figures/force_displacement.png")
    args = ap.parse_args()

    n = len(args.csv)
    fig, axes = plt.subplots(1, n, figsize=(4.2 * n, 4.4), sharex=True, sharey=True, squeeze=False)
    colors = plt.rcParams["axes.prop_cycle"].by_key()["color"]
    for i, path in enumerate(args.csv):
        ax = axes[0, i]
        d = np.genfromtxt(path, delimiter=",", names=True)[1:]  # first row can be a partial line
        x = d["x_mm"]
        f = np.sign(x) * np.abs(load_force(d))  # gauge pushes against the spring, so force has the sign of x
        cmd = -d["F_N"]                         # force the user should feel
        unsat = np.abs(d["duty"]) < 0.99
        m = unsat & (np.abs(x) > 1.0)
        k_cmd = np.polyfit(x[m], cmd[m], 1)[0] * 1000.0 if m.sum() > 20 else np.nan  # K actually used, from the log
        c = colors[i % len(colors)]
        lab = args.label[i] if i < len(args.label) else f"K = {k_cmd:.0f}"

        # Push-out (|x| growing) and return (|x| shrinking) separate motor force from friction
        ax_abs = np.convolve(np.abs(x), np.ones(15) / 15, mode="same")
        out_m = np.gradient(ax_abs) > 0.002
        in_m = np.gradient(ax_abs) < -0.002
        ax.plot(x, f, ".", ms=1.2, color=c, alpha=0.15)
        edges = np.arange(np.floor(x.min()), np.ceil(x.max()) + args.bin, args.bin)
        xo, fo = binned(x[out_m], f[out_m], edges)
        xi, fi = binned(x[in_m], f[in_m], edges)
        ax.plot(xo, fo, "-", lw=1.5, color=c, label="pushing out")
        ax.plot(xi, fi, ":", lw=2, color=c, label="returning")
        xs = np.linspace(x.min(), x.max(), 50)
        ax.plot(xs, k_cmd * xs / 1000.0, "k--", lw=1, label="commanded K·x")

        for side, s in [("+", 1), ("-", -1)]:
            mo, mi = out_m & unsat & (s * x > 1.0), in_m & unsat & (s * x > 1.0)
            if mo.sum() > 20 and mi.sum() > 20:
                ko = np.polyfit(x[mo], f[mo], 1)[0] * 1000.0
                ki = np.polyfit(x[mi], f[mi], 1)[0] * 1000.0
                fr = (np.mean(f[mo] - k_cmd * x[mo] / 1000.0) - np.mean(f[mi] - k_cmd * x[mi] / 1000.0)) / 2 * s
                print(f"{lab} {side} side: stiffness pushing {ko:.0f}, returning {ki:.0f}, mean {(ko + ki) / 2:.0f} N/m "
                      f"(commanded {k_cmd:.0f}); friction about {fr:.2f} N")
        sat = np.abs(f[~unsat])
        if sat.size > 20:
            print(f"{lab}: force with motor saturated (duty = 1): median {np.median(sat):.2f} N")

        ax.axhline(0, color="k", lw=0.6)
        ax.axvline(0, color="k", lw=0.6)
        ax.set_xlabel("Handle displacement x (mm)")
        ax.set_title(lab)
        ax.legend(fontsize=7, loc="upper left")
    axes[0, 0].set_ylabel("Force at handle top (N)")
    fig.suptitle("Force vs capstan displacement")
    fig.tight_layout()
    out = pathlib.Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out, dpi=200)
    print(f"plot saved to {out}")


if __name__ == "__main__":
    main()
