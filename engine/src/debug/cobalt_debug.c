/**
 * Copyright (c) 2026 Shadee
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifdef DEBUG
#include "cobalt_config_data.h"
#include "cobalt_debug.h"
#include <display.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <libdragon.h>

#define COBALT_DBG_FONT_ID 1

#define COBALT_DBG_CHAR_WIDTH 6
#define COBALT_DBG_LINE_BREAK_HEIGHT 10
#define COBALT_DBG_BOX_WIDTH 120.0f
#define COBALT_DBG_RIGHT_MARGIN 5.0f

#define COBALT_DBG_HISTORY_LENGTH 32

#define COBALT_DBG_TIMINGS_UPDT_TICKS (TICKS_PER_SECOND * 0.25) // Refresh timings text 4x per second
#define COBALT_DBG_MEM_UPDT_TICKS (TICKS_PER_SECOND * 5) // Refresh memory text every 5 seconds
#define COBALT_DBG_FPS_UPDT_TICKS (TICKS_PER_SECOND) // Refresh fps text every seconds

#define COBALT_DBG_MEM_DRAW_ORDER 1
#define COBALT_DBG_FPS_DRAW_ORDER 2

/**
 * Spans from 4 to C64_DBG_STAGE_COUNT - 1.
 * (Y = 40 to Y = 40 * (C64_DBG_STAGE_COUNT - 1))
 * 
 * Leaves 2 linebreaks from COBALT_DBG_FPS_DRAW_ORDER for visual clarity.
 */
#define COBALT_DBG_TIMINGS_DRAW_ORDER 4

typedef struct {
    // Stage debug
    uint32_t start_ticks[C64_DBG_STAGE_COUNT];
    uint32_t accum_ticks[C64_DBG_STAGE_COUNT];
    uint32_t history[C64_DBG_STAGE_COUNT][COBALT_DBG_HISTORY_LENGTH];
    uint32_t history_idx;
    uint32_t history_count;
    uint32_t last_timing_ticks;
    char line_str[C64_DBG_STAGE_COUNT][32];

    // Memory debug
    uint32_t last_mem_ticks;
    char mem_str[40];
    
    // Frame count debug
    uint32_t last_fps_ticks;
    char fps_str[16];
} DebugProfiler; // 1852 bytes

static DebugProfiler profiler;
static rdpq_font_t* font;

// Linker symbol marking the end of the BSS / static data segment in Libdragon
extern char __bss_end[];

void dbg_time_begin(dbg_frame_stage_t stage) { 
    profiler.start_ticks[stage] = timer_ticks(); 
}

void dbg_time_end(dbg_frame_stage_t stage) { 
    profiler.accum_ticks[stage] += timer_ticks() - profiler.start_ticks[stage]; 
}

void dbg_time_add_ticks(dbg_frame_stage_t stage, uint32_t ticks) {
    profiler.accum_ticks[stage] += ticks;
}

void profiler_init(uint32_t now) {
    profiler.last_mem_ticks = now - COBALT_DBG_MEM_UPDT_TICKS;
    profiler.last_fps_ticks = now - COBALT_DBG_FPS_UPDT_TICKS;
    profiler.last_timing_ticks = now - COBALT_DBG_TIMINGS_UPDT_TICKS;
}

void dbg_overlay_init(void) {
    font = rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO);
    rdpq_text_register_font(COBALT_DBG_FONT_ID, font);

    uint32_t now = get_ticks();
    profiler_init(now);
}

void dbg_overlay_free(void) {
    rdpq_text_unregister_font(COBALT_DBG_FONT_ID);
    rdpq_font_free(font);
}

void draw_stat(const rdpq_textparms_t* text_params, int position, char* stat_str) {
    float x = (float)display_get_width() - COBALT_DBG_BOX_WIDTH - COBALT_DBG_RIGHT_MARGIN;
    float y = (float)(position * COBALT_DBG_LINE_BREAK_HEIGHT);

    rdpq_text_print(text_params, COBALT_DBG_FONT_ID, x, y, stat_str);
}

void dbg_overlay_draw(void) {
    rdpq_textparms_t parms = {
        .align = ALIGN_RIGHT,
        .disable_aa_fix = true,
        .width = COBALT_DBG_BOX_WIDTH
    };

    // Display memory + fps first, then timings
    if (g_displayed_stats & C64_DBG_SHOW_MEM) {
        draw_stat(&parms, COBALT_DBG_MEM_DRAW_ORDER, profiler.mem_str);
    }

    if (g_displayed_stats & C64_DBG_SHOW_FPS) {
        draw_stat(&parms, COBALT_DBG_FPS_DRAW_ORDER, profiler.fps_str);
    }

    if ((g_displayed_stats & C64_DBG_SHOW_TIMINGS)) {
        for (int stage = 0; stage < C64_DBG_STAGE_COUNT; stage++) {
            int stage_draw_position = COBALT_DBG_TIMINGS_DRAW_ORDER + stage;
            draw_stat(&parms, stage_draw_position, profiler.line_str[stage]);
        }
    }
}

char* get_name_for_stage(dbg_frame_stage_t stage) {
    switch (stage) {
        case C64_DBG_STAGE_FRAME: return "Frame";
        case C64_DBG_STAGE_CPU_UPDT: return "Updt";
        case C64_DBG_STAGE_CPU_PHYSICS: return "Phys";
        case C64_DBG_STAGE_CPU_DRAW_CMD: return "Draw cmd";
        default: return "";
    }
}

void compute_memory_frame_end(uint32_t now) {
    heap_stats_t st; // Compte dynamic memory usage
    sys_get_heap_stats(&st);

    uint32_t static_used = (uint32_t)__bss_end - 0x80000000; // Compute static memory usage
    uint32_t total_used = static_used + st.used; // Compute total active memory in exact bytes

    // Calculate percentage against TARGET_MEM_BYTES
    int mem_used_percentage = g_cobalt_conf.target_mem_bytes > 0
        ? (int)((total_used * 100LL) / g_cobalt_conf.target_mem_bytes)
        : 0;

    snprintf(profiler.mem_str, sizeof(profiler.mem_str), "MEM: %d%%", mem_used_percentage);
    profiler.last_mem_ticks = now;
}

void compute_fps_frame_end(uint32_t now) {
    snprintf(profiler.fps_str, sizeof(profiler.fps_str), "FPS: %.1f", display_get_fps());
    profiler.last_fps_ticks = now;
}

void compute_timings_frame_end(uint32_t now) {
    bool update_timings = (g_displayed_stats & C64_DBG_SHOW_TIMINGS) 
        && TICKS_DISTANCE(profiler.last_timing_ticks, now) >= COBALT_DBG_TIMINGS_UPDT_TICKS;

    for (int stage = 0; stage < C64_DBG_STAGE_COUNT; stage++) {
        uint32_t accum_ticks = profiler.accum_ticks[stage];

        // Push each stage's accumulated ticks into the profiler's history
        profiler.history[stage][profiler.history_idx] = accum_ticks;

        // Zero out the accumulated ticks from this frame
        profiler.accum_ticks[stage] = 0;
        if (!update_timings) continue;

        // Compute the average time
        uint64_t total_ticks = 0;
        for (int i = 0; i < profiler.history_count; i++)
        {
            total_ticks += profiler.history[stage][i];
        }

        float avg_ticks = profiler.history_count > 0
            ? (float)total_ticks / (float)profiler.history_count
            : 0;

        // Convert ticks to milliseconds
        float stage_ms_time = 0;
        if (avg_ticks > 0) stage_ms_time = avg_ticks / (float)TICKS_PER_SECOND * 1000.0f;

        // Update each text line before clearing ticks
        snprintf(
            profiler.line_str[stage], sizeof(profiler.line_str[stage]), "%s: %.4fms",
            get_name_for_stage(stage),
            stage_ms_time
        );
    }

    // Advance the history index for the next frame
    profiler.history_idx = (profiler.history_idx + 1) % COBALT_DBG_HISTORY_LENGTH;
    if (profiler.history_count < COBALT_DBG_HISTORY_LENGTH) profiler.history_count++;

    if (update_timings) profiler.last_timing_ticks = now;
}

void dbg_frame_end(void) {
    uint32_t now = get_ticks();

    if ((g_displayed_stats & C64_DBG_SHOW_FPS) 
        && TICKS_DISTANCE(profiler.last_fps_ticks, now) >= COBALT_DBG_FPS_UPDT_TICKS) {
        compute_fps_frame_end(now);
    }

    if ((g_displayed_stats & C64_DBG_SHOW_MEM) 
        && TICKS_DISTANCE(profiler.last_mem_ticks, now) >= COBALT_DBG_MEM_UPDT_TICKS) {
        compute_memory_frame_end(now);
    }

    compute_timings_frame_end(now);
}

#endif
