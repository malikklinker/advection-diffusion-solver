#include "read_initFile.h"
#include "utility.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Mode parse_mode(const char* val) {
    if (strcmp(val, "diffusion") == 0)
        return MODE_DIFFUSION;
    if (strcmp(val, "advection") == 0)
        return MODE_ADVECTION;
    if (strcmp(val, "advection_diffusion") == 0)
        return MODE_ADV_DIFF;

    fprintf(stderr, "Error: unknown mode '%s'\n", val);
    exit(EXIT_FAILURE);
}

static AdvectionScheme parse_scheme(const char* val) {
    if (strcmp(val, "none") == 0)
        return SCHEME_NONE;
    if (strcmp(val, "upwind") == 0)
        return SCHEME_UPWIND;
    if (strcmp(val, "centered") == 0)
        return SCHEME_CENTERED;
    if (strcmp(val, "lax_wendroff") == 0)
        return SCHEME_LAX_WENDROFF;

    fprintf(stderr, "Error: unknown scheme '%s'\n", val);
    exit(EXIT_FAILURE);
}

static InitialCondition parse_ic(const char* val) {
    if (strcmp(val, "diffusion_step") == 0)
        return IC_DIFFUSION_STEP;
    if (strcmp(val, "sine") == 0)
        return IC_SINE;
    if (strcmp(val, "discont") == 0)
        return IC_DISCONT;

    fprintf(stderr, "Error: unknown ic '%s'\n", val);
    exit(EXIT_FAILURE);
}

static BoundaryCondition parse_bc(const char* val) {
    if (strcmp(val, "dirichlet") == 0)
        return BC_DIRICHLET;
    if (strcmp(val, "periodic") == 0)
        return BC_PERIODIC;

    fprintf(stderr, "Error: unknown bc '%s'\n", val);
    exit(EXIT_FAILURE);
}

void load_init_file(const char* path, SimConfig* cfg) {
    char line[MAX_STR_LEN + 1];

    FILE* f = fopen(path, "r");

    if (!f) {
        perror(path);       // Prints OS error that fopen got
        exit(EXIT_FAILURE); // Terminates program and makes the main exit with 1
    }

    while (fgets(line, sizeof(line), f)) {
        char* comment = strchr(line, '#');
        if (comment)
            *comment = '\0';

        char key[64], value[64]; // Magic numbers or fstring in scan gets mad
        int n = sscanf(line, "%63s %63s", key, value);

        if (n <= 0)
            continue; // blank or comment-only line (sscanf returns EOF = -1)
        if (n == 1) {
            fprintf(stderr, "Error: missing value for key '%s'\n", key);
            exit(EXIT_FAILURE);
        }

        // parsing and filling cfg

        if (strcmp(key, "mode") == 0) {
            cfg->mode = parse_mode(value);
        } else if (strcmp(key, "scheme") == 0) {
            cfg->scheme = parse_scheme(value);
        } else if (strcmp(key, "ic") == 0) {
            cfg->ic = parse_ic(value);
        } else if (strcmp(key, "bc") == 0) {
            cfg->bc = parse_bc(value);
        } else if (strcmp(key, "N") == 0) {
            cfg->N = (int)strtol(value, NULL, 10);
        } else if (strcmp(key, "xa") == 0) {
            cfg->xa = strtod(value, NULL);
        } else if (strcmp(key, "xb") == 0) {
            cfg->xb = strtod(value, NULL);
        } else if (strcmp(key, "a") == 0) {
            cfg->a = strtod(value, NULL);
        } else if (strcmp(key, "kappa") == 0) {
            cfg->kappa = strtod(value, NULL);
        } else if (strcmp(key, "cfl") == 0) {
            cfg->cfl = strtod(value, NULL);
        } else if (strcmp(key, "tmax") == 0) {
            cfg->tmax = strtod(value, NULL);
        } else if (strcmp(key, "tol") == 0) {
            cfg->tol = strtod(value, NULL);
        } else {
            fprintf(stderr, "Error: unknown parameter '%s'\n", key);
            exit(EXIT_FAILURE);
        }
    }

    fclose(f);
}
