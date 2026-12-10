/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_RECT_H
#define COBALT64_RECT_H

#include <stdint.h>

typedef enum __attribute__((packed)) {
    C64_ANC_TOP_LEFT,
    C64_ANC_TOP_CENTER,
    C64_ANC_TOP_RIGHT,

    C64_ANC_MIDDLE_LEFT,
    C64_ANC_MIDDLE_CENTER,
    C64_ANC_MIDDLE_RIGHT,

    C64_ANC_BOTTOM_LEFT,
    C64_ANC_BOTTOM_CENTER,
    C64_ANC_BOTTOM_RIGHT,
} anchor_t;

typedef union {
    uint16_t coords[4];
    struct { // Grants access to each coordinate individually
        uint16_t x;
        uint16_t y;
        uint16_t w;
        uint16_t h;
    } bounds;
} Rect; // 8 bytes

#endif // COBALT64_RECT_H
