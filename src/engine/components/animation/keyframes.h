#ifndef COBALT64_ANIM_KEYFRAMES_H
#define COBALT64_ANIM_KEYFRAMES_H

#include <stdint.h>

// Used for ANIM_PROP_TRANSFORM_* (except ROT)
typedef struct {
    float time;
    float x, y, z;
} KeyframeVec3; // 16 bytes

// Used for ANIM_PROP_TRANSFORM_ROT
typedef struct {
    float time;
    float x, y, z, w;
} KeyframeQuat; // 20 bytes

// Used for ANIM_PROP_T3D_ANIM_TIME / ANIM_PROP_PARTICLE_RATE
typedef struct {
    float time;
    float value;
} KeyframeFloat; // 8 bytes

// Used for ANIM_PROP_SPRITE_* / ANIM_PROP_ACTIVE
typedef struct {
    float time;
    uint16_t value;
    uint16_t padding_;
} KeyframeU16; // 8 bytes

#endif // COBALT64_ANIM_KEYFRAMES_H
