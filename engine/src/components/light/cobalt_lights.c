/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_lights.h"
#include "cobalt_lights_internal.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"
#include "cobalt_camera.h"
#include "cobalt_math.h"
#include "draw_helpers_internal.h"

static uint8_t last_active_light_count = 0xFF;

void light_apply(int idx, const LightSource* light) {
    uint16_t obj_idx = light->obj_idx;
    const Object* o = &scene_objs[obj_idx];
    T3DMat4FP* mtx = &scene_matrices[obj_idx];

    // Ensure dynamic light matrices are up-to-date (even if the light itself has no mesh)
    renderer_sync_transform(o, obj_idx, mtx);

    switch (light->type) {
        case C64_LIGHT_TYPE_DIRECTIONAL: {
            C64Vector3 dir;
            mtx_get_forward(mtx, &dir);
            t3d_light_set_directional(idx, light->light_color.color, &dir);
            break;
        }

        case C64_LIGHT_TYPE_POINT: {
            C64Vector3 pos;
            mtx_get_position(mtx, &pos);
            t3d_light_set_point(idx, light->light_color.color, &pos, light->size, light->ignoreNormals);
            break;
        }

        default:
            break;
    }
}

void setup_lights(void) {
    t3d_light_set_ambient(g_scene_ambient.color);

    uint8_t active_count = 0;
    for (int i = 0; i < g_scene_header.light_count; i++) {
        const LightSource* light = &scene_lights[i];
        const Object* o = &scene_objs[light->obj_idx];
        if (!obj_is_active(o)) continue;

        light_apply(active_count++, light);
    }

    t3d_light_set_count(active_count);
    last_active_light_count = active_count;
}

void lights_update_dynamic(void) {
    // First count active lights so we know if slot indices shifted
    uint8_t active_count = 0;
    for (int i = 0; i < g_scene_header.light_count; i++) {
        if (obj_is_active(&scene_objs[scene_lights[i].obj_idx])) {
            active_count++;
        }
    }

    bool count_changed = (active_count != last_active_light_count);
    if (count_changed) {
        t3d_light_set_count(active_count);
        last_active_light_count = active_count;
    }

    uint8_t slot = 0;
    const ActiveCameraState* camera_state = camera_get_active_state();

    for (int i = 0; i < g_scene_header.light_count; i++) {
        const LightSource* light = &scene_lights[i];
        const Object* o = &scene_objs[light->obj_idx];
        if (!obj_is_active(o)) continue;

        bool is_dynamic = !obj_is_static(o);
        bool needs_update = count_changed;

        if (is_dynamic) {
            const Transform* tr = get_transform_from_object(light->obj_idx);

            bool needs_billboard = (o->billboard_mode != BILLBOARD_NONE) && camera_state->moved_this_frame;
            if (tr->update_matrix || needs_billboard) {
                needs_update = true;
            }
        }

        if (needs_update) {
            light_apply(slot, light);
        }
        slot++;
    }
}

void fog_apply(void) {
    if (!g_scene_fog.enabled) {
        t3d_fog_set_enabled(false);
        return;
    }

    rdpq_set_fog_color(g_scene_fog.fog_color.lc);
    t3d_fog_set_range(g_scene_fog.near, g_scene_fog.far);
    t3d_fog_set_enabled(true);
}

void lights_reset(void) { last_active_light_count = 0xFF; }
