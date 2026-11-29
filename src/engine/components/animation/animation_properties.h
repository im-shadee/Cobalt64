#ifndef COBALT64_ANIM_PROP_H
#define COBALT64_ANIM_PROP_H

#include <stdint.h>

/** Identifies which variable of an entity to modify. */
typedef enum __attribute__((packed)) {
    ANIM_PROP_NONE = 0,

    ANIM_PROP_TRANSFORM_POS,
    ANIM_PROP_TRANSFORM_ROT,
    ANIM_PROP_TRANSFORM_SCALE,
    ANIM_PROP_TRANSFORM_SHEAR,

    ANIM_PROP_SPRITE_FRAME,
    ANIM_PROP_SPRITE_FLIP_X,
    ANIM_PROP_SPRITE_FLIP_Y,

    ANIM_PROP_BONE_ANIM_TIME,

    ANIM_PROP_PARTICLE_RATE,
} TargetPropertyID;

typedef enum __attribute__((packed)) {
    INTERP_STEP = 0,
    INTERP_LIN,
} InterpolationMode;

#endif // COBALT64_ANIM_PROP_H
