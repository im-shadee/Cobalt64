/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_SCENES_H
#define COBALT64_SCENES_H

#include <stdint.h>
#include "cobalt_transform.h"
#include "cobalt_actors.h"

#define COBALT_INVALID_BEHAVIOR_INDEX16 0xFFFF
#define COBALT_INVALID_BEHAVIOR_INDEX8 0xFF

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Retrieves an ActorInstance component using its object ID.
 * 
 * @param obj_idx The unique object ID to search for.
 * @return A pointer to the ActorInstance, or NULL if not found.
 * 
 * remarks: This performs an O(n) linear scan. Use with caution in high-frequency loops.
 */
ActorInstance* find_actor_instance_by_idx(uint16_t obj_idx);

Transform* get_transform_from_object(uint16_t obj_idx);
Transform* get_transform(uint16_t transform_idx);
uint16_t get_object_idx_from_transform(uint16_t transform_idx);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_SCENES_H
