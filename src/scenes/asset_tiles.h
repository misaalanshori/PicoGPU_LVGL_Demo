#pragma once
// asset_tiles.h — Inline tileset and tilemap data for the tile engine demo.
// 8 tiles, each 16×16 px, 8bpp RGB332. Tilemap is 20×15 tiles.

#include <stdint.h>
#include "color_utils.h"

#define TILE_W          16
#define TILE_H          16
#define TILE_COUNT       8
#define TILE_BYTES      (TILE_W * TILE_H)
#define TILESET_BYTES   (TILE_COUNT * TILE_BYTES)

// Tilemap dimensions in tiles
#define TMAP_COLS   20
#define TMAP_ROWS   15
#define TMAP_BYTES  (TMAP_COLS * TMAP_ROWS)

// Pixel shorthand (local only)
#define _K  COL_BLACK
#define _W  COL_WHITE
#define _G  COL_GREEN
#define _B  COL_BLUE
#define _R  COL_RED
#define _Y  COL_YELLOW
#define _C  COL_CYAN
#define _O  COL_ORANGE
#define _D  COL_GRAY_DARK
#define _M  COL_GRAY_MID
#define _L  COL_GRAY_LIGHT
#define _T  COL_TEAL
#define _N  COL_NAVY
#define _P  COL_PURPLE

// Tile 0 — Black void
#define TILE0_ROW _K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K,_K

// Tile 1 — Grass (green + highlights)
#define TILE1_ROW _G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G,_G

// Tile 2 — Stone wall (grey checkerboard)
#define TILE2_ROW_A _M,_M,_M,_M,_D,_D,_M,_M,_M,_M,_D,_D,_M,_M,_M,_M
#define TILE2_ROW_B _D,_D,_M,_M,_M,_M,_D,_D,_M,_M,_M,_M,_D,_D,_M,_M

// Tile 3 — Water (blue)
#define TILE3_ROW_A _B,_B,_B,_C,_C,_B,_B,_B,_B,_B,_C,_C,_B,_B,_B,_B
#define TILE3_ROW_B _C,_B,_B,_B,_B,_B,_C,_B,_B,_B,_B,_B,_C,_B,_B,_B

// Tile 4 — Sand (yellow)
#define TILE4_ROW _Y,_Y,_Y,_O,_Y,_Y,_Y,_Y,_Y,_Y,_O,_Y,_Y,_Y,_Y,_Y

// Tile 5 — Lava (red/orange)
#define TILE5_ROW_A _R,_R,_O,_R,_R,_R,_O,_R,_R,_R,_R,_O,_R,_R,_O,_R
#define TILE5_ROW_B _O,_R,_R,_R,_O,_R,_R,_R,_O,_R,_R,_R,_R,_O,_R,_R

// Tile 6 — Ice (light blue/white)
#define TILE6_ROW_A _W,_W,_C,_W,_W,_W,_C,_W,_W,_W,_W,_C,_W,_W,_C,_W
#define TILE6_ROW_B _W,_C,_W,_W,_C,_W,_W,_W,_C,_W,_W,_W,_W,_C,_W,_W

// Tile 7 — Purple crystal
#define TILE7_ROW_A _P,_P,_L,_P,_P,_P,_L,_P,_P,_P,_L,_P,_P,_P,_L,_P
#define TILE7_ROW_B _L,_P,_P,_L,_P,_P,_P,_L,_P,_P,_P,_L,_P,_P,_P,_L

static const uint8_t tileset[TILESET_BYTES] = {
    // Tile 0 — void
    TILE0_ROW,TILE0_ROW,TILE0_ROW,TILE0_ROW,
    TILE0_ROW,TILE0_ROW,TILE0_ROW,TILE0_ROW,
    TILE0_ROW,TILE0_ROW,TILE0_ROW,TILE0_ROW,
    TILE0_ROW,TILE0_ROW,TILE0_ROW,TILE0_ROW,
    // Tile 1 — grass
    TILE1_ROW,TILE1_ROW,TILE1_ROW,TILE1_ROW,
    TILE1_ROW,TILE1_ROW,TILE1_ROW,TILE1_ROW,
    TILE1_ROW,TILE1_ROW,TILE1_ROW,TILE1_ROW,
    TILE1_ROW,TILE1_ROW,TILE1_ROW,TILE1_ROW,
    // Tile 2 — stone
    TILE2_ROW_A,TILE2_ROW_B,TILE2_ROW_A,TILE2_ROW_B,
    TILE2_ROW_A,TILE2_ROW_B,TILE2_ROW_A,TILE2_ROW_B,
    TILE2_ROW_A,TILE2_ROW_B,TILE2_ROW_A,TILE2_ROW_B,
    TILE2_ROW_A,TILE2_ROW_B,TILE2_ROW_A,TILE2_ROW_B,
    // Tile 3 — water
    TILE3_ROW_A,TILE3_ROW_B,TILE3_ROW_A,TILE3_ROW_B,
    TILE3_ROW_A,TILE3_ROW_B,TILE3_ROW_A,TILE3_ROW_B,
    TILE3_ROW_A,TILE3_ROW_B,TILE3_ROW_A,TILE3_ROW_B,
    TILE3_ROW_A,TILE3_ROW_B,TILE3_ROW_A,TILE3_ROW_B,
    // Tile 4 — sand
    TILE4_ROW,TILE4_ROW,TILE4_ROW,TILE4_ROW,
    TILE4_ROW,TILE4_ROW,TILE4_ROW,TILE4_ROW,
    TILE4_ROW,TILE4_ROW,TILE4_ROW,TILE4_ROW,
    TILE4_ROW,TILE4_ROW,TILE4_ROW,TILE4_ROW,
    // Tile 5 — lava
    TILE5_ROW_A,TILE5_ROW_B,TILE5_ROW_A,TILE5_ROW_B,
    TILE5_ROW_A,TILE5_ROW_B,TILE5_ROW_A,TILE5_ROW_B,
    TILE5_ROW_A,TILE5_ROW_B,TILE5_ROW_A,TILE5_ROW_B,
    TILE5_ROW_A,TILE5_ROW_B,TILE5_ROW_A,TILE5_ROW_B,
    // Tile 6 — ice
    TILE6_ROW_A,TILE6_ROW_B,TILE6_ROW_A,TILE6_ROW_B,
    TILE6_ROW_A,TILE6_ROW_B,TILE6_ROW_A,TILE6_ROW_B,
    TILE6_ROW_A,TILE6_ROW_B,TILE6_ROW_A,TILE6_ROW_B,
    TILE6_ROW_A,TILE6_ROW_B,TILE6_ROW_A,TILE6_ROW_B,
    // Tile 7 — crystal
    TILE7_ROW_A,TILE7_ROW_B,TILE7_ROW_A,TILE7_ROW_B,
    TILE7_ROW_A,TILE7_ROW_B,TILE7_ROW_A,TILE7_ROW_B,
    TILE7_ROW_A,TILE7_ROW_B,TILE7_ROW_A,TILE7_ROW_B,
    TILE7_ROW_A,TILE7_ROW_B,TILE7_ROW_A,TILE7_ROW_B,
};

// Tilemap: 20 columns × 15 rows
// 0=void, 1=grass, 2=stone, 3=water, 4=sand, 5=lava, 6=ice, 7=crystal
static const uint8_t tilemap[TMAP_BYTES] = {
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    2,1,1,1,1,1,1,1,1,2,3,3,3,3,3,3,1,1,1,2,
    2,1,1,1,1,7,1,1,1,2,3,3,3,3,3,3,1,7,1,2,
    2,1,1,2,2,2,2,1,1,2,3,3,3,3,3,3,1,1,1,2,
    2,1,1,2,4,4,2,1,1,2,2,2,2,2,2,3,1,1,1,2,
    2,1,1,2,4,4,2,1,1,1,1,1,1,2,3,3,1,1,1,2,
    2,1,1,2,2,2,2,1,1,1,1,1,1,2,3,3,1,1,1,2,
    2,1,1,1,1,1,1,1,5,5,5,1,1,2,3,3,6,6,1,2,
    2,1,1,1,1,1,1,1,5,5,5,1,1,2,3,3,6,6,1,2,
    2,1,7,1,1,1,1,1,5,5,5,1,1,2,2,2,2,2,2,2,
    2,1,1,1,4,4,4,4,4,4,4,1,1,1,1,1,1,1,1,2,
    2,1,1,1,4,4,4,4,4,4,4,1,1,1,1,1,1,7,1,2,
    2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,
    2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
};

// Undefine local shorthands
#undef _K
#undef _W
#undef _G
#undef _B
#undef _R
#undef _Y
#undef _C
#undef _O
#undef _D
#undef _M
#undef _L
#undef _T
#undef _N
#undef _P
#undef TILE0_ROW
#undef TILE1_ROW
#undef TILE2_ROW_A
#undef TILE2_ROW_B
#undef TILE3_ROW_A
#undef TILE3_ROW_B
#undef TILE4_ROW
#undef TILE5_ROW_A
#undef TILE5_ROW_B
#undef TILE6_ROW_A
#undef TILE6_ROW_B
#undef TILE7_ROW_A
#undef TILE7_ROW_B
