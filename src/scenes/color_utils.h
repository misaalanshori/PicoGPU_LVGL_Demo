#pragma once
// color_utils.h — RGB332 / RGB565 color helpers and curated palette
// All inline, no dependencies.

#include <stdint.h>

// =============================================================================
// Color packing helpers
// =============================================================================

// Pack an 8-bit-per-channel color into RGB332 (RRRGGGBB).
// Pass r,g,b in [0,255].
static inline uint8_t rgb332(uint8_t r, uint8_t g, uint8_t b) {
    return (uint8_t)(((r >> 5) << 5) | ((g >> 5) << 2) | (b >> 6));
}

// Pack an 8-bit-per-channel color into RGB565 little-endian.
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((uint16_t)(r >> 3) << 11) |
                      ((uint16_t)(g >> 2) << 5)  |
                       (uint16_t)(b >> 3));
}

// Linear interpolate between two uint8 values, t in [0.0, 1.0].
static inline uint8_t lerp_u8(uint8_t a, uint8_t b, float t) {
    return (uint8_t)((float)a + t * ((float)b - (float)a));
}

// =============================================================================
// Curated 8bpp RGB332 palette — 16 entries
// =============================================================================
// Indices are used throughout scenes for consistent colour language.
#define COL_BLACK       rgb332(  0,   0,   0)
#define COL_WHITE       rgb332(255, 255, 255)
#define COL_RED         rgb332(220,  40,  40)
#define COL_GREEN       rgb332( 40, 200,  60)
#define COL_BLUE        rgb332( 40,  80, 220)
#define COL_CYAN        rgb332(  0, 200, 220)
#define COL_MAGENTA     rgb332(220,   0, 220)   // NOTE: also chroma key!
#define COL_YELLOW      rgb332(240, 210,   0)
#define COL_ORANGE      rgb332(240, 120,   0)
#define COL_PURPLE      rgb332(140,   0, 200)
#define COL_PINK        rgb332(240, 100, 180)
#define COL_TEAL        rgb332(  0, 160, 140)
#define COL_GRAY_DARK   rgb332( 50,  50,  50)
#define COL_GRAY_MID    rgb332(120, 120, 120)
#define COL_GRAY_LIGHT  rgb332(190, 190, 190)
#define COL_NAVY        rgb332( 20,  20, 120)

// Chroma key transparent colour (magenta in whichever bpp)
#define COL_TRANSPARENT_8BPP   COL_MAGENTA
#define COL_TRANSPARENT_16BPP  0xF81Fu   // RGB565 magenta

// =============================================================================
// RGB565 palette (for 16bpp scenes)
// =============================================================================
#define COL565_BLACK    0x0000u
#define COL565_WHITE    0xFFFFu
#define COL565_RED      0xF800u
#define COL565_GREEN    0x07E0u
#define COL565_BLUE     0x001Fu
#define COL565_CYAN     0x07FFu
#define COL565_MAGENTA  0xF81Fu
#define COL565_YELLOW   0xFFE0u
#define COL565_ORANGE   0xFC00u
