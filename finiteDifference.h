#pragma once

#include "utility.h"

void apply_bc(const SimConfig* cfg, fp* u);
void step_solution(const SimConfig* cfg, SimState* state, fp dt);
