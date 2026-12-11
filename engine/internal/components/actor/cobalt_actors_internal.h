#ifndef COBALT64_ACTORS_INTERNAL_H
#define COBALT64_ACTORS_INTERNAL_H

#include "cobalt_actors.h"
#include "cobalt_physics.h"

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
extern const uint16_t g_actor_behavior_count;

extern const TriggerActorBehavior g_trigger_behavior_reg[];
extern const uint16_t g_trigger_behavior_count;

extern const CollisionActorBehavior g_collision_behavior_reg[];
extern const uint16_t g_collision_behavior_count;

#endif // COBALT64_ACTORS_INTERNAL_H
