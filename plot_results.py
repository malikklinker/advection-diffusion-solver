#!/usr/bin/env python3
# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy", "matplotlib"]
# ///
"""Run AM129 Project C simulations and plot all required figures."""

from pathlib import Path
import re
import subprocess
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

CODE_DIR = Path(__file__).resolve().parent
EXE = CODE_DIR / "advect_diff.ex"
DATA_DIR = CODE_DIR / "data"
FIG_DIR = CODE_DIR / "figures"


def run_sim(name: str, **params) -> tuple[str, Path]:
    DATA_DIR.mkdir(parents=True, exist_ok=True)
    init_path = DATA_DIR / f"{name}.init"
    prefix = DATA_DIR / name
    init_path.write_text("".join(f"{k} {v}\n" for k, v in params.items()))
    res = subprocess.run([str(EXE), str(init_path), str(prefix)],
                         capture_output=True, text=True, check=True)
    return res.stdout.strip(), prefix


def load_dat(prefix: Path, suffix: str) -> tuple[np.ndarray, np.ndarray]:
    data = np.loadtxt(f"{prefix}_{suffix}.dat")
    return data[:, 0], data[:, 1]


def parse_tmax(stdout: str) -> tuple[float, int]:
    m = re.search(r"tmax:\s*([0-9eE.+\-]+),\s*steps:\s*(\d+)", stdout)
    return float(m.group(1)), int(m.group(2))


def plot_diffusion() -> None:
    print("\n--- Diffusion (Q a-d) ---")
    kappa = 1.156
    snaps = [("t0.2", 0.2), ("t0.5", 0.5), ("t0.8", 0.8), ("final", 1.0)]

    for N in (32, 128):
        out, _ = run_sim(f"diff_steady_N{N}", mode="diffusion", ic="diffusion_step",
                         bc="dirichlet", N=N, kappa=kappa, cfl=1.0, tmax=0.0, tol="1e-6")
        tmax, steps = parse_tmax(out)
        print(f"N={N}: tmax={tmax:.6f} s, steps={steps}")

        _, prefix = run_sim(f"diff_snaps_N{N}", mode="diffusion", ic="diffusion_step",
                            bc="dirichlet", N=N, kappa=kappa, cfl=1.0, tmax=f"{tmax:.10f}")
        x0, u0 = load_dat(prefix, "t0")

        fig, axes = plt.subplots(2, 2, figsize=(9, 6.5), sharex=True, sharey=True)
        for ax, (tag, frac) in zip(axes.flat, snaps):
            x, u = load_dat(prefix, tag)
            ax.plot(x0, u0, "k--", label="t/tmax = 0")
            ax.plot(x, u, "r-", lw=2, label=f"t/tmax = {frac:g}")
            ax.set_title(f"t/tmax = {frac:g} (t = {frac * tmax:.3f} s)")
            ax.set_ylim(-5, 105)
            ax.grid(True, alpha=0.3)
            ax.legend(loc="upper left")

        fig.supxlabel("x (cm)")
        fig.supylabel("u(x, t) (°F)")
        fig.suptitle(f"1D Diffusion (N={N}, kappa={kappa}, tmax={tmax:.4f} s)")
        fig.tight_layout()
        fig.savefig(FIG_DIR / f"diffusion_N{N}.png", dpi=300)
        plt.close(fig)

    # Q(c) & Q(d) console summaries
    out_c, _ = run_sim("diff_cfl_bad", mode="diffusion", ic="diffusion_step",
                       bc="dirichlet", N=32, kappa=kappa, cfl=1.05, tmax=0.0)
    print(f"Q(c) CFL=1.05: {out_c}")

    for factor in (0.1, 1.0, 10.0):
        k = kappa * factor
        out_d, _ = run_sim(f"diff_k{factor:g}", mode="diffusion", ic="diffusion_step",
                           bc="dirichlet", N=32, kappa=f"{k:.6f}", cfl=1.0, tmax=0.0)
        tmax_d, steps_d = parse_tmax(out_d)
        print(f"Q(d) kappa={k:.4f} ({factor:g}x): tmax={tmax_d:.6f} s, steps={steps_d}")


def plot_advection() -> None:
    print("\n--- Advection (Q f-g) ---")
    schemes = ["upwind", "centered", "lax_wendroff"]
    ics = ["sine", "discont"]

    for N in (32, 128):
        fig, axes = plt.subplots(3, 2, figsize=(10, 9), sharex=True)
        for r, scheme in enumerate(schemes):
            for c, ic in enumerate(ics):
                _, prefix = run_sim(f"adv_{scheme}_{ic}_N{N}", mode="advection",
                                    scheme=scheme, ic=ic, bc="periodic",
                                    N=N, a=1.0, cfl=0.9, tmax=1.0)
                x, u0 = load_dat(prefix, "t0")
                _, uf = load_dat(prefix, "final")
                print(f"N={N:3d} {scheme:12s} {ic:7s}: max_err={np.max(np.abs(uf - u0)):.3e}")

                ax = axes[r, c]
                ax.plot(x, u0, "k--", label="t = 0")
                ax.plot(x, uf, "r-", lw=1.8, label="t = tmax")
                ax.set_ylim(-1.6, 1.6)
                ax.set_title(f"{scheme} | {ic}")
                ax.grid(True, alpha=0.3)
                ax.legend(loc="lower left", fontsize=8)

        fig.supxlabel("x")
        fig.supylabel("u(x, t)")
        fig.suptitle(f"1D Advection (N={N}, a=1, C=0.9, tmax=1.0)")
        fig.tight_layout()
        fig.savefig(FIG_DIR / f"advection_N{N}.png", dpi=300)
        plt.close(fig)

    # Q(g): CFL = 0.9 vs 1.2
    fig, axes = plt.subplots(1, 2, figsize=(10, 4.2), sharex=True)
    for ax, (scheme, ic) in zip(axes, [("lax_wendroff", "sine"), ("upwind", "discont")]):
        _, p09 = run_sim(f"cfl09_{scheme}_{ic}", mode="advection", scheme=scheme,
                         ic=ic, bc="periodic", N=128, a=1.0, cfl=0.9, tmax=1.0)
        _, p12 = run_sim(f"cfl12_{scheme}_{ic}", mode="advection", scheme=scheme,
                         ic=ic, bc="periodic", N=128, a=1.0, cfl=1.2, tmax=1.0)
        x, u0 = load_dat(p09, "t0")
        _, u09 = load_dat(p09, "final")
        _, u12 = load_dat(p12, "final")

        ax.plot(x, u0, "k--", label="t = 0")
        ax.plot(x, u09, "b-", lw=2, label="C = 0.9")
        ax.plot(x, u12, "r-.", label="C = 1.2")
        ax.set_ylim(-3, 3)
        ax.set_title(f"{ic} ({scheme}, N=128)")
        ax.grid(True, alpha=0.3)
        ax.legend(loc="lower left", fontsize=8)

    fig.supxlabel("x")
    fig.supylabel("u(x, t)")
    fig.suptitle("Advection CFL Test (C = 0.9 vs C = 1.2)")
    fig.tight_layout()
    fig.savefig(FIG_DIR / "advection_cfl.png", dpi=300)
    plt.close(fig)


def plot_extra_credit() -> None:
    print("\n--- Extra Credit: Strang Splitting (Q h) ---")
    N, kappa = 32, 1.0 / 64.0
    fig, axes = plt.subplots(1, 2, figsize=(10, 4.2), sharex=True)

    for ax, (scheme, cfl_pure) in zip(axes, [("centered", 1.0), ("lax_wendroff", 0.9)]):
        _, p_pure = run_sim(f"ec_pure_{scheme}", mode="advection", scheme=scheme,
                            ic="discont", bc="periodic", N=N, a=1.0, cfl=cfl_pure, tmax=1.0)
        _, p_diff = run_sim(f"ec_strang_{scheme}", mode="advection_diffusion", scheme=scheme,
                            ic="discont", bc="periodic", N=N, a=1.0, kappa=f"{kappa:.8f}",
                            cfl=1.0, tmax=1.0)
        x, u0 = load_dat(p_pure, "t0")
        _, u_pure = load_dat(p_pure, "final")
        _, u_diff = load_dat(p_diff, "final")

        ax.plot(x, u0, "k--", label="t = 0")
        ax.plot(x, u_pure, "r-.", label=f"kappa = 0 (C={cfl_pure:g})")
        ax.plot(x, u_diff, "b-o", ms=3.5, lw=2, label=f"Strang kappa = {kappa:.5f} (C=1)")
        ax.set_ylim(-1.8, 1.8)
        ax.set_title(f"{scheme} (N={N}, discont)")
        ax.grid(True, alpha=0.3)
        ax.legend(loc="lower left", fontsize=8)

    fig.supxlabel("x")
    fig.supylabel("u(x, t)")
    fig.suptitle("Extra Credit: Strang Splitting (kappa = dx/2 = 1/64, C = 1)")
    fig.tight_layout()
    fig.savefig(FIG_DIR / "extra_credit_adv_diff.png", dpi=300)
    plt.close(fig)


def main() -> None:
    FIG_DIR.mkdir(parents=True, exist_ok=True)
    plot_diffusion()
    plot_advection()
    plot_extra_credit()
    print(f"\nSaved all figures to {FIG_DIR}")


if __name__ == "__main__":
    main()
