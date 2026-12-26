#pragma once
// asset_sprites.h — Inline sprite pixel data (8bpp RGB332) for PicoGPU demo.
// All sprites are stored in flash as const arrays.
// Transparent pixels use COL_MAGENTA (0xE3 in RGB332 = 0b11100011).

#include <stdint.h>
#include "color_utils.h"

// Shorthand for common pixels in sprite art
#define M  COL_MAGENTA      // transparent (chroma key)
#define W  COL_WHITE
#define K  COL_BLACK
#define R  COL_RED
#define G  COL_GREEN
#define B  COL_BLUE
#define Y  COL_YELLOW
#define C  COL_CYAN
#define O  COL_ORANGE
#define P  COL_PURPLE

// =============================================================================
// 16×16 star sprite (8bpp RGB332)
// =============================================================================
#define SPRITE_STAR_W   16
#define SPRITE_STAR_H   16
static const uint8_t spr_star[SPRITE_STAR_W * SPRITE_STAR_H] = {
    M,M,M,M,M,M,Y,Y,M,M,M,M,M,M,M,M,
    M,M,M,M,M,Y,Y,Y,Y,M,M,M,M,M,M,M,
    M,M,M,M,M,Y,Y,Y,Y,M,M,M,M,M,M,M,
    Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,
    Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,
    M,M,M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,
    M,M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,M,
    M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,M,M,
    M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,M,M,
    M,M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,M,
    M,M,M,Y,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,M,
    M,M,M,M,M,Y,Y,Y,Y,Y,Y,Y,Y,M,M,M,
    M,M,M,M,M,M,Y,Y,Y,Y,M,M,M,M,M,M,
    M,M,M,M,M,M,Y,Y,Y,M,M,M,M,M,M,M,
    M,M,M,M,M,M,M,Y,M,M,M,M,M,M,M,M,
    M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,
};

// =============================================================================
// 16×16 rocket sprite (8bpp RGB332) — 4 animation frames (rotations)
// =============================================================================
#define SPRITE_ROCKET_W   16
#define SPRITE_ROCKET_H   16
#define SPRITE_ROCKET_FRAMES 4

// Frame 0 — nose pointing UP
static const uint8_t spr_rocket_f0[SPRITE_ROCKET_W * SPRITE_ROCKET_H] = {
    M,M,M,M,M,M,Y,Y,M,M,M,M,M,M,M,M,
    M,M,M,M,M,Y,W,W,Y,M,M,M,M,M,M,M,
    M,M,M,M,Y,W,W,W,W,Y,M,M,M,M,M,M,
    M,M,M,M,Y,W,R,R,W,Y,M,M,M,M,M,M,
    M,M,M,Y,Y,W,R,R,W,Y,Y,M,M,M,M,M,
    M,M,M,Y,W,W,W,W,W,W,Y,M,M,M,M,M,
    M,M,M,Y,W,W,W,W,W,W,Y,M,M,M,M,M,
    M,M,M,Y,W,W,W,W,W,W,Y,M,M,M,M,M,
    M,M,M,Y,W,W,W,W,W,W,Y,M,M,M,M,M,
    M,M,M,Y,W,W,W,W,W,W,Y,M,M,M,M,M,
    M,M,Y,Y,W,W,W,W,W,W,Y,Y,M,M,M,M,
    M,Y,Y,W,W,W,W,W,W,W,W,Y,Y,M,M,M,
    Y,Y,M,Y,W,W,W,W,W,W,Y,M,Y,Y,M,M,
    Y,M,M,M,Y,W,O,O,W,Y,M,M,M,Y,M,M,
    M,M,M,M,M,Y,O,O,Y,M,M,M,M,M,M,M,
    M,M,M,M,M,M,Y,Y,M,M,M,M,M,M,M,M,
};

// =============================================================================
// 16×16 9-patch border sprite (8bpp RGB332)
// Corner size: 4×4 px.
// Corners are solid, edges are single-pixel.
// =============================================================================
#define SPRITE_9PATCH_W    16
#define SPRITE_9PATCH_H    16
#define SPRITE_9PATCH_CORNER 5

static const uint8_t spr_9patch[SPRITE_9PATCH_W * SPRITE_9PATCH_H] = {
    // Row 0 — top corners + top edge
    C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,C,C,C,C,M,M,M,M,M,M,C,C,C,C,C,
    // Row 5 — left/right edges
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    C,M,M,M,M,M,M,M,M,M,M,M,M,M,M,C,
    // Row 11 — bottom
    C,C,C,C,C,M,M,M,M,M,M,C,C,C,C,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,K,K,K,C,M,M,M,M,M,M,C,K,K,K,C,
    C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,
};

// =============================================================================
// 8×8 simple ball sprite (for chroma key demo)
// =============================================================================
#define SPRITE_BALL_W  8
#define SPRITE_BALL_H  8
static const uint8_t spr_ball[SPRITE_BALL_W * SPRITE_BALL_H] = {
    M,M,C,C,C,C,M,M,
    M,C,C,W,W,C,C,M,
    C,C,W,W,C,C,C,C,
    C,W,W,C,C,C,C,C,
    C,C,C,C,C,C,C,C,
    C,C,C,C,C,C,C,C,
    M,C,C,C,C,C,C,M,
    M,M,C,C,C,C,M,M,
};

// Undefine local shorthands so they don't leak
#undef M
#undef W
#undef K
#undef R
#undef G
#undef B
#undef Y
#undef C
#undef O
#undef P

// =============================================================================
// RLE helper: build a simple RLE stream for spr_star at runtime.
// Returns the byte count written. Buffer must be at least 256 bytes.
// =============================================================================
static inline uint32_t build_star_rle(uint8_t *buf, uint32_t buf_size) {
    // We encode spr_star[] with our simple RLE:
    // non-zero COUNT byte followed by one pixel = run of COUNT identical pixels
    // zero byte (0x00) followed by N byte followed by N literal pixels = literal run
    const uint8_t *src = spr_star;
    const uint32_t total = SPRITE_STAR_W * SPRITE_STAR_H;
    uint32_t out = 0;
    uint32_t i = 0;

    while (i < total && out + 4 < buf_size) {
        uint8_t val = src[i];
        // Count the run length
        uint8_t run = 1;
        while (run < 255 && i + run < total && src[i + run] == val) {
            run++;
        }
        if (run >= 2) {
            // Emit a RUN token: [count][pixel]
            buf[out++] = run;
            buf[out++] = val;
            i += run;
        } else {
            // Count literals until a run of ≥2 starts or buffer ends
            uint8_t lit = 0;
            uint32_t lit_start = i;
            while (lit < 255 && i + lit < total) {
                uint32_t j = i + lit;
                if (j + 1 < total && src[j] == src[j+1] && (j + 2 >= total || src[j+1] == src[j+2])) {
                    break; // a run of ≥2 is starting — break off literals here
                }
                lit++;
            }
            if (lit == 0) lit = 1; // always emit at least one
            buf[out++] = 0x00;
            buf[out++] = lit;
            for (uint8_t k = 0; k < lit; k++) {
                buf[out++] = src[lit_start + k];
            }
            i += lit;
        }
    }
    return out;
}
