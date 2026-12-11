/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>
#include <stdbool.h>
#include <libdragon.h>
#include "cobalt_math.h"
#include "cobalt_model.h"
#include "cobalt_model_internal.h"
#include "cobalt_sprite.h"
#include "cobalt_transform.h"
#include "cobalt_object.h"
#include "cobalt_camera.h"
#include "cobalt_scenes.h"
#include "cobalt_scenes_internal.h"
#include "draw_helpers_internal.h"

#define C64_RDP_DITHER_MASK ((uint64_t)0xF << 36) // Covers both RGBDITHER (39:38) and ALPHADITHER (37:36)

void custom_tile_callback(void* userData, rdpq_texparms_t* tileParams, rdpq_tile_t tile) {
    const MaterialInstance* inst = (const MaterialInstance*)userData;
    if (tile == TILE0) {
        tileParams->s.translate += (float)inst->uv_offset_x * COBALT_FP10_2_TO_FLOAT;
        tileParams->t.translate += (float)inst->uv_offset_y * COBALT_FP10_2_TO_FLOAT;
    }
}

void material_draw_override(T3DModel* model, const MaterialInstance* material) {
    rdpq_set_prim_color(material->base_color.lc);
    rdpq_set_env_color(material->shade_color.lc);

    // Optional runtime texture, combiner & dither override on primary material
    T3DMaterial* target_mat = NULL;
    sprite_t* orig_tex = NULL;
    uint32_t orig_hash = 0;
    rdpq_combiner_t orig_comb = 0;
    uint64_t orig_other_val = 0;
    uint64_t orig_other_mask = 0;

    bool has_tex_override    = (material->override_tex_index != COBALT_INVALID_BEHAVIOR_INDEX16);
    bool has_comb_override   = (material->combiner != COBALT_NO_COMB_OVERRIDE);
    bool has_dither_override = (material->dither_mode != COBALT_NO_DITHER_OVERRIDE);

    if (has_tex_override || has_comb_override || has_dither_override) {
        T3DModelIter it = t3d_model_iter_create(model, T3D_CHUNK_TYPE_MATERIAL);
        if (t3d_model_iter_next(&it)) {
            target_mat = it.material;

            if (has_tex_override) {
                orig_tex = target_mat->textureA.texture;
                orig_hash = target_mat->textureA.textureHash;
                target_mat->textureA.texture = scene_shared_textures[material->override_tex_index];
                target_mat->textureA.textureHash ^= (uint32_t)(material->override_tex_index + 1);
            }

            if (has_comb_override) {
                orig_comb = target_mat->colorCombiner;
                target_mat->colorCombiner = material->combiner;
            }

            if (has_dither_override) {
                orig_other_val  = target_mat->otherModeValue;
                orig_other_mask = target_mat->otherModeMask;

                target_mat->otherModeValue = (orig_other_val & ~C64_RDP_DITHER_MASK)
                    | ((uint64_t)(material->dither_mode & 0xF) << 36);
                target_mat->otherModeMask  |= C64_RDP_DITHER_MASK;
            }
        }
    }

    bool has_uv_scroll = (material->uv_offset_x != 0 || material->uv_offset_y != 0);
    t3d_model_draw_custom(model, (T3DModelDrawConf){
        .userData = (void *)material,
        .tileCb = has_uv_scroll ? custom_tile_callback : NULL
    });

    // Restore original shared material properties
    if (target_mat) {
        if (has_tex_override) {
            target_mat->textureA.texture = orig_tex;
            target_mat->textureA.textureHash = orig_hash;
        }
        if (has_comb_override) {
            target_mat->colorCombiner = orig_comb;
        }
        if (has_dither_override) {
            target_mat->otherModeValue = orig_other_val;
            target_mat->otherModeMask  = orig_other_mask;
        }
    }
}

void draw_model(T3DMat4FP* mtx, T3DModel* md_shared, const MaterialInstance* material){
    t3d_matrix_push(mtx);

    if (!material) t3d_model_draw(md_shared); // Apply T3D defaults if the model has no override
    else material_draw_override(md_shared, material);

    t3d_matrix_pop(1);
}

void c64_md_draw_models(uint8_t culling_mask) {
    for (int i = 0; i < g_scene_header.model_instances_count; i++) {
        ModelInstance* md_inst = &scene_model_instances[i];
        if (!md_inst->flags.enabled) continue; // Do not render disabled model components

        uint16_t obj_idx = md_inst->obj_index;
        Object* o = &scene_objs[obj_idx];
        if (!obj_should_render(o)) continue; // Skip if the object is disabled, free or destroyed
        if (obj_is_culled(o, culling_mask)) continue; // Skip if this object's render_layer is culled by camera

        // Get the shared model and the object's matrix to hand for drawing
        T3DModel* md_shared = scene_shared_models[md_inst->model_index];
        T3DMat4FP* md_render_mtx = &scene_matrices[obj_idx];

        // Update the render matrix if the object is not baked and moved (or if it has a billboard behavior)
        renderer_sync_transform(o, obj_idx, md_render_mtx);

        // Per-camera frustum culling (bypassed if Object has `no_cull` set)
        if (!o->flags.no_cull) {
            C64Vector3 world_pos;

            // Unpack the object's final 3D world position from its FP matrix
            mtx_get_position(md_render_mtx, &world_pos);

            // Reject objects whose bounding sphere lies completely outside the active camera's view
            if (!camera_sphere_in_frustum(world_pos, 2.0f)) continue; // TODO: Replace 2 with actual model radius
        }

        // Apply fog if enabled and if this model is affected by fog
        if (g_scene_fog.enabled) t3d_fog_set_enabled(md_inst->flags.receive_fog);

        const MaterialInstance* material = (md_inst->material_index != COBALT_INVALID_BEHAVIOR_INDEX16)
            ? &scene_material_data[md_inst->material_index]
            : NULL;

        draw_model(md_render_mtx, md_shared, material);
    }
}
