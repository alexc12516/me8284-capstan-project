# Fit a plant model to recorded spring releases and plot model vs experiment.
import argparse
import pathlib

import matplotlib.pyplot as plt
import numpy as np
from scipy.optimize import least_squares

# Same values as firmware/HapticSpring/config.h at recording time
R_CAPSTAN, R_SECTOR, L_HANDLE = 0.00415, 0.075, 0.0889
TAU_MAX, F_LIMIT = 0.01, 3.0
DUTY_MIN, DUTY_EPS = 100 / 255, 0.05
ALPHA, DT_FW = 0.1, 1e-3  # velocity filter weight and the dt the firmware assumes
U_PER_N = (R_CAPSTAN / R_SECTOR) * L_HANDLE / TAU_MAX  # duty command per newton
M = 0.05  # assumed handle mass [kg]; only parameter ratios to M are identifiable from position data


def duty_map(u):
    # Firmware setDuty(): clamp, dead band, friction lift.
    u = np.clip(u, -1, 1)
    mag = abs(u)
    return 0.0 if mag < DUTY_EPS else np.sign(u) * (DUTY_MIN + (1 - DUTY_MIN) * mag)


def simulate(p, k, b_virt, x0, v0, t_end, slow_period=3.4e-3, dt=5e-5):
    # p = (F_s, b, F_c): force at full duty [N], viscous + back-EMF damping [N s/m], Coulomb friction [N].
    f_s, b, f_c = p
    periods = [1e-3] * 9 + [slow_period]  # 9 normal cycles, then one slowed by serial printing
    x, v, x_prev, v_f = x0, v0, x0, 0.0
    t, t_ctrl, j, pwm = 0.0, 0.0, 0, 0.0
    ts, xs = [], []
    while t < t_end:
        if t >= t_ctrl:  # controller samples and holds
            v_f = (1 - ALPHA) * v_f + ALPHA * (x - x_prev) / DT_FW
            x_prev = x
            force = np.clip(-k * x - b_virt * v_f, -F_LIMIT, F_LIMIT)
            pwm = duty_map(U_PER_N * force)
            t_ctrl += periods[j % 10]
            j += 1
        drive = f_s * pwm - b * v
        if abs(v) < 1e-4 and abs(drive) <= f_c:  # stuck by static friction
            v = 0.0
        else:
            v += (drive - f_c * np.sign(v if v != 0 else drive)) / M * dt
        x += v * dt
        t += dt
        ts.append(t)
        xs.append(x)
    return np.array(ts), np.array(xs)


def find_releases(t, x, x_min=15.0, n_max=6):
    # Releases: sample right after a large peak where the handle starts falling fast toward centre.
    out = []
    v = np.gradient(x, t)
    for i in range(2, len(x) - 40):
        if abs(x[i]) > x_min and np.sign(v[i]) == -np.sign(x[i]) and abs(v[i]) > 150 and abs(v[i - 1]) < 150:
            if not out or t[i] - t[out[-1]] > 1.0:
                out.append(i)
    return out[:n_max]


def fit(t, x, rel, k, horizon=0.35):
    # Least-squares fit of (F_s, b, F_c) to all release segments.
    def resid(p):
        r = []
        for i in rel:
            m = (t >= t[i]) & (t <= t[i] + horizon)
            v0 = (x[i + 1] - x[i - 1]) / (t[i + 1] - t[i - 1]) / 1e3
            ts, xs = simulate(p, k, 0.0, x[i] / 1e3, v0, horizon)
            r.append(np.interp(t[m] - t[i], ts, xs) * 1e3 - x[m])
        return np.concatenate(r)
    res = least_squares(resid, x0=[3.0, 1.0, 0.1], bounds=([0.1, 0.0, 0.0], [50, 20, 2]))
    rms = np.sqrt(np.mean(res.fun ** 2))
    return res.x, rms


def main():
    ap = argparse.ArgumentParser(description="Compare the fitted model with a recorded spring log.")
    ap.add_argument("csv", nargs="?", default="analysis/data/spring_k100.csv")
    ap.add_argument("--k", type=float, default=100.0, help="spring stiffness used in the recording [N/m]")
    ap.add_argument("--outdir", default="analysis/figures")
    args = ap.parse_args()
    outdir = pathlib.Path(args.outdir)
    outdir.mkdir(parents=True, exist_ok=True)

    d = np.genfromtxt(args.csv, delimiter=",", names=True)
    t = (d["t_ms"] - d["t_ms"][0]) / 1000.0
    x = d["x_mm"]
    rel = find_releases(t, x)
    print(f"{len(rel)} releases found at t = {np.round(t[rel], 2)} s")
    print(f"real control rate: {10 / np.mean(np.diff(d['t_ms'])) * 1e3:.0f} Hz average")

    p, rms = fit(t, x, rel, args.k)
    print(f"fitted (M = {M} kg assumed): F_s = {p[0]:.2f} N, b = {p[1]:.2f} N s/m, F_c = {p[2]:.3f} N, RMS error {rms:.2f} mm")

    # Model vs experiment for the first release.
    i = rel[0]
    m = (t >= t[i] - 0.1) & (t <= t[i] + 0.5)
    v0 = (x[i + 1] - x[i - 1]) / (t[i + 1] - t[i - 1]) / 1e3
    ts, xs = simulate(p, args.k, 0.0, x[i] / 1e3, v0, 0.5)
    fig, ax = plt.subplots(figsize=(6, 3.2))
    ax.plot(t[m] - t[i], x[m], "o-", ms=3, label="Experiment")
    ax.plot(ts, xs * 1e3, "--", label="Model (fitted)")
    ax.axhline(0, color="gray", lw=0.5)
    ax.set_xlabel("Time after release (s)")
    ax.set_ylabel("Handle position (mm)")
    ax.set_title(f"Virtual spring release, K = {args.k:g} N/m (RMS error {rms:.1f} mm)")
    ax.legend()
    fig.tight_layout()
    fig.savefig(outdir / "model_vs_experiment.png", dpi=200)

    print(f"figure saved to {outdir}/model_vs_experiment.png")


if __name__ == "__main__":
    main()
