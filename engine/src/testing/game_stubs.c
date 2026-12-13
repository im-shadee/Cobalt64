#include <stdint.h>
#include <libdragon.h>
#include "cobalt_actors.h"
#include "cobalt_actors_internal.h"
#include "cobalt_config_data.h"
#include "cobalt_debug.h"
#include "cobalt_collider_internal.h"

// Default engine boot configuration
const CobaltEngineConfig g_cobalt_conf = {
    .res_width = 320,
    .res_height = 240,
    .fb_count = 2,
    .target_fps = 60,
    .target_mem_bytes = 4194304,
    .dither_mode = DITHER_SQUARE_SQUARE,
    .scene_data_mem = 64000,
    .global_data_mem = 16000,
    .output_sample_rate = 32000,
    .music_frequency = 32000,
    .sfx_frequency = 22050,
    .music_channel_count = 6,
    .sfx_channel_count = 6,
};

const dbg_stats_t g_displayed_stats = C64_DBG_SHOW_ALL;

// Empty actor behavior registry until game behaviors are registered
const ActorBehavior g_actor_behavior_reg[] = { 0 };
const uint16_t g_actor_behavior_count = 0;

const TriggerActorBehavior g_trigger_behavior_reg[] = { 0 };
const uint16_t g_trigger_behavior_count = 0;

const CollisionActorBehavior g_collision_behavior_reg[] = { 0 };
const uint16_t g_collision_behavior_count = 0;

const ColliderMeshAsset g_collider_mesh_reg[] = { 0 };
