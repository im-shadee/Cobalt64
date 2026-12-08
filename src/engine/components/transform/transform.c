/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_math.h"
#include "transform.h"
#include "scenes.h"
#include <assert.h>
#include <stdbool.h>

void transform_set_rotation_euler(Transform* tr, const C64Vector3 euler) {
    assert(tr); // Crash if the transform is null

    // Convert euler angles to quaternions
    tr->rotation = c64_quat_from_euler_deg(euler);

    // Mark the render matrix as dirty so it rebuilds with the new angles next rendering pass
    tr->is_dirty = true;
}

void transform_set_rotation_quat(Transform* tr, const C64Quat quat) {
    assert(tr); // Crash if the transform is null

    // Assign the new angles to the container inside the transform
    tr->rotation = quat;

    // Mark the render matrix as dirty so it rebuilds with the new angles next rendering pass
    tr->is_dirty = true;
}

void transform_set_position(Transform* tr, const C64Vector3 pos) {
    assert(tr); // Crash if the transform is null

    // Assign the new position to the container inside the transform
    tr->position = pos;

    // Mark the render matrix as dirty so it rebuilds with the new angles next rendering pass
    tr->is_dirty = true;
}

void transform_set_scale(Transform* tr, const C64Vector3 scale) {
    assert(tr); // Crash if the transform is null

    // Assign the new scale to the container inside the transform
    tr->scale = scale;

    // Mark the render matrix as dirty so it rebuilds with the new scale next rendering pass
    tr->is_dirty = true;
}

void transform_set_shear(Transform* tr, const C64Vector3 shear) {
    assert(tr); // Crash if the transform is null

    // Assign the new shear to the container inside the transform
    tr->shear = shear;

    // Mark the render matrix as dirty so it rebuilds with the new shearing next rendering pass
    tr->is_dirty = true;
}

bool transform_is_world_dirty(uint16_t transform_idx) {
    uint16_t curr = transform_idx;
    while (curr != COBALT_INVALID_BEHAVIOR_INDEX16) {
        const Transform* tr = get_transform(curr);
        if (tr->is_dirty) return true;
        curr = tr->hierarchy_tree.parent_idx;
    }
    return false;
}
