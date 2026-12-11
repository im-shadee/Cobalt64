/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_MODELS_H
#define COBALT64_MODELS_H

#include <t3d/t3dmodel.h> // Convenience include for easy shared mesh access
#include <stdint.h>
#include "cobalt_color.h"

#define COBALT_NO_COMB_OVERRIDE 0ULL
#define COBALT_NO_DITHER_OVERRIDE 0xFF

#ifdef __cplusplus
extern "C" {
#endif

/** 
 * Overrides for T3D's shared material component. 
 * Defines per-model colors, texture overrides and offset settings.
 */
typedef struct {
    uint64_t combiner; // RDP Color Combiner formula
    Color8 base_color; // Multiplicative tint (PRIM color; default = COBALT_COLOR_WHITE)
    Color8 shade_color; // Secondary tint (ENV color; optional)
    int16_t uv_offset_x, uv_offset_y;
    uint16_t override_tex_index; // Index into the shared texture array.
    uint8_t dither_mode;
    uint8_t padding_;
} MaterialInstance; // 24 bytes

/** 
 * Describes a model instance pointing to a shared mesh with local properties such as
 * base/shade color if eligible to the combiner and state.
 */
typedef struct  {
    uint16_t model_index; // Index to the shared model in the scene pool
    uint16_t obj_index;
    uint16_t material_index; // Index to the shared material instance for this model
    
    union {
        uint8_t bits;
        struct {
            uint8_t enabled : 1; // Whether to render the model.
            uint8_t receive_fog : 1; // Whether the model is affected by scene fog.
            uint8_t unused_ : 6;
        };
    } flags;

    uint8_t padding_;
} ModelInstance; // 8 bytes

#ifdef __cplusplus
}
#endif

#endif // COBALT64_MODELS_H
