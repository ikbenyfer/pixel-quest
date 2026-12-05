/* Original chiptune synthesizer: procedurally composed music per world + sound effects */
#ifdef PQ_XENON
#define AR 48000 /* the Xbox 360 plays 48 kHz */
#else
#define AR 44100
#endif
#define NV 40
enum { W_SQ, W_TRI, W_SAW, W_SIN, W_NOISE, W_KICK };
typedef struct {
    int on, wave, mus;
    float f, fmul, vol, ph, duty, sus, vib, vibf, pan;
    int t, delay, att, dec, len, rel;
    u32 nz; float nzv; float nzacc;
} Voice;
static Voice V[NV];
static SDL_AudioDeviceID adev;
static float vol_music = 0.6f, vol_sfx = 0.8f;
static float echo_buf[AR / 2]; static int echo_pos;

enum { SFX_JUMP, SFX_LAND, SFX_COIN, SFX_STOMP, SFX_HURT, SFX_DIE, SFX_DASH, SFX_ICE, SFX_FIRE, SFX_WIND, SFX_WATER, SFX_SHADOW,
       SFX_TIME, SFX_LIGHT, SFX_BLIP, SFX_BOSSHIT, SFX_ROAR, SFX_SECRET, SFX_CHECK, SFX_POWERUP, SFX_MOVE, SFX_SELECT, SFX_BREAK,
       SFX_BURN, SFX_FREEZE, SFX_BOOM, SFX_SHOOT, SFX_HEAL, SFX_SLASH, SFX_CLANK, SFX_SPLASH, SFX_SPRING, SFX_SHARD, SFX_DOOR,
       SFX_NOVA, SFX_WARN, SFX_CLEAR, SFX_BLIP2, SFX_BLIP3, SFX_TICK, SFX_N };

static float midi_f(float m) { return 440.f * powf(2.f, (m - 69.f) / 12.f); }

static int voice_alloc(int mus) {
    int lo = mus ? 0 : 12, hi = mus ? 12 : NV;
    for (int i = lo; i < hi; i++) if (!V[i].on) return i;
    int best = lo, bt = -1;
    for (int i = lo; i < hi; i++) if (V[i].t > bt) { bt = V[i].t; best = i; }
    return best;
}
/* start a note.  len/att/dec/rel in seconds */
static void note(int wave, float f0, float f1, float vol, float delay, float att, float dec, float sus, float len, float rel, float duty, int mus) {
    int i = voice_alloc(mus);
    Voice *v = &V[i];
    memset(v, 0, sizeof *v);
    v->on = 1; v->wave = wave; v->mus = mus; v->f = f0; v->vol = vol; v->duty = duty > 0 ? duty : 0.5f;
    v->delay = (int)(delay * AR); v->att = imax(1, (int)(att * AR)); v->dec = imax(1, (int)(dec * AR)); v->sus = sus;
    v->len = imax(v->att, (int)(len * AR)); v->rel = imax(1, (int)(rel * AR));
    int tot = v->len;
    v->fmul = (f1 > 0 && f0 > 0 && tot > 0) ? powf(f1 / f0, 1.f / (float)tot) : 1.f;
    v->nz = 0xACE1u + (u32)i * 77; v->pan = 0;
}

/* ---------- music ---------- */
typedef struct {
    int bpm, len;
    signed char lead[128], ldur[128], bass[128], bdur[128], arp[128], pad[128];
    u8 drum[128];
    int leadW, bassW, arpW; float leadV, bassV, arpV, duty, vib, padV;
    int swing;
} Song;
#define NTRACK 24
static Song songs[NTRACK];
static int cur_track = -1, mus_step, mus_fade = 0;
static double mus_acc;
enum { TR_TITLE = 0, TR_MAP = 9, TR_STORY = 10, TR_END = 11, TR_FINAL = 12, TR_BOSS0 = 13 /*..20*/, TR_CREDITS = 21, TR_SILENT = 23 };

static const int SC_MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, SC_MIN[7] = {0, 2, 3, 5, 7, 8, 10}, SC_DOR[7] = {0, 2, 3, 5, 7, 9, 10},
                 SC_LYD[7] = {0, 2, 4, 6, 7, 9, 11}, SC_PHR[7] = {0, 1, 3, 5, 7, 8, 10}, SC_MIX[7] = {0, 2, 4, 5, 7, 9, 10},
                 SC_HMI[7] = {0, 2, 3, 5, 7, 8, 11};
typedef struct { int root; const int *sc; int prog[8]; int bpm, leadW, bassW, arpW; float duty; int drums, arp, oct, seed, bassPat; float vib; int pad; } Style;

static int sc_note(const int *sc, int root, int deg) { int o = deg >= 0 ? deg / 7 : -((6 - deg) / 7); int d = deg - o * 7; return root + o * 12 + sc[d]; }

static const u8 DRUMS[7][16] = {
    {1, 0, 4, 0, 2, 0, 4, 0, 1, 0, 4, 1, 2, 0, 4, 0},       /* gentle */
    {1, 4, 4, 1, 2, 4, 1, 4, 1, 4, 4, 1, 2, 4, 6, 4},       /* driving */
    {1, 0, 0, 0, 0, 0, 4, 0, 0, 0, 1, 0, 2, 0, 4, 0},       /* sparse */
    {5, 4, 4, 5, 6, 4, 5, 4, 5, 4, 4, 5, 6, 4, 6, 6},       /* boss */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},       /* none */
    {1, 0, 4, 0, 3, 0, 4, 0, 1, 0, 4, 0, 3, 0, 4, 4},       /* mechanical */
    {1, 0, 0, 4, 2, 0, 1, 0, 0, 4, 1, 0, 2, 0, 8, 0},       /* march */
};
static const u8 BASSP[4][16] = {
    {1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0},
    {1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0},
    {1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0},
};
static const int RHY[10][8] = {
    {4, 4, 4, 4, 0}, {2, 2, 4, 2, 2, 4, 0}, {6, 2, 4, 4, 0}, {3, 3, 2, 4, 4, 0}, {2, 2, 2, 2, 8, 0},
    {4, 2, 2, 8, 0}, {8, 4, 4, 0}, {2, 4, 2, 4, 4, 0}, {3, 3, 3, 3, 4, 0}, {4, 4, 8, 0}};

static void gen_bar(Song *s, Style *st, Rng *r, int bar, int *prev, int ending) {
    int base = bar * 16, chord = st->prog[bar % 8];
    const int *rh = RHY[rni(r, 0, 9)];
    int pos = 0;
    for (int k = 0; rh[k] && pos < 16; k++) {
        int d = rh[k];
        int strong = (pos % 4) == 0;
        int deg;
        if (strong) { int ct[3] = {chord, chord + 2, chord + 4}; int best = ct[0], bd = 99;
            for (int c = 0; c < 3; c++) for (int o = -7; o <= 7; o += 7) { int cd = ct[c] + o; int dd = abs(cd - *prev) + rni(r, 0, 2); if (dd < bd) { bd = dd; best = cd; } }
            deg = best; }
        else deg = *prev + rni(r, -2, 2);
        deg = clampi(deg, -3, 11);
        if (ending && pos + d >= 16) deg = chord == 0 ? 0 : 7;
        int rest = !strong && rnc(r, 0.12f);
        s->lead[base + pos] = rest ? 0 : (signed char)(sc_note(st->sc, st->root + 12 * st->oct, deg) - 24);
        s->ldur[base + pos] = (signed char)d;
        if (!rest) *prev = deg;
        pos += d;
    }
}
static void gen_song(Song *s, Style *st) {
    memset(s, 0, sizeof *s);
    Rng r = {(u32)st->seed * 2654435761u + 12345u};
    s->bpm = st->bpm; s->len = 128; s->leadW = st->leadW; s->bassW = st->bassW; s->arpW = st->arpW; s->duty = st->duty; s->vib = st->vib;
    s->leadV = 0.16f; s->bassV = 0.2f; s->arpV = st->arp ? 0.06f : 0; s->padV = st->pad ? 0.045f : 0;
    int prev = 4;
    /* A A' B A'' structure: generate bars 0,1 and 4,5 then copy/vary */
    Rng save;
    gen_bar(s, st, &r, 0, &prev, 0); gen_bar(s, st, &r, 1, &prev, 0);
    save = r;
    for (int i = 0; i < 32; i++) { s->lead[32 + i] = s->lead[i]; s->ldur[32 + i] = s->ldur[i]; }
    for (int i = 16; i < 32; i++) { s->lead[32 + i] = 0; s->ldur[32 + i] = 0; }
    prev = 4; gen_bar(s, st, &r, 3, &prev, 1);
    gen_bar(s, st, &r, 4, &prev, 0); gen_bar(s, st, &r, 5, &prev, 0);
    for (int i = 0; i < 16; i++) { s->lead[96 + i] = s->lead[i]; s->ldur[96 + i] = s->ldur[i]; }
    r = save; prev = 2; gen_bar(s, st, &r, 7, &prev, 1);
    for (int b = 0; b < 8; b++) {
        int chord = st->prog[b];
        for (int i = 0; i < 16; i++) {
            int st_i = b * 16 + i;
            if (BASSP[st->bassPat][i]) {
                int deg = chord + ((i == 6 || i == 14) && st->bassPat ? 4 : 0);
                s->bass[st_i] = (signed char)(sc_note(st->sc, st->root - 12, deg) - 24);
                s->bdur[st_i] = (signed char)(st->bassPat == 2 ? 2 : 3);
            }
            if (st->arp) { int deg = chord + ((i % 4) == 0 ? 0 : (i % 4) == 1 ? 2 : (i % 4) == 2 ? 4 : 7); s->arp[st_i] = (signed char)(sc_note(st->sc, st->root + 12, deg) - 24); }
            if (st->pad && i == 0) s->pad[st_i] = (signed char)(sc_note(st->sc, st->root, chord) - 24);
            s->drum[st_i] = DRUMS[st->drums][i];
            if (st->drums == 3 && b % 4 == 3 && i >= 12) s->drum[st_i] |= 2;
        }
    }
}
static void music_init(void) {
    /* root, scale, progression(8 bars), bpm, lead, bass, arp, duty, drums, arp?, oct, seed, bassPat, vib, pad */
    Style styles[NTRACK];
    memset(styles, 0, sizeof styles);
    Style t0 = {57, SC_MAJ, {0, 4, 5, 3, 0, 4, 3, 4}, 92, W_TRI, W_TRI, W_SQ, .5f, 0, 1, 1, 11, 0, 0.004f, 1};
    Style w1 = {60, SC_LYD, {0, 4, 5, 3, 0, 4, 1, 4}, 112, W_SQ, W_TRI, W_SQ, .25f, 0, 1, 1, 101, 1, 0.003f, 0};
    Style w2 = {62, SC_MIN, {0, 5, 2, 6, 0, 5, 3, 4}, 88, W_SIN, W_TRI, W_SIN, .5f, 2, 1, 2, 202, 0, 0.006f, 1};
    Style w3 = {52, SC_PHR, {0, 1, 0, 6, 0, 1, 5, 6}, 132, W_SAW, W_SQ, W_SQ, .125f, 1, 0, 1, 303, 2, 0.002f, 0};
    Style w4 = {65, SC_MIX, {0, 6, 3, 0, 0, 6, 4, 4}, 120, W_SQ, W_TRI, W_TRI, .5f, 0, 1, 1, 404, 3, 0.004f, 1};
    Style w5 = {57, SC_DOR, {0, 3, 0, 4, 5, 3, 1, 4}, 84, W_SIN, W_SIN, W_TRI, .5f, 2, 1, 1, 505, 0, 0.008f, 1};
    Style w6 = {55, SC_HMI, {0, 5, 3, 4, 0, 5, 1, 4}, 100, W_SQ, W_SAW, W_SIN, .125f, 6, 1, 1, 606, 3, 0.005f, 1};
    Style w7 = {59, SC_MIN, {0, 0, 5, 5, 3, 3, 4, 4}, 140, W_SQ, W_SQ, W_SQ, .25f, 5, 1, 1, 707, 2, 0.f, 0};
    Style w8 = {50, SC_HMI, {0, 5, 2, 4, 0, 5, 6, 4}, 124, W_SAW, W_SAW, W_SQ, .5f, 1, 1, 1, 808, 1, 0.004f, 1};
    styles[0] = t0; styles[1] = w1; styles[2] = w2; styles[3] = w3; styles[4] = w4; styles[5] = w5; styles[6] = w6; styles[7] = w7; styles[8] = w8;
    Style mp = {60, SC_MAJ, {0, 3, 4, 0, 5, 3, 4, 4}, 104, W_SQ, W_TRI, W_TRI, .5f, 0, 1, 1, 909, 3, 0.003f, 1};
    Style story = {57, SC_MIN, {0, 5, 3, 4, 0, 5, 3, 4}, 72, W_SIN, W_TRI, W_SIN, .5f, 4, 1, 1, 1010, 0, 0.007f, 1};
    Style end = {60, SC_MAJ, {0, 4, 5, 3, 0, 4, 3, 0}, 80, W_TRI, W_TRI, W_SIN, .5f, 0, 1, 1, 1111, 0, 0.006f, 1};
    Style fin = {50, SC_PHR, {0, 1, 5, 6, 0, 1, 3, 4}, 152, W_SAW, W_SAW, W_SQ, .25f, 3, 1, 1, 1212, 2, 0.002f, 1};
    Style cred = {65, SC_MAJ, {0, 5, 3, 4, 0, 5, 3, 4}, 100, W_SQ, W_TRI, W_TRI, .5f, 0, 1, 1, 2121, 1, 0.004f, 1};
    styles[TR_MAP] = mp; styles[TR_STORY] = story; styles[TR_END] = end; styles[TR_FINAL] = fin; styles[TR_CREDITS] = cred;
    for (int w = 0; w < 8; w++) {
        Style b = styles[1 + w];
        b.bpm = (int)(b.bpm * 1.18f) + 8; b.drums = 3; b.seed += 5000; b.bassPat = 2;
        if (b.sc == SC_LYD || b.sc == SC_MAJ || b.sc == SC_MIX) b.sc = SC_MIN;
        b.leadW = w == 4 ? W_SQ : b.leadW;
        styles[TR_BOSS0 + w] = b;
    }
    for (int i = 0; i < NTRACK; i++) if (styles[i].bpm) gen_song(&songs[i], &styles[i]);
}

static void mus_tick_step(void) {
    Song *s = &songs[cur_track];
    int i = mus_step % s->len;
    float spb = 60.f / s->bpm / 4.f;
    float sw = (s->swing && (i & 1)) ? spb * 0.15f : 0;
    if (s->lead[i] > 0) {
        float d = s->ldur[i] * spb;
        note(s->leadW, midi_f(s->lead[i] + 24), 0, s->leadV, sw, 0.008f, 0.08f, 0.6f, d * 0.85f, 0.06f, s->duty, 1);
    }
    if (s->bass[i] > 0) note(s->bassW, midi_f(s->bass[i] + 24), 0, s->bassV, sw, 0.005f, 0.05f, 0.7f, s->bdur[i] * spb * 0.8f, 0.04f, 0.5f, 1);
    if (s->arpV > 0 && s->arp[i] > 0) note(s->arpW, midi_f(s->arp[i] + 24), 0, s->arpV, sw, 0.002f, 0.05f, 0.2f, spb * 0.7f, 0.03f, 0.25f, 1);
    if (s->padV > 0 && s->pad[i] > 0) {
        float d = 16 * spb;
        note(W_TRI, midi_f(s->pad[i] + 24), 0, s->padV, 0, 0.3f, 0.5f, 0.7f, d * 0.95f, 0.3f, 0.5f, 1);
        note(W_TRI, midi_f(s->pad[i] + 24 + 7), 0, s->padV * 0.7f, 0, 0.3f, 0.5f, 0.7f, d * 0.95f, 0.3f, 0.5f, 1);
    }
    u8 d = s->drum[i];
    if (d & 1) note(W_KICK, 150, 40, 0.45f, sw, 0.001f, 0.08f, 0.3f, 0.1f, 0.05f, 0.5f, 1);
    if (d & 2) note(W_NOISE, 3000, 1500, 0.22f, sw, 0.001f, 0.06f, 0.2f, 0.08f, 0.06f, 0.5f, 1);
    if (d & 4) note(W_NOISE, 9000, 9000, 0.06f, sw, 0.001f, 0.02f, 0.f, 0.02f, 0.01f, 0.5f, 1);
    if (d & 8) note(W_NOISE, 8000, 8000, 0.07f, sw, 0.001f, 0.1f, 0.2f, 0.12f, 0.08f, 0.5f, 1);
}

static void audio_cb(void *ud, Uint8 *stream, int len) {
    (void)ud;
    int16_t *out = (int16_t *)stream;
    int n = len / 4;
    for (int k = 0; k < n; k++) {
        if (cur_track >= 0) {
            Song *s = &songs[cur_track];
            mus_acc += 1.0;
            double sps = AR * 60.0 / s->bpm / 4.0;
            if (mus_acc >= sps) { mus_acc -= sps; mus_tick_step(); mus_step++; }
        }
        float m = 0, fx = 0;
        for (int i = 0; i < NV; i++) {
            Voice *v = &V[i];
            if (!v->on) continue;
            if (v->delay > 0) { v->delay--; continue; }
            float env;
            int t = v->t;
            if (t < v->att) env = (float)t / v->att;
            else if (t < v->att + v->dec) env = 1.f - (1.f - v->sus) * (float)(t - v->att) / v->dec;
            else if (t < v->len) env = v->sus;
            else if (t < v->len + v->rel) env = v->sus * (1.f - (float)(t - v->len) / v->rel);
            else { v->on = 0; continue; }
            float f = v->f;
            if (v->mus && cur_track >= 0 && songs[cur_track].vib > 0 && t > AR / 8) f *= 1.f + songs[cur_track].vib * sinf((float)t / AR * 6.2831853f * 5.5f);
            v->ph += f / AR;
            if (v->ph >= 1) v->ph -= floorf(v->ph);
            float smp;
            switch (v->wave) {
            case W_SQ: smp = v->ph < v->duty ? 0.8f : -0.8f; break;
            case W_TRI: smp = v->ph < 0.5f ? v->ph * 4 - 1 : 3 - v->ph * 4; break;
            case W_SAW: smp = (v->ph * 2 - 1) * 0.7f; break;
            case W_SIN: smp = sinf(v->ph * 6.2831853f); break;
            case W_NOISE:
                v->nzacc += f / AR;
                if (v->nzacc >= 1) { v->nzacc -= floorf(v->nzacc); u32 b = ((v->nz >> 0) ^ (v->nz >> 2) ^ (v->nz >> 3) ^ (v->nz >> 5)) & 1; v->nz = (v->nz >> 1) | (b << 15); v->nzv = (v->nz & 1) ? 0.8f : -0.8f; }
                smp = v->nzv; break;
            default: smp = sinf(v->ph * 6.2831853f); break;
            }
            v->f *= v->fmul;
            v->t++;
            if (v->mus) m += smp * env * v->vol; else fx += smp * env * v->vol;
        }
        float fade = mus_fade > 0 ? (float)mus_fade / (AR * 0.6f) : 1.f;
        if (mus_fade > 0) mus_fade--;
        m *= vol_music * fade;
        float e = echo_buf[echo_pos];
        float mixd = m + e * 0.28f;
        echo_buf[echo_pos] = m * 0.6f + e * 0.35f;
        echo_pos = (echo_pos + 1) % (AR * 3 / 10);
        float o = mixd + fx * vol_sfx;
        o = tanhf(o * 1.1f);
        int16_t sm = (int16_t)(o * 30000);
        out[k * 2] = sm; out[k * 2 + 1] = sm;
    }
}

static void audio_init(void) {
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = AR; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = audio_cb;
    music_init();
    adev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (adev) SDL_PauseAudioDevice(adev, 0);
}
static void audio_lock(void) { if (adev) SDL_LockAudioDevice(adev); }
static void audio_unlock(void) { if (adev) SDL_UnlockAudioDevice(adev); }

static void music_play(int track) {
    if (simMute) return;
    if (track == cur_track) return;
    audio_lock();
    for (int i = 0; i < 12; i++) V[i].on = 0;
    cur_track = (track >= 0 && track < NTRACK && songs[track].bpm) ? track : -1;
    mus_step = 0; mus_acc = 0; mus_fade = 0;
    audio_unlock();
}

static int sfx_cool[SFX_N];
static void sfx(int id) {
    if (simMute) return;
    if (!adev) return;
    if (sfx_cool[id] > gframe) return;
    sfx_cool[id] = gframe + 2;
    audio_lock();
    switch (id) {
    case SFX_JUMP: note(W_SQ, 300, 620, 0.14f, 0, .002f, .05f, .5f, .09f, .03f, .25f, 0); break;
    case SFX_LAND: note(W_NOISE, 1200, 300, 0.12f, 0, .001f, .03f, .2f, .04f, .03f, .5f, 0); break;
    case SFX_COIN: note(W_SQ, 988, 0, 0.11f, 0, .001f, .03f, .6f, .05f, .02f, .5f, 0); note(W_SQ, 1319, 0, 0.11f, .05f, .001f, .05f, .6f, .12f, .08f, .5f, 0); break;
    case SFX_STOMP: note(W_SQ, 500, 120, 0.16f, 0, .001f, .05f, .5f, .1f, .04f, .5f, 0); note(W_NOISE, 2000, 500, .1f, 0, .001f, .04f, .2f, .06f, .03f, .5f, 0); break;
    case SFX_HURT: note(W_SAW, 400, 120, 0.2f, 0, .001f, .1f, .5f, .2f, .05f, .5f, 0); note(W_NOISE, 1500, 300, .12f, 0, .001f, .1f, .2f, .15f, .05f, .5f, 0); break;
    case SFX_DIE: for (int i = 0; i < 6; i++) note(W_SQ, 600 - i * 80, 500 - i * 80, 0.14f, i * 0.09f, .002f, .05f, .5f, .08f, .04f, .5f, 0); break;
    case SFX_DASH: note(W_NOISE, 4000, 800, 0.18f, 0, .002f, .1f, .4f, .18f, .08f, .5f, 0); note(W_SQ, 200, 500, .06f, 0, .002f, .1f, .4f, .12f, .05f, .125f, 0); break;
    case SFX_ICE: for (int i = 0; i < 4; i++) note(W_SIN, 1800 + i * 400, 0, 0.09f, i * 0.03f, .001f, .08f, .2f, .1f, .1f, .5f, 0); break;
    case SFX_FIRE: note(W_NOISE, 1500, 400, 0.18f, 0, .005f, .15f, .4f, .22f, .1f, .5f, 0); note(W_SAW, 180, 90, .1f, 0, .005f, .1f, .5f, .18f, .08f, .5f, 0); break;
    case SFX_WIND: note(W_NOISE, 600, 1800, 0.12f, 0, .05f, .2f, .5f, .3f, .2f, .5f, 0); break;
    case SFX_WATER: note(W_SIN, 300, 900, 0.14f, 0, .002f, .06f, .5f, .1f, .05f, .5f, 0); note(W_SIN, 500, 1200, 0.1f, .07f, .002f, .06f, .5f, .08f, .05f, .5f, 0); break;
    case SFX_SHADOW: note(W_SAW, 600, 80, 0.12f, 0, .01f, .2f, .5f, .35f, .2f, .5f, 0); note(W_SIN, 220, 110, .1f, 0, .01f, .2f, .5f, .35f, .2f, .5f, 0); break;
    case SFX_TIME: for (int i = 0; i < 4; i++) note(W_SQ, i % 2 ? 1200 : 900, 0, 0.08f, i * 0.12f, .001f, .02f, .0f, .03f, .02f, .5f, 0); note(W_SIN, 400, 200, .12f, 0, .02f, .3f, .5f, .5f, .2f, .5f, 0); break;
    case SFX_LIGHT: for (int i = 0; i < 5; i++) note(W_TRI, midi_f(84 + i * 4), 0, 0.1f, i * 0.035f, .001f, .06f, .4f, .1f, .12f, .5f, 0); break;
    case SFX_BLIP: note(W_SQ, 700 + irnd(0, 60), 0, 0.05f, 0, .001f, .01f, .5f, .02f, .01f, .5f, 0); break;
    case SFX_BLIP2: note(W_SQ, 380 + irnd(0, 40), 0, 0.06f, 0, .001f, .01f, .5f, .025f, .01f, .25f, 0); break;
    case SFX_BLIP3: note(W_TRI, 1100 + irnd(0, 100), 0, 0.08f, 0, .001f, .01f, .5f, .02f, .01f, .5f, 0); break;
    case SFX_BOSSHIT: note(W_SQ, 200, 60, 0.2f, 0, .001f, .1f, .5f, .15f, .05f, .5f, 0); note(W_NOISE, 3000, 400, .18f, 0, .001f, .1f, .3f, .15f, .05f, .5f, 0); break;
    case SFX_ROAR: note(W_SAW, 120, 50, 0.25f, 0, .05f, .4f, .7f, .9f, .3f, .5f, 0); note(W_NOISE, 500, 150, .18f, 0, .05f, .4f, .6f, .9f, .3f, .5f, 0); break;
    case SFX_SECRET: { int ns[] = {79, 78, 75, 69, 68, 76, 80, 84}; for (int i = 0; i < 8; i++) note(W_SQ, midi_f(ns[i]), 0, 0.09f, i * 0.07f, .001f, .03f, .6f, .06f, .04f, .5f, 0); } break;
    case SFX_CHECK: for (int i = 0; i < 3; i++) note(W_TRI, midi_f(72 + i * 7), 0, 0.14f, i * 0.08f, .001f, .05f, .5f, .12f, .15f, .5f, 0); break;
    case SFX_POWERUP: { int ns[] = {60, 64, 67, 72, 67, 72, 76, 79, 84}; for (int i = 0; i < 9; i++) note(W_SQ, midi_f(ns[i]), 0, 0.11f, i * 0.09f, .001f, .04f, .6f, .1f, .1f, .25f, 0);
        note(W_TRI, midi_f(48), 0, .2f, .0f, .01f, .2f, .6f, .8f, .4f, .5f, 0); } break;
    case SFX_MOVE: note(W_SQ, 660, 0, 0.07f, 0, .001f, .02f, .3f, .03f, .02f, .5f, 0); break;
    case SFX_SELECT: note(W_SQ, 660, 0, 0.09f, 0, .001f, .02f, .5f, .05f, .02f, .5f, 0); note(W_SQ, 990, 0, 0.09f, .05f, .001f, .02f, .5f, .08f, .04f, .5f, 0); break;
    case SFX_BREAK: note(W_NOISE, 2500, 200, 0.22f, 0, .001f, .15f, .3f, .25f, .1f, .5f, 0); note(W_SQ, 150, 50, .12f, 0, .001f, .1f, .3f, .15f, .05f, .5f, 0); break;
    case SFX_BURN: note(W_NOISE, 800, 2400, 0.12f, 0, .02f, .2f, .5f, .4f, .2f, .5f, 0); break;
    case SFX_FREEZE: for (int i = 0; i < 3; i++) note(W_SIN, 2400 - i * 300, 2600, 0.08f, i * 0.04f, .001f, .1f, .2f, .12f, .1f, .5f, 0); note(W_NOISE, 9000, 6000, .05f, 0, .001f, .1f, .1f, .15f, .1f, .5f, 0); break;
    case SFX_BOOM: note(W_NOISE, 1200, 80, 0.3f, 0, .001f, .3f, .4f, .5f, .3f, .5f, 0); note(W_KICK, 120, 30, .4f, 0, .001f, .2f, .3f, .3f, .1f, .5f, 0); break;
    case SFX_SHOOT: note(W_SQ, 900, 300, 0.07f, 0, .001f, .05f, .3f, .08f, .03f, .5f, 0); break;
    case SFX_HEAL: for (int i = 0; i < 4; i++) note(W_TRI, midi_f(72 + i * 4), 0, 0.12f, i * 0.06f, .001f, .05f, .5f, .08f, .08f, .5f, 0); break;
    case SFX_SLASH: note(W_NOISE, 6000, 2000, 0.12f, 0, .001f, .04f, .3f, .06f, .03f, .5f, 0); break;
    case SFX_CLANK: note(W_SQ, 1800, 1500, 0.08f, 0, .001f, .02f, .3f, .04f, .04f, .125f, 0); note(W_SQ, 2300, 2100, 0.06f, 0, .001f, .02f, .3f, .04f, .04f, .125f, 0); break;
    case SFX_SPLASH: note(W_NOISE, 3000, 500, 0.14f, 0, .001f, .15f, .3f, .2f, .1f, .5f, 0); break;
    case SFX_SPRING: note(W_SQ, 200, 900, 0.14f, 0, .001f, .1f, .5f, .15f, .05f, .25f, 0); break;
    case SFX_SHARD: { int ns[] = {72, 76, 79, 84, 88, 91, 96}; for (int i = 0; i < 7; i++) note(W_TRI, midi_f(ns[i]), 0, 0.12f, i * 0.06f, .001f, .05f, .5f, .2f, .2f, .5f, 0); } break;
    case SFX_DOOR: note(W_SQ, 100, 200, 0.12f, 0, .01f, .3f, .5f, .5f, .1f, .125f, 0); break;
    case SFX_NOVA: for (int i = 0; i < 8; i++) note(W_TRI, midi_f(60 + i * 5), 0, 0.12f, i * 0.05f, .001f, .1f, .6f, .4f, .4f, .5f, 0); note(W_NOISE, 3000, 100, .25f, .4f, .01f, .5f, .5f, .8f, .5f, .5f, 0); break;
    case SFX_WARN: note(W_SQ, 440, 0, 0.1f, 0, .001f, .02f, .6f, .1f, .02f, .5f, 0); note(W_SQ, 440, 0, 0.1f, .18f, .001f, .02f, .6f, .1f, .02f, .5f, 0); break;
    case SFX_CLEAR: { int ns[] = {67, 72, 76, 79, 76, 79, 84}; float tm[] = {0, .12f, .24f, .36f, .54f, .66f, .8f}; for (int i = 0; i < 7; i++) note(W_SQ, midi_f(ns[i]), 0, 0.12f, tm[i], .001f, .04f, .6f, i == 6 ? .6f : .1f, .2f, .5f, 0); } break;
    case SFX_TICK: note(W_SQ, 2000, 0, 0.05f, 0, .001f, .01f, .0f, .01f, .01f, .5f, 0); break;
    }
    audio_unlock();
}
static void audio_set_volume(int music10, int sfx10) { vol_music = music10 / 10.f * 0.9f; vol_sfx = sfx10 / 10.f; }
