#include "audio.h"

#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { RATE = 44100, STEPS_PER_BAR = 16, MAX_STEPS = 16 * STEPS_PER_BAR };

/* ---- tunes ----
 * The lead is written as NOTE:LENGTH ("-" is a rest). The bass line and
 * arpeggio are generated from one chord per bar. All original. */

typedef struct {
    const char *lead, *chords;
    int bpm;
    int unit;       /* sixteenths per length unit in the lead */
    bool driving;   /* busy game-style accompaniment, or a gentle one */
} Tune;

static const Tune TUNES[] = {
    [MUSIC_MENU] = {
        .bpm = 92, .unit = 2, .driving = false,
        .chords = "F Dm Bb C F Am Bb C",
        .lead =
            "A4:3 C5:1 E5:2 C5:2   D5:3 C5:1 A4:4 "
            "D5:2 F5:2 E5:1 D5:1 A4:2   G4:3 A4:1 Bb4:2 -:2 "
            "A4:3 C5:1 F5:2 E5:2   G5:3 E5:1 C5:4 "
            "D5:1 E5:1 F5:2 D5:2 Bb4:2   C5:2 E5:2 G4:3 -:1",
    },
    [MUSIC_GAME] = {
        .bpm = 132, .unit = 1, .driving = true,
        .chords = "Gm Gm F C Gm Gm F C Eb F Gm Bb Eb F D D",
        .lead =
            "G4:3 Bb4:3 D5:2 C5:3 Bb4:3 G4:2   F4:3 G4:3 Bb4:2 G4:4 -:4 "
            "A4:3 C5:3 F5:2 E5:3 C5:3 A4:2   G4:3 C5:3 E5:2 D5:4 -:4 "
            "G4:3 Bb4:3 D5:2 F5:3 D5:3 Bb4:2   G5:3 F5:3 D5:2 C5:4 Bb4:4 "
            "A4:2 A4:1 C5:3 F5:2 A5:3 F5:3 C5:2   E5:3 D5:3 C5:2 G4:4 -:4 "
            "Bb4:6 G4:2 Eb5:6 D5:2   C5:6 A4:2 F5:8 "
            "D5:6 Bb4:2 G5:6 F5:2   D5:4 F5:4 Bb5:8 "
            "G5:6 Eb5:2 Bb4:4 Eb5:4   A5:6 F5:2 C5:4 F5:4 "
            "F#5:3 D5:3 A4:2 F#5:3 A5:3 D5:2   D5:2 -:2 D5:2 -:2 C5:2 Bb4:2 A4:2 F#4:2",
    },
};

typedef struct { int root, third; } Chord;  /* bass MIDI note; 3 = minor, 4 = major */

typedef struct {
    int steps;
    int note[MAX_STEPS], len[MAX_STEPS];  /* lead notes by the step they start on */
    Chord chord[MAX_STEPS / STEPS_PER_BAR];
} Score16;

static Score16 compiled[3];

static int parse_pitch(const char **p)
{
    static const int SEMITONE[] = {9, 11, 0, 2, 4, 5, 7};  /* A..G */
    int n = SEMITONE[*(*p)++ - 'A'];
    if (**p == '#') { n++; (*p)++; }
    else if (**p == 'b') { n--; (*p)++; }
    return n;
}

static void compile(const Tune *t, Score16 *out)
{
    memset(out, 0, sizeof *out);
    int bars = 0, step = 0;
    for (const char *p = t->chords; *p && bars < MAX_STEPS / STEPS_PER_BAR; bars++) {
        int pc = (parse_pitch(&p) + 12) % 12;
        out->chord[bars] = (Chord){pc < 7 ? 48 + pc : 36 + pc, *p == 'm' ? 3 : 4};
        p += *p == 'm';
        p += strspn(p, " ");
    }
    out->steps = bars * STEPS_PER_BAR;
    for (const char *p = t->lead; *p && step < out->steps;) {
        int note = 0;
        if (*p == '-')
            p++;
        else {
            note = parse_pitch(&p);
            note += 12 * (*p++ - '0' + 1);
        }
        p++;  /* ':' */
        int len = (*p++ - '0') * t->unit;
        out->note[step] = note;
        out->len[step] = len;
        step += len;
        p += strspn(p, " ");
    }
    SDL_assert(step == out->steps);
}

/* ---- synthesis ---- */

typedef struct {
    float phase, freq, slide;   /* slide: Hz per sample */
    float volume, duty;         /* duty 0 = triangle, otherwise square */
    int age, length;            /* in samples */
} Voice;

static float voice_sample(Voice *v)
{
    if (v->age >= v->length)
        return 0;
    float wave = v->duty > 0 ? (v->phase < v->duty ? 1.f : -1.f)
                             : 4.f * fabsf(v->phase - 0.5f) - 1.f;
    /* short fades at both ends avoid clicks; a slow decay shapes the note */
    float env = 1.f - 0.6f * (float)v->age / (float)v->length;
    env *= fminf(1.f, fminf((float)v->age / 100.f, (float)(v->length - v->age) / 300.f));
    v->phase += v->freq / RATE;
    v->phase -= floorf(v->phase);
    v->freq += v->slide;
    v->age++;
    return wave * env * v->volume;
}

static void voice_start(Voice *v, float f0, float f1, int length, float volume, float duty)
{
    *v = (Voice){.freq = f0, .slide = (f1 - f0) / (float)length, .volume = volume,
                 .duty = duty, .length = length};
}

static void voice_note(Voice *v, int midi, int length, float volume, float duty)
{
    float f = 440.f * powf(2.f, (float)(midi - 69) / 12.f);
    voice_start(v, f, f, length, volume, duty);
}

/* ---- sound effects: a few tones one after another ---- */

typedef struct { float f0, f1; int ms; } Tone;
typedef struct { float volume, duty; Tone tone[6]; } Effect;

static const struct { unsigned event; Effect fx; } EFFECTS[] = {
    {EV_MOVE,      {.10f, .25f, {{330, 330, 25}}}},
    {EV_ROTATE,    {.10f, .25f, {{440, 620, 45}}}},
    {EV_LOCK,      {.35f, .0f,  {{190, 80, 90}}}},
    {EV_CLEAR,     {.16f, .5f,  {{587, 587, 60}, {784, 784, 60}, {988, 988, 120}}}},
    {EV_CLEAR4,    {.18f, .5f,  {{523, 523, 60}, {698, 698, 60}, {880, 880, 60},
                                 {1047, 1047, 60}, {1397, 1397, 90}, {1397, 1760, 260}}}},
    {EV_LEVEL_UP,  {.14f, .125f, {{440, 880, 130}, {554, 1108, 130}, {659, 1318, 200}}}},
    {EV_GAME_OVER, {.18f, .5f,  {{392, 370, 180}, {330, 311, 180}, {277, 262, 180}, {196, 98, 600}}}},
};
enum { NUM_EFFECTS = sizeof EFFECTS / sizeof *EFFECTS };

static struct { Voice voice; int tone; bool playing; } effect[NUM_EFFECTS];

static float effects_sample(void)
{
    float sum = 0;
    for (int i = 0; i < NUM_EFFECTS; i++) {
        if (!effect[i].playing)
            continue;
        if (effect[i].voice.age >= effect[i].voice.length) {
            const Effect *fx = &EFFECTS[i].fx;
            int n = effect[i].tone++;
            if (n >= 6 || fx->tone[n].ms == 0) {
                effect[i].playing = false;
                continue;
            }
            const Tone *t = &fx->tone[n];
            voice_start(&effect[i].voice, t->f0, t->f1, t->ms * RATE / 1000, fx->volume, fx->duty);
        }
        sum += voice_sample(&effect[i].voice);
    }
    return sum;
}

/* ---- sequencer ---- */

static struct {
    Music tune;         /* keeps its place while paused */
    bool playing;
    float volume;
    int step, samples_left;
    Voice lead, arp, bass;
} seq;

static void play_step(void)
{
    const Tune *t = &TUNES[seq.tune];
    const Score16 *s = &compiled[seq.tune];
    int step_len = RATE * 60 / (t->bpm * 4);
    int at = seq.step % STEPS_PER_BAR;
    const Chord *c = &s->chord[seq.step / STEPS_PER_BAR];

    if (s->note[seq.step])
        voice_note(&seq.lead, s->note[seq.step], s->len[seq.step] * step_len * 9 / 10, .20f, .5f);

    const int arp[] = {0, c->third, 7, 12};
    if (t->driving) {
        static const int OCTAVE[] = {0, 0, 12, 0, 0, 12, 0, 12};
        voice_note(&seq.arp, c->root + 12 + arp[at % 4], step_len * 3 / 4, .06f, .125f);
        if (at % 2 == 0)
            voice_note(&seq.bass, c->root + OCTAVE[at / 2], step_len * 8 / 5, .34f, 0);
    } else {
        static const int ORDER[] = {0, 1, 2, 3, 2, 1, 2, 1};
        if (at % 2 == 0)
            voice_note(&seq.arp, c->root + 12 + arp[ORDER[at / 2]], step_len * 2, .07f, .25f);
        if (at % 8 == 0)
            voice_note(&seq.bass, c->root + (at ? 7 : 0), step_len * 8, .34f, 0);
    }
    seq.samples_left = step_len;
    seq.step = (seq.step + 1) % s->steps;
}

void audio_render(float *out, int samples)
{
    for (int i = 0; i < samples; i++) {
        float x = effects_sample();
        if (seq.playing) {
            if (seq.samples_left-- <= 0)
                play_step();
            x += seq.volume * (voice_sample(&seq.lead) + voice_sample(&seq.arp) + voice_sample(&seq.bass));
        }
        out[i] = fmaxf(-1.f, fminf(1.f, x));
    }
}

/* ---- device ---- */

static SDL_AudioDeviceID device;

static void callback(void *user, Uint8 *stream, int len)
{
    (void)user;
    audio_render((float *)(void *)stream, len / (int)sizeof(float));
}

bool audio_open(void)
{
    compile(&TUNES[MUSIC_MENU], &compiled[MUSIC_MENU]);
    compile(&TUNES[MUSIC_GAME], &compiled[MUSIC_GAME]);
    SDL_AudioSpec want = {.freq = RATE, .format = AUDIO_F32SYS, .channels = 1,
                          .samples = 1024, .callback = callback};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
        device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!device) {
        fprintf(stderr, "block-game: no sound (%s)\n", SDL_GetError());
        return false;
    }
    SDL_PauseAudioDevice(device, 0);
    return true;
}

void audio_close(void)
{
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
}

void audio_music(Music m, int volume)
{
    if (!device)
        return;
    SDL_LockAudioDevice(device);
    seq.playing = m != MUSIC_NONE;
    seq.volume = (float)volume / 10.f;
    if (seq.playing && m != seq.tune) {
        seq.tune = m;
        seq.step = seq.samples_left = 0;
        seq.lead.length = seq.arp.length = seq.bass.length = 0;
    }
    SDL_UnlockAudioDevice(device);
}

void audio_events(unsigned events)
{
    if (!device || !events)
        return;
    SDL_LockAudioDevice(device);
    for (int i = 0; i < NUM_EFFECTS; i++) {
        if (events & EFFECTS[i].event) {
            effect[i].playing = true;
            effect[i].tone = 0;
            effect[i].voice.length = 0;
        }
    }
    SDL_UnlockAudioDevice(device);
}
