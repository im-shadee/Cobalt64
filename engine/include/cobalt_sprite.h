/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_SPRITE_H
#define COBALT64_SPRITE_H

#include <stdint.h>
#include "cobalt_color.h"
#include "cobalt_ui.h"
#include "cobalt_camera.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef sprite_t Texture2D;

/** Wraps libdragon's sprite type with shared texture indexing and instance flags. */
typedef struct {
    uint16_t obj_index;
    uint16_t material_index;

    union {
        uint8_t bits;
        struct {
            uint8_t flip_x : 1; // Whether to flip the sprite on the X axis.
            uint8_t flip_y : 1; // Whether to flip the sprite on the Y axis.
            uint8_t enabled : 1; // Whether to render the sprite.
            uint8_t is_ui : 1; // Whether the sprite instance is used a UI (no world scaling).
            uint8_t wrap_uv : 1; // Whether to allow UV wrapping/scrolling or crop.
            uint8_t receive_fog : 1; // Whether the sprite is affected by scene fog (only for non-UI sprites).
            uint8_t unused_ : 2;
        };
    } flags;

    anchor_t anchor;
    int8_t sort_order; // UI draw order / sub-layer priority (-128..127)
    uint8_t padding_;
} SpriteInstance; // 8 bytes

/** Sets the sort order (-128..127) of a set sprite to `order`. Lower indexes are rendered first. */
void sprite_set_sort_order(SpriteInstance* sp, int8_t order);

#ifdef __cplusplus
}
#endif

#endif // COBALT64_SPRITE_H
