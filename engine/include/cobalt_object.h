/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_OBJECT_H
#define COBALT64_OBJECT_H

#include <stdint.h>
#include <stdbool.h>

#define BILLBOARD_ALL_AXES (BILLBOARD_AXIS_X | BILLBOARD_AXIS_Y | BILLBOARD_AXIS_Z)

#ifdef __cplusplus
extern "C" {
#endif

// Packed ensures the enum only takes up 1 byte in memory
typedef enum __attribute__((packed)) {
    C64_OBJ_TYPE_DEFAULT = 0,
    C64_OBJ_TYPE_PLAYER,
    C64_OBJ_TYPE_PROP,
    C64_OBJ_TYPE_TRIGGER,
    C64_OBJ_TYPE_CAMERA
} object_tags_t;

typedef enum __attribute__((packed)) {
    C64_OBJ_LAYER_NONE = 0,

    /*0x01*/ C64_OBJ_LAYER_DEFAULT = (1 << 0), // General solid objects
    /*0x02*/ C64_OBJ_LAYER_WORLD = (1 << 1), // Static level geometry
    /*0x04*/ C64_OBJ_LAYER_TRIGGER = (1 << 2), // Non-solid sensors / zones

    // Bits 3..7 (0x08 to 0x80) left completely free for game code
    /*0x08*/ C64_OBJ_LAYER_USER_0 = (1 << 3),
    /*0x10*/ C64_OBJ_LAYER_USER_1 = (1 << 4),
    /*0x20*/ C64_OBJ_LAYER_USER_2 = (1 << 5),
    /*0x40*/ C64_OBJ_LAYER_USER_3 = (1 << 6),
    /*0x80*/ C64_OBJ_LAYER_USER_4 = (1 << 7),
    C64_OBJ_LAYER_ALL = 0xFF
} object_layer_t;

typedef enum __attribute__((packed)) {
    BILLBOARD_NONE = 0,
    BILLBOARD_AXIS_X = 1 << 0,
    BILLBOARD_AXIS_Y = 1 << 1,
    BILLBOARD_AXIS_Z = 1 << 2,
    BILLBOARD_ALL = 0xFF
} billboard_flags_t;

typedef struct {
    /** Set of bit flags representing object state. */
    union {
        uint8_t bits;
        struct {
            /*0x01*/ uint8_t active_self : 1; // Whether this object is active (participating in the game loop)
            /*0x02*/ uint8_t active_in_hierarchy : 1; // Whether this object is active in the hierarchy
            /*0x04*/ uint8_t visible : 1; // Whether this object is visible (rendered by the graphics pipeline)
            /*0x08*/ uint8_t destroy : 1; // Whether this object is pending destruction
            /*0x10*/ uint8_t free : 1; // Whether this object is free, i.e. a free slot in the object pool
            /*0x20*/ uint8_t is_static : 1; // Whether this object is static (no transform)
            /*0x40*/ uint8_t no_cull : 1; // Whether to bypass frustrum culling.
            uint8_t unused_ : 1;
        };
    } flags; // 1 byte

    object_layer_t layer; // Rendering layer of this object
    object_tags_t tag; // Tag of this object

    // Engine-optimized billboarding mode for objects.
    // Only applies if the object has a renderable component, that is a sprite or a model.
    billboard_flags_t billboard_mode;
} Object; // 4 bytes

#ifndef __cplusplus
_Static_assert(sizeof(Object) == 4, "Object must be 4 bytes");
#endif

/** 
 * Initializes an object in the object pool with set flags, a layer and a tag.
 * @return The index of that object in the object pool.
 */
uint16_t obj_init(uint8_t flags, object_layer_t layer, object_tags_t tag);

/**
 * Sets an object from the object pool as destroyed. Its index in the pool becomes invalid.
 * This runs on_remove hooks on all of the object's components.
 */
void obj_destroy(uint16_t index);

/**
 * Retrieves the object at position 'index' in the object array.
 * @return A pointer to the object, or NULL if free/destroyed.
 */
//static inline Object* obj_get(uint16_t index) { return scene_get_object(index); }

/** Toggles the object's active state. */
void obj_set_active(Object* o, bool value);

/** Toggles the object's visibility state. */
static inline void obj_set_visible(Object* o, bool value) { o->flags.visible = value; }

/** 
 * Checks whether the object is active.
 * @return 1 if active, 0 otherwise.
 * 
 * remarks: An object is "active" if it is locally active and its hierarchy path is active.
 */
static inline bool obj_is_active(const Object* o) { 
    return o->flags.active_self && o->flags.active_in_hierarchy; 
}

/** Checks whether the object is visible. */
static inline bool obj_is_visible(const Object* o) { return o->flags.visible; }

/** Checks whether the object is pending destruction. */
static inline bool obj_is_destroyed(const Object* o) { return o->flags.destroy; }

/** Checks whether the object is static. */
static inline bool obj_is_static(const Object* o) { return o->flags.is_static; }

/** Checks whether an object should render this frame. */
static inline bool obj_should_render(const Object* o) { 
    return obj_is_active(o) && o->flags.visible && !o->flags.free && !o->flags.destroy; 
}

/** Checks whether the object's render layer is excluded by the camera's culling mask. */
static inline bool obj_is_culled(const Object* o, object_layer_t culling_mask) {
    return !(culling_mask & (1 << o->layer));
}

#ifdef __cplusplus
}
#endif

#endif // COBALT64_OBJECT_H
