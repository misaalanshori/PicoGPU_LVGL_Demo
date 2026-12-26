#ifndef AUDIO_H
#define AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { SFX_NONE, SFX_MOVE, SFX_OPEN, SFX_BACK, SFX_POINT, SFX_FLAP, SFX_CRASH, SFX_DONE, SFX_COUNT } sfx_t;

void audio_start(void);
void sfx_play(sfx_t sound);  /* over the music */

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_H */
