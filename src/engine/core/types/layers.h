/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_LAYERS_H
#define COBALT64_LAYERS_H

typedef enum __attribute__((packed)) {
    C64_OBJ_LAYER_NONE = 0,

    /*0x01*/ C64_OBJ_LAYER_DEFAULT = (1 << 0), // General solid objects
    /*0x02*/ C64_OBJ_LAYER_WORLD = (1 << 1), // Static level geometry
    /*0x04*/C64_OBJ_LAYER_TRIGGER = (1 << 2), // Non-solid sensors / zones

    // Bits 3..7 (0x08 to 0x80) left completely free for game code
    /*0x08*/C64_OBJ_LAYER_USER_0 = (1 << 3),
    /*0x10*/C64_OBJ_LAYER_USER_1 = (1 << 4),
    /*0x20*/C64_OBJ_LAYER_USER_2 = (1 << 5),
    /*0x40*/C64_OBJ_LAYER_USER_3 = (1 << 6),
    /*0x80*/C64_OBJ_LAYER_USER_4 = (1 << 7),
    C64_OBJ_LAYER_ALL = 0xFF
} object_layer_t;

typedef enum __attribute__((packed)) {
    C64_LIGHT_LAYER_NONE = 0,
    /*0x01*/ C64_LIGHT_LAYER_0 = 1 << 0,
    /*0x02*/ C64_LIGHT_LAYER_1 = 1 << 1,
    /*0x04*/ C64_LIGHT_LAYER_2 = 1 << 2,
    /*0x08*/ C64_LIGHT_LAYER_3 = 1 << 3,
    /*0x10*/ C64_LIGHT_LAYER_4 = 1 << 4,
    /*0x20*/ C64_LIGHT_LAYER_5 = 1 << 5,
    /*0x40*/ C64_LIGHT_LAYER_6 = 1 << 6,
    /*0x80*/ C64_LIGHT_LAYER_7 = 1 << 7,
    C64_LIGHT_LAYER_ALL = 0xFF
} light_layer_t;

#endif // COBALT64_LAYERS_H
