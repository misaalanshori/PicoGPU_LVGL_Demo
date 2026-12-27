// overlay.cpp — the status bar of the demos, and their log.

#include "scenes.h"
#include <stdio.h>
#include <stdarg.h>

static uint16_t dbg_render_ms     = 0;
static uint8_t  dbg_ring_peak_pct = 0;
static uint8_t  dbg_missed_frames = 0;
static uint32_t dbg_frame_count   = 0;
static uint32_t dbg_vram_used     = 0;
static uint32_t dbg_vram_free     = 0;
static uint8_t  dbg_error_count   = 0;   // since the program started
static uint8_t  dbg_last_error    = 0;

static const char *error_name(uint8_t err) {
    switch (err) {
        case 0x00: return "OK";
        case 0x01: return "UNKNOWN_OP";
        case 0x02: return "CRC_FAIL";
        case 0x03: return "INV_PARAM";
        case 0x04: return "VRAM_FULL";
        case 0x05: return "NOT_INIT";
        case 0x06: return "VM_UNAVAIL";
        case 0x07: return "OOM";
        case 0x08: return "FT_UNAVAIL";
        case 0x09: return "CLIP_OVF";
        case 0x0A: return "CLIP_UDF";
        case 0x0B: return "VRAM_NFD";
        case 0x0C: return "DL_ACTIVE";
        case 0x0D: return "NO_DL";
        case 0x0E: return "VM_FAULT";
        case 0x0F: return "BUSY";
        case 0x10: return "FRAME_!OPEN";
        case 0xFF: return "INTERNAL";
        default:   return "???";
    }
}

// =============================================================================
// debug_overlay_begin_frame
// =============================================================================
void debug_overlay_begin_frame(uint8_t scene_idx) {
    // Read frame stats
    gpu_get_frame_stats(&dbg_render_ms, &dbg_ring_peak_pct,
                        &dbg_missed_frames, &dbg_frame_count);

    // Read VRAM
    dbg_vram_used = gpu_get_vram_used();
    dbg_vram_free = gpu_get_vram_free();

    // Drain events and count errors
    gpu_event_record_t evts[16];
    uint8_t n = gpu_get_events(evts, 16);

    // Rate-limit overflow log: print at most once per second to avoid flooding serial.
    static uint32_t s_last_overflow_log_ms = 0;
    uint32_t now_ms = (uint32_t)millis();
    uint32_t overflow_count = 0;

    for (uint8_t i = 0; i < n; i++) {
        if (evts[i].event_type == GPU_EVT_ERROR) {
            dbg_error_count++;
            dbg_last_error = (uint8_t)evts[i].payload;
            debug_log("[GPU ERR] %s (0x%02X), command 0x%02X, in scene %u", error_name(dbg_last_error), dbg_last_error,
                      GPU_EVT_ERROR_OPCODE(evts[i].payload), scene_idx);
        } else if (evts[i].event_type == GPU_EVT_VRAM_NEARLY_FULL) {
            debug_log("[WARN] VRAM nearly full: %lu bytes free", (unsigned long)evts[i].payload);
        } else if (evts[i].event_type == GPU_EVT_BUFFER_OVERFLOW) {
            overflow_count += evts[i].payload;
        }
        // GPU_EVT_FRAME_COMPLETE and other events are silently consumed
    }

    // Print overflow summary at most once per second
    if (overflow_count > 0 && (now_ms - s_last_overflow_log_ms) >= 1000) {
        debug_log("[WARN] Event ring overflowed, %lu events lost",
                  (unsigned long)overflow_count);
        s_last_overflow_log_ms = now_ms;
    }
}

// =============================================================================
// debug_overlay_draw — status bar at the bottom of the screen
// =============================================================================
static int16_t s_disp_w   = DISP_W;
static int16_t s_disp_h   = DISP_H;
static bool    s_disp_565 = false;
static bool    s_still    = false;

void debug_overlay_set_display(int16_t w, int16_t h, bool rgb565_mode, bool still_picture) {
    s_disp_w   = w;
    s_disp_h   = h;
    s_disp_565 = rgb565_mode;
    s_still    = still_picture;
}

// Overlay colours are RGB332 constants; widen them for 16bpp profiles.
static uint16_t overlay_color(uint8_t c) {
    if (!s_disp_565) return c;
    return rgb565((uint8_t)((c >> 5) * 255 / 7), (uint8_t)(((c >> 2) & 7) * 255 / 7),
                  (uint8_t)((c & 3) * 85));
}

void debug_overlay_draw(const char *instead) {
    // Two frames in a row, one for each buffer
    static uint32_t s_last_ms = 0;
    static int      s_frames = 0;
    if (s_still && ++s_frames > 2) {
        if (millis() - s_last_ms < 500) return;
        s_frames = 1;
    }
    if (s_frames < 2) s_last_ms = millis();

    const int16_t y = s_disp_h - DISP_STATUS_BAR_H;

    // Background bar — dark translucent strip
    gpu_rect_filled(0, y, s_disp_w, DISP_STATUS_BAR_H, overlay_color(COL_GRAY_DARK));

    // Build the text string
    char buf[80];
    uint32_t vram_kb_used = dbg_vram_used / 1024;
    uint32_t vram_kb_free = dbg_vram_free / 1024;
    uint16_t fps = (dbg_render_ms > 0) ? (1000u / dbg_render_ms) : 0;

    snprintf(buf, sizeof(buf),
             "F:%lu FPS:%u RNG:%u%% VRAM:%luK/%luK ERR:%u",
             (unsigned long)dbg_frame_count,
             fps,
             dbg_ring_peak_pct,
             (unsigned long)vram_kb_used,
             (unsigned long)(vram_kb_used + vram_kb_free),
             dbg_error_count);

    uint8_t text_col = (dbg_error_count > 0) ? COL_RED : COL_WHITE;
    if (instead) {
        snprintf(buf, sizeof(buf), "%s", instead);
        text_col = COL_YELLOW;
    }
    gpu_render_text(2, y + 2, 0, overlay_color(text_col), 1, buf);
}

// =============================================================================
// debug_log
// =============================================================================
void debug_log(const char *fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    printf("[lab] %s\r\n", buf);
}

// =============================================================================
// debug_log_gpu_error
// =============================================================================
void debug_log_gpu_error(const char *context, uint8_t err) {
    debug_log("%s -> GPU status: %s (0x%02X)", context, error_name(err), err);
}
