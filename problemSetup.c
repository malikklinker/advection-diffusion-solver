#include "problemSetup.h"
#include "read_initFile.h"
#include "utility.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void validate_config(const SimConfig* cfg) {
    if (cfg->N <= 0) {
        fprintf(stderr, "Error: N must be larger than 0\n");
        exit(EXIT_FAILURE);
    }
    if (cfg->cfl <= 0.0) {
        fprintf(stderr, "Error: cfl must be greater than 0\n");
        exit(EXIT_FAILURE);
    }
    if ((cfg->mode == MODE_DIFFUSION || cfg->mode == MODE_ADV_DIFF) &&
        cfg->kappa <= 0.0) {
        fprintf(stderr, "Error: kappa must be greater than 0 for diffusion\n");
        exit(EXIT_FAILURE);
    }
    if ((cfg->mode == MODE_ADVECTION || cfg->mode == MODE_ADV_DIFF) &&
        cfg->a == 0.0) {
        fprintf(stderr, "Error: a must be non-zero for advection\n");
        exit(EXIT_FAILURE);
    }
}

static void compute_steps(SimConfig* cfg) {
    cfg->dx = (cfg->xb - cfg->xa) / (fp)cfg->N;

    switch (cfg->mode) {
    case MODE_DIFFUSION:
        cfg->dt = cfg->cfl * (cfg->dx * cfg->dx) / (2.0 * cfg->kappa);
        break;
    case MODE_ADVECTION:
        cfg->dt = cfg->cfl * cfg->dx / fabs(cfg->a);
        break;
    case MODE_ADV_DIFF:
        cfg->dt = cfg->cfl * fmin(cfg->dx / fabs(cfg->a),
                                  (cfg->dx * cfg->dx) / (2.0 * cfg->kappa));
        break;
    }
}

static void allocate_state(SimState* state, int N) {
    size_t len = (size_t)N + 2;
    state->x = calloc(len, sizeof(fp));
    state->u = calloc(len, sizeof(fp));
    state->u_next = calloc(len, sizeof(fp));

    if (!state->x || !state->u || !state->u_next) {
        fprintf(stderr, "Error: allocation failed (out of memory)\n");
        exit(EXIT_FAILURE);
    }
}

static void fill_grid(SimState* state, const SimConfig* cfg) {
    for (int i = 0; i <= cfg->N + 1; ++i) {
        state->x[i] = cfg->xa + ((fp)i - 0.5) * cfg->dx;
    }
}

static void fill_ic(SimState* state, const SimConfig* cfg) {
    switch (cfg->ic) {
    case IC_DIFFUSION_STEP:
        for (int i = 1; i <= cfg->N; ++i) {
            state->u[i] = 0.0;
        }
        break;
    case IC_SINE:
        for (int i = 1; i <= cfg->N; ++i) {
            state->u[i] = sin(2.0 * PI * state->x[i]);
        }
        break;
    case IC_DISCONT:
        for (int i = 1; i <= cfg->N; ++i) {
            fp xi = state->x[i];
            state->u[i] = (xi >= 1.0 / 3.0 && xi <= 2.0 / 3.0) ? 1.0 : -1.0;
        }
        break;
    }
}

void problem_cleanup(SimState* state) {
    free(state->x);
    free(state->u);
    free(state->u_next);
    *state = (SimState){0};
}

void problem_setup(const char* init_path, SimConfig* cfg, SimState* state) {
    *cfg = (SimConfig){
        .N = 0,
        .xa = 0.0,
        .xb = 1.0,
        .a = 0.0,
        .kappa = 0.0,
        .cfl = 1.0,
        .tmax = 0.0,
        .tol = 1e-6,
        .dx = 0.0,
        .dt = 0.0,
        .mode = MODE_DIFFUSION,
        .scheme = SCHEME_NONE,
        .ic = IC_DIFFUSION_STEP,
        .bc = BC_DIRICHLET,
    };
    *state = (SimState){0};

    load_init_file(init_path, cfg);
    validate_config(cfg);
    compute_steps(cfg);
    allocate_state(state, cfg->N);
    fill_grid(state, cfg);
    fill_ic(state, cfg);
}
