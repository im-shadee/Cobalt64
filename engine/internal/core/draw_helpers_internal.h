/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_DRAW_HELPERS_H
#define COBALT64_DRAW_HELPERS_H

#include <stdint.h>
#include <t3d/t3dmath.h>
#include "cobalt_object.h"

void renderer_sync_transform(const Object* o, uint16_t obj_idx, T3DMat4FP* mtx);

#endif // COBALT64_DRAW_HELPERS_H
