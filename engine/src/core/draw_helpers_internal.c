/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "draw_helpers_internal.h"
#include "cobalt_transform.h"
#include "cobalt_camera.h"
#include "cobalt_scenes.h"

void renderer_sync_transform(const Object* o, uint16_t obj_idx, T3DMat4FP* mtx) {
    if (obj_is_static(o)) return;

    Transform* tr = get_transform_from_object(obj_idx);
    const ActiveCameraState* cam_state = camera_get_active_state();
    bool needs_billboard = (o->billboard_mode != BILLBOARD_NONE) && cam_state->moved_this_frame;

    if (tr->update_matrix || needs_billboard) {
        mtx_update(mtx, obj_idx, o->billboard_mode);
        data_cache_hit_writeback(mtx, sizeof(T3DMat4FP));
        tr->update_matrix = false;
    }
}
