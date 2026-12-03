/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "cobalt_math.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * Data structure holding the position, rotation and scale of an object as well as an index to its rendering matrix.
 * During reads, the matrix is recalculated only if it's dirty.
 */
typedef struct {
    C64Quat rotation;
    C64Vector3 position, scale, shear;

    /** Data structure that holds indexes to this transform's parent, first child and next sibling. */
    struct {
        uint16_t parent_idx;
        uint16_t first_child_idx;
        uint16_t next_sibling_idx;
    } hierarchy_tree; // 6 bytes

    // Notifies that the transform's local fields changed since the last sync pass. 
    // Clears every end of frame.
    bool is_dirty;

    // Render cache flag that notifies that this transform's render matrix needs to update.
    // Set whenever [is_dirty] is true on this node or its ancestors.
    // Clears inside the rendering pass, only when a camera actually renders this object.
    bool update_matrix;
} Transform; // 60 bytes

/** Sets the position vector of a transform and marks it as dirty. */
void transform_set_position(Transform* tr, const C64Vector3 pos);

/** Sets the rotation of a transform from euler angles and marks it as dirty. */
void transform_set_rotation_euler(Transform* tr, const C64Vector3 angles);

/** Sets the rotation of a transform as quaternion and marks it as dirty. */
void transform_set_rotation_quat(Transform* tr, const C64Quat angles);

/** Sets the scale vector of a transform and marks it as dirty. */
void transform_set_scale(Transform* tr, const C64Vector3 scale);

/** Sets the shear vector of a transform and marks it as dirty. */
void transform_set_shear(Transform* tr, const C64Vector3 shear);

/** Checks whether this transform or any ancestor in its hierarchy is locally dirty. */
bool transform_is_world_dirty(uint16_t transform_idx);

#endif // TRANSFORM_H
