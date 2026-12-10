#pragma once

#define MAX_FILE_LEN 50
#define MAX_STR_LEN 200
#define PI 3.14159265358979323846

typedef double fp;

typedef enum { MODE_DIFFUSION, MODE_ADVECTION, MODE_ADV_DIFF } Mode;

typedef enum {
  SCHEME_NONE,
  SCHEME_UPWIND,
  SCHEME_CENTERED,
  SCHEME_LAX_WENDROFF
} AdvectionScheme;

typedef enum { IC_DIFFUSION_STEP, IC_SINE, IC_DISCONT } InitialCondition;

typedef enum { BC_DIRICHLET, BC_PERIODIC } BoundaryCondition;

typedef struct {
  int N;
  fp xa, xb, a, kappa, cfl, tmax, tol, dx, dt;
  Mode mode;
  AdvectionScheme scheme;
  InitialCondition ic;
  BoundaryCondition bc;
} SimConfig;

typedef struct {
  fp *x, *u, *u_next;
} SimState;
