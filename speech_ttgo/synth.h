/* Formant speech synthesizer (Klatt style), hardware independent. */
#ifndef SYNTH_H
#define SYNTH_H

#define FS 16000
#define FRAME 80            /* 5 ms */

typedef void (*sink_fn)(int sample);   /* signed, about +/-2000 */

typedef struct {
    int pitch;      /* Hz */
    int speed;      /* percent, 100 = normal */
    int size;       /* formant scale percent, >100 = smaller head */
    int whisper;
} voice_t;

extern voice_t voice;

/* Parse a line of phonemes. Returns number of samples it will produce,
 * or -1 with *bad pointing at the unknown word. */
int synth_prepare(const char *line, const char **bad);
void synth_run(sink_fn out);
const char *synth_names(int i);       /* NULL past the end */

#endif
