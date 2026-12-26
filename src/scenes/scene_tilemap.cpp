// scene_tilemap.cpp — Scene 12: Tile Engine (DRAW_TILEMAP).
// Tests: UPLOAD_VRAM (tileset + map), DRAW_TILEMAP with pixel scroll.

#include "scenes.h"
#include "asset_tiles.h"
#include <stdio.h>

static uint32_t g_tile_vram = 0;
static uint32_t g_map_vram  = 0;
static float    g_scroll_x  = 0;
static float    g_scroll_y  = 0;

void scene_tilemap_init(void) {
    debug_log("=== SCENE 12: TILE ENGINE ===");

    // Upload tileset
    g_tile_vram = gpu_get_vram_used();
    gpu_upload_vram(g_tile_vram, GPU_BLIT_RAW, tileset, TILESET_BYTES);
    debug_log("Tileset VRAM: offset=%lu  bytes=%u",
              (unsigned long)g_tile_vram, TILESET_BYTES);

    // Upload tilemap
    g_map_vram = gpu_get_vram_used();
    gpu_upload_vram(g_map_vram, GPU_BLIT_RAW, tilemap, TMAP_BYTES);
    debug_log("Tilemap VRAM: offset=%lu  bytes=%u",
              (unsigned long)g_map_vram, TMAP_BYTES);

    uint8_t st = gpu_get_status();
    debug_log_gpu_error("tilemap init", st);

    g_scroll_x = 0;
    g_scroll_y = 0;
}

void scene_tilemap_update(void) {
    // Diagonal scroll, bouncing off map edges
    uint32_t ms = millis();
    float t = (float)(ms % 10000) / 10000.0f;

    // Max scroll: map_pixels - screen_pixels
    float max_sx = (float)(TMAP_COLS * TILE_W - DISP_W);
    float max_sy = (float)(TMAP_ROWS * TILE_H - DISP_DRAW_H);

    // Triangle wave scroll
    g_scroll_x = fabsf(sinf(t * 2.0f * 3.14159f)) * max_sx;
    g_scroll_y = fabsf(cosf(t * 2.0f * 3.14159f * 0.7f)) * max_sy;

    int16_t sx = (int16_t)g_scroll_x;
    int16_t sy = (int16_t)g_scroll_y;

    // Draw the tilemap
    gpu_draw_tilemap(g_tile_vram, g_map_vram,
                     TILE_W, TILE_H,
                     TMAP_COLS, TMAP_ROWS,
                     sx, sy);

    // HUD overlay (no clip needed — just text on top)
    gpu_rect_filled(0, 0, DISP_W, 14, rgb332(0, 0, 0));
    gpu_render_text(2, 2, 0, COL_WHITE, 1, "DRAW_TILEMAP: Scrolling World");

    char buf[48];
    snprintf(buf, sizeof(buf), "Scroll: (%d, %d)  Map: %dx%d tiles",
             sx, sy, TMAP_COLS, TMAP_ROWS);
    gpu_render_text(2, DISP_DRAW_H - 12, 0, COL_YELLOW, 1, buf);
}

void scene_tilemap_exit(void) {}
