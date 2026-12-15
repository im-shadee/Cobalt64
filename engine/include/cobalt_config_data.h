// Compiled into .rodata (ROM)

/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef COBALT64_CONFIG_DATA_H
#define COBALT64_CONFIG_DATA_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t dither_mode;

    uint32_t target_mem_bytes; // The target memory the game is expected to run on (4MB or 8MB (4MB + Expansion Pak)).
    uint32_t scene_data_mem; // Amount of memory bytes allocated for scene-specific data at boot.
    uint32_t global_data_mem; // Amount of memory bytes allocated for persistent data at boot.

    uint32_t channels_max_frequency;

    uint16_t res_width;
    uint16_t res_height;

    uint16_t default_scene_index; // The index of the scene the game starts on.

    uint16_t output_sample_rate; // Controls global audio quality and RSP usage.
    uint8_t channel_count;

    uint8_t fb_count; // The amount of framebuffers to use (1-3).
    uint8_t target_fps; // The target framerate to cap the game at.

    const char* game_name; // The name of the game.
    const char* scene_data_path; // The path to the scenes folder. Set at build time, not by the user.
} CobaltEngineConfig; // 40 bytes

extern const CobaltEngineConfig g_cobalt_conf;

#ifdef __cplusplus
}
#endif

#endif // COBALT64_CONFIG_DATA_H
