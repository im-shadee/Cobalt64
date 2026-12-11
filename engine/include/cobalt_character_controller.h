/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_CHARACTER_CONTROLLER_H
#define COBALT64_CHARACTER_CONTROLLER_H

#include <stdint.h>
#include "cobalt_math.h"

/** Tiny outer buffer around the capsule to prevent floating point imprecisions. */
#define COBALT_CC_SKIN_WIDTH(radius) ((radius) * 0.05f)

#ifdef __cplusplus
extern "C" {
#endif

typedef enum __attribute__((packed)) {
    C64_CC_COLLISION_NONE = 0,
    C64_CC_COLLISION_SIDES = (1 << 0),
    C64_CC_COLLISION_ABOVE = (1 << 1),
    C64_CC_COLLISION_BELOW = (1 << 2),
    C64_CC_COLLISION_ALL = 0xFF
} cc_collision_flags_t;

typedef struct {
    C64Vector3 velocity; // Tracks movement divided by dt from the last move() call.
    C64Vector3 ground_normal; // Normal of the floor currently stood on.
    float slope_limit; // Stores cos(maxSlopeAngle) for fast dot checks.
    float step_offset; // Maximum stair/curb height the character can automatically step up.
    float min_move_dist; // Minimum movement threshold to prevent jittering when still.
    uint16_t ground_mat_id; // PhysicsMaterial index of the floor below the character.
    uint16_t collider_idx; // Index to the collider instance in the collider pool.

    union {
        uint8_t bits;
        struct {
            uint8_t enabled : 1; // Whether this component is enabled.
            uint8_t grounded : 1; // True if C64_CC_COLLISION_BELOW was hit this frame.
            uint8_t unused_ : 6;
        };
    } flags;

    cc_collision_flags_t collision_flags; // Where to update collision this move() call.
    uint8_t padding_[2];
} CharacterController; // 44 bytes

#ifdef __cplusplus
}
#endif

#endif // COBALT64_CHARACTER_CONTROLLER_H
