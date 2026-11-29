#ifndef COBALT64_TIMELINE_TRACK_H
#define COBALT64_TIMELINE_TRACK_H

#include "animation_properties.h"
#include "keyframes.h"
#include <stdint.h>

typedef struct {
    uint16_t component_idx; // Index of the target component in its array
    uint16_t keyframe_count;
    uint16_t keyframe_size; // Size of a key in bytes
    TargetPropertyID property; // Determine which component is targeted
    InterpolationMode interp_mode;
} TimelineTrackHeader; // 8 bytes

typedef struct {
    TimelineTrackHeader data;
    void* keyframes;
} TimelineTrack; // 16 bytes

#endif // COBALT64_TIMELINE_TRACK_H
