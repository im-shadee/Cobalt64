/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_COLLIDER_INTERNAL_H
#define COBALT64_COLLIDER_INTERNAL_H

#include "cobalt_collider.h"
#include "cobalt_transform.h"

// Registry of shared .rodata collision meshes
extern const ColliderMeshAsset g_collider_mesh_reg[];

/**
 * Recomputes the world-space broad-phase AABB (world_min / world_max) for a collider
 * based on its shape type and its owning object's current world transform.
 */
void c64_collider_update_aabb(Collider* collider, Transform* tr);

#endif // COBALT64_COLLIDER_INTERNAL_H
