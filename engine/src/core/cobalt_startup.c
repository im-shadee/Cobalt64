/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_actors.h"
#include "cobalt_config_data.h"
#include "cobalt_debug.h"
#include "cobalt_math.h"
#include "cobalt_model.h"
#include "cobalt_sprite.h"
#include "cobalt_object.h"
#include "cobalt_startup.h"

#include "cobalt_actors_internal.h"
#include "cobalt_camera_internal.h"
#include "cobalt_lights_internal.h"
#include "cobalt_memory.h"
#include "cobalt_model_internal.h"
#include "cobalt_physics_internal.h"
#include "cobalt_rigidbody_internal.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_sprite_internal.h"

#include <assert.h>
#include <libdragon.h>
#include <stdbool.h>
#include <t3d/t3d.h>

uint64_t last_ticks = 0;

void graphics_start_drawing(const Camera* cam, T3DViewport* vp) {
    uint8_t culling_mask = cam ? cam->culling_mask : C64_OBJ_LAYER_ALL;

    rdpq_mode_push();
    lights_update_dynamic();
    fog_apply();
    c64_md_draw_models(culling_mask);
    c64_spr_draw_sprites(cam, vp);
    rdpq_mode_pop();
}

void actors_on_add() {
    for (int i = 0; i < g_scene_header.actor_instances_count; i++) {
        ActorInstance* instance = &scene_actor_instances[i];

        // Skip inactive/free slots
        if (!instance->enabled || !obj_should_render(&scene_objs[instance->obj_idx])) continue;
        assert(instance->behavior_id < g_actor_behavior_count);

        // Look up the shared behavior blueprint using the index
        const ActorBehavior* behavior = &g_actor_behavior_reg[instance->behavior_id];

        // Call the add function pointer if it exists
        if (behavior->on_add) behavior->on_add(instance->obj_idx, get_actor_data(instance));
    }
}

void actors_on_destroy() {
    for (int i = 0; i < g_scene_header.actor_instances_count; i++) {
        ActorInstance* instance = &scene_actor_instances[i];

        if (!obj_is_destroyed(&scene_objs[instance->obj_idx])) continue;
        assert(instance->behavior_id < g_actor_behavior_count);

        // Look up the shared behavior blueprint using the index
        const ActorBehavior* behavior = &g_actor_behavior_reg[instance->behavior_id];

        // Call the destroy function pointer if it exists
        if (behavior->on_destroy) behavior->on_destroy(instance->obj_idx, get_actor_data(instance));
    }
}

void actors_start() {
    for (int i = 0; i < g_scene_header.actor_instances_count; i++) {
        ActorInstance* instance = &scene_actor_instances[i];

        // Skip inactive/free slots
        if (!instance->enabled || !obj_should_render(&scene_objs[instance->obj_idx])) continue;
        assert(instance->behavior_id < g_actor_behavior_count);

        // Look up the shared behavior blueprint using the index
        const ActorBehavior* behavior = &g_actor_behavior_reg[instance->behavior_id];

        // Call the start function pointer if it exists
        if (behavior->start) behavior->start(instance->obj_idx, get_actor_data(instance));
    }
}

void actors_update(float dt) {
    for (int i = 0; i < g_scene_header.actor_instances_count; i++) {
        ActorInstance* instance = &scene_actor_instances[i];

        // Skip inactive/free slots
        if (!instance->enabled || !obj_should_render(&scene_objs[instance->obj_idx])) continue;
        assert(instance->behavior_id < g_actor_behavior_count);

        // Look up the shared behavior blueprint using the index
        const ActorBehavior* behavior = &g_actor_behavior_reg[instance->behavior_id];

        // Call the update function pointer if it exists
        if (behavior->update) behavior->update(instance->obj_idx, get_actor_data(instance), dt);
    }
}

void time_init(void) {
    last_ticks = timer_ticks();
}

float time_tick(void) {
    uint64_t current_ticks = timer_ticks();
    uint64_t delta_ticks = current_ticks - last_ticks;
    last_ticks = current_ticks;

    return (float)delta_ticks / (float)TICKS_PER_SECOND; // Convert ticks into fractional seconds
}

void libdragon_setup(void) {
    INIT_DEBUG(); // Initialize debug logging
    
    dfs_init(DFS_DEFAULT_LOCATION); // Initialize the filesystem (allows to read files bundled into the ROM)
    display_init(
        (resolution_t){
            .height = g_cobalt_conf.res_height, 
            .width = g_cobalt_conf.res_width, 
            .interlaced = ((g_cobalt_conf.res_height) > 288) ? INTERLACE_HALF : INTERLACE_OFF,
        },
        DEPTH_16_BPP, 
        g_cobalt_conf.fb_count, // Framebuffers
        GAMMA_NONE, 
        FILTERS_RESAMPLE
    );
    display_set_fps_limit(g_cobalt_conf.target_fps); // Cap the FPS to the user-defined number

    rdpq_init();
    rdpq_mode_dithering(g_cobalt_conf.dither_mode);
    joypad_init();
    t3d_init((T3DInitParams){});
}

void engine_init(void) {
    libdragon_setup(); // Libdragon init

    // Initialize engine memory arena
    if (!engine_mem_init()) {
        // Handle out-of-memory error (e.g., if user requested 8MB on a 4MB console)
        assertf(false, "Out of memory during engine boot!");
    }
    
    init_trig_table(); // Initialize trig.h sine table
    DBG_OVERLAY_INIT(); // Debug components
    scene_init(); // Initialize scene header
}

void engine_run(void) {
    // On Add pass
    actors_on_add(); // TODO: Handle what happens when objects/components aren't active at this state
    
    // Start pass
    actors_start(); // TODO: Handle what happens when objects/components aren't active at this state

    scene_sync_dirty_transforms(); // Propagate any is_dirty changes made in on_add/start into update_matrix
    scene_colliders_sync_dirty(); // Compute initial world min/max before frame 1
    
    setup_lights();

    surface_t depth = surface_alloc(FMT_RGBA16, display_get_width(), display_get_height()); // Allocate Z-buffer in memory
    T3DViewport viewport = t3d_viewport_create();

    // Compute fixed dt once from runtime config, with a fallback to 30 Hz
    const float fixed_dt = g_cobalt_conf.target_fps > 0
        ? 1.0f / (float)g_cobalt_conf.target_fps
        : 0.033333335f;
    c64_phys_set_fixed_dt(fixed_dt);

    // Reset timer right before entering the loop so boot and setup time doesn't spike frame 1 dt
    float fixed_accumulator = 0.0f;
    time_init();

    // Update pass
    while (1) {
        dbg_time_begin(C64_DBG_STAGE_FRAME); // Start timing the total frame time

        dbg_time_begin(C64_DBG_STAGE_CPU_UPDT);
        float delta_time = time_tick(); // Compute delta time for this frame
        if (delta_time > 0.1f) delta_time = 0.1f; // Avoid massive dt spikes if the engine hitches

        joypad_poll(); // Poll for inputs first
        actors_update(delta_time); // Update actors
        dbg_time_end(C64_DBG_STAGE_CPU_UPDT);

        // Fixed rate physics step
        fixed_accumulator += delta_time;
        while (fixed_accumulator >= fixed_dt) {
            c64_rb_update(fixed_dt);
            fixed_accumulator -= fixed_dt;
        }

        rdpq_attach(display_get(), &depth);

        t3d_frame_start(); // Start rendering a new frame
        t3d_viewport_attach(&viewport);

        dbg_time_begin(C64_DBG_STAGE_CPU_UPDT);
        scene_sync_dirty_transforms(); // Sync all transforms
        scene_colliders_sync_dirty();

        // Update camera and clear buffers according to camera flags
        Camera* cam_main = camera_get_main();
        const ActiveCameraState* cam_state = camera_get_active_state();

        if (cam_main) {
            camera_update(cam_main, &viewport);
            camera_handle_flags(cam_main, &cam_state->pos);
        } 
        else {
            t3d_screen_clear_color(RGBA32(0x20, 0x30, 0x60, 0xFF));
            t3d_screen_clear_depth();
        }
        dbg_time_end(C64_DBG_STAGE_CPU_UPDT);
        
        dbg_time_begin(C64_DBG_STAGE_CPU_DRAW_CMD);
        graphics_start_drawing(cam_main, &viewport);
        dbg_time_end(C64_DBG_STAGE_CPU_DRAW_CMD);

        DBG_DRAW(); // Draw debug overlay in debug builds if enabled
        rdpq_detach_show();

        dbg_time_begin(C64_DBG_STAGE_CPU_UPDT);
        // Destroy pass (TODO)
        actors_on_destroy();
        dbg_time_end(C64_DBG_STAGE_CPU_UPDT);

        dbg_time_end(C64_DBG_STAGE_FRAME); // Stop ticking the total frame time
        DBG_FRAME_END(); // Mark the frame as ended for the profiler
    }
}
