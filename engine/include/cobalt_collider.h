/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_COLLIDER_H
#define COBALT64_COLLIDER_H

#include <stdint.h>
#include "cobalt_math.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Defines the collider type (primitives/mesh). */
typedef enum __attribute__((packed)) {
    C64_COLLIDER_AABB = 0,
    C64_COLLIDER_SPHERE = 1,
    C64_COLLIDER_CAPSULE = 2,
    C64_COLLIDER_CYLINDER = 3,
    C64_COLLIDER_MESH = 4
} collider_type_t;

/** Runtime data struct containing per-instance collider data (center, scale, bounds, flags, type). */
typedef struct {
    C64Vector3 center_offset; // The collider's center offset relative to its owning Transform.
    C64Vector3 scale; // Half-extents (box), x = radius (Sphere), x = radius, y = height (capsule)
    C64Vector3 world_min, world_max; // Bounds of the collider updated when the object moves.

    uint16_t obj_idx; // Index the the owning object in the pool.
    uint16_t shared_collider_idx; // Index to the shared collider data into `.rodata`.
    uint16_t phys_material_idx; // Index to the physics material in the pool (or 0xFFFF if none).

    union {
        uint8_t raw;
        struct {
            uint8_t enabled : 1; // Whether the component is enabled. NOTE: you can also use C64_SURFACE_NONE.

            // Whether the collider stops the player, or lets the player in.
            // If true, triggers on_trigger functions instead of on_collision functions. 
            uint8_t is_trigger : 1;
            uint8_t unused_ : 6;
        };
    } flags;
    
    collider_type_t collider_type; // Type of the collider (primitive (cube, etc.) or mesh).
} Collider; // 56 bytes

/** Data struct representing a BVH node. Used for faster collider comparison. */
typedef struct {
    C64Vector3 aabb_min, aabb_max; // Bounding box min/max.
    uint16_t tri_count; // > 0 = LEAF; == 0 = INTERNAL.

    // If leaf: first triangle index. If branch: index of right child. 
    // NOTE: left child is always current_idx + 1.
    uint16_t first_or_right;
    uint8_t padding_[4]; // Padding to 32 bytes so the struct fits in cache lines.
} BvhNode; // 32 bytes

// Ensure BvhNodes fit in cache lines properly
_Static_assert((16 % sizeof(BvhNode)) == 0 || (sizeof(BvhNode) % 16) == 0,
               "BvhNode size must either divide 16 bytes (1, 2, 4, 8, 16) or be a multiple of 16 (32, 48, 64, ...)");

/** Shared collider data. Contains mesh data and optional bvh nodes for fast collision checks. */
typedef struct {
    C64Vector3 aabb_min; // Precomputed local bounding box min
    C64Vector3 aabb_max; // Precomputed local bounding box max
    const C64Vector3* vertices;
    const uint16_t* indices;
    const BvhNode* bvh_nodes; // Null for small meshes
    uint32_t tri_count;
} ColliderMeshAsset; // 16 bytes

#ifdef __cplusplus
}
#endif

#endif // COBALT64_COLLIDER_H
