/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_PHYSICS_H
#define COBALT64_PHYSICS_H

#include <stdint.h>
#include "cobalt_math.h"

#define COBALT_GRAVITY 9.81f

#ifdef __cplusplus
extern "C" {
#endif

/** Decides which value for a surface's friction and bounciness wins during collision interactions. */
typedef enum __attribute__((packed)) {
    /** Blends both surfaces equally. Use for normal surfaces. */
    C64_PHYS_COMBINE_AVG = 0, 

    /** 
     * The lowest value always wins. 
     * Use for slippery surfaces to make any surface slide on it (even with high friction). 
     */
    C64_PHYS_COMBINE_MIN = 1,

    /** 
     * Multiplies the two values. 
     * General-purpose default: two normal surfaces stay moderate, while anything touching 0 also becomes 0. 
     */
    C64_PHYS_COMBINE_MULT = 2,

    /** 
     * The Highest value always wins. 
     * Use for elastic surfaces to make any surface bounce on it (even with low bounciness). 
     */
    C64_PHYS_COMBINE_MAX = 3
} physics_combine_mode_t;

/** Defines the surface type for a collider with special gameplay behaviors. */
typedef enum __attribute__((packed)) {
    /*0x00*/ C64_SURFACE_NONE = 0,

    // Built-in engine traversal rules
    /*0x01*/ C64_SURFACE_ONE_WAY = (1 << 0), // Entities pass through from below/behind (jump-through platforms).
    /*0x02*/ C64_SURFACE_SLIPPERY = (1 << 1), // Forces slope sliding & lowers steering grip (ice, steep roofs).
    /*0x04*/ C64_SURFACE_NO_GRAB = (1 << 2), // Prevents ledge-grabbing or wall-jumping on this surface.
    /*0x08*/ C64_SURFACE_CLIMBABLE = (1 << 3), // Walls that can grabbed or climbed (vines, ladders).

    // Game-defined custom surface bits
    /*0x10*/ C64_SURFACE_USER_1 = (1 << 4),
    /*0x20*/ C64_SURFACE_USER_2 = (1 << 5),
    /*0x40*/ C64_SURFACE_USER_3 = (1 << 6),
    /*0x80*/ C64_SURFACE_USER_4 = (1 << 7)
} physics_surface_flags_t;

/** 
 * Data structure holding surface data (e.g. friction, bounciness, combine modes, etc.) 
 * Each instance is shared and stored in `.rodata`.
 */
typedef struct {
    float bounciness; // The bounciness of the component. 0 = no bounce, 1 = elastic bounce.
    float friction; // The friction of the component (0 = ice, 1 = full stop).

    // The index to the particle table. The particle effect at this index will play upon interaction.
    uint16_t particle_id;

    // An index to the sfx table for an optional footstep sfx. The sound effect at this index will play upon interaction.
    uint16_t footstep_sfx_id;

    // An index to the sfx table for an optional impact sfx. The sound effect at this index will play upon interaction.
    uint16_t impact_sfx_id;

    physics_combine_mode_t friction_combine; // The combine mode for the friction setting.
    physics_combine_mode_t bounce_combine; // The combine mode for the bounciness setting.
    physics_surface_flags_t surface_flags; // The surface type of this material.
    uint8_t padding_[3];
} PhysicsMaterial; // 20 bytes

typedef struct {
    C64Vector3 point; // World contact point.
    C64Vector3 normal; // Surface normal pointing from `other` to `self`.
    float penetration; // Overlap depth along normal.
    uint16_t other_obj_idx; // Index to the hit entity object in the object pool.
    uint16_t material_id; // Index to the shared physics material in `.rodata`.
} ContactInfo; // 32 bytes

float c64_phys_get_fixed_dt(void);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_PHYSICS_H
