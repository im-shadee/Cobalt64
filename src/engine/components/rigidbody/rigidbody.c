/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdbool.h>
#include "rigidbody.h"
#include "cobalt_math.h"

void c64_rb_add_force(Rigidbody* rb, C64Vector3 force) {
    t3d_vec3_add(&rb->accum_force, &rb->accum_force, &force);
    rb->flags.sleeping = false;
}

void c64_rb_add_impulse(Rigidbody* rb, C64Vector3 impulse) {
    C64Vector3 mass_impulse;
    t3d_vec3_scale(&mass_impulse, &impulse, rb->inv_mass);
    t3d_vec3_add(&rb->velocity, &rb->velocity, &mass_impulse);
    rb->flags.sleeping = false;
}

void c64_rb_set_velocity(Rigidbody* rb, C64Vector3 velocity) {
    if (!c64_vec3_equals(velocity, COBALT_VEC3_ZERO, 0.0001f)) {
        rb->flags.sleeping = false; // Wake the body up if the new velocity is big enough
    }
    rb->velocity = velocity;
}

void c64_rb_add_velocity_change(Rigidbody* rb, C64Vector3 dv) {
    t3d_vec3_add(&rb->velocity, &rb->velocity, &dv);
    rb->flags.sleeping = false;
}

void c64_rb_set_mass(Rigidbody* rb, float mass) {
    rb->inv_mass = mass > 0.0f ? 1.0f / mass : 0.0f;
}

void c64_rb_set_sleeping(Rigidbody* rb, bool value) {
    // If set to sleep, reset velocity and forces
    if (value) {
        rb->velocity = COBALT_VEC3_ZERO;
        rb->accum_force = COBALT_VEC3_ZERO;
    }
    rb->flags.sleeping = value;
}
