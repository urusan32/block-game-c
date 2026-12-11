/* Chiptune music and sound effects, synthesized in code. */
#ifndef AUDIO_H
#define AUDIO_H

#include "app.h"

bool audio_open(void);   /* false if there is no sound device; other calls are then no-ops */
void audio_close(void);
void audio_music(Music m, int volume);  /* MUSIC_NONE pauses; volume is 0-10 */
void audio_events(unsigned events);     /* play effects for EV_* bits */

/* Fill a mono buffer. Called by the sound device; public so it can be checked offline. */
void audio_render(float *out, int samples);

#endif
