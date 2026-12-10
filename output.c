#include "output.h"
#include "utility.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

void write_output(const char* filepath, const SimConfig* cfg,
                  const SimState* state) {
    FILE* f = fopen(filepath, "w");
    if (!f) {
        perror(filepath);
        exit(EXIT_FAILURE);
    }
    for (size_t i = 1; i <= (size_t)cfg->N; ++i) {
        fprintf(f, "%.15e %.15e\n", state->x[i], state->u[i]);
    }
    fclose(f);
}
