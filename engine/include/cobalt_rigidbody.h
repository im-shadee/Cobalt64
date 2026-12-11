/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_RIGIDBODY_H
#define COBALT64_RIGIDBODY_H

#include <stdint.h>
#include <stdbool.h>
#include "cobalt_math.h"

// Speed threshold within which a rigidbody is flagged as sleeping
#define COBALT_RB_SLEEP_EPSILON 0.05f
#define COBALT_RB_SLEEP_EPSILON_SQ (COBALT_RB_SLEEP_EPSILON * COBALT_RB_SLEEP_EPSILON)

#ifdef __cplusplus
extern "C" {
#endif

typedef enum __attribute__((packed)) {
    C64_RB_NONE = 0,
    C64_RB_FREEZE_X = (1 << 0),
    C64_RB_FREEZE_Y = (1 << 1),
    C64_RB_FREEZE_Z = (1 << 2),
    C64_RB_FREEZE_ALL = 0xFF
} rb_freeze_flags_t;

typedef struct {
    C64Vector3 velocity; // Current linear speed in world units/sec.
    C64Vector3 accum_force; // Accumulated force cleared at the end of each fixed step.
    
    float inv_mass; // Inverse mass of the object. 0 represents an immovable object.
    float drag; // Linear air resistance (0 to 1).
    float gravity_scale; // Multiplier applied to the global gravity for this rigidbody.
    
    uint16_t obj_idx; // Index to the object owning the component in the object array.
    
    union
    {
        uint8_t bits;
        struct {
            uint8_t enabled : 1; // Whether the component is active.
            uint8_t kinematic : 1; // Whether physics affect the rigidbody.
            uint8_t sleeping : 1; // Enabled when the rigidbody is inactive. Physics simulation stop until interaction.
            uint8_t unused : 5;
        };
    } flags;
    
    rb_freeze_flags_t freeze_flags;
} Rigidbody; // 40 bytes

/** Adds `force` to the rigidbody's accumulated forces, and wakes the body. */
void c64_rb_add_force(Rigidbody* rb, C64Vector3 force);

/** Applies `impulse` to the rigidbody's velocity divided by its mass, and wakes the body. */
void c64_rb_add_impulse(Rigidbody* rb, C64Vector3 impulse);

/** Overrides the rigidbody's velocity, and wakes the body if `velocity` is different than (0,0,0). */
void c64_rb_set_velocity(Rigidbody* rb, C64Vector3 velocity);

/** Adds a small change in velocity to the rigidbody (ignoring mass and dt), and wakes the body. */
void c64_rb_add_velocity_change(Rigidbody* rb, C64Vector3 dv);

/** Updates and stores the mass of the rigidbody as the inverted mass. */
void c64_rb_set_mass(Rigidbody* rb, float mass);

/** Sets the sleeping flag of the rigidbody to `value`. Zeroes out velocity and forces when put to sleep. */
void c64_rb_set_sleeping(Rigidbody* rb, bool value);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_RIGIDBODY_H
