/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_sprite.h"
#include "cobalt_math.h"
#include "cobalt_model.h"
#include "draw_helpers_internal.h"
#include "cobalt_color.h"
#include "cobalt_scenes_internal.h"
#include "cobalt_scenes.h"
#include "cobalt_config_data.h"

static bool sprites_sort_dirty = true;

#pragma region Helpers

static void sprite_get_anchor_pivot(anchor_t anchor, float w, float h, float* cx, float* cy) {
    switch (anchor % 3) {
        case 0: *cx = 0.0f; break; // Left
        case 1: *cx = w * 0.5f; break; // Center
        case 2: *cx = w; break; // Right
        default: *cx = 0.0f; break;
    }
    switch (anchor / 3) {
        case 0: *cy = 0.0f; break; // Top
        case 1: *cy = h * 0.5f; break; // Middle
        case 2: *cy = h; break; // Bottom
        default: *cy = 0.0f; break;
    }
}

static Color8 sprite_apply_fog_tint(Color8 base, float fog_t) {
    if (fog_t <= 0.0f) return base;
    if (fog_t >= 1.0f) fog_t = 1.0f;

    Color8 fog = g_scene_fog.fog_color;
    return (Color8){ .channels = {
        .r = (uint8_t)((float)base.channels.r + ((float)fog.channels.r - (float)base.channels.r) * fog_t),
        .g = (uint8_t)((float)base.channels.g + ((float)fog.channels.g - (float)base.channels.g) * fog_t),
        .b = (uint8_t)((float)base.channels.b + ((float)fog.channels.b - (float)base.channels.b) * fog_t),
        .a = base.channels.a // Keep sprite's original alpha intact
    }};
}

static bool sprite_is_transformed(const SpriteInstance* sp, float scale_x, float scale_y) {
    return sp->flags.flip_x 
        || sp->flags.flip_y
        || sp->flags.wrap_uv
        || scale_x != 1.0f
        || scale_y != 1.0f;
}

static bool sprite_needs_standard_mode(const SpriteInstance* sp, const MaterialInstance* mat, float scale_x, float scale_y, float fog_t) {
    // Only stay on fast copy mode if untinted, raw TEX combiner, and 1:1 unflipped
    bool has_custom_comb = mat->combiner != COBALT_NO_COMB_OVERRIDE && mat->combiner != RDPQ_COMBINER_TEX;
    bool has_tint = mat->base_color.raw != 0xFFFFFFFF || mat->shade_color.raw != 0x00000000;
    
    return (fog_t > 0.0f) 
        || has_custom_comb 
        || has_tint 
        || sprite_is_transformed(sp, scale_x, scale_y);
}

static void sprite_configure_rdp(const SpriteInstance* sp, const MaterialInstance* mat, float scale_x, float scale_y, float fog_t) {
    if (!sprite_needs_standard_mode(sp, mat, scale_x, scale_y, fog_t)) {
        rdpq_set_mode_copy(true);
        return;
    }

    rdpq_set_mode_standard();
    
    rdpq_dither_t dither = (mat->dither_mode != COBALT_NO_DITHER_OVERRIDE)
        ? (rdpq_dither_t)mat->dither_mode
        : g_cobalt_conf.dither_mode;
    rdpq_mode_dithering(dither);
    
    // If fog is active on a raw TEX combiner, upgrade to TEX_FLAT so PRIM carries the fog tint
    rdpq_combiner_t comb = (mat->combiner != COBALT_NO_COMB_OVERRIDE)
        ? mat->combiner
        : RDPQ_COMBINER_TEX;
        
    if (fog_t > 0.0f && comb == RDPQ_COMBINER_TEX) {
        comb = RDPQ_COMBINER_TEX_FLAT;
    }
    Color8 final_prim = sprite_apply_fog_tint(mat->base_color, fog_t);
    Color8 final_env  = sprite_apply_fog_tint(mat->shade_color, fog_t);

    rdpq_mode_combiner(comb);
    rdpq_set_prim_color(final_prim.lc);
    rdpq_set_env_color(final_env.lc);

    if (mat->base_color.channels.a < 255) {
        rdpq_mode_alphacompare(0);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    } 
    else {
        rdpq_mode_blender(0);
        rdpq_mode_alphacompare(1);
    }
}

static void sprite_draw(const SpriteInstance* sp, const Object* o, uint16_t obj_idx, const Camera* cam, T3DViewport* vp) {
    if (sp->material_index == COBALT_INVALID_BEHAVIOR_INDEX16) return;

    const MaterialInstance* mat = &scene_material_data[sp->material_index];
    if (mat->override_tex_index == COBALT_INVALID_BEHAVIOR_INDEX16) return;

    Texture2D* tex = scene_shared_textures[mat->override_tex_index];
    if (!tex) return;

    T3DMat4FP* obj_mtx = &scene_matrices[obj_idx];
    renderer_sync_transform(o, obj_idx, obj_mtx); // Update the render matrix if dynamic (or billboarded)

    C64Vector3 pos, scale = COBALT_VEC3_ONE;
    mtx_get_position(obj_mtx, &pos);

    if (!obj_is_static(o)) scale = get_transform_from_object(obj_idx)->scale;

    // Resolve screen coordinates & scale (2D UI vs. 3D world projection)
    float screen_x, screen_y;
    float final_sx = scale.x;
    float final_sy = scale.y;
    float fog_t = 0.0f;

    if (sp->flags.is_ui) {
        screen_x = pos.x;
        screen_y = pos.y;
    } 
    else {
        if (!cam) return;

        // World-space bounding radius based on the sprite's largest world scale axis
        float bound_radius = (scale.x > scale.y ? scale.x : scale.y) * 0.75f;
        if (!o->flags.no_cull && !camera_sphere_in_frustum(pos, bound_radius)) return;

        C64Vector3 view_pos;
        t3d_viewport_calc_viewspace_pos(vp, &view_pos, &pos);

        // Guard against near-zero Z right on the camera eye plane
        if (view_pos.z <= 0.001f) return;

        // Compute linear fog factor [0..1] if enabled on both scene and sprite
        if (sp->flags.receive_fog && g_scene_fog.enabled && view_pos.z > g_scene_fog.near) {
            float fog_range = g_scene_fog.far - g_scene_fog.near;
            if (fog_range > 0.001f) {
                fog_t = (view_pos.z - g_scene_fog.near) / fog_range;
                if (fog_t > 1.0f) fog_t = 1.0f;
            }
        }

        screen_x = view_pos.x;
        screen_y = view_pos.y;

        float proj_scale_y;
        if (cam->projection == C64_PROJ_MODE_ORTHOGRAPHIC) {
            proj_scale_y = (float)cam->viewport.bounds.h / cam->fov;
        } 
        else {
            // Compute tan(fov * 0.5) via the Q15 quarter-circle LUTs
            uint16_t half_fov_bam = (uint16_t)((cam->fov * 0.5f) * DEG_TO_BAM);
            float tan_half_fov = (float)fixed_sin(half_fov_bam) / (float)fixed_cos(half_fov_bam);
            proj_scale_y = ((float)cam->viewport.bounds.h * 0.5f) / tan_half_fov;
        }

        float depth_scale = (cam->projection == C64_PROJ_MODE_ORTHOGRAPHIC)
            ? proj_scale_y
            : proj_scale_y / view_pos.z;

        float tex_scale = depth_scale / (float)tex->height;
        final_sx *= tex_scale;
        final_sy *= tex_scale;
    }

    // Compute pivot and configure RDP state
    float cx = 0.0f, cy = 0.0f;
    sprite_get_anchor_pivot(sp->anchor, (float)tex->width, (float)tex->height, &cx, &cy);
    sprite_configure_rdp(sp, mat, final_sx, final_sy, fog_t);

    float s0 = (float)mat->uv_offset_x * COBALT_FP10_2_TO_FLOAT;
    float t0 = (float)mat->uv_offset_y * COBALT_FP10_2_TO_FLOAT;

    if (!sp->flags.wrap_uv) {
        // Standard sprite or sprite-sheet sub-rectangle blit
        rdpq_sprite_blit(tex, screen_x, screen_y, &(rdpq_blitparms_t){
            .cx = (int)cx,
            .cy = (int)cy,
            .s0 = (int)s0,
            .t0 = (int)t0,
            .scale_x = final_sx,
            .scale_y = final_sy,
            .flip_x = sp->flags.flip_x,
            .flip_y = sp->flags.flip_y,
        });
    } 
    else {
        // Continuous UV-wrapped scrolling rectangle (requires power-of-two texture dimensions)
        rdpq_sprite_upload(TILE0, tex, &(rdpq_texparms_t){
            .s = { .repeats = REPEAT_INFINITE },
            .t = { .repeats = REPEAT_INFINITE },
        });

        float x0 = screen_x - cx * final_sx;
        float y0 = screen_y - cy * final_sy;
        float x1 = x0 + (float)tex->width * final_sx;
        float y1 = y0 + (float)tex->height * final_sy;

        float s1 = s0 + (float)tex->width;
        float t1 = t0 + (float)tex->height;

        if (sp->flags.flip_x) { float tmp = s0; s0 = s1; s1 = tmp; }
        if (sp->flags.flip_y) { float tmp = t0; t0 = t1; t1 = tmp; }

        rdpq_texture_rectangle_scaled(TILE0, x0, y0, x1, y1, s0, t0, s1, t1);
    }
}

static void sort_sprites_by_priority(uint16_t count) {
    for (uint16_t i = 1; i < count; i++) {
            SpriteInstance key = scene_sprites[i];
            int j = i - 1;

            while (j >= 0 && scene_sprites[j].sort_order > key.sort_order) {
                scene_sprites[j + 1] = scene_sprites[j];
                j--;
            }
            scene_sprites[j + 1] = key;
        }
        sprites_sort_dirty = false;
}

#pragma endregion

#pragma region Public

void sprite_set_sort_order(SpriteInstance* sp, int8_t order) {
    if (sp->sort_order != order) {
        sp->sort_order = order;
        sprites_sort_dirty = true;
    }
}

#pragma endregion

#pragma region Internal

void c64_spr_draw_sprites(const Camera* cam, T3DViewport* vp) {
    uint16_t count = g_scene_header.sprite_instances_count;
    if (count == 0) return;

    // Re-sort sprite componentes when sort_order has changed (insertion sort)
    if (sprites_sort_dirty) sort_sprites_by_priority(count);
    
    uint8_t culling_mask = cam ? cam->culling_mask : C64_OBJ_LAYER_ALL;
    for (uint16_t i = 0; i < count; i++) {
        const SpriteInstance* sp = &scene_sprites[i];
        if (!sp->flags.enabled) continue; // Skip rendering if the sprite component is disabled

        const Object* o = &scene_objs[sp->obj_index];
        if (!obj_should_render(o)) continue; // Skip if the object is disabled, free or destroyed
        if (obj_is_culled(o, culling_mask)) continue; // Skip if this object's render_layer is culled by camera

        sprite_draw(sp, o, sp->obj_index, cam, vp);
    }
}

void c64_spr_reset(void) {
    sprites_sort_dirty = true;
}

#pragma endregion
