/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_CAMERA_INTERNAL_H
#define COBALT64_CAMERA_INTERNAL_H

#include <t3d/t3d.h> // T3DViewport
#include "cobalt_math.h"
#include "cobalt_camera.h"

/**
 * Configures the viewport, projection mode, and view matrix for a camera, and updates `g_active_cam_state` 
 * and the FOV culling cache for the current pass.
 * @param cam Pointer to the Camera configuration to apply.
 * @param vp Pointer to the target Tiny3D viewport to update.
 */
void camera_update(const Camera* cam, T3DViewport* vp);

void camera_handle_flags(const Camera* cam, const C64Vector3* pos);

#endif // COBALT64_CAMERA_INTERNAL_H
