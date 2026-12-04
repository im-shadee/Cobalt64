/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef CAMERA_H
#define CAMERA_H

#include "color.h"
#include "rect.h"
#include "cobalt_math.h"
#include "cobalt_models.h"
#include <stdbool.h>
#include <stdint.h>
#include <t3d/t3d.h>

typedef enum __attribute__((packed)) {
    PROJ_MODE_ORTHOGRAPHIC = 0,
    PROJ_MODE_PERSPECTIVE = 1
} cam_projection_mode_t;

typedef enum __attribute__((packed)) {
    CAM_BACKGROUND_SKYBOX = 0,
    CAM_BACKGROUND_SOLID = 1,
    CAM_BACKGROUND_OVERLAY = 2
} cam_clear_flags_t;

typedef struct {
    T3DMat4FP render_matrix;
    MaterialInstance material; // Modifiable color tint, UV offset, etc.
    T3DModel* sky_mesh; // Shared raw geo asset.
    float scale;
} SkyboxInstance; // 96 bytes

typedef struct {
    C64Vector3 pos;
    C64Vector3 up;
    C64Vector3 right;
    C64Vector3 forward;
    bool moved_this_frame;
} ActiveCameraState;

typedef struct {
    Rect viewport;
    float exposure, fov, near, far;
    Color8 background_color;
    uint16_t obj_idx;
    
    cam_clear_flags_t clear_flags;
    cam_projection_mode_t projection;

    uint8_t culling_mask;
    bool enabled;

    // Whether to force the camera's horizon to level with the world.
    // Ignores rolling/tilting from the camera's (or any of its parents) own rotation.
    bool lock_up;
} Camera; // 36 bytes

extern ActiveCameraState g_active_cam_state;

/**
 * Retrieves the currently active main camera in the scene.
 * Checks the cached main camera index first; if disabled or inactive, scans the
 * scene's camera pool for the first active, enabled camera and updates the cache.
 * @return Pointer to the active Camera, or NULL if no valid camera exists.
 */
Camera* camera_get_main(void);

/**
 * Sets the active main camera by its index in the scene camera pool.
 * @param idx Index into `scene_cameras` (ignored if out of bounds).
 */
void camera_set_main(uint8_t idx);

/**
 * Configures the viewport, projection mode, and view matrix for a camera, and updates `g_active_cam_state` 
 * and the FOV culling cache for the current pass.
 * @param cam Pointer to the Camera configuration to apply.
 * @param vp Pointer to the target Tiny3D viewport to update.
 */
void camera_update(const Camera* cam, T3DViewport* vp);

void camera_handle_flags(const Camera* cam, const C64Vector3* pos);

/**
 * Tests whether a 3D bounding sphere lies within the active camera's view frustum.
 * Checks near/far clip planes along the forward axis and tests against the cached
 * squared cosine of the camera's wider half-FOV cone (skipped in orthographic mode).
 * @param center World-space center position of the bounding sphere.
 * @param radius Radius of the bounding sphere in world units.
 * @return true if any part of the sphere intersects or lies inside the frustum; false otherwise.
 */
bool camera_sphere_in_frustum(C64Vector3 center, float radius);

#endif // CAMERA_H
