/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_BILLBOARD_H
#define COBALT64_BILLBOARD_H

#define BILLBOARD_ALL_AXES (BILLBOARD_AXIS_X | BILLBOARD_AXIS_Y | BILLBOARD_AXIS_Z)

typedef enum __attribute__((packed)) {
    BILLBOARD_NONE = 0,
    BILLBOARD_AXIS_X = 1 << 0,
    BILLBOARD_AXIS_Y = 1 << 1,
    BILLBOARD_AXIS_Z = 1 << 2,
    BILLBOARD_ALL = 0xFF
} billboard_flags_t;

#endif // COBALT64_BILLBOARD_H
