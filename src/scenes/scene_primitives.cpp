// scene_primitives.cpp — Scene 4: Primitives Gallery.
// Tests every DRAW_PRIMITIVE sub-opcode:
//   SET_PIXEL, LINE, LINE_DASHED, RECT, RECT_FILLED, RECT_ROUNDED, RECT_ROUNDED_FILLED,
//   CIRCLE, CIRCLE_FILLED, ELLIPSE, ELLIPSE_FILLED, ARC, TRIANGLE, TRIANGLE_FILLED,
//   POLYGON_FILLED, FLOOD_FILL.
// Each primitive gets a labelled cell in a grid. Animation pulses colors.

#include "scenes.h"
#include <math.h>
#include <stdio.h>

static uint32_t g_tick = 0;

void scene_primitives_init(void) {
    debug_log("=== SCENE 4: PRIMITIVES GALLERY ===");
    g_tick = 0;
}

// Draw a titled cell with a surrounding box.
static void cell_begin(int16_t x, int16_t y, int16_t w, int16_t h,
                        const char *label, uint8_t border_col) {
    gpu_rect(x, y, w, h, 1, border_col);
    gpu_render_text(x + 2, y + 2, 0, COL_WHITE, 1, label);
}

void scene_primitives_update(void) {
    g_tick++;
    float t  = (float)(millis() % 3000) / 3000.0f;
    float p  = sinf(t * 2.0f * 3.14159f) * 0.5f + 0.5f;   // 0..1 pulse
    uint8_t pulse_r = lerp_u8(80,  220, p);
    uint8_t pulse_g = lerp_u8(200, 80,  p);
    uint8_t pulse_b = lerp_u8(60,  200, p);
    uint8_t pcol = rgb332(pulse_r, pulse_g, pulse_b);

    gpu_fill_screen(COL_BLACK);
    gpu_render_text(2, 2, 0, COL_CYAN, 1, "Primitives Gallery");

    // Grid: 4 columns x 4 rows, each cell 78x52 px (with 2px gap)
    const int16_t CW = 78, CH = 52, GAP = 2;
    const int16_t START_Y = 14;

    // ---- Row 0 ----
    // Cell (0,0): SET_PIXEL scatter
    { int16_t cx=GAP, cy=START_Y;
      cell_begin(cx, cy, CW, CH, "PIXEL", COL_GRAY_MID);
      for (int i = 0; i < 60; i++) {
          int16_t px = cx + 4 + (int16_t)((i * 97 + g_tick) % (CW - 8));
          int16_t py = cy + 12 + (int16_t)((i * 53 + g_tick) % (CH - 16));
          uint8_t c = rgb332((uint8_t)(i*4), (uint8_t)(255 - i*4), (uint8_t)(i*2+50));
          gpu_set_pixel(px, py, c);
      }
    }
    // Cell (1,0): LINE
    { int16_t cx=CW+GAP*2, cy=START_Y;
      cell_begin(cx, cy, CW, CH, "LINE", COL_GRAY_MID);
      for (int i = 0; i < 8; i++) {
          float a = (float)i / 8.0f * 3.14159f + t * 3.14159f;
          int16_t x1 = cx + CW/2 + (int16_t)(cosf(a) * 28);
          int16_t y1 = cy + CH/2 + (int16_t)(sinf(a) * 18);
          int16_t x2 = cx + CW/2 - (int16_t)(cosf(a) * 28);
          int16_t y2 = cy + CH/2 - (int16_t)(sinf(a) * 18);
          uint8_t c = rgb332((uint8_t)(i*30), 200, (uint8_t)(255-i*30));
          gpu_line(x1, y1, x2, y2, 1, c);
      }
    }
    // Cell (2,0): LINE_DASHED
    { int16_t cx=(CW+GAP)*2+GAP, cy=START_Y;
      cell_begin(cx, cy, CW, CH, "DASHED", COL_GRAY_MID);
      for (int i = 0; i < 5; i++) {
          int16_t ly = cy + 14 + i * 8;
          gpu_line_dashed(cx+4, ly, cx+CW-4, ly, (uint8_t)(4+i), (uint8_t)(2+i), pcol);
      }
    }
    // Cell (3,0): RECT
    { int16_t cx=(CW+GAP)*3+GAP, cy=START_Y;
      cell_begin(cx, cy, CW, CH, "RECT", COL_GRAY_MID);
      for (int i = 0; i < 4; i++) {
          int16_t m = i * 6;
          uint8_t c = rgb332((uint8_t)(200 - i*40), (uint8_t)(50 + i*40), 120);
          gpu_rect(cx+4+m, cy+14+m, CW-8-m*2, CH-18-m*2, 1+(uint8_t)i, c);
      }
    }

    // ---- Row 1 ----
    // Cell (0,1): RECT_FILLED
    { int16_t cx=GAP, cy=START_Y+CH+GAP;
      cell_begin(cx, cy, CW, CH, "RECTFILL", COL_GRAY_MID);
      int16_t fw = (int16_t)(p * (CW - 10));
      gpu_rect_filled(cx+5, cy+14, fw, CH-18, pcol);
    }
    // Cell (1,1): RECT_ROUNDED
    { int16_t cx=CW+GAP*2, cy=START_Y+CH+GAP;
      cell_begin(cx, cy, CW, CH, "RNDRECT", COL_GRAY_MID);
      uint8_t rad = (uint8_t)(4 + (uint8_t)(p * 10));
      gpu_rect_rounded(cx+6, cy+14, CW-12, CH-18, rad, 2, pcol);
    }
    // Cell (2,1): RECT_ROUNDED_FILLED
    { int16_t cx=(CW+GAP)*2+GAP, cy=START_Y+CH+GAP;
      cell_begin(cx, cy, CW, CH, "RNDFILL", COL_GRAY_MID);
      gpu_rect_rounded_filled(cx+6, cy+14, CW-12, CH-18, 8, pcol);
    }
    // Cell (3,1): CIRCLE + CIRCLE_FILLED
    { int16_t cx=(CW+GAP)*3+GAP, cy=START_Y+CH+GAP;
      cell_begin(cx, cy, CW, CH, "CIRCLE", COL_GRAY_MID);
      int16_t r = (int16_t)(5 + p * 8);
      gpu_circle(cx+CW/2, cy+CH/2+5, r+5, 2, COL_CYAN);
      gpu_circle_filled(cx+CW/2, cy+CH/2+5, r, pcol);
    }

    // ---- Row 2 ----
    // Cell (0,2): ELLIPSE + ELLIPSE_FILLED
    { int16_t cx=GAP, cy=START_Y+(CH+GAP)*2;
      cell_begin(cx, cy, CW, CH, "ELLIPSE", COL_GRAY_MID);
      int16_t rx = (int16_t)(20 + p * 12), ry = (int16_t)(8 + (1.0f-p) * 8);
      gpu_ellipse(cx+CW/2, cy+CH/2+5, rx+4, ry+2, 1, COL_TEAL);
      gpu_ellipse_filled(cx+CW/2, cy+CH/2+5, rx, ry, pcol);
    }
    // Cell (1,2): ARC
    { int16_t cx=CW+GAP*2, cy=START_Y+(CH+GAP)*2;
      cell_begin(cx, cy, CW, CH, "ARC", COL_GRAY_MID);
      int16_t arc_end = (int16_t)(t * 360.0f);
      gpu_arc(cx+CW/2, cy+CH/2+5, 18, 0, arc_end, 3, COL_YELLOW);
      gpu_arc(cx+CW/2, cy+CH/2+5, 12, arc_end, 360, 2, COL_ORANGE);
    }
    // Cell (2,2): TRIANGLE + TRIANGLE_FILLED
    { int16_t cx=(CW+GAP)*2+GAP, cy=START_Y+(CH+GAP)*2;
      cell_begin(cx, cy, CW, CH, "TRIANGLE", COL_GRAY_MID);
      int16_t mid_x = cx + CW/2, mid_y = cy + CH/2 + 5;
      float ang = t * 2.0f * 3.14159f;
      int16_t x0=mid_x+(int16_t)(cosf(ang)*20),     y0=mid_y+(int16_t)(sinf(ang)*14);
      int16_t x1=mid_x+(int16_t)(cosf(ang+2.094f)*20), y1=mid_y+(int16_t)(sinf(ang+2.094f)*14);
      int16_t x2=mid_x+(int16_t)(cosf(ang+4.189f)*20), y2=mid_y+(int16_t)(sinf(ang+4.189f)*14);
      gpu_triangle_filled(x0, y0, x1, y1, x2, y2, pcol);
      gpu_triangle(x0-3, y0-2, x1-3, y1-2, x2-3, y2-2, COL_WHITE);
    }
    // Cell (3,2): POLYGON_FILLED
    { int16_t cx=(CW+GAP)*3+GAP, cy=START_Y+(CH+GAP)*2;
      cell_begin(cx, cy, CW, CH, "POLYGON", COL_GRAY_MID);
      const uint8_t N = 6;
      int16_t xs[N], ys[N];
      float base_ang = t * 2.0f * 3.14159f;
      int16_t mid_x = cx+CW/2, mid_y = cy+CH/2 + 5;
      for (int i = 0; i < N; i++) {
          float a = base_ang + (float)i * (2.0f * 3.14159f / N);
          int16_t r2 = (i & 1) ? 16 : 26;
          xs[i] = mid_x + (int16_t)(cosf(a) * r2);
          ys[i] = mid_y + (int16_t)(sinf(a) * r2 * 0.7f);
      }
      gpu_polygon_filled(N, xs, ys, pcol);
    }

    // ---- Row 3 ----
    // Cell (0,3): FLOOD_FILL demo (static — draw once then flood fill)
    { int16_t cx=GAP, cy=START_Y+(CH+GAP)*3;
      cell_begin(cx, cy, CW, CH, "FLDFILL", COL_GRAY_MID);
      // Draw a closed shape
      gpu_rect(cx+10, cy+16, 40, 26, 2, COL_CYAN);
      // Flood fill the interior — seed point inside rect
      gpu_flood_fill(cx+30, cy+28, pcol);
    }
    // Cell (1,3): Thick LINE
    { int16_t cx=CW+GAP*2, cy=START_Y+(CH+GAP)*3;
      cell_begin(cx, cy, CW, CH, "THICK", COL_GRAY_MID);
      uint8_t thick = (uint8_t)(1 + (uint8_t)(p * 5));
      gpu_line(cx+6, cy+16, cx+CW-6, cy+CH-8, thick, pcol);
      gpu_line(cx+6, cy+CH-8, cx+CW-6, cy+16, (uint8_t)(thick/2+1), COL_CYAN);
      char thk[12]; snprintf(thk, sizeof(thk), "w=%u", thick);
      gpu_render_text(cx+2, cy+CH-14, 0, COL_WHITE, 1, thk);
    }
    // Remaining cells: labels for info
    { int16_t cx=(CW+GAP)*2+GAP, cy=START_Y+(CH+GAP)*3;
      cell_begin(cx, cy, CW, CH, "SRAM FREE", COL_GRAY_MID);
      char buf[20];
      snprintf(buf, sizeof(buf), "%luK", (unsigned long)(gpu_get_sram_free()/1024));
      gpu_render_text(cx+4, cy+20, 0, COL_GREEN, 2, buf);
    }
    { int16_t cx=(CW+GAP)*3+GAP, cy=START_Y+(CH+GAP)*3;
      cell_begin(cx, cy, CW, CH, "STATUS", COL_GRAY_MID);
      uint8_t st = gpu_get_status();
      uint8_t col = (st == 0) ? COL_GREEN : COL_RED;
      char buf[20]; snprintf(buf, sizeof(buf), "0x%02X", st);
      gpu_render_text(cx+4, cy+20, 0, col, 2, buf);
    }
}

void scene_primitives_exit(void) {}
