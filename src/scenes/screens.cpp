// screens.cpp — an app that goes through all resolutions of PicoGPU. In each it shows a
// landscape at sunset, computed for just these pixels and colors.
//
// Left and right: another resolution. Up and down: other colors.

#include "scenes.h"
#include "apps/apps.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

namespace {

// ---------------------------------------------------------------------------
// The resolutions, from many colors to many pixels
// ---------------------------------------------------------------------------
struct Signal { uint8_t profile; uint16_t w, h; uint8_t hz; };
const Signal signals[] = {
    { GPU_PROFILE_320x240_16BPP, 640, 480, 60 },     { GPU_PROFILE_320x180_16BPP, 1280, 720, 60 },
    { GPU_PROFILE_424x240_16BPP, 848, 480, 60 },     { GPU_PROFILE_400x300_16BPP, 800, 600, 60 },
    { GPU_PROFILE_480x270_16BPP, 1920, 1080, 30 },   { GPU_PROFILE_512x384_16BPP, 1024, 768, 60 },
    { GPU_PROFILE_640x360_16BPP, 1280, 720, 60 },
    { GPU_PROFILE_320x240_DOUBLE, 640, 480, 60 },    { GPU_PROFILE_320x180_DOUBLE, 1280, 720, 60 },
    { GPU_PROFILE_400x300_DOUBLE, 800, 600, 60 },    { GPU_PROFILE_512x384_DOUBLE, 1024, 768, 60 },
    { GPU_PROFILE_640x360_SINGLE, 1280, 720, 60 },   { GPU_PROFILE_640x360_DOUBLE, 1280, 720, 60 },
    { GPU_PROFILE_640x480_SINGLE, 640, 480, 60 },    { GPU_PROFILE_848x480_SINGLE, 848, 480, 60 },
    { GPU_PROFILE_640x480_4BPP, 640, 480, 60 },      { GPU_PROFILE_800x600_4BPP, 800, 600, 60 },
    { GPU_PROFILE_1024x768_4BPP, 1024, 768, 60 },    { GPU_PROFILE_1280x720_4BPP, 1280, 720, 60 },
    { GPU_PROFILE_1024x768_2BPP, 1024, 768, 60 },    { GPU_PROFILE_1280x720_2BPP, 1280, 720, 60 },
    { GPU_PROFILE_1280x720_2BPP_DOUBLE, 1280, 720, 60 }, { GPU_PROFILE_1600x900_2BPP, 1600, 900, 60 },
    { GPU_PROFILE_1680x1050_2BPP, 1680, 1050, 60 },
    { GPU_PROFILE_1280x720_1BPP, 1280, 720, 60 },    { GPU_PROFILE_1920x1080_1BPP_30HZ, 1920, 1080, 30 },
    { GPU_PROFILE_1920x1080_1BPP, 1920, 1080, 60 },  { GPU_PROFILE_2560x1440_1BPP, 2560, 1440, 30 },
};
const int SIGNALS = sizeof signals / sizeof signals[0];

struct Colors { uint8_t bits, format; const char *name; };
const Colors all_colors[] = {
    { 16, GPU_PIXEL_FORMAT_RGB565, "65,536 colors" },
    {  8, GPU_PIXEL_FORMAT_INDEX8, "256 colors, chosen" }, { 8, GPU_PIXEL_FORMAT_RGB332, "256 colors, RGB332" }, { 8, GPU_PIXEL_FORMAT_MONO8, "256 greys" },
    {  4, GPU_PIXEL_FORMAT_INDEX4, "16 colors, chosen" },  { 4, GPU_PIXEL_FORMAT_RGB121, "16 colors, RGB121" },  { 4, GPU_PIXEL_FORMAT_MONO4, "16 greys" },
    {  2, GPU_PIXEL_FORMAT_INDEX2, "4 colors, chosen" },   { 2, GPU_PIXEL_FORMAT_MONO2, "4 greys" },
    {  1, GPU_PIXEL_FORMAT_MONO1, "Black and white" },     { 1, GPU_PIXEL_FORMAT_INDEX1, "2 colors, chosen" },
};
const int COLORS = sizeof all_colors / sizeof all_colors[0];

int s_signal = 0, s_colors = 0;     // stay chosen when the app is closed
bool s_open, waiting;
gpu_profile_info_t info;            // of the current one

// ---------------------------------------------------------------------------
// The landscape. u and v: 0 to 1 across and down the picture.
// ---------------------------------------------------------------------------
struct Rgb { float r, g, b; };
Rgb mix(const Rgb &a, const Rgb &b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
float clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

const float HORIZON = 0.70f, SUN_U = 0.64f, SUN_V = 0.50f, SUN_R = 0.055f;
const int RIDGES = 3;

float noise(int seed, float x) {    // smooth, 0 to 1
    const int i = (int)floorf(x);
    const float f = x - i, s = f * f * (3 - 2 * f);
    auto at = [seed](int n) { uint32_t h = (uint32_t)(n * 374761393 + seed * 668265263); h = (h ^ h >> 13) * 1274126177u; return (float)((h ^ h >> 16) & 0xFFFF) / 65535.0f; };
    return at(i) + (at(i + 1) - at(i)) * s;
}
float ridge(int k, float u) {       // where its top is, as v
    static const float base[RIDGES] = { 0.60f, 0.655f, 0.70f }, height[RIDGES] = { 0.17f, 0.12f, 0.07f }, width[RIDGES] = { 3.1f, 4.7f, 7.0f };
    const float x = u * width[k] + 5;
    const float n = noise(k, x) * 0.6f + noise(k + 7, x * 2.3f) * 0.25f + noise(k + 13, x * 6.1f) * 0.1f + noise(k + 19, x * 17) * 0.05f;
    return base[k] - height[k] * (n - 0.25f);
}
Rgb sky(float v) {
    static const Rgb top = { 14, 16, 58 }, middle = { 112, 44, 116 }, low = { 246, 120, 62 }, edge = { 255, 206, 120 };
    const float t = clamp01(v / HORIZON);
    return t < 0.45f ? mix(top, middle, t / 0.45f) : t < 0.8f ? mix(middle, low, (t - 0.45f) / 0.35f) : mix(low, edge, (t - 0.8f) / 0.2f);
}

// What a row and a column have in common is computed once
struct Row { bool water; float v, shift, depth; Rgb sky; };
Row row_at(float v) {
    Row r;
    r.water = v > HORIZON;
    r.depth = r.water ? (v - HORIZON) / (1 - HORIZON) : 0;
    r.v     = r.water ? HORIZON - (v - HORIZON) * 1.6f : v;      // the mirrored sky
    r.shift = r.water ? sinf(v * 420 / (0.3f + r.depth)) * 0.012f * r.depth : 0;
    r.sky   = sky(r.v);
    return r;
}
float clouds(const Row &row, float x) {     // smooth enough to compute it only here and there
    const float n = noise(31, x * 5 + row.v * 9) * noise(37, row.v * 42 + x * 2);
    return clamp01((n - 0.42f) * 2.2f) * clamp01(row.v * 2.4f) * 0.55f;
}
Rgb landscape(const Row &row, float u, float aspect, const float *ridges, float cloud, float grain) {
    Rgb c = row.sky;
    const float x = u + row.shift, dx = (x - SUN_U) * aspect, dy = row.v - SUN_V, d2 = dx * dx + dy * dy;
    int k = RIDGES - 1;
    while (k >= 0 && row.v < ridges[k]) k--;
    if (k < 0) {
        const float glow = 0.012f / (0.012f + d2);
        c = mix(c, { 255, 214, 130 }, glow * 0.75f);
        if (d2 < SUN_R * SUN_R) c = { 255, 244, 205 };
        else if (!row.water && row.v < 0.38f && grain > 0.9992f - (0.38f - row.v) * 0.002f) c = mix(c, { 255, 255, 255 }, 0.9f);  // stars
        if (cloud > 0) c = mix(c, { 255, 160, 120 }, cloud);
    } else {
        static const Rgb hill[RIDGES] = { { 112, 60, 104 }, { 66, 38, 78 }, { 26, 20, 44 } };
        const float below = clamp01((row.v - ridges[k]) * 9);
        c = mix(hill[k], mix(hill[k], { 255, 150, 90 }, 0.28f), below * (RIDGES - 1 - k) * 0.5f);
    }
    if (row.water) {
        c = mix(c, { 12, 18, 52 }, 0.30f + 0.35f * row.depth);
        // the sun's path, in pieces
        const float away = fabsf(dx) / (0.03f + 0.10f * row.depth);
        if (away < 1 && noise(53, u * 90 + row.depth * 300) > 0.35f + 0.55f * away) c = mix(c, { 255, 220, 140 }, 0.85f * (1 - away * 0.6f));
    }
    return c;
}

// ---------------------------------------------------------------------------
// The colors that a screen has
// ---------------------------------------------------------------------------
struct Work {
    uint16_t palette[256];          // RGB565
    uint8_t  r[256], g[256], b[256];
    uint8_t  nearest[4096], known[512];  // for 4 bits per channel
};
Work *work;
int colors;                         // in the palette, 0: RGB565
bool greys;

uint16_t rgb565(int r, int g, int b) { return (uint16_t)((r * 31 + 127) / 255 << 11 | (g * 63 + 127) / 255 << 5 | (b * 31 + 127) / 255); }

int find(int r, int g, int b) {
    int best = 0, least = 1 << 30;
    for (int i = 0; i < colors; i++) {
        const int dr = r - work->r[i], dg = g - work->g[i], db = b - work->b[i], far = 3 * dr * dr + 6 * dg * dg + db * db;
        if (far < least) { least = far; best = i; }
    }
    return best;
}
int number_of(int r, int g, int b) {
    const int at = r >> 4 << 8 | g >> 4 << 4 | b >> 4;
    if (!(work->known[at >> 3] & 1 << (at & 7))) {
        work->known[at >> 3] |= (uint8_t)(1 << (at & 7));
        work->nearest[at] = (uint8_t)find((r & 0xF0) | 8, (g & 0xF0) | 8, (b & 0xF0) | 8);
    }
    return work->nearest[at];
}

// The best colors for the picture: they start apart from each other and move to the
// middle of what is closest to them (k-means). Black and white stay, for the text.
void choose_colors(float aspect) {
    const int SAMPLES = 1500, fixed = colors > 2 ? 2 : 0;
    uint8_t (*const sample)[3] = (uint8_t (*)[3])malloc(SAMPLES * (3 + sizeof(int)));
    int *const far = sample ? (int *)(void *)(sample + SAMPLES) : nullptr;  // from the closest color so far
    if (colors <= 2 || !sample) {   // amber on dark blue
        static const uint8_t two[2][3] = { { 0, 0, 64 }, { 255, 182, 64 } };
        for (int i = 0; i < colors && i < 2; i++) { work->r[i] = two[i][0]; work->g[i] = two[i][1]; work->b[i] = two[i][2]; }
        free(sample);
        return;
    }
    for (int i = 0; i < SAMPLES; i++) {
        const float u = (float)(i * 379 % SAMPLES) / SAMPLES, v = (float)i / SAMPLES;
        float ridges[RIDGES];
        const Row row = row_at(v);
        for (int k = 0; k < RIDGES; k++) ridges[k] = ridge(k, u + row.shift);
        const Rgb c = landscape(row, u, aspect, ridges, clouds(row, u + row.shift), 0);
        sample[i][0] = (uint8_t)c.r; sample[i][1] = (uint8_t)c.g; sample[i][2] = (uint8_t)c.b;
    }
    const int wanted = colors;
    work->r[0] = work->g[0] = work->b[0] = 0;
    work->r[1] = work->g[1] = work->b[1] = 255;
    for (int i = 0; i < SAMPLES; i++) far[i] = 1 << 30;
    for (colors = 1; colors <= wanted; colors++) {      // the next is the sample that is farthest from all
        const int k = colors - 1;
        int which = 0;
        for (int i = 0; i < SAMPLES; i++) {
            const int dr = sample[i][0] - work->r[k], dg = sample[i][1] - work->g[k], db = sample[i][2] - work->b[k], d = 3 * dr * dr + 6 * dg * dg + db * db;
            if (d < far[i]) far[i] = d;
            if (far[i] > far[which]) which = i;
        }
        if (colors < fixed || colors == wanted) continue;
        work->r[colors] = sample[which][0]; work->g[colors] = sample[which][1]; work->b[colors] = sample[which][2];
    }
    colors = wanted;
    static uint32_t sum[256][4];
    for (int round = 0; round < (colors > 32 ? 2 : 8); round++) {
        memset(sum, 0, sizeof sum);
        for (int i = 0; i < SAMPLES; i++) {
            uint32_t *const s = sum[find(sample[i][0], sample[i][1], sample[i][2])];
            for (int q = 0; q < 3; q++) s[q] += sample[i][q];
            s[3]++;
        }
        for (int i = fixed; i < colors; i++) if (sum[i][3]) {
            work->r[i] = (uint8_t)(sum[i][0] / sum[i][3]); work->g[i] = (uint8_t)(sum[i][1] / sum[i][3]); work->b[i] = (uint8_t)(sum[i][2] / sum[i][3]);
        }
    }
    free(sample);
}

void prepare_colors(const Colors &c, float aspect) {
    memset(work->known, 0, sizeof work->known);
    colors = c.bits == 16 ? 0 : 1 << c.bits;
    greys  = (c.format & 15) == 1;
    for (int i = 0; i < colors; i++) {
        const int v = i * 255 / (colors - 1);
        if (greys) { work->r[i] = work->g[i] = work->b[i] = (uint8_t)v; }
        else if (c.bits == 8) { work->r[i] = (uint8_t)((i >> 5) << 5); work->g[i] = (uint8_t)((i >> 2 & 7) << 5); work->b[i] = (uint8_t)((i & 3) << 6); }
        else { work->r[i] = (uint8_t)((i >> 3) * 255); work->g[i] = (uint8_t)((i >> 1 & 3) * 85); work->b[i] = (uint8_t)((i & 1) * 255); }
    }
    if ((c.format & 15) != 2) return;
    choose_colors(aspect);
    for (int i = 0; i < colors; i++) work->palette[i] = rgb565(work->r[i], work->g[i], work->b[i]);
    gpu_set_palette(0, work->palette, (uint16_t)colors);
}

// ---------------------------------------------------------------------------
// Drawing, some rows at a time. Both cores compute the landscape, a row each. What
// rounding a pixel loses goes to its neighbors (Floyd and Steinberg).
// ---------------------------------------------------------------------------
const int BAND = 8;
float   *ridges;                    // RIDGES for each column
int16_t *error_here, *error_next;   // 3 per column, 1/16 of a level
uint8_t *shaded[2];                 // rows of the landscape, 3 bytes per pixel, or 1 for greys
uint8_t *band;                      // BAND rows as they are sent
int      drawn;                     // rows
bool     drawing;

void release(void) {
    drawing = false;
    free(ridges); free(error_here); free(error_next); free(band); free(work); free(shaded[0]);
    shaded[0] = shaded[1] = nullptr;
    ridges = nullptr; error_here = error_next = nullptr; band = nullptr; work = nullptr;
}

void show_caption(void) {
    const Signal &s = signals[s_signal];
    const Colors &c = all_colors[s_colors];
    const int scale = info.height / 240 > 0 ? info.height / 240 : 1;
    const uint16_t black = colors == 0 ? 0 : (uint16_t)find(0, 0, 0), white = colors == 0 ? 0xFFFF : (uint16_t)find(255, 255, 255);
    char size[24], more[64];
    snprintf(size, sizeof size, "%d x %d", info.width, info.height);
    if (s.w != info.width) snprintf(more, sizeof more, "%s, at %dx%d, %d Hz", c.name, s.w, s.h, s.hz);
    else snprintf(more, sizeof more, "%s, %d Hz", c.name, s.hz);
    const int letter = 8 * scale, h = 40 * scale, wide = (int)strlen(more) * letter, big = (int)strlen(size) * 2 * letter;
    const int w = (wide > big ? wide : big) + 12 * scale, x = 8 * scale, y = info.height - h - 8 * scale;
    gpu_rect_rounded_filled((int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (uint8_t)(4 * scale), black);
    gpu_rect_rounded((int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, (uint8_t)(4 * scale), 1, white);
    gpu_render_text((int16_t)(x + 6 * scale), (int16_t)(y + 6 * scale), 0, white, (uint8_t)(2 * scale), size);
    gpu_render_text((int16_t)(x + 6 * scale), (int16_t)(y + 27 * scale), 0, white, (uint8_t)scale, more);
    // Each pixel alone, to see that they arrive
    for (int py = 0; py < 12; py++) for (int px = py & 1; px < 12; px += 2) gpu_set_pixel((int16_t)(info.width - 16 + px), (int16_t)(info.height - 16 + py), white);
}

bool start(void) {
    const Signal &s = signals[s_signal];
    release();
    gpu_profile_info(s.profile, &info);
    while (all_colors[s_colors].bits != info.bits) s_colors = (s_colors + 1) % COLORS;
    const Colors &c = all_colors[s_colors];
    debug_log("screen %dx%d, format 0x%02x, %dx%d at %d Hz", info.width, info.height, c.format, s.w, s.h, s.hz);
    if (gpu_get_profile() != s.profile) scene_profile(s.profile, false);
    gpu_set_pixel_format(c.format);
    if (gpu_get_status() != GPU_ERR_OK) {      // no memory for a palette and sound
        gpu_audio_config(0, 0);
        gpu_set_pixel_format(c.format);
    }
    gpu_set_dither_mode(0);
    gpu_set_blend_mode(0);
    gpu_enable_transparency(false);
    const int w = info.width;
    work       = (Work *)malloc(sizeof(Work));
    ridges     = (float *)malloc(sizeof(float) * RIDGES * w);
    error_here = (int16_t *)calloc((size_t)(w + 2) * 3, 2);
    error_next = (int16_t *)calloc((size_t)(w + 2) * 3, 2);
    shaded[0]  = (uint8_t *)malloc((size_t)w * 6);
    shaded[1]  = shaded[0] ? shaded[0] + w * 3 : nullptr;
    band       = (uint8_t *)malloc((size_t)w * BAND * (info.bits == 16 ? 2 : 1));
    if (!work || !ridges || !error_here || !error_next || !band || !shaded[0]) {
        debug_log("ERROR: no memory for a picture of %d columns", w);
        release();
        return false;
    }
    prepare_colors(c, (float)info.width / info.height * (info.width * s.h == info.height * s.w ? 1.0f : (float)s.w * info.height / (s.h * info.width)));
    for (int x = 0; x < w; x++) for (int k = 0; k < RIDGES; k++) ridges[x * RIDGES + k] = ridge(k, (x + 0.5f) / w);
    drawn   = 0;
    drawing = true;
    gpu_fill_screen(colors ? (uint16_t)find(0, 0, 0) : 0);
    show_caption();
    if (info.buffers == 2) gpu_swap_buffers();  // the next one shows the picture when it is done
    gpu_batch_flush();
    return true;
}

void shade(int part) {              // row drawn + part
    const int w = info.width, y = drawn + part, STEP = 16;
    if (y >= info.height) return;
    const float aspect = (float)w / info.height;
    const Row row = row_at((y + 0.5f) / info.height);
    const int shift = (int)(row.shift * w);
    uint32_t random = (uint32_t)y * 2654435761u + 1;
    uint8_t *out = shaded[part];
    float cloud = 0, cloud_step = 0, next_cloud = clouds(row, row.shift);
    for (int x = 0; x < w; x++, cloud += cloud_step) {
        if (x % STEP == 0) {
            cloud      = next_cloud;
            next_cloud = clouds(row, (float)(x + STEP) / w + row.shift);
            cloud_step = (next_cloud - cloud) / STEP;
        }
        random ^= random << 13; random ^= random >> 17; random ^= random << 5;
        const int from = x + shift < 0 ? 0 : x + shift >= w ? w - 1 : x + shift;
        const Rgb c = landscape(row, (x + 0.5f) / w, aspect, ridges + from * RIDGES, cloud, (float)(random >> 8) * (1 / 16777216.0f));
        if (greys) { *out++ = (uint8_t)(0.299f * c.r + 0.587f * c.g + 0.114f * c.b); continue; }
        out[0] = (uint8_t)c.r; out[1] = (uint8_t)c.g; out[2] = (uint8_t)c.b;
        out += 3;
    }
}

int limit(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

void diffuse(const uint8_t *in, uint8_t *out) {
    const int w = info.width, channels = greys ? 1 : 3;
    int16_t *here = error_here + 3, *next = error_next + 3;
    memset(error_next, 0, sizeof(int16_t) * 3 * (size_t)(w + 2));
    if (greys) {
        const int top = colors - 1;
        for (int x = 0; x < w; x++, here++, next++) {
            const int v = limit(*in++ + (*here >> 4)), k = (v * top + 127) / 255, e = v - k * 255 / top;
            *out++ = (uint8_t)k;
            here[1]  = (int16_t)(here[1] + e * 7);
            next[-1] = (int16_t)(next[-1] + e * 3);
            next[0]  = (int16_t)(next[0] + e * 5);
            next[1]  = (int16_t)(next[1] + e);
        }
    } else {
        for (int x = 0; x < w; x++, in += 3, here += 3, next += 3) {
            const int v[3] = { limit(in[0] + (here[0] >> 4)), limit(in[1] + (here[1] >> 4)), limit(in[2] + (here[2] >> 4)) };
            int shown[3];
            if (colors == 0) {
                const int r = v[0] >> 3, g = v[1] >> 2, b = v[2] >> 3;
                ((uint16_t *)out)[x] = (uint16_t)(r << 11 | g << 5 | b);
                shown[0] = r << 3; shown[1] = g << 2; shown[2] = b << 3;
            } else {
                const int k = number_of(v[0], v[1], v[2]);
                out[x] = (uint8_t)k;
                shown[0] = work->r[k]; shown[1] = work->g[k]; shown[2] = work->b[k];
            }
            for (int q = 0; q < channels; q++) {
                const int e = v[q] - shown[q];
                here[3 + q]  = (int16_t)(here[3 + q] + e * 7);
                next[q - 3]  = (int16_t)(next[q - 3] + e * 3);
                next[q]      = (int16_t)(next[q] + e * 5);
                next[3 + q]  = (int16_t)(next[3 + q] + e);
            }
        }
    }
    int16_t *const t = error_here; error_here = error_next; error_next = t;
}

void draw_band(void) {
    static uint8_t piece[4080];
    const int bytes = info.bits == 16 ? 2 : 1, w = info.width;
    const int first = drawn, rows = info.height - drawn < BAND ? info.height - drawn : BAND;
    for (int y = 0; y < rows; y += 2, drawn += 2) {
        platform_both(shade);
        for (int part = 0; part < 2 && y + part < rows; part++) diffuse(shaded[part], band + (y + part) * w * bytes);
    }
    drawn = first;
    platform_gpu_lock();            // not before: the sound needs the GPU too
    for (int x = 0; x < w; x += 255) {
        const int wide = w - x < 255 ? w - x : 255;
        for (int y = 0; y < rows; y++) memcpy(piece + y * wide * bytes, band + (y * w + x) * bytes, (size_t)(wide * bytes));
        gpu_blit_sprite((int16_t)x, (int16_t)drawn, (uint8_t)wide, (uint8_t)rows, GPU_BLIT_RAW, piece, (uint32_t)(wide * rows * bytes));
    }
    drawn += rows;
    const bool done = drawn >= info.height;
    if (done) {
        show_caption();
        if (info.buffers == 2) gpu_swap_buffers();
    }
    gpu_batch_flush();
    platform_gpu_unlock();
    if (!done) return;
    release();
    debug_log("screen done");
}

void change(int signal, int color) {
    if (signal) {
        s_signal = (s_signal + signal + SIGNALS) % SIGNALS;
        gpu_profile_info(signals[s_signal].profile, &info);
    }
    if (color) {
        const int before = s_colors;
        do s_colors = (s_colors + color + COLORS) % COLORS; while (all_colors[s_colors].bits != info.bits);
        if (s_colors == before) return;
    }
    drawing = false;
    waiting = true;     // screens_tick() starts it: whoever clicks fast skips some
}

} // namespace

void screens_open(const app_t *) {
    platform_gpu_take();
    s_open = waiting = true;
}

void screens_close(void) {
    if (!s_open) return;
    s_open = false;
    release();
    platform_gpu_give_back();
}

void screens_tick(void) {
    if (waiting) {
        waiting = false;
        platform_gpu_lock();
        start();
        platform_gpu_unlock();
    }
    if (drawing) draw_band();
}

bool screens_key(app_key_t key) {
    switch (key) {
        case KEY_CLICK: case KEY_RIGHT: case KEY_OK: change(1, 0); return true;
        case KEY_LEFT: change(-1, 0); return true;
        case KEY_UP:   change(0, -1); return true;
        case KEY_DOWN: change(0, 1); return true;
        default: return false;
    }
}
