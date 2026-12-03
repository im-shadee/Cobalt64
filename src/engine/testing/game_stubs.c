#include "actors.h"
#include "config_data.h"
#include <libdragon.h>

// Default engine boot configuration (matches config_data.h)
const CobaltEngineConfig g_cobalt_conf = {
    .res_width   = 320,
    .res_height  = 240,
    .fb_count    = 3,
    .dither_mode = DITHER_SQUARE_SQUARE,
    // Add any other required fields from CobaltConfig here
};

// Empty actor behavior registry until game behaviors are registered
const ActorBehavior g_actor_behavior_reg[] = { 0 };
const uint16_t G_ACTOR_BEHAVIOR_COUNT = 0; // Match the exact type declared in actors.h
