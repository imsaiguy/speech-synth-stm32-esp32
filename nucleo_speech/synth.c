/* Formant speech synthesizer (Klatt style).
 *
 * voice pulses + aspiration noise -> nasal zero/pole -> F1..F5 in series
 * frication noise -> two band-pass filters + bypass, added in parallel
 */
#include <math.h>
#include <string.h>
#include <ctype.h>
#include "synth.h"

#define PI 3.14159265f
#define OUT_GAIN 2.0f

voice_t voice = { 110, 100, 100, 0 };

enum { VOWEL, SONOR, NASAL, FRIC, STOP, ASPIR, GLOT, PAUSE };

typedef struct {
    const char *name;
    int type;
    short f1, f2, f3;          /* formants, Hz */
    short b1, b2, b3;          /* bandwidths, Hz */
    float av, ah, af;          /* voicing, aspiration, frication 0..1 */
    short nf1, nw1, nf2, nw2;  /* noise bands: centre, width */
    float g2, bypass;          /* second band gain, flat noise gain */
    short ms;                  /* duration (closure for stops) */
    short fz;                  /* nasal zero; 270 = off */
} ph_t;

#define V(n,a,b,c,ms)      {n,VOWEL,a,b,c,60,90,150, 1,0,0, 0,0,0,0, 0,0, ms,270}
#define S(n,a,b,c,av,ms)   {n,SONOR,a,b,c,70,100,160, av,0,0, 0,0,0,0, 0,0, ms,270}
#define N(n,a,b,c,z,ms)    {n,NASAL,a,b,c,100,200,250, 0.6f,0,0, 0,0,0,0, 0,0, ms,z}

static const ph_t table[] = {
    V("IY", 270,2290,3010, 130), V("IH", 390,1990,2550, 90),
    V("EH", 530,1840,2480, 110), V("AE", 660,1720,2410, 150),
    V("AA", 730,1090,2440, 140), V("AH", 640,1190,2390, 100),
    V("AO", 570, 840,2410, 140), V("UH", 440,1020,2240, 90),
    V("UW", 300, 870,2240, 130), V("ER", 490,1350,1690, 140),
    V("AX", 500,1400,2400, 60),
    /* diphthong halves (internal) */
    V("_E", 480,1900,2500, 110), V("_A", 730,1150,2450, 120),
    V("_O", 520, 920,2400, 110), V("_I", 350,2100,2700, 70),
    V("_U", 350, 900,2250, 70),

    S("W",  290, 650,2200, 0.8f, 70), S("Y",  270,2200,3000, 0.8f, 60),
    S("R",  330,1100,1500, 0.8f, 80), S("L",  360,1000,2800, 0.7f, 70),

    N("M",  250,1000,2200,  450, 80), N("N",  250,1500,2600,  700, 75),
    N("NG", 250,2000,2500, 1000, 90),

    /* name type  F1  F2   F3    bw         av    ah af    noise bands           g2  byp   ms  fz */
    {"F", FRIC, 340,1100,2100, 200,150,200, 0,0,0.5f, 7000,3000,1500,1000, 0.1f,0.35f,110,270},
    {"V", FRIC, 220,1100,2100,  90,150,200, 0.6f,0,0.3f, 7000,3000,1500,1000, 0.1f,0.35f, 70,270},
    {"TH",FRIC, 320,1400,2500, 200,150,200, 0,0,0.4f, 6500,2500,1400,800, 0.15f,0.3f,110,270},
    {"DH",FRIC, 270,1400,2500,  90,150,200, 0.7f,0,0.2f, 6500,2500,1400,800, 0.15f,0.3f, 50,270},
    {"S", FRIC, 320,1700,2600, 200,150,200, 0,0,0.8f, 5500,1200,7000,1500, 0.6f,0, 120,270},
    {"Z", FRIC, 240,1700,2600,  90,150,200, 0.5f,0,0.5f, 5500,1200,7000,1500, 0.6f,0,  85,270},
    {"SH",FRIC, 300,1800,2500, 200,150,200, 0,0,0.8f, 2600,800,3800,1500, 0.6f,0, 125,270},
    {"ZH",FRIC, 250,1800,2500,  90,150,200, 0.5f,0,0.5f, 2600,800,3800,1500, 0.6f,0,  80,270},
    {"HH",ASPIR,500,1500,2500, 200,200,250, 0,0.6f,0, 0,0,0,0, 0,0, 70,270},

    {"P", STOP, 200, 900,2100, 90,120,170, 0,0,0.5f, 900,900,2000,2000, 0.3f,0.3f, 70,270},
    {"B", STOP, 200, 900,2100, 90,120,170, 0.25f,0,0.35f, 900,900,2000,2000, 0.3f,0.3f, 60,270},
    {"T", STOP, 200,1700,2600, 90,120,170, 0,0,0.7f, 4500,2000,6500,2000, 0.7f,0.1f, 60,270},
    {"D", STOP, 200,1700,2600, 90,120,170, 0.25f,0,0.45f, 4000,2000,6000,2000, 0.6f,0.1f, 50,270},
    {"K", STOP, 200,2000,2400, 90,120,170, 0,0,0.8f, 2000,600,3500,1500, 0.2f,0.05f, 70,270},
    {"G", STOP, 200,2000,2400, 90,120,170, 0.25f,0,0.6f, 2000,600,3500,1500, 0.2f,0.05f, 55,270},

    {"Q", GLOT,  500,1400,2400, 90,120,170, 0,0,0, 0,0,0,0, 0,0, 70,270},
    {"_", PAUSE, 500,1400,2400, 90,120,170, 0,0,0, 0,0,0,0, 0,0, 60,270},
};
#define NPH ((int)(sizeof table / sizeof table[0]))

static const struct { const char *name, *a, *b; } diph[] = {
    {"EY","_E","_I"}, {"AY","_A","_I"}, {"OY","_O","_I"},
    {"AW","_A","_U"}, {"OW","_O","_U"},
};

/* one segment of the utterance */
typedef struct {
    float f1,f2,f3,b1,b2,b3,fz, av,ah,af, nf1,nw1,nf2,nw2,g2,bypass;
    float f0;                  /* pitch multiplier at end of segment */
    short frames, ft, at;      /* length, formant and amplitude ramps */
    char creak;
} seg_t;

#define MAXSEG 1000
static seg_t seg[MAXSEG];
static int nseg;

static const ph_t *find(const char *n)
{
    for (int i = 0; i < NPH; i++)
        if (!strcmp(table[i].name, n)) return &table[i];
    return 0;
}

const char *synth_names(int i)
{
    if (i < NPH) {
        if (table[i].name[0] != '_') return table[i].name;
        return "";
    }
    i -= NPH;
    if (i < 5) return diph[i].name;
    if (i == 5) return "CH";
    if (i == 6) return "JH";
    return 0;
}

static seg_t *add(const ph_t *p, int ms, int stress)
{
    static seg_t dummy;
    if (nseg >= MAXSEG) return &dummy;
    seg_t *s = &seg[nseg++];
    memset(s, 0, sizeof *s);
    float k = voice.size / 100.0f;
    s->f1 = p->f1 * k; s->f2 = p->f2 * k; s->f3 = p->f3 * k;
    s->b1 = p->b1; s->b2 = p->b2; s->b3 = p->b3; s->fz = p->fz;
    s->av = p->av; s->ah = p->ah; s->af = 0;
    s->nf1 = p->nf1; s->nw1 = p->nw1; s->nf2 = p->nf2; s->nw2 = p->nw2;
    s->g2 = p->g2; s->bypass = p->bypass;
    s->f0 = stress ? 1.18f : 1.0f;
    if (stress) ms = ms * 13 / 10;
    s->frames = (ms * 100 / voice.speed + 4) / 5;
    if (s->frames < 1) s->frames = 1;
    s->ft = 8;                 /* 40 ms */
    s->at = 3;                 /* 15 ms */
    return s;
}

static void add_phone(const ph_t *p, int stress)
{
    seg_t *s;
    if (p->type == STOP) {
        /* closure (voiced stops keep a low murmur), burst, aspiration */
        s = add(p, p->ms, 0);
        s->av = p->av; s->b1 = 200; s->at = 2; s->ft = 6;
        if (p->av > 0) { s->f2 = 300; s->f3 = 2500; s->b2 = s->b3 = 1000; }
        s = add(p, 10, 0);
        s->af = p->af; s->av = 0; s->at = 1;
        if (p->av == 0) {
            s = add(p, 40, 0);
            s->ah = 0.45f; s->b1 = 250; s->at = 2;
        }
        return;
    }
    s = add(p, p->ms, stress);
    s->af = p->af;
    if (p->type == NASAL) { s->at = 2; s->ft = 4; }
    if (p->type == SONOR) s->ft = 12;
    if (p->type == GLOT) s->at = 1;
}

static void end_phrase(char mark)
{
    /* bend the pitch of the last voiced segments */
    int n = 0;
    for (int i = nseg - 1; i >= 0 && n < 3; i--) {
        if (seg[i].av < 0.5f) continue;
        if (mark == '?') seg[i].f0 = n == 0 ? 1.5f : n == 1 ? 1.15f : 0.95f;
        else if (mark == ',') seg[i].f0 = n == 0 ? 1.12f : 1.0f;
        else seg[i].f0 = n == 0 ? 0.72f : n == 1 ? 0.85f : 0.95f;
        n++;
    }
}

int synth_prepare(const char *line, const char **bad)
{
    static char word[8];
    int creak = 0;
    nseg = 0;
    add(find("_"), 30, 0);

    while (*line) {
        if (*line == ' ' || *line == '\t') { line++; continue; }
        if (strchr(".,?!", *line)) {
            end_phrase(*line);
            add(find("_"), *line == ',' ? 200 : 350, 0);
            line++;
            continue;
        }
        int n = 0, stress = 0;
        while (*line && !strchr(" \t.,?!", *line)) {
            if (n < 6) word[n++] = toupper((unsigned char)*line);
            line++;
        }
        word[n] = 0;
        if (n && isdigit((unsigned char)word[n-1])) {
            stress = word[n-1] == '1';
            word[--n] = 0;
        }

        int first = nseg, done = 0;
        for (int i = 0; i < 5 && !done; i++)
            if (!strcmp(word, diph[i].name)) {
                add_phone(find(diph[i].a), stress);
                add_phone(find(diph[i].b), stress);
                if (nseg > first + 1) seg[nseg-1].ft = 16;   /* slow glide */
                done = 1;
            }
        if (!done && (!strcmp(word, "CH") || !strcmp(word, "JH"))) {
            int v = word[0] == 'J';
            add_phone(find(v ? "D" : "T"), 0);
            add_phone(find(v ? "ZH" : "SH"), 0);
            seg[nseg-1].frames = seg[nseg-1].frames * 2 / 3 + 1;
            done = 1;
        }
        if (!done) {
            const ph_t *p = word[0] == '_' ? 0 : find(word);
            if (!p) { if (bad) *bad = word; return -1; }
            add_phone(p, stress);
            done = 1;
            if (p->type == GLOT) { creak = 1; continue; }
        }
        if (creak && nseg > first) { seg[first].creak = 1; creak = 0; }
    }
    if (nseg && seg[nseg-1].av > 0) end_phrase('.');
    add(find("_"), 80, 0);

    /* HH takes the mouth shape of whatever follows it */
    for (int i = 0; i + 1 < nseg; i++)
        if (seg[i].ah >= 0.55f) {
            seg[i].f1 = seg[i+1].f1; seg[i].f2 = seg[i+1].f2;
            seg[i].f3 = seg[i+1].f3;
        }

    int total = 0;
    for (int i = 0; i < nseg; i++) total += seg[i].frames;
    return total * FRAME;
}

/* ---------- filters ---------- */
typedef struct { float a, b, c, y1, y2; } res_t;
typedef struct { float b0, a1, a2, x1, x2, y1, y2; } bp_t;

static void res_set(res_t *r, float f, float bw)
{
    float c = -expf(-2 * PI * bw / FS);
    float b = 2 * expf(-PI * bw / FS) * cosf(2 * PI * f / FS);
    r->a = 1 - b - c; r->b = b; r->c = c;
}
static inline float res_run(res_t *r, float x)
{
    float y = r->a * x + r->b * r->y1 + r->c * r->y2;
    r->y2 = r->y1; r->y1 = y;
    return y;
}
/* anti-resonator: keeps its input history in y1,y2 */
static inline float zero_run(res_t *r, float x)
{
    float y = (x - r->b * r->y1 - r->c * r->y2) / r->a;
    r->y2 = r->y1; r->y1 = x;
    return y;
}
static void bp_set(bp_t *p, float f, float bw)
{
    if (f < 100) f = 100;
    if (f > 7500) f = 7500;
    float w = 2 * PI * f / FS;
    float al = sinf(w) * (bw < 100 ? 100 : bw) / (2 * f);
    float n = 1 / (1 + al);
    p->b0 = al * n; p->a1 = -2 * cosf(w) * n; p->a2 = (1 - al) * n;
}
static inline float bp_run(bp_t *p, float x)
{
    float y = p->b0 * (x - p->x2) - p->a1 * p->y1 - p->a2 * p->y2;
    p->x2 = p->x1; p->x1 = x; p->y2 = p->y1; p->y1 = y;
    return y;
}

static unsigned rng = 1;
static inline float noise(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (int)rng * (1.0f / 2147483648.0f);
}

/* move v toward target, arriving after 'left' frames */
static inline void ramp(float *v, float target, int left)
{
    if (left > 0) *v += (target - *v) / left;
    else *v = target;
}

void synth_run(sink_fn out)
{
    res_t r1 = {0}, r2 = {0}, r3 = {0}, r4 = {0}, r5 = {0}, np = {0}, nz = {0};
    bp_t n1 = {0}, n2 = {0};
    seg_t cur = seg[0];
    float phase = 0, period = FS / (float)voice.pitch, lastg = 0;
    float av = 0, ah = 0, af = 0;
    int total_frames = 0, frame = 0;
    for (int i = 0; i < nseg; i++) total_frames += seg[i].frames;

    for (int i = 0; i < nseg; i++) {
        const seg_t *t = &seg[i];
        float f0_from = cur.f0 ? cur.f0 : 1.0f;
        for (int k = 0; k < t->frames; k++, frame++) {
            int fl = t->ft - k, al = t->at - k;
            ramp(&cur.f1, t->f1, fl); ramp(&cur.f2, t->f2, fl);
            ramp(&cur.f3, t->f3, fl); ramp(&cur.fz, t->fz, al);
            ramp(&cur.b1, t->b1, al); ramp(&cur.b2, t->b2, al);
            ramp(&cur.b3, t->b3, al);
            ramp(&cur.av, t->av, al); ramp(&cur.ah, t->ah, al);
            ramp(&cur.af, t->af, al);
            /* noise filters switch at once, but hold while noise fades out */
            if (t->nf1 > 0) {
                cur.nf1 = t->nf1; cur.nw1 = t->nw1; cur.nf2 = t->nf2;
                cur.nw2 = t->nw2; cur.g2 = t->g2; cur.bypass = t->bypass;
            }
            cur.f0 = f0_from + (t->f0 - f0_from) * (k + 1) / t->frames;

            res_set(&r1, cur.f1, cur.b1);
            res_set(&r2, cur.f2, cur.b2);
            res_set(&r3, cur.f3, cur.b3);
            res_set(&r4, 3300 * voice.size / 100.0f, 250);
            res_set(&r5, 3750 * voice.size / 100.0f, 300);
            res_set(&np, 270, 100);
            res_set(&nz, cur.fz, 100);
            bp_set(&n1, cur.nf1, cur.nw1);
            bp_set(&n2, cur.nf2, cur.nw2);

            /* pitch falls slowly over the utterance */
            float f0 = voice.pitch * cur.f0
                     * (1.06f - 0.14f * frame / total_frames);
            float jitter = 0.01f;
            if (t->creak && k < 8) { f0 *= 0.5f; jitter = 0.2f; }

            for (int s = 0; s < FRAME; s++) {
                /* smooth the amplitudes to avoid clicks */
                av += (cur.av - av) * 0.04f;
                ah += (cur.ah - ah) * 0.04f;
                af += (cur.af - af) * 0.15f;

                phase += 1;
                if (phase >= period) {
                    phase -= period;
                    period = FS / f0 * (1 + jitter * noise());
                }
                /* Rosenberg glottal pulse, then differentiated */
                float x = phase / period, g = 0;
                if (x < 0.40f) g = 0.5f * (1 - cosf(PI * x / 0.40f));
                else if (x < 0.56f) g = cosf(PI * (x - 0.40f) / 0.32f);
                float pulse = (g - lastg) * period * 0.05f;
                lastg = g;

                float nse = noise();
                float breath = nse * (x < 0.56f ? 1.0f : 0.5f);
                float src;
                if (voice.whisper)
                    src = breath * (av * 0.25f + ah * 0.35f);
                else
                    src = pulse * av + breath * (ah * 0.35f + av * 0.01f);

                float y = zero_run(&nz, res_run(&np, src));
                y = res_run(&r5, y);
                y = res_run(&r4, y);
                y = res_run(&r3, y);
                y = res_run(&r2, y);
                y = res_run(&r1, y);

                float fn = nse * af;
                y += 1.6f * (bp_run(&n1, fn) + cur.g2 * bp_run(&n2, fn))
                   + 0.25f * cur.bypass * fn;

                /* soft limit, then scale for a 12-bit DAC */
                float v = y * OUT_GAIN * 0.5f;
                v = v / (1 + fabsf(v) * 0.35f);
                int out_v = (int)(v * 1400);
                if (out_v > 2000) out_v = 2000;
                if (out_v < -2000) out_v = -2000;
                out(out_v);
            }
        }
    }
}
