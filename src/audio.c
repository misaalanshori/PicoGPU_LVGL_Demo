/* Music, noise and short sounds. Everything is computed in a task of its own, so that
 * a slow picture does not interrupt it. */
#include "audio.h"
#include "melody.h"
#include "platform.h"
#include "settings.h"

#include <math.h>
#include <stdint.h>

#define RATE 48000
#define TONE 6000 /* amplitude at full volume */

static int16_t sine[256];
static volatile sfx_t wanted_sfx;
static volatile uint32_t sfx_number; /* counts sfx_play() */

static uint32_t noise(void) {
    static uint32_t seed = 0x12345678;
    seed = seed * 1103515245u + 12345u;
    return seed >> 16;
}

static uint32_t step_for(uint32_t hz) { return (uint32_t)(((uint64_t)hz << 32) / RATE); }

/*---------------------------------------------------------------------------
 * Sounds: a few tones one after another
 *--------------------------------------------------------------------------*/
typedef struct { uint16_t hz, ms; } tone_t;
static const tone_t sounds[SFX_COUNT][6] = {
    [SFX_MOVE]  = { { 1046, 18 } },
    [SFX_OPEN]  = { { 784, 45 }, { 1175, 70 } },
    [SFX_BACK]  = { { 784, 45 }, { 523, 70 } },
    [SFX_POINT] = { { 880, 80 }, { 1046, 110 } },
    [SFX_FLAP]  = { { 200, 16 }, { 280, 16 }, { 360, 16 }, { 440, 16 }, { 520, 16 } },
    [SFX_CRASH] = { { 150, 60 }, { 115, 60 }, { 80, 60 }, { 45, 90 } },
    [SFX_DONE]  = { { 880, 120 }, { 0, 60 }, { 880, 120 }, { 0, 60 }, { 1175, 260 } },
};

void sfx_play(sfx_t sound) {
    wanted_sfx = sound;
    sfx_number = sfx_number + 1;
}

/* false: nothing is playing */
static bool next_sfx(int32_t *sample) {
    static uint32_t seen, phase, left, total;
    static const tone_t *tone, *end;
    if (sfx_number != seen) {
        seen = sfx_number;
        tone = sounds[wanted_sfx];
        end  = tone + 6;
        left = total = tone->ms * (RATE / 1000);
    }
    while (tone && left == 0) {
        if (++tone == end || tone->ms == 0) { tone = NULL; break; }
        left = total = tone->ms * (RATE / 1000);
    }
    if (!tone) return false;
    /* 2 ms in and out, otherwise each tone starts and ends with a click */
    const uint32_t edge = RATE / 500, in = total - left, near = in < left ? in : left;
    *sample = tone->hz ? sine[phase >> 24] * (int32_t)(near < edge ? near : edge) / (int32_t)edge : 0;
    phase += step_for(tone->hz);
    left--;
    return true;
}

/*---------------------------------------------------------------------------
 * Music
 *--------------------------------------------------------------------------*/
static int32_t next_tetris(void) {
    static uint32_t phase, left; /* samples of this note */
    static int note = -1;
    if (left == 0) {
        note = (note + 1) % (int)KOROBEINIKI_LENGTH;
        left = korobeiniki[note].duration * (RATE / 60);
    }
    left--;
    const uint32_t hz = korobeiniki[note].freq;
    if (hz == 0) return 0;
    phase += step_for(hz);
    return sine[phase >> 24];
}

/* Brown noise below 76 Hz, and drops */
static int32_t next_rain(void) {
    static float wash, drop;
    wash = 0.99f * wash + 0.15f * (float)(int16_t)noise() * (4000.0f / 32768.0f);
    drop *= 0.92f;
    if (noise() % 1000 < 3) drop = (float)(int16_t)noise() * (4000.0f / 32768.0f);
    return (int32_t)(wash + drop);
}

static void fill(void) {
    static int32_t gain; /* follows the volume slowly, 16.16 */
    for (int wanted = platform_audio_wanted(); wanted > 0;) {
        int16_t samples[240];
        const int count = wanted < 240 ? wanted : 240;
        const int32_t target = settings.volume * settings.volume * (65536 / 10000);
        for (int i = 0; i < count; i++) {
            int32_t s;
            if (!next_sfx(&s)) {
                switch (settings.music) {
                    case MUSIC_TETRIS: s = next_tetris(); break;
                    case MUSIC_RAIN:   s = next_rain(); break;
                    case MUSIC_NOISE:  s = (int16_t)noise() * 4000 / 32768; break;
                    default:           s = 0; break;
                }
            }
            gain += (target - gain) / 256;
            s = (int32_t)(((int64_t)s * gain) >> 15); /* full volume: twice as loud as before */
            samples[i] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
        }
        platform_audio_write(samples, count);
        wanted -= count;
    }
}

void audio_start(void) {
    for (int i = 0; i < 256; i++) sine[i] = (int16_t)(sinf((float)i * 6.2831853f / 256.0f) * TONE);
    platform_audio_start(fill);
}
