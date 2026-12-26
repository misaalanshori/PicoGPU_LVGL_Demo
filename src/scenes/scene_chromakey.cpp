// scene_chromakey.cpp — Scene 10: Chroma Key Transparency.
// Tests: SET_CHROMA_KEY, ENABLE_TRANSPARENCY (on/off).
// Shows sprites with magenta transparent backgrounds over a complex background.

#include "scenes.h"
#include "asset_sprites.h"
#include <math.h>
#include <stdio.h>

static uint32_t g_star_vram = 0;
static uint32_t g_ball_vram = 0;

void scene_chromakey_init(void) {
    debug_log("=== SCENE 10: CHROMA KEY ===");

    // Upload star sprite (has magenta background)
    g_star_vram = gpu_get_vram_used();
    gpu_upload_vram(g_star_vram, GPU_BLIT_RAW, spr_star, sizeof(spr_star));

    // Upload ball sprite (has magenta background)
    g_ball_vram = gpu_get_vram_used();
    gpu_upload_vram(g_ball_vram, GPU_BLIT_RAW, spr_ball, sizeof(spr_ball));

    // The key is a colour of the active format: the default, RGB565 magenta,
    // would be cyan on this 8bpp profile
    gpu_set_chroma_key(COL_TRANSPARENT_8BPP);
    debug_log("Chroma key set to 0x%02X (magenta)", COL_TRANSPARENT_8BPP);
}

// Draw a vivid background (circles, lines)
static void draw_background(void) {
    for (int i = 0; i < 6; i++) {
        uint8_t c = rgb332((uint8_t)(i * 40), (uint8_t)(200 - i*30), (uint8_t)(100 + i*20));
        gpu_circle_filled((int16_t)(30 + i * 45), (int16_t)(60 + i * 15), (int16_t)(20 + i * 5), c);
    }
    for (int i = 0; i < 8; i++) {
        uint8_t c = rgb332((uint8_t)(100 + i*20), (uint8_t)(i*30), (uint8_t)(200 - i*20));
        gpu_line(0, (int16_t)(20 + i * 22), DISP_W, (int16_t)(20 + i * 22 + 10), 2, c);
    }
}

void scene_chromakey_update(void) {
    float t   = (float)(millis() % 4000) / 4000.0f;
    float ang = t * 2.0f * 3.14159f;

    gpu_fill_screen(COL_BLACK);
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Chroma Key Transparency");

    // ---- Left half: transparency DISABLED ----
    gpu_render_text(2, 14, 0, COL_RED, 1, "Transparency OFF:");
    gpu_enable_transparency(false);
    // Background in left half
    gpu_push_clip_rect(0, 24, DISP_W/2, DISP_DRAW_H - 28);
    draw_background();
    // Sprite shows magenta BG pixels (not transparent)
    int16_t sx = 20 + (int16_t)(cosf(ang) * 40);
    int16_t sy = 60 + (int16_t)(sinf(ang * 2) * 20);
    gpu_draw_vram_sprite(sx, sy, SPRITE_STAR_W, SPRITE_STAR_H,
                         g_star_vram, GPU_TRANSFORM_ROT_0, 0);
    // Balls
    for (int i = 0; i < 4; i++) {
        float a = ang + (float)i * 1.57f;
        gpu_draw_vram_sprite(
            40 + (int16_t)(cosf(a) * 30), 110 + (int16_t)(sinf(a) * 20),
            SPRITE_BALL_W, SPRITE_BALL_H, g_ball_vram, GPU_TRANSFORM_ROT_0, 0);
    }
    gpu_pop_clip_rect();

    // ---- Right half: transparency ENABLED ----
    gpu_render_text(DISP_W/2 + 2, 14, 0, COL_GREEN, 1, "Transparency ON:");
    gpu_enable_transparency(true);
    gpu_push_clip_rect(DISP_W/2, 24, DISP_W/2, DISP_DRAW_H - 28);
    draw_background();
    // Same sprites — magenta pixels skipped
    gpu_draw_vram_sprite(DISP_W/2 + sx - 20, sy, SPRITE_STAR_W, SPRITE_STAR_H,
                         g_star_vram, GPU_TRANSFORM_ROT_0, 0);
    for (int i = 0; i < 4; i++) {
        float a = ang + (float)i * 1.57f;
        gpu_draw_vram_sprite(
            DISP_W/2 + 40 + (int16_t)(cosf(a) * 30), 110 + (int16_t)(sinf(a) * 20),
            SPRITE_BALL_W, SPRITE_BALL_H, g_ball_vram, GPU_TRANSFORM_ROT_0, 0);
    }
    gpu_pop_clip_rect();

    // Centre divider
    gpu_line(DISP_W/2, 14, DISP_W/2, DISP_DRAW_H - 2, 1, COL_WHITE);

    // Key colour readout
    char buf[32];
    snprintf(buf, sizeof(buf), "Key=0x%02X (magenta)", COL_TRANSPARENT_8BPP);
    gpu_render_text(2, DISP_DRAW_H - 18, 0, COL_GRAY_LIGHT, 1, buf);
}

void scene_chromakey_exit(void) {
    // Leave transparency enabled for subsequent scenes (sprites look better)
    gpu_enable_transparency(true);
    gpu_set_chroma_key(COL_TRANSPARENT_8BPP);
}
