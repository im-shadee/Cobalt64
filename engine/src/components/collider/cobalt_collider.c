/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_math.h"
#include "cobalt_collider.h"
#include "cobalt_collider_internal.h"
#include "cobalt_transform.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"

void compute_obb_world_aabb(
    const T3DMat4* world_mat,
    C64Vector3 local_center,
    C64Vector3 half_extents,
    C64Vector3* out_min,
    C64Vector3* out_max
) {
    // Transform local center into world space
    C64Vector3 world_center;
    world_center.x = world_mat->m[0][0] * local_center.x + world_mat->m[1][0] * local_center.y + world_mat->m[2][0] * local_center.z + world_mat->m[3][0];
    world_center.y = world_mat->m[0][1] * local_center.x + world_mat->m[1][1] * local_center.y + world_mat->m[2][1] * local_center.z + world_mat->m[3][1];
    world_center.z = world_mat->m[0][2] * local_center.x + world_mat->m[1][2] * local_center.y + world_mat->m[2][2] * local_center.z + world_mat->m[3][2];

    // Project half extents onto world XYZ. 
    // Taking absolute value guarantees positive world extents regardless of rotation
    C64Vector3 world_extents;
    world_extents.x = fabsf(world_mat->m[0][0]) * half_extents.x + fabsf(world_mat->m[1][0]) * half_extents.y + fabsf(world_mat->m[2][0]) * half_extents.z;
    world_extents.y = fabsf(world_mat->m[0][1]) * half_extents.x + fabsf(world_mat->m[1][1]) * half_extents.y + fabsf(world_mat->m[2][1]) * half_extents.z;
    world_extents.z = fabsf(world_mat->m[0][2]) * half_extents.x + fabsf(world_mat->m[1][2]) * half_extents.y + fabsf(world_mat->m[2][2]) * half_extents.z;

    // Reconstruct final world AABB min and max bounds around world_center
    t3d_vec3_diff(out_min, &world_center, &world_extents);
    t3d_vec3_add(out_max, &world_center, &world_extents);
}

void c64_collider_update_aabb(Collider* collider, Transform* tr) {
    // Build the full world matrix (accounting for parent hierarchy, never billboarded)
    T3DMat4 world_mtx;
    mtx_build_world(&world_mtx, collider->obj_idx, BILLBOARD_NONE);

    // Extract world-space origin from the matrix's translation row
    C64Vector3 world_center;
    C64Vector3 world_pos = {{ world_mtx.m[3][0], world_mtx.m[3][1], world_mtx.m[3][2] }};

    switch (collider->collider_type) {
        case C64_COLLIDER_AABB: {
            // Treat local center_offset and half-extents (scale) as an oriented box and wrap in a world AABB
            compute_obb_world_aabb(
                &world_mtx, 
                collider->center_offset, 
                collider->scale, 
                &collider->world_min, 
                &collider->world_max
            );
            break;
        }

        case C64_COLLIDER_SPHERE: {
            // Transform local center_offset into world space so offset spheres orbit with rotation
            world_center.x = world_mtx.m[0][0] * collider->center_offset.x + world_mtx.m[1][0] * collider->center_offset.y + world_mtx.m[2][0] * collider->center_offset.z + world_pos.x;
            world_center.y = world_mtx.m[0][1] * collider->center_offset.x + world_mtx.m[1][1] * collider->center_offset.y + world_mtx.m[2][1] * collider->center_offset.z + world_pos.y;
            world_center.z = world_mtx.m[0][2] * collider->center_offset.x + world_mtx.m[1][2] * collider->center_offset.y + world_mtx.m[2][2] * collider->center_offset.z + world_pos.z;

            // Spheres are rotation-invariant, scale radius by the largest transform axis
            float max_scale = fmaxf(fabsf(tr->scale.x), fmaxf(fabsf(tr->scale.y), fabsf(tr->scale.z)));
            float radius = collider->scale.x * max_scale;

            C64Vector3 ext = {{ radius, radius, radius }};
            t3d_vec3_diff(&collider->world_min, &world_center, &ext);
            t3d_vec3_add(&collider->world_max, &world_center, &ext);
            break;
        }

        case C64_COLLIDER_CYLINDER: {
            // Cylinders remain upright along the world Y-axis (scale.x = radius, scale.y = total height)
            t3d_vec3_add(&world_center, &world_pos, &collider->center_offset);

            float radius = collider->scale.x * fmaxf(fabsf(tr->scale.x), fabsf(tr->scale.z));
            float half_height = (collider->scale.y * 0.5f) * fabsf(tr->scale.y);
            
            C64Vector3 ext = {{ radius, half_height, radius }};
            t3d_vec3_diff(&collider->world_min, &world_center, &ext);
            t3d_vec3_add(&collider->world_max, &world_center, &ext);
            break;
        }

        case C64_COLLIDER_CAPSULE: {
            // Transform local center_offset into world space
            world_center.x = world_mtx.m[0][0] * collider->center_offset.x + world_mtx.m[1][0] * collider->center_offset.y + world_mtx.m[2][0] * collider->center_offset.z + world_pos.x;
            world_center.y = world_mtx.m[0][1] * collider->center_offset.x + world_mtx.m[1][1] * collider->center_offset.y + world_mtx.m[2][1] * collider->center_offset.z + world_pos.y;
            world_center.z = world_mtx.m[0][2] * collider->center_offset.x + world_mtx.m[1][2] * collider->center_offset.y + world_mtx.m[2][2] * collider->center_offset.z + world_pos.z;

            // Compute scaled radius, total half-height, and the inner line segment half-length between hemisphere centers
            float radius = collider->scale.x * fmaxf(fabsf(tr->scale.x), fabsf(tr->scale.z));
            float half_height = (collider->scale.y * 0.5f) * fabsf(tr->scale.y);
            float half_segment = fmaxf(0.0f, half_height - radius);

            // Extract the rotated local Up vector (row 1) and normalize it before scaling by half_segment
            C64Vector3 up_axis = {{ world_mtx.m[1][0], world_mtx.m[1][1], world_mtx.m[1][2] }};
            float up_length = t3d_vec3_len(&up_axis);
            if (up_length > 0.0001f) {
                t3d_vec3_scale(&up_axis, &up_axis, half_segment / up_length);
            }

            // Find the two world-space hemisphere centers (p0, p1) and inflate their min/max by radius
            C64Vector3 p0, p1;
            t3d_vec3_diff(&p0, &world_center, &up_axis);
            t3d_vec3_add(&p1, &world_center, &up_axis);

            collider->world_min.x = fminf(p0.x, p1.x) - radius;
            collider->world_min.y = fminf(p0.y, p1.y) - radius;
            collider->world_min.z = fminf(p0.z, p1.z) - radius;

            collider->world_max.x = fmaxf(p0.x, p1.x) + radius;
            collider->world_max.y = fmaxf(p0.y, p1.y) + radius;
            collider->world_max.z = fmaxf(p0.z, p1.z) + radius;
            break;
        }

        case C64_COLLIDER_MESH: {
            // Skip if the collider has no reference to a collider mesh asset
            if (collider->shared_collider_idx == COBALT_INVALID_BEHAVIOR_INDEX16) break;

            // Get the asset from the registry using the local index
            const ColliderMeshAsset* asset = &g_collider_mesh_reg[collider->shared_collider_idx];

            C64Vector3 local_center, half_extents;
            t3d_vec3_add(&local_center, &asset->aabb_min, &asset->aabb_max);
            t3d_vec3_scale(&local_center, &local_center, 0.5f);
            t3d_vec3_add(&local_center, &local_center, &collider->center_offset);

            t3d_vec3_diff(&half_extents, &asset->aabb_max, &asset->aabb_min);
            t3d_vec3_scale(&half_extents, &half_extents, 0.5f);

            compute_obb_world_aabb(&world_mtx, local_center, half_extents, &collider->world_min, &collider->world_max);
            break;
        }
    }
}
