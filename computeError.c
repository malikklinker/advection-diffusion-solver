#include "computeError.h"
#include "utility.h"
#include <math.h>
#include <stddef.h>

fp compute_error(const SimConfig* cfg, const SimState* state, fp dt) {
    fp result = 0;
    for (size_t i = 1; i <= (size_t)cfg->N; ++i) {
        result += fabs(state->u_next[i] - state->u[i]);
    }
    result *= 1 / (cfg->N * dt);
    return result;
}
