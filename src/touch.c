/* On-screen controls drawn by the game itself, for the native touch builds
   (Android phone/tablet, Meta Quest flatscreen, iPad, Switch in handheld mode).
   The browser has its own HTML buttons (web/shell.html); both end up in touchMask:
   bit k held = key k held.
   - left part of the screen: a joystick that appears where your thumb lands
   - right: SPRING, ZWAARD, KRACHT, DASH
   - top: MAATJE, < Q, E >, NOVA, PAUZE */
#ifdef PQ_NATIVE_TOUCH
#define TF_MAX 10
typedef struct { long long id; float x, y, x0, y0; int on, stick; } TFinger;
static TFinger tfing[TF_MAX];
static Uint32 touchLastT, padLastT;

typedef struct { int x, y, r, bits; const char *label; u32 col; } TButton;
static const TButton TBTN[] = {
    {SW - 30, SH - 32, 19, (1 << K_JUMP) | (1 << K_CONFIRM), "SPRING", 0x60d0ff},
    {SW - 72, SH - 22, 16, (1 << K_ATTACK) | (1 << K_BACK), "ZWAARD", 0xffd060},
    {SW - 68, SH - 62, 15, 1 << K_POWER, "KRACHT", 0xb080ff},
    {SW - 28, SH - 76, 15, 1 << K_DASH, "DASH", 0x80f0a0},
    {150, 13, 11, 1 << K_TELE, "MAATJE", 0x8ab8ff},
    {196, 13, 11, 1 << K_PREV, "< Q", 0xd0c8f0},
    {232, 13, 11, 1 << K_NEXT, "E >", 0xd0c8f0},
    {272, 13, 11, 1 << K_NOVA, "NOVA", 0xffa0e0},
    {SW - 18, 13, 11, 1 << K_PAUSE, "II", 0xffffff},
};
#define TBTN_N ((int)(sizeof TBTN / sizeof TBTN[0]))

static int touch_hit(const TButton *b, float x, float y) { float dx = x - b->x, dy = y - b->y, r = b->r + 7.f; return dx * dx + dy * dy <= r * r; }

/* x, y in game pixels (0..SW, 0..SH); down: 1 = pressed/moved, 0 = lifted */
static void touch_finger(long long id, float x, float y, int down) {
    int f = -1;
    for (int i = 0; i < TF_MAX; i++) if (tfing[i].on && tfing[i].id == id) f = i;
    if (!down) { if (f >= 0) tfing[f].on = 0; return; }
    if (f < 0) {
        for (int i = 0; i < TF_MAX; i++) if (!tfing[i].on) { f = i; break; }
        if (f < 0) return;
        tfing[f].on = 1; tfing[f].id = id; tfing[f].x0 = x; tfing[f].y0 = y;
        int onBtn = 0; for (int b = 0; b < TBTN_N; b++) if (touch_hit(&TBTN[b], x, y)) onBtn = 1;
        tfing[f].stick = !onBtn && x < SW * 0.45f;
    }
    tfing[f].x = x; tfing[f].y = y;
    touchUsed = 1; touchLastT = SDL_GetTicks();
}
static void touch_reset(void) { memset(tfing, 0, sizeof tfing); }

/* called from poll_input: the keys the fingers hold right now */
static int touch_mask(void) {
    int m = 0;
    for (int i = 0; i < TF_MAX; i++) {
        TFinger *t = &tfing[i];
        if (!t->on) continue;
        if (t->stick) {
            float dx = t->x - t->x0, dy = t->y - t->y0;
            if (dx < -7) m |= 1 << K_LEFT;
            if (dx > 7) m |= 1 << K_RIGHT;
            if (dy < -12) m |= 1 << K_UP;
            if (dy > 12) m |= 1 << K_DOWN;
            /* drag far: the stick follows the thumb */
            float d = sqrtf(dx * dx + dy * dy);
            if (d > 30) { t->x0 = t->x - dx * 30 / d; t->y0 = t->y - dy * 30 / d; }
        } else
            for (int b = 0; b < TBTN_N; b++) if (touch_hit(&TBTN[b], t->x, t->y)) m |= TBTN[b].bits;
    }
    return m;
}

static void touch_disc(int cx, int cy, int r, u32 col, int a) {
    for (int y = -r; y <= r; y++) {
        int w = (int)sqrtf((float)(r * r - y * y));
        rectf(cx - w, cy + y, w * 2 + 1, 1, WITHA(C(col), a));
    }
}
static void touch_ring(int cx, int cy, int r, u32 col, int a) {
    for (int k = 0; k < 48; k++) {
        float an = k * 6.2832f / 48;
        rectf(cx + (int)(cosf(an) * r), cy + (int)(sinf(an) * r), 1, 1, WITHA(C(col), a));
    }
}
/* drawn last, over everything; hidden after a controller was used */
static void touch_draw(void) {
    if (!touchUsed || padLastT > touchLastT) return;
    int held = touch_mask();
    for (int b = 0; b < TBTN_N; b++) {
        const TButton *t = &TBTN[b];
        int on = (held & t->bits) == t->bits;
        touch_disc(t->x, t->y, t->r, on ? t->col : 0x101020, on ? 150 : 90);
        touch_ring(t->x, t->y, t->r, t->col, 200);
        draw_text_c(t->x, t->y - 3, t->label, WITHA(C(t->col), 230));
    }
    int sx = 52, sy = SH - 52, kx = sx, ky = sy;
    for (int i = 0; i < TF_MAX; i++) if (tfing[i].on && tfing[i].stick) { sx = (int)tfing[i].x0; sy = (int)tfing[i].y0; kx = (int)tfing[i].x; ky = (int)tfing[i].y; }
    touch_disc(sx, sy, 30, 0x101020, 70);
    touch_ring(sx, sy, 30, 0xd0c8f0, 150);
    touch_disc(kx, ky, 12, 0xd0c8f0, 150);
}
#else
static void touch_draw(void) {}
#endif
