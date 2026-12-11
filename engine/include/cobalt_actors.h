/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_ACTORS_H
#define COBALT64_ACTORS_H

#include <stdint.h>
#include <stdbool.h>

#define C64_MAX_SIMULTANEOUS_OVERLAPS 4
#define C64_INVALID_OVERLAP_ID 0xFFFF

#ifdef __cplusplus
extern "C" {
#endif

/** Represents a set of variables designed for a specific ActorInstance component. */
typedef void* ActorData;

/** 
 * Ties a specific game object to its actor instance data.
 * Stores an index pointing to its ActorBehaviour, an enabled flag, and an actor data pointer.
 */
typedef struct
{
    uint32_t data_byte_offset; // Byte offset to instance-specific actor data (e.g. per-instance health, speed variables, etc.).
    uint16_t behavior_id; // Points to the shared ActorBehavior.
    uint16_t obj_idx; // Object index associated with this instance.
    bool enabled; // Whether this object is enabled. If not, it does not run the shared actor behavior.
    uint8_t padding_[3];
} ActorInstance; // 12 bytes

ActorData get_actor_data(const ActorInstance* instance);

/** Per-instance runtime trigger state and overlap tracker. */
typedef struct {
    uint16_t overlapping_ids_[C64_MAX_SIMULTANEOUS_OVERLAPS]; // Fixed array tracking current overlaps.
    uint16_t behavior_id; // Points to the shared TriggerActorBehavior.
    uint16_t obj_idx; // Object index associated with this instance.
    uint16_t actor_idx;
    bool enabled;
    uint8_t padding_;
} TriggerActorInstance; // 16 bytes

/** Per-instance runtime collision state and overlap tracker. */
typedef struct {
    uint16_t overlapping_ids_[C64_MAX_SIMULTANEOUS_OVERLAPS]; // Fixed array tracking current overlaps.
    uint16_t behavior_id; // Points to the shared CollisionActorBehavior.
    uint16_t obj_idx; // Object index associated with this instance.
    uint16_t actor_idx; 
    bool enabled;
    uint8_t padding_;
} CollisionActorInstance; // 16 bytes

#ifdef __cplusplus
}
#endif

#endif // COBALT64_ACTORS_H
