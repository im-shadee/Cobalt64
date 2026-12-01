#ifndef COBALT64_BOUND_TRACK_H
#define COBALT64_BOUND_TRACK_H

#include "timeline_track.h"
#include <stdint.h>

/** Runtime bridge between a component instance and a shared asset track. */
typedef struct {
    TimelineTrack* track_data;
    void* target_ptr;
    bool* dirty_flag; // Used to set a transform's render matrix to update if it moves during an animation
    uint16_t last_key_index; // Stores the previously used keyframe index to quickly deduce the current keyframe
} BoundTrack; // 16 bytes

#endif // COBALT64_BOUND_TRACK_H
