/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "camera.h"
#include "color.h"
#include "cobalt_math.h"
#include "object.h"
#include "scenes.h"
#include <assert.h>
#include <stdint.h>
#include <t3d/t3d.h> // T3DViewport

uint8_t camera_main_idx = 0;
float min_cos_sq = 0.0f;
ActiveCameraState g_active_cam_state;

Camera* camera_get_main(void) {
    if (g_scene_header.camera_count == 0) {
        return NULL;
    }

    // Check cached main camera first
    if (camera_main_idx < g_scene_header.camera_count) {
        Camera* cam = &scene_cameras[camera_main_idx];
        if (cam->enabled && obj_is_active(&scene_objs[cam->obj_idx])) {
            return cam;
        }
    }

    // Find the first active and enabled camera and update the cache
    for (int i = 0; i < g_scene_header.camera_count; i++) {
        Camera* cam = &scene_cameras[i];
        if (cam->enabled && obj_is_active(&scene_objs[cam->obj_idx])) {
            camera_main_idx = i;
            return cam;
        }
    }

    return NULL;
}

void camera_set_main(uint8_t idx) {
    if (idx < g_scene_header.camera_count) camera_main_idx = idx;
}

void camera_update_fov_cache(float fov_deg, float aspect) {
    uint16_t half_fov_bam = (uint16_t)((fov_deg * 0.5f) * DEG_TO_BAM);

    float sin_y = (float)fixed_sin(half_fov_bam) * (1.0f / (float)TRIG_MAX_VAL);
    float cos_y = (float)fixed_cos(half_fov_bam) * (1.0f / (float)TRIG_MAX_VAL);

    float cos_y_sq  = cos_y * cos_y;
    float tan_x_num = sin_y * aspect;
    float cos_x_sq  = cos_y_sq / (cos_y_sq + tan_x_num * tan_x_num);

    min_cos_sq = (cos_x_sq < cos_y_sq) ? cos_x_sq : cos_y_sq;
}

void camera_set_mode(const Camera* cam, T3DViewport* vp) {
    assert(cam); assert(vp);
    float aspect = (float)cam->viewport.bounds.w / (float)cam->viewport.bounds.h;
    switch (cam->projection) {
        case PROJ_MODE_ORTHOGRAPHIC:
        {
            float half_h = cam->fov * 0.5f;
            float half_w = half_h * aspect;
            t3d_viewport_set_ortho(vp, -half_w, half_w, -half_h, half_h, cam->near, cam->far);
            break;
        }

        case PROJ_MODE_PERSPECTIVE:
            t3d_viewport_set_perspective(vp, T3D_DEG_TO_RAD(cam->fov), aspect, cam->near, cam->far);
            camera_update_fov_cache(cam->fov, aspect);
            break;
        
        default:
            break;
    }
}

void camera_draw_background_solid(Color8 color) {
    t3d_screen_clear_color(color.lc);
    t3d_screen_clear_depth();
}

void camera_draw_skybox(const C64Vector3* cam_pos) {
    // Build the matrix (scale + camera position translation)
    T3DMat4 temp;
    t3d_mat4_identity(&temp);
    t3d_mat4_scale(&temp, g_scene_skybox.scale, g_scene_skybox.scale, g_scene_skybox.scale);
    
    temp.m[3][0] = cam_pos->x;
    temp.m[3][1] = cam_pos->y;
    temp.m[3][2] = cam_pos->z;

    // Convert to fixed-point matrix for the RSP
    t3d_mat4_to_fixed((T3DMat4FP*)&g_scene_skybox.render_matrix, &temp);

    // Push matrix and configure render state via rdpq
    t3d_matrix_push((T3DMat4FP*)&g_scene_skybox.render_matrix);

    rdpq_set_mode_standard();
    rdpq_mode_zbuf(true, false); // Test depth, disable writing so world geometry draws over it
    t3d_model_draw(g_scene_skybox.sky_mesh); // Draw the shared T3DModel asset

    // Restore depth writing and pop transformation matrix
    rdpq_mode_zbuf(true, true);
    t3d_matrix_pop(1);
}

void camera_handle_flags(const Camera* cam, const C64Vector3* pos) {
    assert(cam);

    switch (cam->clear_flags) {
        case CAM_BACKGROUND_SOLID:
            camera_draw_background_solid(cam->background_color);
            break;

        case CAM_BACKGROUND_SKYBOX:
            if (g_scene_skybox.sky_mesh) {
                t3d_screen_clear_depth();
                camera_draw_skybox(pos);
                break;
            }
            
            // If no skybox mesh is defined, draw the background color
            camera_draw_background_solid(cam->background_color);
            break;

        case CAM_BACKGROUND_OVERLAY:
            t3d_screen_clear_depth(); // Only resets Z-buffer so overlay 3D meshes render on top
            break;

        default:
            break;
    }
}

bool camera_sphere_in_frustum(C64Vector3 center, float radius) {
    const Camera* cam = camera_get_main();
    if (!cam) return true;

    // Compute the vector pointing from the camera's world position to the object's center
    C64Vector3 to_obj;
    t3d_vec3_diff(&to_obj, &center, &g_active_cam_state.pos);

    // Project onto forward axis and reject near/far planes
    float z = t3d_vec3_dot(&to_obj, &g_active_cam_state.forward);
    if (z + radius < cam->near || z - radius > cam->far) return false;

    if (cam->projection == PROJ_MODE_ORTHOGRAPHIC) return true;

    // If the camera is inside the object's bounding sphere, it is always visible
    float dist_sq = t3d_vec3_len2(&to_obj);
    if (dist_sq <= (radius * radius)) return true;

    // Cone-test against the cached wider horizontal/vertical half-FOV cosine squared
    float z_padded = z + radius;
    return (z_padded > 0.0f) && ((z_padded * z_padded) >= (dist_sq * min_cos_sq));
}

void camera_update(const Camera* cam, T3DViewport* vp) {
    assert(cam); assert(vp);

    // Set viewport area from rect and exposure
    t3d_light_set_exposure(cam->exposure);
    t3d_viewport_set_area(vp, cam->viewport.bounds.x, cam->viewport.bounds.y, 
        cam->viewport.bounds.w, cam->viewport.bounds.h);

    camera_set_mode(cam, vp); // Set projection mode & update FOV culling cache

    uint16_t obj_idx = cam->obj_idx; // Grab the object index from the matrix index (1:1 arrays)
    T3DMat4FP* cam_mtx = &scene_matrices[obj_idx];

    static uint16_t last_cam_obj_idx = 0xFFFF;
    bool cam_was_dirty = false;

    // If the camera is dynamic and dirty (or its parent moved), rebuild its matrix now
    if (!obj_is_static(&scene_objs[obj_idx])) {
        Transform* tr = get_transform_from_object(obj_idx);
        if (tr->update_matrix) {
            mtx_update(cam_mtx, obj_idx, BILLBOARD_NONE);
            tr->update_matrix = false;
            cam_was_dirty = true;
        }
    }

    g_active_cam_state.moved_this_frame = cam_was_dirty || (obj_idx != last_cam_obj_idx);
    last_cam_obj_idx = obj_idx;

    // Extract world position, forward & up directions from the camera's FP matrix
    C64Vector3 cam_pos, cam_forward, cam_up;
    mtx_get_position(cam_mtx, &cam_pos);
    mtx_get_forward(cam_mtx, &cam_forward);

    if (cam->lock_up) cam_up = COBALT_VEC3_UP;
    else mtx_get_up(cam_mtx, &cam_up);

     C64Vector3 cam_right;
    t3d_vec3_cross(&cam_right, &cam_forward, &cam_up);

    C64Vector3 cam_target = {{
        cam_pos.x + cam_forward.x,
        cam_pos.y + cam_forward.y,
        cam_pos.z + cam_forward.z
    }};

    g_active_cam_state.pos = cam_pos;
    g_active_cam_state.up = cam_up;
    g_active_cam_state.right = cam_right;
    g_active_cam_state.forward = cam_forward;

    t3d_viewport_look_at(vp, &cam_pos, &cam_target, &cam_up);
}
