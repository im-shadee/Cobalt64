/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "draw_helpers_internal.h"
#include "transform.h"
#include "camera.h"
#include "scenes.h"

void renderer_sync_transform(const Object* o, uint16_t obj_idx, T3DMat4FP* mtx) {
    if (obj_is_static(o)) return;

    Transform* tr = get_transform_from_object(obj_idx);
    bool needs_billboard = (o->billboard_mode != BILLBOARD_NONE) && g_active_cam_state.moved_this_frame;

    if (tr->update_matrix || needs_billboard) {
        mtx_update(mtx, obj_idx, o->billboard_mode);
        data_cache_hit_writeback(mtx, sizeof(T3DMat4FP));
        tr->update_matrix = false;
    }
}
