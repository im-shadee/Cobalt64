#ifndef COBALT64_TIMELINE_TRACK_H
#define COBALT64_TIMELINE_TRACK_H

#include "animation_properties.h"
#include "keyframes.h"
#include <stdint.h>

/** Define what property to animate, how many keyframes exist, and how to interpolate them. */
typedef struct {
    uint16_t component_idx; // Index of the target component in its array
    uint16_t keyframe_count;
    uint16_t keyframe_size; // Size of a key in bytes
    TargetPropertyID property; // Determine which component is targeted
    InterpolationMode interp_mode;
} TimelineTrackHeader; // 8 bytes

/** Container structure that pairs TimelineTrackHeader data with a pointer to a keyframe data array. */
typedef struct {
    TimelineTrackHeader data;
    void* keyframes;
} TimelineTrack; // 12 bytes

#endif // COBALT64_TIMELINE_TRACK_H
