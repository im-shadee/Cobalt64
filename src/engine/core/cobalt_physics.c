/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_physics.h"
#include "cobalt_physics_internal.h"

static float s_fixed_dt = 1.0f / 30.0f;

void c64_phys_set_fixed_dt(float fixed_dt) {
    s_fixed_dt = fixed_dt;
}

float c64_phys_get_fixed_dt(void) {
    return s_fixed_dt;
}
