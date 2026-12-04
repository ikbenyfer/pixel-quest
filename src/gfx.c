/* Framebuffer, drawing primitives, bitmap font and sprite construction tools */
static u32 fb[SW * SH];
static int camx, camy;

static inline u32 blendc(u32 d, u32 c, u32 a) {
    u32 ia = 255 - a;
    return 0xFF000000u | (((CR(c) * a + CR(d) * ia) / 255) << 16) | (((CG(c) * a + CG(d) * ia) / 255) << 8) | ((CB(c) * a + CB(d) * ia) / 255);
}
static inline void pset(int x, int y, u32 c) {
    if ((unsigned)x >= SW || (unsigned)y >= SH) return;
    u32 a = CA(c);
    if (!a) return;
    u32 *d = &fb[y * SW + x];
    *d = a == 255 ? c : blendc(*d, c, a);
}
static inline void padd(int x, int y, u32 c) {
    if ((unsigned)x >= SW || (unsigned)y >= SH) return;
    u32 a = CA(c), *d = &fb[y * SW + x];
    u32 r = CR(*d) + CR(c) * a / 255, g = CG(*d) + CG(c) * a / 255, b = CB(*d) + CB(c) * a / 255;
    *d = 0xFF000000u | ((r > 255 ? 255 : r) << 16) | ((g > 255 ? 255 : g) << 8) | (b > 255 ? 255 : b);
}
static inline u32 mulc(u32 c, float f) {
    int r = (int)(CR(c) * f), g = (int)(CG(c) * f), b = (int)(CB(c) * f);
    return (c & 0xFF000000u) | (clampi(r, 0, 255) << 16) | (clampi(g, 0, 255) << 8) | clampi(b, 0, 255);
}
static inline u32 mixc(u32 a, u32 b, float t) {
    int r = (int)(CR(a) + (CR(b) - (int)CR(a)) * t), g = (int)(CG(a) + (CG(b) - (int)CG(a)) * t), bb = (int)(CB(a) + (CB(b) - (int)CB(a)) * t);
    return 0xFF000000u | (clampi(r, 0, 255) << 16) | (clampi(g, 0, 255) << 8) | clampi(bb, 0, 255);
}
static inline u32 lighten(u32 c, float f) { return mixc(c, 0xFFFFFFFF, f); }

static void rectf(int x, int y, int w, int h, u32 c) {
    int x0 = imax(x, 0), y0 = imax(y, 0), x1 = imin(x + w, SW), y1 = imin(y + h, SH);
    if (x0 >= x1 || y0 >= y1) return;
    u32 a = CA(c);
    for (int j = y0; j < y1; j++) {
        u32 *row = fb + j * SW;
        if (a == 255) for (int i = x0; i < x1; i++) row[i] = c;
        else for (int i = x0; i < x1; i++) row[i] = blendc(row[i], c, a);
    }
}
static void rect_add(int x, int y, int w, int h, u32 c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) padd(i, j, c);
}
static void rectl(int x, int y, int w, int h, u32 c) {
    rectf(x, y, w, 1, c); rectf(x, y + h - 1, w, 1, c); rectf(x, y + 1, 1, h - 2, c); rectf(x + w - 1, y + 1, 1, h - 2, c);
}
static void line(int x0, int y0, int x1, int y1, u32 c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int guard = 0; guard < 2000; guard++) {
        pset(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void line_add(int x0, int y0, int x1, int y1, u32 c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int guard = 0; guard < 2000; guard++) {
        padd(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void circf(int cx, int cy, int r, u32 c) {
    for (int y = -r; y <= r; y++) {
        int w = (int)sqrtf((float)(r * r - y * y) + 0.5f);
        if (CA(c) == 255) rectf(cx - w, cy + y, w * 2 + 1, 1, c);
        else for (int x = -w; x <= w; x++) pset(cx + x, cy + y, c);
    }
}
static void ring(int cx, int cy, int r, u32 c) {
    if (r <= 0) { pset(cx, cy, c); return; }
    int x = r, y = 0, e = 1 - r;
    while (x >= y) {
        pset(cx + x, cy + y, c); pset(cx - x, cy + y, c); pset(cx + x, cy - y, c); pset(cx - x, cy - y, c);
        pset(cx + y, cy + x, c); pset(cx - y, cy + x, c); pset(cx + y, cy - x, c); pset(cx - y, cy - x, c);
        y++;
        if (e < 0) e += 2 * y + 1; else { x--; e += 2 * (y - x) + 1; }
    }
}
/* soft additive glow */
static void glow(int cx, int cy, int r, u32 c, float inten) {
    if (r < 1) return;
    int x0 = imax(cx - r, 0), x1 = imin(cx + r, SW - 1), y0 = imax(cy - r, 0), y1 = imin(cy + r, SH - 1);
    float ir = 1.f / (float)(r * r);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            float d = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * ir;
            if (d >= 1) continue;
            float f = (1 - d); f = f * f * inten;
            /* dithered quantisation keeps it pixel-art looking */
            static const float bay[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
            f = floorf(f * 6 + bay[(y & 3) * 4 + (x & 3)] / 16.f) / 6.f;
            if (f <= 0) continue;
            padd(x, y, WITHA(c, (u32)clampi((int)(f * 255), 0, 255)));
        }
}
static void fill_screen(u32 c) { for (int i = 0; i < SW * SH; i++) fb[i] = c; }
static void dim_screen(int a) { u32 k = (u32)a; for (int i = 0; i < SW * SH; i++) fb[i] = blendc(fb[i], 0xFF000000u, k); }

/* ---------- sprites ---------- */
static Sprite sp_new(int w, int h) { Sprite s; s.w = w; s.h = h; s.px = (u32 *)calloc((size_t)w * h, 4); return s; }
static inline void sp_set(Sprite *s, int x, int y, u32 c) { if ((unsigned)x < (unsigned)s->w && (unsigned)y < (unsigned)s->h) s->px[y * s->w + x] = c; }
static inline u32 sp_get(const Sprite *s, int x, int y) { return ((unsigned)x < (unsigned)s->w && (unsigned)y < (unsigned)s->h) ? s->px[y * s->w + x] : 0; }
static void sp_rect(Sprite *s, int x, int y, int w, int h, u32 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) sp_set(s, i, j, c); }
static void sp_ellipse(Sprite *s, float cx, float cy, float rx, float ry, u32 c) {
    for (int y = (int)(cy - ry - 1); y <= (int)(cy + ry + 1); y++)
        for (int x = (int)(cx - rx - 1); x <= (int)(cx + rx + 1); x++) {
            float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
            if (dx * dx + dy * dy <= 1.f) sp_set(s, x, y, c);
        }
}
static void sp_tri(Sprite *s, float x0, float y0, float x1, float y1, float x2, float y2, u32 c) {
    int minx = (int)floorf(fminf(x0, fminf(x1, x2))), maxx = (int)ceilf(fmaxf(x0, fmaxf(x1, x2)));
    int miny = (int)floorf(fminf(y0, fminf(y1, y2))), maxy = (int)ceilf(fmaxf(y0, fmaxf(y1, y2)));
    float d = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
    if (fabsf(d) < 1e-6f) return;
    for (int y = miny; y <= maxy; y++)
        for (int x = minx; x <= maxx; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float a = ((y1 - y2) * (px - x2) + (x2 - x1) * (py - y2)) / d;
            float b = ((y2 - y0) * (px - x2) + (x0 - x2) * (py - y2)) / d;
            float cc = 1 - a - b;
            if (a >= 0 && b >= 0 && cc >= 0) sp_set(s, x, y, c);
        }
}
static void sp_line(Sprite *s, int x0, int y0, int x1, int y1, u32 c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int g = 0; g < 1000; g++) {
        sp_set(s, x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void sp_thick(Sprite *s, float x0, float y0, float x1, float y1, float r, u32 c) {
    float len = hypotf(x1 - x0, y1 - y0);
    int n = (int)(len * 2) + 1;
    for (int i = 0; i <= n; i++) { float t = (float)i / n; sp_ellipse(s, x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, r, r, c); }
}
/* pixel-art shading: lit from top-left */
static void sp_shade(Sprite *s, float hl, float sh) {
    u32 *cp = (u32 *)malloc((size_t)s->w * s->h * 4);
    memcpy(cp, s->px, (size_t)s->w * s->h * 4);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            u32 c = cp[y * s->w + x];
            if (!CA(c)) continue;
            int up = y == 0 || !CA(cp[(y - 1) * s->w + x]) || cp[(y - 1) * s->w + x] != c;
            int lf = x == 0 || !CA(cp[y * s->w + x - 1]);
            int dn = y == s->h - 1 || !CA(cp[(y + 1) * s->w + x]) || cp[(y + 1) * s->w + x] != c;
            int dn2 = y >= s->h - 2 || !CA(cp[(y + 2) * s->w + x]);
            int rt = x == s->w - 1 || !CA(cp[y * s->w + x + 1]);
            u32 o = c;
            if (dn || rt) o = mulc(c, 1 - sh);
            else if (dn2) o = mulc(c, 1 - sh * 0.5f);
            if (up || lf) o = lighten(c, hl);
            s->px[y * s->w + x] = o | 0xFF000000u;
        }
    free(cp);
}
static void sp_outline(Sprite *s, u32 oc) {
    u32 *cp = (u32 *)malloc((size_t)s->w * s->h * 4);
    memcpy(cp, s->px, (size_t)s->w * s->h * 4);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            if (CA(cp[y * s->w + x])) continue;
            int n = 0;
            if (x > 0 && CA(cp[y * s->w + x - 1])) n++;
            if (x < s->w - 1 && CA(cp[y * s->w + x + 1])) n++;
            if (y > 0 && CA(cp[(y - 1) * s->w + x])) n++;
            if (y < s->h - 1 && CA(cp[(y + 1) * s->w + x])) n++;
            if (n) s->px[y * s->w + x] = oc;
        }
    free(cp);
}
/* subtle texture noise for organic surfaces */
static void sp_noise(Sprite *s, float amt, int seed) {
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++) {
            u32 c = s->px[y * s->w + x];
            if (!CA(c)) continue;
            float n = hash2(x, y, seed);
            if (n < 0.12f) s->px[y * s->w + x] = mulc(c, 1 - amt);
            else if (n > 0.9f) s->px[y * s->w + x] = lighten(c, amt * 0.7f);
        }
}
static Sprite sp_flip(const Sprite *s) {
    Sprite o = sp_new(s->w, s->h);
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) o.px[y * s->w + x] = s->px[y * s->w + (s->w - 1 - x)];
    return o;
}
/* sprite from text rows and a key → colour table */
static Sprite sp_str(const char **rows, int n, const char *keys, const u32 *cols) {
    int w = 0;
    for (int i = 0; i < n; i++) w = imax(w, (int)strlen(rows[i]));
    Sprite s = sp_new(w, n);
    for (int y = 0; y < n; y++)
        for (int x = 0; rows[y][x]; x++) {
            const char *k = strchr(keys, rows[y][x]);
            if (k && rows[y][x] != '.') s.px[y * w + x] = cols[k - keys];
        }
    return s;
}

/* blit with optional flip / alpha / tint.  tint: 0 none, 1 = solid colour flash, 2 = mix tint */
static void blit_ex(const Sprite *s, int x, int y, int flip, int alpha, int tintmode, u32 tint, float tamt) {
    if (!s || !s->px) return;
    int x0 = imax(0, -x), y0 = imax(0, -y), x1 = imin(s->w, SW - x), y1 = imin(s->h, SH - y);
    for (int j = y0; j < y1; j++) {
        const u32 *src = s->px + j * s->w;
        u32 *dst = fb + (y + j) * SW + x;
        for (int i = x0; i < x1; i++) {
            u32 c = src[flip ? s->w - 1 - i : i];
            u32 a = CA(c);
            if (!a) continue;
            if (tintmode == 1) c = (c & 0xFF000000u) | (tint & 0xFFFFFF);
            else if (tintmode == 2) c = (c & 0xFF000000u) | (mixc(c, tint, tamt) & 0xFFFFFF);
            a = a * (u32)alpha / 255;
            if (!a) continue;
            dst[i] = a >= 255 ? (c | 0xFF000000u) : blendc(dst[i], c, a);
        }
    }
}
static void blit(const Sprite *s, int x, int y, int flip) { blit_ex(s, x, y, flip, 255, 0, 0, 0); }
static void blit_add(const Sprite *s, int x, int y, int flip, int alpha) {
    if (!s || !s->px) return;
    for (int j = 0; j < s->h; j++)
        for (int i = 0; i < s->w; i++) {
            u32 c = s->px[j * s->w + (flip ? s->w - 1 - i : i)];
            if (!CA(c)) continue;
            padd(x + i, y + j, WITHA(c, CA(c) * (u32)alpha / 255));
        }
}
/* nearest-neighbour scaled blit (for title logos / portraits) */
static void blit_scaled(const Sprite *s, int x, int y, int sc, int flip) {
    for (int j = 0; j < s->h * sc; j++)
        for (int i = 0; i < s->w * sc; i++) {
            int sx = i / sc; if (flip) sx = s->w - 1 - sx;
            u32 c = s->px[(j / sc) * s->w + sx];
            if (CA(c)) pset(x + i, y + j, c);
        }
}

/* ---------- bitmap font (5x8, proportional) ---------- */
static const u8 FONT[95][8] = {
{0,0,0,0,0,0,0,0},{4,4,4,4,4,0,4,0},{10,10,0,0,0,0,0,0},{10,10,31,10,31,10,10,0},{4,15,20,14,5,30,4,0},{24,25,2,4,8,19,3,0},
{8,20,20,8,21,18,13,0},{4,4,0,0,0,0,0,0},{2,4,8,8,8,4,2,0},{8,4,2,2,2,4,8,0},{0,4,21,14,21,4,0,0},{0,4,4,31,4,4,0,0},
{0,0,0,0,0,4,4,8},{0,0,0,31,0,0,0,0},{0,0,0,0,0,0,4,0},{1,1,2,4,8,16,16,0},{14,17,19,21,25,17,14,0},{4,12,4,4,4,4,14,0},
{14,17,1,2,4,8,31,0},{31,2,4,2,1,17,14,0},{2,6,10,18,31,2,2,0},{31,16,30,1,1,17,14,0},{6,8,16,30,17,17,14,0},{31,1,2,4,8,8,8,0},
{14,17,17,14,17,17,14,0},{14,17,17,15,1,2,12,0},{0,0,4,0,0,4,0,0},{0,0,4,0,0,4,4,8},{2,4,8,16,8,4,2,0},{0,0,31,0,31,0,0,0},
{8,4,2,1,2,4,8,0},{14,17,1,2,4,0,4,0},{14,17,23,21,23,16,14,0},{14,17,17,17,31,17,17,0},{30,17,17,30,17,17,30,0},{14,17,16,16,16,17,14,0},
{28,18,17,17,17,18,28,0},{31,16,16,30,16,16,31,0},{31,16,16,30,16,16,16,0},{14,17,16,23,17,17,15,0},{17,17,17,31,17,17,17,0},{14,4,4,4,4,4,14,0},
{7,2,2,2,2,18,12,0},{17,18,20,24,20,18,17,0},{16,16,16,16,16,16,31,0},{17,27,21,21,17,17,17,0},{17,17,25,21,19,17,17,0},{14,17,17,17,17,17,14,0},
{30,17,17,30,16,16,16,0},{14,17,17,17,21,18,13,0},{30,17,17,30,20,18,17,0},{15,16,16,14,1,1,30,0},{31,4,4,4,4,4,4,0},{17,17,17,17,17,17,14,0},
{17,17,17,17,17,10,4,0},{17,17,17,21,21,21,10,0},{17,17,10,4,10,17,17,0},{17,17,17,10,4,4,4,0},{31,1,2,4,8,16,31,0},{14,8,8,8,8,8,14,0},
{16,16,8,4,2,1,1,0},{14,2,2,2,2,2,14,0},{4,10,17,0,0,0,0,0},{0,0,0,0,0,0,31,0},{8,4,0,0,0,0,0,0},{0,0,14,1,15,17,15,0},
{16,16,22,25,17,17,30,0},{0,0,14,16,16,17,14,0},{1,1,13,19,17,17,15,0},{0,0,14,17,31,16,14,0},{6,9,8,28,8,8,8,0},{0,0,15,17,17,15,1,14},
{16,16,22,25,17,17,17,0},{4,0,12,4,4,4,14,0},{2,0,6,2,2,2,18,12},{16,16,18,20,24,20,18,0},{12,4,4,4,4,4,14,0},{0,0,26,21,21,17,17,0},
{0,0,22,25,17,17,17,0},{0,0,14,17,17,17,14,0},{0,0,30,17,17,30,16,16},{0,0,15,17,17,15,1,1},{0,0,22,25,16,16,16,0},{0,0,15,16,14,1,30,0},
{8,8,28,8,8,9,6,0},{0,0,17,17,17,19,13,0},{0,0,17,17,17,10,4,0},{0,0,17,17,21,21,10,0},{0,0,17,10,4,10,17,0},{0,0,17,17,17,15,1,14},
{0,0,31,2,4,8,31,0},{2,4,4,8,4,4,2,0},{4,4,4,4,4,4,4,0},{8,4,4,2,4,4,8,0},{0,0,8,21,2,0,0,0}};
static int glyph_l[95], glyph_w[95];
static void font_init(void) {
    for (int g = 0; g < 95; g++) {
        int mn = 5, mx = -1;
        for (int r = 0; r < 8; r++) for (int c = 0; c < 5; c++) if (FONT[g][r] & (16 >> c)) { if (c < mn) mn = c; if (c > mx) mx = c; }
        if (mx < 0) { glyph_l[g] = 0; glyph_w[g] = 3; } else { glyph_l[g] = mn; glyph_w[g] = mx - mn + 1; }
    }
}
/* decode one character: returns ascii base and accent type (1 acute 2 grave 3 diaeresis 4 circumflex) */
static const char *utf8_next(const char *s, int *ch, int *acc) {
    unsigned char c = (unsigned char)*s;
    *acc = 0;
    if (c == 0xC3 && s[1]) {
        unsigned char d = (unsigned char)s[1];
        const char *base = "?"; int a = 0;
        switch (d) {
        case 0xA9: base = "e"; a = 1; break; case 0xA8: base = "e"; a = 2; break; case 0xAB: base = "e"; a = 3; break; case 0xAA: base = "e"; a = 4; break;
        case 0xAF: base = "i"; a = 3; break; case 0xBC: base = "u"; a = 3; break; case 0xB6: base = "o"; a = 3; break; case 0xA1: base = "a"; a = 1; break;
        case 0xA0: base = "a"; a = 2; break; case 0xB3: base = "o"; a = 1; break; case 0x89: base = "E"; a = 1; break; case 0xA4: base = "a"; a = 3; break;
        }
        *ch = base[0]; *acc = a; return s + 2;
    }
    if (c >= 0x80) { /* skip unknown multibyte (e.g. em dash) → '-' */
        int n = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
        *ch = '-'; for (int i = 0; i < n && *s; i++) s++;
        return s;
    }
    *ch = c; return s + 1;
}
static int char_adv(int ch) { if (ch < 32 || ch > 126) ch = '?'; return ch == ' ' ? 4 : glyph_w[ch - 32] + 1; }
static int text_w(const char *s) {
    int w = 0, ch, acc;
    while (*s) { s = utf8_next(s, &ch, &acc); if (ch == '\n') break; w += char_adv(ch); }
    return w > 0 ? w - 1 : 0;
}
static int draw_char(int x, int y, int ch, int acc, u32 c, int sc) {
    if (ch < 32 || ch > 126) ch = '?';
    int g = ch - 32, l = glyph_l[g];
    for (int r = 0; r < 8; r++)
        for (int cc = 0; cc < 5; cc++)
            if (FONT[g][r] & (16 >> cc)) {
                if (acc && r < 2 && ch >= 'a') continue;
                if (sc == 1) pset(x + cc - l, y + r, c); else rectf(x + (cc - l) * sc, y + r * sc, sc, sc, c);
            }
    if (acc) {
        int ax = x + (glyph_w[g] - 1) / 2 * sc, ay = y + (ch >= 'a' ? 0 : -2 * sc);
        if (acc == 1) { rectf(ax + sc, ay, sc, sc, c); rectf(ax, ay + sc, sc, sc, c); }
        else if (acc == 2) { rectf(ax - sc, ay, sc, sc, c); rectf(ax, ay + sc, sc, sc, c); }
        else if (acc == 3) { rectf(ax - sc, ay + sc, sc, sc, c); rectf(ax + sc, ay + sc, sc, sc, c); }
        else { rectf(ax, ay, sc, sc, c); rectf(ax - sc, ay + sc, sc, sc, c); rectf(ax + sc, ay + sc, sc, sc, c); }
    }
    return char_adv(ch) * sc;
}
static int draw_text_n(int x, int y, const char *s, u32 c, int maxch) {
    int ox = x, ch, acc, n = 0;
    while (*s && (maxch < 0 || n < maxch)) {
        s = utf8_next(s, &ch, &acc); n++;
        if (ch == '\n') { y += 10; x = ox; continue; }
        x += draw_char(x, y, ch, acc, c, 1);
    }
    return x;
}
static int draw_text(int x, int y, const char *s, u32 c) { return draw_text_n(x, y, s, c, -1); }
static void draw_text_sh(int x, int y, const char *s, u32 c) { draw_text(x + 1, y + 1, s, C(0x100818)); draw_text(x, y, s, c); }
static void draw_text_c(int cx, int y, const char *s, u32 c) { draw_text_sh(cx - text_w(s) / 2, y, s, c); }
static void draw_text_big(int x, int y, const char *s, u32 c, int sc) {
    int ch, acc;
    while (*s) { s = utf8_next(s, &ch, &acc); x += draw_char(x, y, ch, acc, c, sc); }
}
static int text_w_big(const char *s, int sc) { return (text_w(s) + 1) * sc; }
static void draw_text_big_c(int cx, int y, const char *s, u32 c, u32 sh, int sc) {
    int w = text_w_big(s, sc);
    draw_text_big(cx - w / 2 + sc, y + sc, s, sh, sc);
    draw_text_big(cx - w / 2, y, s, c, sc);
}
/* word wrap into buffer lines; returns line count.  Uses character counts for typewriter */
static int wrap_text(const char *s, int maxw, char out[][128], int maxlines) {
    int n = 0; char cur[128] = ""; int curlen = 0;
    const char *p = s;
    while (*p && n < maxlines) {
        const char *q = p; while (*q && *q != ' ' && *q != '\n') q++;
        char word[128]; int wl = (int)(q - p); if (wl > 120) wl = 120;
        memcpy(word, p, wl); word[wl] = 0;
        char trial[260];
        snprintf(trial, sizeof trial, "%s%s%s", cur, curlen ? " " : "", word);
        if (curlen && text_w(trial) > maxw) { strcpy(out[n++], cur); strcpy(cur, word); curlen = wl; }
        else { strncpy(cur, trial, 127); cur[127] = 0; curlen = (int)strlen(cur); }
        if (*q == '\n') { if (n < maxlines) strcpy(out[n++], cur); cur[0] = 0; curlen = 0; }
        p = *q ? q + 1 : q;
    }
    if (curlen && n < maxlines) strcpy(out[n++], cur);
    return n;
}
static int utf8_len(const char *s) { int n = 0, ch, acc; while (*s) { s = utf8_next(s, &ch, &acc); n++; } return n; }

/* ordered dither helper */
static const u8 BAYER4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static inline int dith(int x, int y, float t) { return t * 16.f > BAYER4[(y & 3) * 4 + (x & 3)] + 0.5f; }
static void grad_rows(int y0, int y1, u32 a, u32 b) {
    for (int y = y0; y < y1; y++) {
        float t = (float)(y - y0) / (float)imax(1, y1 - y0 - 1);
        float steps = 8; float q = t * steps; int k = (int)q; float fr = q - k;
        u32 c0 = mixc(a, b, k / steps), c1 = mixc(a, b, (k + 1) / steps);
        for (int x = 0; x < SW; x++) fb[y * SW + x] = dith(x, y, fr) ? c1 : c0;
    }
}

/* 9-slice pixel panel used by all UI */
static void panel(int x, int y, int w, int h, u32 fill, u32 border, u32 hi) {
    rectf(x + 2, y + 2, w - 4, h - 4, fill);
    rectf(x + 2, y, w - 4, 1, C(0x0a0612)); rectf(x + 2, y + h - 1, w - 4, 1, C(0x0a0612));
    rectf(x, y + 2, 1, h - 4, C(0x0a0612)); rectf(x + w - 1, y + 2, 1, h - 4, C(0x0a0612));
    pset(x + 1, y + 1, C(0x0a0612)); pset(x + w - 2, y + 1, C(0x0a0612)); pset(x + 1, y + h - 2, C(0x0a0612)); pset(x + w - 2, y + h - 2, C(0x0a0612));
    rectf(x + 2, y + 1, w - 4, 1, border); rectf(x + 2, y + h - 2, w - 4, 1, border);
    rectf(x + 1, y + 2, 1, h - 4, border); rectf(x + w - 2, y + 2, 1, h - 4, border);
    rectf(x + 3, y + 2, w - 6, 1, hi);
    pset(x + 3, y + 3, hi); pset(x + w - 4, y + 3, hi);
}
