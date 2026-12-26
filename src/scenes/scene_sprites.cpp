// scene_sprites.cpp — Scene 6: Sprite Engine.
// Tests: BLIT_SPRITE (RAW), BLIT_SPRITE (RLE), UPLOAD_VRAM, DRAW_VRAM_SPRITE,
//        all GPU_TRANSFORM_* flags, GPU_TRANSFORM_PALETTE.

#include "scenes.h"
#include "asset_sprites.h"
#include <math.h>
#include <stdio.h>

static uint32_t g_star_vram   = 0;
static uint32_t g_rocket_vram = 0;
static uint32_t g_rle_vram    = 0;
static bool     g_init_done   = false;
static uint8_t  g_rle_buf[512];
static uint32_t g_rle_len     = 0;

void scene_sprites_init(void) {
    debug_log("=== SCENE 6: SPRITE ENGINE ===");
    g_init_done = false;

    // The sprites' background is magenta. The key is a colour of the active
    // format, so RGB332 here.
    gpu_set_chroma_key(COL_TRANSPARENT_8BPP);
    gpu_enable_transparency(true);

    // Upload star sprite to VRAM (RAW)
    g_star_vram = gpu_get_vram_used();
    gpu_upload_vram(g_star_vram, GPU_BLIT_RAW, spr_star, sizeof(spr_star));
    debug_log("Star VRAM offset: %lu", (unsigned long)g_star_vram);

    // Upload rocket sprite to VRAM (RAW)
    g_rocket_vram = gpu_get_vram_used();
    gpu_upload_vram(g_rocket_vram, GPU_BLIT_RAW, spr_rocket_f0, sizeof(spr_rocket_f0));
    debug_log("Rocket VRAM offset: %lu", (unsigned long)g_rocket_vram);

    // Build + upload RLE-encoded star as a second copy (tests RLE upload path)
    g_rle_len = build_star_rle(g_rle_buf, sizeof(g_rle_buf));
    g_rle_vram = gpu_get_vram_used();
    gpu_upload_vram(g_rle_vram, GPU_BLIT_RLE, g_rle_buf, g_rle_len);
    debug_log("RLE star VRAM offset: %lu  RLE len: %lu", (unsigned long)g_rle_vram, (unsigned long)g_rle_len);

    uint8_t st = gpu_get_status();
    debug_log_gpu_error("sprite upload", st);
    g_init_done = true;
}

void scene_sprites_update(void) {
    if (!g_init_done) return;

    float t = (float)(millis() % 4000) / 4000.0f;
    float ang = t * 2.0f * 3.14159f;

    gpu_fill_screen(rgb332(10, 10, 40));

    // Title
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Sprite Engine: VRAM + Transforms");

    // ------ Section 1: BLIT_SPRITE (direct, no VRAM) ------
    gpu_render_text(2, 14, 0, COL_YELLOW, 1, "BLIT_SPRITE (direct):");
    int16_t bx = (int16_t)(20 + cosf(ang) * 14);
    int16_t by = (int16_t)(26 + sinf(ang * 2) * 6);
    gpu_blit_sprite(bx, by, SPRITE_STAR_W, SPRITE_STAR_H,
                    GPU_BLIT_RAW, spr_star, sizeof(spr_star));

    // Also blit with RLE flag (the prebuilt RLE stream)
    gpu_blit_sprite(bx + 20, by, SPRITE_STAR_W, SPRITE_STAR_H,
                    GPU_BLIT_RLE, g_rle_buf, g_rle_len);
    gpu_render_text(180, 14, 0, COL_WHITE, 1, "RAW and RLE");

    // ------ Section 2: DRAW_VRAM_SPRITE — all transform flags ------
    gpu_render_text(2, 52, 0, COL_YELLOW, 1, "DRAW_VRAM_SPRITE transforms:");

    const struct { uint8_t flags; const char *name; } transforms[] = {
        { GPU_TRANSFORM_ROT_0,   "ROT0" },
        { GPU_TRANSFORM_ROT_90,  "ROT90" },
        { GPU_TRANSFORM_ROT_180, "ROT180" },
        { GPU_TRANSFORM_ROT_270, "ROT270" },
        { GPU_TRANSFORM_HFLIP,   "HFLIP" },
        { GPU_TRANSFORM_VFLIP,   "VFLIP" },
        { GPU_TRANSFORM_HFLIP | GPU_TRANSFORM_VFLIP, "H+V" },
        { GPU_TRANSFORM_PALETTE, "PAL" },
    };
    for (int i = 0; i < 8; i++) {
        uint16_t pal = (transforms[i].flags & GPU_TRANSFORM_PALETTE)
                       ? (uint16_t)COL_CYAN : 0;
        const int16_t x = 8 + (i % 4) * 78, y = 63 + (i / 4) * 20;
        gpu_draw_vram_sprite(x, y, SPRITE_STAR_W, SPRITE_STAR_H, g_star_vram, transforms[i].flags, pal);
        gpu_render_text(x + SPRITE_STAR_W + 3, y + 4, 0, COL_WHITE, 1, transforms[i].name);
    }

    // ------ Section 3: Rocket bouncing around ------
    gpu_render_text(2, 106, 0, COL_YELLOW, 1, "Bouncing rocket:");
    int16_t rx = 10 + (int16_t)(t * (DISP_W - 40));
    int16_t ry = 116 + (int16_t)(sinf(ang * 3) * 20);
    // Alternate transform based on direction
    uint8_t dir_flag = (t < 0.5f) ? GPU_TRANSFORM_ROT_0 : GPU_TRANSFORM_HFLIP;
    gpu_draw_vram_sprite(rx, ry, SPRITE_ROCKET_W, SPRITE_ROCKET_H,
                         g_rocket_vram, dir_flag, 0);

    // ------ Section 4: Palette flash effect ------
    gpu_render_text(2, 150, 0, COL_YELLOW, 1, "Palette silhouette:");
    uint8_t flash_colors[] = { COL_RED, COL_GREEN, COL_BLUE, COL_YELLOW, COL_CYAN };
    uint8_t fc = flash_colors[(millis() / 300) % 5];
    gpu_draw_vram_sprite(10, 162, SPRITE_STAR_W, SPRITE_STAR_H,
                         g_star_vram, GPU_TRANSFORM_PALETTE, fc);
    gpu_draw_vram_sprite(36, 162, SPRITE_STAR_W, SPRITE_STAR_H,  // the copy that was uploaded as RLE
                         g_rle_vram, GPU_TRANSFORM_ROT_90 | GPU_TRANSFORM_PALETTE, fc);
    gpu_draw_vram_sprite(62, 162, SPRITE_STAR_W, SPRITE_STAR_H,
                         g_star_vram, GPU_TRANSFORM_ROT_180 | GPU_TRANSFORM_PALETTE, fc);

    // VRAM status
    char buf[48];
    snprintf(buf, sizeof(buf), "VRAM used: %luB free: %luB",
             (unsigned long)gpu_get_vram_used(), (unsigned long)gpu_get_vram_free());
    gpu_render_text(2, 196, 0, COL_GRAY_LIGHT, 1, buf);
}

void scene_sprites_exit(void) {
    // VRAM persists — no cleanup needed
}
