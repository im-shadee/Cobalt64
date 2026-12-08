/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "rigidbody_internal.h"
#include "cobalt_math.h"
#include "cobalt_physics.h"
#include "transform.h"
#include "scenes.h"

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
