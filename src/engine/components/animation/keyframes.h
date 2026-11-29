#ifndef COBALT64_ANIM_KEYFRAMES_H
#define COBALT64_ANIM_KEYFRAMES_H

#include <stdint.h>

// Used for PROP_TRANSFORM_*
typedef struct {
    float time;
    float x, y, z;
} KeyframeVec3; // 16 bytes

// Used for PROP_T3D_ANIM_TIME / PROP_PARTICLE_RATE
typedef struct {
    float time;
    float value;
} KeyframeFloat; // 8 bytes

// Used for PROP_SPRITE_* / PROP_ACTIVE
typedef struct {
    float time;
    uint16_t value;
    uint16_t _padding;
} KeyframeU16;

#endif // COBALT64_ANIM_KEYFRAMES_H
