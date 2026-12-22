#include "finiteDifference.h"
#include "utility.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void apply_bc(const SimConfig* cfg, fp* u) {
    switch (cfg->bc) {
    case BC_DIRICHLET:
        u[0] = 0.0;
        u[cfg->N + 1] = 100.0;
        break;
    case BC_PERIODIC:
        u[0] = u[cfg->N];
        u[cfg->N + 1] = u[1];
        break;
    }
}

static void step_diffusion(const SimConfig* cfg, fp* u_in, fp* u_out, fp dt) {
    apply_bc(cfg, u_in);
    const fp r = cfg->kappa * dt / (cfg->dx * cfg->dx);

    for (int i = 1; i <= cfg->N; ++i) {
        u_out[i] = u_in[i] + r * (u_in[i + 1] - 2.0 * u_in[i] + u_in[i - 1]);
    }
}

static void step_advection(const SimConfig* cfg, fp* u_in, fp* u_out, fp dt) {
    apply_bc(cfg, u_in);
    const fp nu = cfg->a * dt / cfg->dx;

    switch (cfg->scheme) {
    case SCHEME_UPWIND: {
        const int upstream = nu < 0.0 ? 1 : -1;
        const fp weight = fabs(nu);
        for (int i = 1; i <= cfg->N; ++i) {
            u_out[i] = u_in[i] - weight * (u_in[i + upstream] - u_in[i]);

        }
        break;
    }
    case SCHEME_CENTERED:
        for (int i = 1; i <= cfg->N; ++i) {
            u_out[i] = u_in[i] - 0.5 * nu * (u_in[i + 1] - u_in[i - 1]);
        }
        break;
    case SCHEME_LAX_WENDROFF:
        for (int i = 1; i <= cfg->N; ++i) {
            u_out[i] =
                u_in[i] - 0.5 * nu * (u_in[i + 1] - u_in[i - 1]) +
                0.5 * nu * nu * (u_in[i + 1] - 2.0 * u_in[i] + u_in[i - 1]);
        }
        break;
    case SCHEME_NONE:
        fprintf(stderr, "Error: advection requires a valid scheme\n");
        exit(EXIT_FAILURE);
    }
}

void step_solution(const SimConfig* cfg, SimState* state, fp dt) {
    switch (cfg->mode) {
    case MODE_DIFFUSION:
        step_diffusion(cfg, state->u, state->u_next, dt);
        break;
    case MODE_ADVECTION:
        step_advection(cfg, state->u, state->u_next, dt);
        break;
    case MODE_ADV_DIFF:
        // Strang splitting: half advection -> full diffusion -> half advection
        step_advection(cfg, state->u, state->u_next, 0.5 * dt);
        step_diffusion(cfg, state->u_next, state->u, dt);
        step_advection(cfg, state->u, state->u_next, 0.5 * dt);
        break;
    }
}
