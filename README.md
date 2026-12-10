# Advection-diffusion solver

A 1D finite-difference solver in C for the linear advection-diffusion equation `u_t + a u_x = κ u_xx`. It supports explicit FTCS diffusion, upwind/centered/Lax-Wendroff advection, and Strang splitting for combined advection-diffusion on a cell-centered grid with Dirichlet or periodic boundary conditions.

## Build and run

Requires GCC and GNU Make; plotting requires Python, NumPy, and Matplotlib.

```sh
make
./advect_diff.ex simulation.init out
python3 plot_results.py
```

`advect_diff.ex` takes an optional init file path (default `simulation.init`) and output prefix (default `out`). Configure `mode` (`diffusion`, `advection`, `advection_diffusion`), `scheme` (`none`, `upwind`, `centered`, `lax_wendroff`), `ic` (`diffusion_step`, `sine`, `discont`), `bc` (`dirichlet`, `periodic`), grid size `N`, `a`, `kappa`, `cfl`, `tmax`, and `tol` in the init file. Output files are written as `<prefix>_t0.dat` and `<prefix>_final.dat` (plus `t0.2`, `t0.5`, and `t0.8` snapshots for fixed-time diffusion runs).

In diffusion mode with `tmax 0.0`, the solver integrates until the L1 time-derivative metric drops below `tol`. `plot_results.py` runs the full experiment suite and writes PNG figures to `figures/`. Explicit schemes require satisfying their CFL stability limits; use `make clean` to remove build artifacts.
