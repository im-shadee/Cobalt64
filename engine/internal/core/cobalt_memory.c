/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "cobalt_config_data.h"
#include "cobalt_memory.h"
#include <malloc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <libdragon.h>

typedef struct {
    uint8_t* global_buffer;
    uint8_t* scene_buffer;

    uint32_t global_offset;
    uint32_t scene_offset;
} EngineMemory;

static EngineMemory engine_memory;

bool engine_mem_init(void) {
    engine_memory.global_offset = 0;
    engine_memory.scene_offset = 0;

    // Ensure the global buffer size itself is 16-byte aligned so scene_buffer also starts aligned
    uint32_t aligned_global_size = (g_cobalt_conf.global_data_mem + 15u) & ~15u;
    uint32_t total_size = aligned_global_size + g_cobalt_conf.scene_data_mem;

    // Sanity check against physical RAM reported by libdragon
    if (total_size >= get_memory_size()) return false;

    // Allocate one contiguous, 16-byte aligned block from libdragon's heap at boot
    uint8_t* base_pool = (uint8_t*)memalign(16, total_size);
    if (!base_pool) return false;

    engine_memory.global_buffer = base_pool;
    engine_memory.scene_buffer  = base_pool + aligned_global_size;

    return true;
}

void* engine_mem_global_alloc(uint32_t size) {
    size = (size + 15u) & ~15u; // 16-byte alignment matching cache line and DMA

    if (engine_memory.global_offset + size > g_cobalt_conf.global_data_mem) {
        return NULL; // Out of memory
    }

    // Grab a pointer to the area allocated to the component and return it
    void* ptr = &engine_memory.global_buffer[engine_memory.global_offset];
    engine_memory.global_offset += size; // Offset to the next free area
    return ptr;
}

void* engine_mem_scene_alloc(uint32_t size) {
    size = (size + 15u) & ~15u; // 16-byte alignment matching cache line and DMA

    if (engine_memory.scene_offset + size > g_cobalt_conf.scene_data_mem) {
        return NULL; // Out of memory
    }

    // Grab a pointer to the area allocated to the component and return it
    void* ptr = &engine_memory.scene_buffer[engine_memory.scene_offset];
    engine_memory.scene_offset += size; // Offset to the next free area
    return ptr;
}

void engine_mem_reset_scene(void) {
    // Reset the offset so addresses get overwritten instead of wasting time resetting each address
    engine_memory.scene_offset = 0;
}
