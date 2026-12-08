/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_ACTORS_H
#define COBALT64_ACTORS_H

#include <stdint.h>
#include <stdbool.h>
#include "cobalt_physics.h"

#pragma region Actor Lifecycle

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

/** 
 * Shared actor behavior blueprint. Contains function pointers for lifecycle events.
 * Stored in `.rodata`.
 */
typedef struct {
    /** Runs once at scene load or when dynamically spawned in the scene before everything else. */
    void (*on_add)(uint16_t obj_idx, ActorData actor_data);

    /** Runs custom behavior right before the object gets destroyed. */
    void (*on_destroy)(uint16_t obj_idx, ActorData actor_data);

    /** Runs once before update. */
    void (*start)(uint16_t obj_idx, ActorData actor_data);

    /** Runs once every frame. */
    void (*update)(uint16_t obj_idx, ActorData actor_data, float dt);
} ActorBehavior; // 16 bytes

extern const ActorBehavior g_actor_behavior_reg[];
extern const uint16_t G_ACTOR_BEHAVIOR_COUNT;

#pragma endregion

#pragma region Trigger Lifecycle

#define C64_MAX_SIMULTANEOUS_OVERLAPS 4
#define C64_INVALID_OVERLAP_ID 0xFFFF

/** Per-instance runtime trigger state and overlap tracker. */
typedef struct {
    uint16_t overlapping_ids_[C64_MAX_SIMULTANEOUS_OVERLAPS]; // Fixed array tracking current overlaps.
    uint16_t behavior_id; // Points to the shared TriggerActorBehavior.
    uint16_t obj_idx; // Object index associated with this instance.
    uint16_t actor_idx; 
    bool enabled;
    uint8_t padding_;
} TriggerActorInstance; // 16 bytes

typedef void (*TriggerCallback)(uint16_t self_idx, uint16_t other_idx, ActorData actor_data);
// 4 bytes

/** 
 * Shared trigger behavior blueprint. Contains function pointers for lifecycle events.
 * Stored in `.rodata`.
 */
typedef struct {
    /** Fired once when a new object enters this trigger. */
    TriggerCallback on_trigger_enter;

    /** Fired every frame if an object stays in this trigger. */
    TriggerCallback on_trigger_stay;

    /** Fired once when an object inside the trigger exits it. */
    TriggerCallback on_trigger_exit;

    uint8_t padding_[4]; // Extra padding to 16 bytes for fast fetching into cache lines.
} TriggerActorBehavior; // 16 bytes

extern const TriggerActorBehavior g_trigger_behavior_reg[];
extern const uint16_t G_TRIGGER_BEHAVIOR_COUNT;

#pragma endregion

#pragma region Collision Lifecycle

/** Per-instance runtime collision state and overlap tracker. */
typedef struct {
    uint16_t overlapping_ids_[C64_MAX_SIMULTANEOUS_OVERLAPS]; // Fixed array tracking current overlaps.
    uint16_t behavior_id; // Points to the shared CollisionActorBehavior.
    uint16_t obj_idx; // Object index associated with this instance.
    uint16_t actor_idx; 
    bool enabled;
    uint8_t padding_;
} CollisionActorInstance; // 16 bytes

typedef void (*CollisionCallback)(uint16_t self_idx, const ContactInfo* contact, ActorData actor_data);
// 4 bytes

/** 
 * Shared collision behavior blueprint. Contains function pointers for lifecycle events.
 * Stored in `.rodata`.
 */
typedef struct {
    /** Fired once when a new object enters this collider. */
    CollisionCallback on_collision_enter;

    /** Fired every frame if an object stays in this collider. */
    CollisionCallback on_collision_stay;

    /** Fired once when an object inside the collider exits it. */
    CollisionCallback on_collision_exit;

    uint8_t padding_[4]; // Extra padding to 16 bytes for fast fetching into cache lines.
} CollisionActorBehavior; // 16 bytes

extern const CollisionActorBehavior g_collision_behavior_reg[];
extern const uint16_t G_COLLISION_BEHAVIOR_COUNT;

#pragma endregion

#endif // COBALT64_ACTORS_H
