#include "actors.h"
#include "config_data.h"
#include "cobalt_debug.h"
#include "cobalt_collider_internal.h"
#include <libdragon.h>

// Default engine boot configuration
const CobaltEngineConfig g_cobalt_conf = {
    .res_width = 320,
    .res_height = 240,
    .fb_count = 3,
    .target_fps = 60,
    .target_mem_bytes = 4194304,
    .dither_mode = DITHER_SQUARE_SQUARE,
};

const dbg_stats_t g_displayed_stats = C64_DBG_SHOW_ALL;

// Empty actor behavior registry until game behaviors are registered
const ActorBehavior g_actor_behavior_reg[] = { 0 };
const uint16_t G_ACTOR_BEHAVIOR_COUNT = 0;

const TriggerActorBehavior g_trigger_behavior_reg[] = { 0 };
const uint16_t G_TRIGGER_BEHAVIOR_COUNT = 0;

const CollisionActorBehavior g_collision_behavior_reg[] = { 0 };
const uint16_t G_COLLISION_BEHAVIOR_COUNT = 0;

const ColliderMeshAsset g_collider_mesh_reg[] = { 0 };
