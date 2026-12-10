#ifndef COBALT64_DEBUG_H
#define COBALT64_DEBUG_H

typedef enum __attribute__((packed)){
    C64_DBG_STAGE_FRAME = 0,
    C64_DBG_STAGE_CPU_UPDT,
    C64_DBG_STAGE_CPU_PHYSICS,
    C64_DBG_STAGE_CPU_DRAW_CMD,
    C64_DBG_STAGE_COUNT
} dbg_frame_stage_t;

typedef enum __attribute__((packed)){
    C64_DBG_SHOW_NONE = 0,
    C64_DBG_SHOW_FPS = (1 << 0),
    C64_DBG_SHOW_MEM = (1 << 1),
    C64_DBG_SHOW_TIMINGS = (1 << 2),
    C64_DBG_SHOW_ALL = 0xFF
} dbg_stats_t;

// Populated at build time in .rodata
extern const dbg_stats_t g_displayed_stats;

#ifdef DEBUG
#define INIT_DEBUG() debug_init(DEBUG_FEATURE_ALL)
#define PRINT_LOG(fmt, ...) debug_printf(fmt, ##__VA_ARGS__)

void dbg_overlay_init(void);
void dbg_overlay_free(void);
void dbg_overlay_draw(void);

void dbg_set_displayed_stats(dbg_stats_t stats);

/** Starts recording the ticks for this stage and stores them in the profiler. */
void dbg_time_begin(dbg_frame_stage_t stage);

/** Stops recording the ticks for this stage and stores them in the profiler. */
void dbg_time_end(dbg_frame_stage_t stage);

/** Adds ticks to a stage's accumulated ticks count. */
void dbg_time_add_ticks(dbg_frame_stage_t stage, uint32_t ticks);

/** Records the frame as ended. Pushes recorded frames into the profiler for display, and updates fps/mem count. */
void dbg_frame_end(void);

#define DBG_OVERLAY_INIT() dbg_overlay_init()
#define DBG_OVERLAY_FREE() dbg_overlay_free()
#define DBG_DRAW() dbg_overlay_draw()
#define DBG_FRAME_END() dbg_frame_end()
#else // DEBUG
#define INIT_DEBUG() ((void)0)
#define PRINT_LOG(fmt, ...) ((void)0)

#define dbg_set_displayed_stats(stats) ((void)0)
#define dbg_time_begin(stage) ((void)0)
#define dbg_time_end(stage) ((void)0)
#define dbg_time_add_ticks(stage, ticks) ((void)0)

#define DBG_OVERLAY_INIT() ((void)0)
#define DBG_OVERLAY_FREE() ((void)0)
#define DBG_DRAW() ((void)0)
#define DBG_FRAME_END() ((void)0)
#endif // DEBUG

#endif // COBALT64_DEBUG_H
