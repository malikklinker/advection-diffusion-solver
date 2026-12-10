#include "computeError.h"
#include "finiteDifference.h"
#include "output.h"
#include "problemSetup.h"
#include "utility.h"

#include <math.h>
#include <stdio.h>

static void swap_buffers(SimState *state) {
    fp *tmp = state->u;
    state->u = state->u_next;
    state->u_next = tmp;
}

int main(int argc, char **argv) {
    const char *init_path = (argc > 1) ? argv[1] : "simulation.init";
    const char *out_prefix = (argc > 2) ? argv[2] : "out";
    const size_t max_steps = 10000000;

    SimConfig cfg;
    SimState state;

    problem_setup(init_path, &cfg, &state);

    char filepath[MAX_STR_LEN];
    snprintf(filepath, sizeof(filepath), "%s_t0.dat", out_prefix);
    write_output(filepath, &cfg, &state);

    fp t = 0.0;
    size_t steps = 0;

    if (cfg.mode == MODE_DIFFUSION && cfg.tmax <= 0.0) {
        fp err = 0.0;
        for (size_t i = 0; i < max_steps; ++i) {
            step_solution(&cfg, &state, cfg.dt);
            err = compute_error(&cfg, &state, cfg.dt);
            swap_buffers(&state);
            t += cfg.dt;
            ++steps;

            if (!isfinite(err)) {
                fprintf(stderr, "Warning: solution diverged at step %zu (t = %.6e)\n",
                        steps, t);
                break;
            }
            if (err < cfg.tol) {
                break;
            }
        }
        if (steps == max_steps) {
            fprintf(stderr, "Warning: reached max_steps (%zu) without converging\n",
                    max_steps);
        }
        printf("tmax: %.6f, steps: %zu, err: %.6e\n", t, steps, err);
    } else {
        const fp snap_fracs[] = {0.2, 0.5, 0.8};
        const char *snap_names[] = {"t0.2", "t0.5", "t0.8"};
        size_t snap_idx = 0;

        while (t < cfg.tmax - 1e-12) {
            fp dt = fmin(cfg.dt, cfg.tmax - t);
            step_solution(&cfg, &state, dt);
            swap_buffers(&state);
            t += dt;
            ++steps;

            if (cfg.mode == MODE_DIFFUSION && snap_idx < 3 &&
                t >= snap_fracs[snap_idx] * cfg.tmax) {
                snprintf(filepath, sizeof(filepath), "%s_%s.dat", out_prefix,
                         snap_names[snap_idx]);
                write_output(filepath, &cfg, &state);
                ++snap_idx;
            }
        }
        printf("Finished: t = %.6f, steps = %zu\n", t, steps);
    }

    snprintf(filepath, sizeof(filepath), "%s_final.dat", out_prefix);
    write_output(filepath, &cfg, &state);

    problem_cleanup(&state);
    return 0;
}
