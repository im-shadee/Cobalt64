/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdbool.h>
#include "cobalt_rigidbody.h"
#include "cobalt_math.h"
#include "cobalt_rigidbody_internal.h"
#include "cobalt_physics.h"
#include "cobalt_transform.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"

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

void c64_rb_update(float fixed_dt) {
    for (int i = 0; i < g_scene_header.rb_count; i++) {
        Rigidbody* rb = &scene_rigidbodies[i];

        // Skip disabled, kinematic, sleeping, or infinite mass bodies
        if (!rb->flags.enabled || rb->flags.kinematic  
            || rb->flags.sleeping || rb->inv_mass == 0.0f) continue;

        // Compute acceleration from accumulated forces (a = F / mass)
        C64Vector3 accel;
        t3d_vec3_scale(&accel, &rb->accum_force, rb->inv_mass);

        // Apply gravity directly to the Y acceleration
        accel.y -= COBALT_GRAVITY * rb->gravity_scale;

        // Integrate velocity (v += a * fixed_dt)
        C64Vector3 dv;
        t3d_vec3_scale(&dv, &accel, fixed_dt);
        t3d_vec3_add(&rb->velocity, &rb->velocity, &dv);

        // Apply linear drag (v *= max(0, 1 - drag * fixed_dt))
        float damping = 1.0f - (rb->drag * fixed_dt);
        if (damping < 0.0f) damping = 0.0f;
        t3d_vec3_scale(&rb->velocity, &rb->velocity, damping);

        // Enforce freeze constraints for each axis
        if (rb->freeze_flags & C64_RB_FREEZE_X) rb->velocity.x = 0.0f;
        if (rb->freeze_flags & C64_RB_FREEZE_Y) rb->velocity.y = 0.0f;
        if (rb->freeze_flags & C64_RB_FREEZE_Z) rb->velocity.z = 0.0f;

        // Integrate position onto owning object transform (pos += v * fixed_dt)
        C64Vector3 dpos;
        t3d_vec3_scale(&dpos, &rb->velocity, fixed_dt);
        Transform* rb_transform = get_transform_from_object(rb->obj_idx);
        C64Vector3 rb_transform_pos = rb_transform->position;
        t3d_vec3_add(&rb_transform_pos, &rb_transform_pos, &dpos);

        // Push the modified vector back into transform, which sets the dirty flag
        transform_set_position(rb_transform, rb_transform_pos);

        // Clear accumulated forces for the next step
        rb->accum_force = COBALT_VEC3_ZERO;
    }
}
