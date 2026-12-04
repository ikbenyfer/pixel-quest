/* Procedural pixel art: world palettes, tilesets, parallax backgrounds, characters, enemies, items */
typedef struct {
    const char *name, *power;
    u32 sky0, sky1, sky2, far, farHi, mid, midHi, nearc, nearHi;
    u32 g0, g1, g2, g3, t0, t1, t2, b0, b1, b2, acc, acc2, water, waterHi, spike, spikeHi, dark;
} WPal;
static const WPal WP[8] = {
    {"Emerald Forest", "Nature Dash", C(0x5bb8ec), C(0x9fdcf4), C(0xe4f6e8), C(0x6fa8a0), C(0x9fd0c0), C(0x2f6f52), C(0x4f9a6a), C(0x1a3f30), C(0x2f5f40),
     C(0x2a1a14), C(0x553826), C(0x7a5234), C(0xa06c42), C(0x1d5a34), C(0x3d9a44), C(0x86d65a), C(0x3e4644), C(0x66706a), C(0x98a29a), C(0xf6d860), C(0xe86a96), C(0x2f86c8), C(0x9fe0ff), C(0x5a3a20), C(0x9a7a4a), C(0x0a1a12)},
    {"Frozen Kingdom", "Ice Control", C(0x7f9ed8), C(0xb8ccf0), C(0xeef4ff), C(0xaabde4), C(0xdce8ff), C(0x6680b4), C(0x92aede), C(0x3a4c78), C(0x5a70a6),
     C(0x1a2038), C(0x34406a), C(0x50609a), C(0x7486c4), C(0xa8bce4), C(0xdce8fa), C(0xffffff), C(0x46669e), C(0x6e92cc), C(0xa6c6f0), C(0x7fe8ff), C(0xffffff), C(0x2f62a8), C(0xbfeaff), C(0x9fd8f8), C(0xffffff), C(0x0a1028)},
    {"Volcanic Depths", "Flame Burst", C(0x1e070e), C(0x5a1418), C(0xb4401c), C(0x3e1616), C(0x6a2a1e), C(0x261010), C(0x44201a), C(0x160808), C(0x2a1010),
     C(0x120c0e), C(0x261a1c), C(0x3e2c28), C(0x5a4036), C(0x4a3028), C(0x7a4e34), C(0xff8a3a), C(0x2e2224), C(0x4e3830), C(0x76523e), C(0xffb02e), C(0xff5a1e), C(0xff5a1e), C(0xffe060), C(0x241418), C(0xd04a2a), C(0x100406)},
    {"Sky Islands", "Wind Glide", C(0x3c8ef0), C(0x8cc6ff), C(0xffe6c4), C(0xf4f6ff), C(0xffffff), C(0x86a6d6), C(0xb4cdf0), C(0xffffff), C(0xffffff),
     C(0x3a2c4a), C(0x76668e), C(0xa898c0), C(0xd8ceea), C(0x2c8a50), C(0x52c464), C(0xa6f07a), C(0xa8946e), C(0xd8c8a0), C(0xf8ecd0), C(0xffd84a), C(0xffffff), C(0x3c8ef0), C(0xd0ecff), C(0xb8b8d0), C(0xffffff), C(0x182040)},
    {"Sunken Kingdom", "Water Mastery", C(0x06203c), C(0x0e4a6e), C(0x2a8aa0), C(0x0c3654), C(0x1a5070), C(0x0f4a5a), C(0x1d6a76), C(0x082e3a), C(0x124a52),
     C(0x162430), C(0x2a4250), C(0x46686a), C(0x6a8e82), C(0xa88850), C(0xdcbc78), C(0xf8e0a6), C(0x1e4c5a), C(0x327680), C(0x5ab0b0), C(0xff7a9a), C(0xffc84a), C(0x1a70a8), C(0x8ae0ff), C(0x6a3a8a), C(0xc88aff), C(0x02101c)},
    {"Shadow Realm", "Shadow Shift", C(0x07040f), C(0x1a0c2c), C(0x3a1a52), C(0x160c26), C(0x2c1a44), C(0x100820), C(0x22143a), C(0x08040e), C(0x1a0e2a),
     C(0x0a0812), C(0x1a1426), C(0x2a2040), C(0x40305e), C(0x3a1a5e), C(0x6a3aa6), C(0xb47af4), C(0x221a32), C(0x342a4a), C(0x4c3c68), C(0xc47aff), C(0xff4a8a), C(0x24163e), C(0x8a6ad0), C(0x4a2a6a), C(0xd8a8ff), C(0x04020a)},
    {"Clockwork Dimension", "Time Control", C(0x1e1810), C(0x4a3820), C(0x9a7440), C(0x342818), C(0x5a4428), C(0x403020), C(0x6a5030), C(0x241c12), C(0x3a2c1a),
     C(0x18181e), C(0x30303a), C(0x4c4c58), C(0x74747e), C(0x7a5a22), C(0xc49c44), C(0xf4d47a), C(0x52341e), C(0x845630), C(0xb47c48), C(0x4ae0ff), C(0xff6a3a), C(0x2a4a5a), C(0x7ad8e8), C(0x5a5a66), C(0xd8d8e4), C(0x0a0806)},
    {"The Void Citadel", "Light Ascension", C(0x000000), C(0x0c0418), C(0x2a0c40), C(0x120a24), C(0x241640), C(0x1a0e32), C(0x2e1c52), C(0x0a0616), C(0x1a1030),
     C(0x07050d), C(0x15102a), C(0x282048), C(0x443a72), C(0x40329a), C(0x8676ff), C(0xe4dcff), C(0x18122c), C(0x282048), C(0x3e346a), C(0xffffff), C(0xffd84a), C(0x30206a), C(0xb0a0ff), C(0x6a5aaa), C(0xffffff), C(0x020106)},
};
static const char *COOP_NAMES[8][4] = {
    {"Twee Paden", "Samen door het Mos", "De Wortelpoort", "Het Oude Bondgenootschap"},
    {"IJzige Handdruk", "Bevroren Bruggen", "Sneeuwblinde Samenwerking", "Kasteel van Twee Sleutels"},
    {"Gloed voor Twee", "Lavaladders", "De Hete Hefboom", "Smidse der Vriendschap"},
    {"Wolkenwacht", "Windbroeders", "Stormschakelaars", "Hemelpoort"},
    {"Golfgenoten", "Diepe Drukplaten", "Koraalsluizen", "Paleis der Twee Stromen"},
    {"Schaduwduo", "Spiegelstappen", "Fluisterpoorten", "Twee Lichten in het Donker"},
    {"Tandwielteam", "Slingerspel", "Tijdsluizen", "Het Dubbele Uurwerk"},
    {"Rand van Samen", "Leegtebruggen", "De Achtvoudige Poort", "Toren der Twee"},
};
static const char *LEVEL_NAMES[8][5] = {
    {"Het Ontwaken", "Mossige Paden", "Glimwormgrotten", "Ruïnes van Weleer", "Hart van het Woud"},
    {"Poort van Rijp", "De IJsmeren", "De Witte Storm", "Verlaten Kasteel", "Troonzaal van Vorst"},
    {"De Asvlakte", "Magmastromen", "Gloeiende Diepte", "Brandende Burcht", "Smidse van de Golem"},
    {"Wolkenkust", "Luchtbruggen", "Stormtempel", "Verloren Eilanden", "Oog van de Storm"},
    {"Koraalstrand", "Gezonken Straten", "Duistere Diepte", "Paleis van Nerea", "De Afgrond"},
    {"Schemerpoort", "Fluisterwoud", "Spiegelzalen", "Kasteel zonder Licht", "De Schaduwridder"},
    {"Tandwielfabriek", "Slingerhallen", "Tijdlabyrint", "De Grote Uurwerkzaal", "Chronos Machine"},
    {"Rand van Niets", "Gebroken Realiteit", "Citadelpoort", "Toren der Acht", "Malgrath"},
};
static const char *POWER_NAMES[8] = {"Nature Dash", "Ice Control", "Flame Burst", "Wind Glide", "Water Mastery", "Shadow Shift", "Time Control", "Light Ascension"};
static const u32 POWER_COL[8] = {C(0x6ee06a), C(0x8ae8ff), C(0xff7a2a), C(0xd8f4ff), C(0x3aa8ff), C(0xa86aff), C(0xf4d47a), C(0xfff6b0)};

/* ---------- tile sprites ---------- */
static Sprite tSolid[8][16][3], tBrick[8][16], tOne[8][3], tSpike[8], tBreak[8], tBurn[8], tCrumble[8], tSpring[8], tDoor[8], tIce, tVoid, tShwall, tShplat, tLightplat;
static Sprite tDeco[8][D_COUNT][2];

static u32 ground_px(int w, int x, int y, int var) {
    const WPal *p = &WP[w];
    float n = hash2(x + var * 37, y + var * 11, w * 13 + 5);
    float n2 = hash2(x / 3 + var * 5, y / 3, w * 7 + 99);
    u32 c = p->g1;
    switch (w) {
    case 0: /* earthy dirt with pebbles and roots */
        c = n < 0.18f ? p->g0 : n > 0.86f ? p->g2 : p->g1;
        if (n2 > 0.9f) c = (hash2(x, y, 3) > 0.5f) ? p->g3 : p->g2;
        if (((x + y * 2 + var * 5) % 23) == 0) c = p->g0;
        break;
    case 1: /* frozen rock with ice veins */
        c = n < 0.2f ? p->g0 : n > 0.88f ? p->g2 : p->g1;
        if (((x + y + var * 3) % 11) == 0 && n2 > 0.4f) c = p->g3;
        break;
    case 2: /* basalt with glowing cracks */
        c = n < 0.22f ? p->g0 : n > 0.9f ? p->g2 : p->g1;
        if (n2 > 0.93f) c = p->acc2;
        else if (n2 > 0.88f) c = C(0x8a2a14);
        break;
    case 3: /* layered pale stone */
        c = ((y + (int)(hash2(x / 4, var, 2) * 3)) % 5 == 0) ? p->g1 : (n < 0.12f ? p->g1 : n > 0.85f ? p->g3 : p->g2);
        break;
    case 4: /* sea rock with shells */
        c = n < 0.2f ? p->g0 : n > 0.85f ? p->g2 : p->g1;
        if (n2 > 0.95f) c = p->acc;
        break;
    case 5: /* shadow stone, purple veins */
        c = n < 0.25f ? p->g0 : n > 0.9f ? p->g2 : p->g1;
        if (((x * 2 - y + var * 7) % 17) == 0) c = p->t0;
        break;
    case 6: { /* riveted metal plates */
        int px = x % 16, py = y % 16;
        c = (py < 1 || px < 1) ? p->g0 : (py == 1 || px == 1) ? p->g3 : (n < 0.1f ? p->g1 : p->g2);
        if ((px == 3 || px == 13) && (py == 3 || py == 13)) c = p->t2;
        if (py > 12) c = mulc(c, 0.85f);
        break; }
    case 7: /* void crystal facets */
        c = n < 0.3f ? p->g0 : p->g1;
        if (((x + y + var) % 9) == 0) c = p->g2;
        if (((x - y + 64 + var) % 13) == 0) c = p->g3;
        break;
    }
    return c;
}
static void gen_solid(Sprite *s, int w, int edges, int var) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = ground_px(w, x, y, var);
            if (edges & 2) { if (x == 0) c = p->g0; else if (x == 1) c = mulc(c, 0.82f); }
            if (edges & 4) { if (x == 15) c = p->g0; else if (x == 14) c = mulc(c, 0.82f); }
            if (edges & 8) { if (y == 15) c = p->g0; else if (y == 14) c = mulc(c, 0.8f); }
            if (edges & 1) {
                int capH = 3 + (hash2(x + var * 16, 1, w) > 0.45f) + (hash2(x + var * 16, 2, w) > 0.75f);
                if (w == 6) capH = 3;
                if (w == 2 || w == 7) capH = 2 + (hash2(x + var * 16, 1, w) > 0.6f);
                if (y < capH) c = y == 0 ? p->t2 : (y == capH - 1 ? p->t0 : ((x + y) % 3 == 0 ? p->t0 : p->t1));
                else if (y == capH) c = mulc(c, 0.6f);
                if (w == 2 && y < capH && hash2(x, y, var) > 0.75f) c = p->acc;
            }
            s->px[y * 16 + x] = c;
        }
    if ((edges & 3) == 3) { sp_set(s, 0, 0, 0); sp_set(s, 1, 0, 0); sp_set(s, 0, 1, 0); }
    if ((edges & 5) == 5) { sp_set(s, 15, 0, 0); sp_set(s, 14, 0, 0); sp_set(s, 15, 1, 0); }
    if ((edges & 10) == 10) { sp_set(s, 0, 15, 0); }
    if ((edges & 12) == 12) { sp_set(s, 15, 15, 0); }
    /* grass blades dangling over side edges for organic worlds */
    if ((edges & 1) && (w == 0 || w == 3 || w == 4)) {
        if (edges & 2) { sp_set(s, 0, 2, p->t0); sp_set(s, 0, 3, p->t0); }
        if (edges & 4) { sp_set(s, 15, 2, p->t0); sp_set(s, 15, 3, p->t0); sp_set(s, 15, 4, p->t0); }
    }
}
static void gen_brick(Sprite *s, int w, int edges) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int row = y / 8, off = row ? 4 : 0;
            int bx = (x + off) % 8, by = y % 8;
            u32 c;
            if (w == 6) { /* copper panel with pipe */
                c = (y == 0 || x == 0) ? p->b2 : (y == 15 || x == 15) ? p->b0 : p->b1;
                if (y >= 6 && y <= 9) c = y == 6 ? p->t2 : y == 9 ? p->t0 : p->t1;
                if ((x == 4 || x == 11) && (y == 3 || y == 12)) c = p->t2;
            } else {
                if (by == 7 || bx == 7) c = p->b0;
                else if (by == 0 || bx == 0) c = p->b2;
                else c = hash2(x, y, w + 40) < 0.15f ? mulc(p->b1, 0.88f) : p->b1;
                if (w == 0 && hash2(x / 2, y / 2, 4) > 0.85f && by < 3) c = p->t1; /* moss */
                if (w == 1 && by < 2 && hash2(x, y, 7) > 0.5f) c = p->t2;          /* frost */
                if (w == 7 && by == 3 && bx == 3) c = p->t1;                       /* glowing rune dots */
            }
            if ((edges & 1) && y == 0) c = lighten(c, 0.25f);
            if ((edges & 2) && x == 0) c = p->g0;
            if ((edges & 4) && x == 15) c = p->g0;
            if ((edges & 8) && y == 15) c = p->g0;
            s->px[y * 16 + x] = c;
        }
}
static void gen_oneway(Sprite *s, int w, int part) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    u32 c0 = p->b0, c1 = p->b1, c2 = p->b2;
    if (w == 0) { c0 = C(0x4a2a14); c1 = C(0x8a5a2a); c2 = C(0xc08a4a); }
    if (w == 3) { c0 = C(0xb8c8e8); c1 = C(0xf0f4ff); c2 = C(0xffffff); }
    if (w == 4) { c0 = C(0x8a3a5a); c1 = C(0xe06a8a); c2 = C(0xffa8c0); }
    if (w == 6) { c0 = p->g0; c1 = p->g2; c2 = p->g3; }
    if (w == 5 || w == 7) { c0 = p->t0; c1 = p->t1; c2 = p->t2; }
    if (w == 3) { /* fluffy cloud ledge */
        for (int x = 0; x < 16; x++) {
            int top = 1 + (int)(2 * (0.5f + 0.5f * sinf(x * 0.8f + part)));
            for (int y = top; y < 8; y++) s->px[y * 16 + x] = y == top ? c2 : y > 6 ? c0 : c1;
        }
        return;
    }
    for (int x = 0; x < 16; x++)
        for (int y = 0; y < 6; y++) {
            u32 c = y == 0 ? c2 : y == 5 ? c0 : c1;
            if (w == 0 && (x % 8) == 7 && y > 0) c = c0;
            if (w == 6 && (x % 4) == 0 && y > 0 && y < 5) c = c0;
            if (w == 1 && y == 0) c = C(0xffffff);
            s->px[y * 16 + x] = c;
        }
    if (part == 0) for (int y = 6; y < 11; y++) sp_set(s, 2, y, c0), sp_set(s, 3, y, c0);
    if (part == 2) for (int y = 6; y < 11; y++) sp_set(s, 12, y, c0), sp_set(s, 13, y, c0);
    if (part == 0) { sp_set(s, 0, 0, 0); sp_set(s, 0, 5, 0); }
    if (part == 2) { sp_set(s, 15, 0, 0); sp_set(s, 15, 5, 0); }
}
static void gen_spike(Sprite *s, int w) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    for (int k = 0; k < 2; k++) {
        float bx = k * 8.f;
        sp_tri(s, bx, 16, bx + 8, 16, bx + 4, 5, p->spike);
        sp_tri(s, bx + 1, 16, bx + 4, 16, bx + 4, 6, p->spikeHi);
    }
    sp_outline(s, C(0x0a0610));
}
static void gen_rune(Sprite *s, int kind, u32 col) {
    /* simple glyph per power in tile centre */
    int cx = 8, cy = 8;
    switch (kind) {
    case PW_DASH: for (int i = 0; i < 5; i++) { sp_set(s, cx - 3 + i, cy - 2 + i / 2, col); sp_set(s, cx - 3 + i, cy + 1 - i / 2, col); } break;
    case PW_FIRE: sp_tri(s, cx - 3, cy + 4, cx + 3, cy + 4, cx, cy - 4, col); sp_set(s, cx, cy + 1, C(0xffffff)); break;
    case PW_LIGHT: for (int i = -3; i <= 3; i++) { sp_set(s, cx + i, cy, col); sp_set(s, cx, cy + i, col); } sp_set(s, cx - 2, cy - 2, col); sp_set(s, cx + 2, cy + 2, col); sp_set(s, cx - 2, cy + 2, col); sp_set(s, cx + 2, cy - 2, col); break;
    }
}
static void gen_break(Sprite *s, int w) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = mixc(p->b1, C(0x6a5a40), 0.35f);
            if (hash2(x, y, 77) < 0.15f) c = mulc(c, 0.85f);
            if (x == 0 || y == 0) c = lighten(c, 0.2f);
            if (x == 15 || y == 15) c = mulc(c, 0.6f);
            s->px[y * 16 + x] = c;
        }
    u32 cr = C(0x2a1a10);
    sp_line(s, 2, 1, 6, 6, cr); sp_line(s, 6, 6, 4, 12, cr); sp_line(s, 6, 6, 12, 4, cr); sp_line(s, 12, 4, 14, 9, cr); sp_line(s, 4, 12, 9, 14, cr);
    gen_rune(s, PW_DASH, C(0x7af07a));
}
static void gen_burn(Sprite *s, int w) {
    (void)w;
    *s = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = (x % 5 == 0) ? C(0x3a2012) : ((y + x / 5 * 3) % 7 == 0 ? C(0x5a3418) : C(0x7a4a22));
            if (hash2(x, y, 9) > 0.9f) c = C(0x9a6230);
            s->px[y * 16 + x] = c;
        }
    /* thorny vines */
    for (int x = 0; x < 16; x++) { int y = 8 + (int)(3 * sinf(x * 0.7f)); sp_set(s, x, y, C(0x2a5a1a)); sp_set(s, x, y + 1, C(0x1a3a10)); if (x % 4 == 0) sp_set(s, x, y - 1, C(0x8ac04a)); }
    gen_rune(s, PW_FIRE, C(0xff8a2a));
}
static void gen_crumble(Sprite *s, int w) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    for (int y = 0; y < 10; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = y == 0 ? p->b2 : y == 9 ? p->b0 : p->b1;
            if (hash2(x, y, 31) > 0.8f) c = mulc(c, 0.8f);
            s->px[y * 16 + x] = c;
        }
    sp_line(s, 4, 0, 6, 9, p->b0); sp_line(s, 11, 0, 9, 9, p->b0);
}
static void gen_spring(Sprite *s, int w) {
    const WPal *p = &WP[w];
    *s = sp_new(16, 16);
    sp_rect(s, 6, 8, 4, 8, C(0xe8dcc0));
    sp_ellipse(s, 8, 7, 8, 5, w == 0 ? C(0xe0403a) : p->acc);
    sp_rect(s, 0, 7, 16, 2, 0);
    sp_ellipse(s, 8, 6, 7.5f, 4.5f, w == 0 ? C(0xe0403a) : p->acc);
    sp_set(s, 5, 4, C(0xffffff)); sp_set(s, 10, 5, C(0xffffff)); sp_set(s, 8, 3, C(0xffffff));
    sp_shade(s, 0.3f, 0.3f);
    sp_outline(s, C(0x1a0a10));
}
static void gen_door(Sprite *s, int w) {
    (void)w;
    *s = sp_new(16, 16);
    sp_rect(s, 0, 0, 16, 16, C(0x2a2228));
    for (int x = 1; x < 16; x += 4) sp_rect(s, x, 0, 2, 16, C(0x6a6270));
    for (int x = 1; x < 16; x += 4) sp_rect(s, x, 0, 1, 16, C(0x9a92a0));
    sp_rect(s, 0, 7, 16, 2, C(0x4a4250));
    gen_rune(s, PW_FIRE, C(0xff6a2a));
}
static void gen_specials(void) {
    tIce = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = C(0x9ad8f4);
            if (((x + y) % 11) == 0) c = C(0xe8f8ff);
            if (y == 0) c = C(0xffffff);
            if (y == 15 || x == 15) c = C(0x5a9ac8);
            tIce.px[y * 16 + x] = WITHA(c, 225);
        }
    tVoid = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            u32 c = hash2(x, y, 5) > 0.5f ? C(0x1a0a2e) : C(0x2a1248);
            if (((x * 3 + y * 2) % 13) == 0) c = C(0x8a4ad8);
            if (x == 0 || y == 0 || x == 15 || y == 15) c = C(0x0a0412);
            tVoid.px[y * 16 + x] = c;
        }
    gen_rune(&tVoid, PW_LIGHT, C(0xfff0a0));
    tShwall = sp_new(16, 16);
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            float n = hash2(x, y, 51);
            u32 c = n > 0.6f ? C(0x2a1440) : C(0x1a0c2c);
            if (((x + y) & 7) == 0) c = C(0x6a3aa6);
            tShwall.px[y * 16 + x] = c;
        }
    tShplat = sp_new(16, 16);
    for (int x = 0; x < 16; x++) for (int y = 0; y < 6; y++) tShplat.px[y * 16 + x] = y == 0 ? C(0xd8a8ff) : y == 5 ? C(0x3a1a5e) : C(0x7a4ac0);
    tLightplat = sp_new(16, 16);
    for (int x = 0; x < 16; x++) for (int y = 0; y < 6; y++) tLightplat.px[y * 16 + x] = y == 0 ? C(0xffffff) : y == 5 ? C(0xc8961e) : C(0xffe27a);
}

/* ---------- decoration sprites ---------- */
static void gen_deco(int w) {
    const WPal *p = &WP[w];
    for (int v = 0; v < 2; v++) {
        Sprite *s;
        /* tuft */
        s = &tDeco[w][D_TUFT][v]; *s = sp_new(16, 16);
        for (int i = 0; i < 5; i++) {
            int x = 2 + i * 3 + (v ? 1 : 0), h = 3 + (int)(hash2(i, v, w) * 4);
            u32 c = (i & 1) ? p->t1 : p->t2;
            if (w == 6) c = (i & 1) ? p->g3 : p->t1;
            for (int y = 0; y < h; y++) sp_set(s, x + (y > h / 2 ? (i & 1) : 0), 15 - y, c);
        }
        /* flower */
        s = &tDeco[w][D_FLOWER][v]; *s = sp_new(16, 16);
        {
            int x = 7 + v * 2;
            for (int y = 9; y < 16; y++) sp_set(s, x, y, p->t0);
            u32 pc = v ? p->acc2 : p->acc;
            if (w == 1) { sp_line(s, x - 3, 7, x + 3, 7, pc); sp_line(s, x, 4, x, 10, pc); sp_line(s, x - 2, 5, x + 2, 9, pc); sp_line(s, x + 2, 5, x - 2, 9, pc); }
            else if (w == 6 || w == 7) { sp_tri(s, x - 2, 12, x + 2, 12, x, 3, pc); sp_set(s, x, 6, C(0xffffff)); }
            else if (w == 2) { sp_tri(s, x - 3, 15, x + 3, 15, x, 6, C(0x2a1a1a)); sp_set(s, x, 7, p->acc); sp_set(s, x, 8, p->acc2); }
            else { sp_ellipse(s, x + .5f, 7, 2.5f, 2.5f, pc); sp_set(s, x, 7, C(0xfff4c0)); }
            if (w == 6) { /* gear sprig */ }
        }
        /* rock */
        s = &tDeco[w][D_ROCK][v]; *s = sp_new(16, 16);
        sp_ellipse(s, 8, 14, 5 + v, 3 + v, w == 2 ? p->g2 : p->g3);
        sp_shade(s, 0.25f, 0.3f);
        /* bush / big plant */
        s = &tDeco[w][D_BUSH][v]; *s = sp_new(16, 16);
        if (w == 0 || w == 3) { sp_ellipse(s, 5, 11, 5, 5, p->t1); sp_ellipse(s, 11, 10, 5, 6, p->t1); sp_ellipse(s, 8, 8, 4, 4, p->t2); if (v) { sp_set(s, 5, 9, p->acc2); sp_set(s, 11, 7, p->acc2); } }
        else if (w == 1) { sp_tri(s, 8, 1, 2, 15, 14, 15, C(0x2a5a5a)); sp_tri(s, 8, 1, 4, 10, 12, 10, C(0xeef6ff)); }
        else if (w == 2) { sp_tri(s, 8, 2, 3, 16, 13, 16, p->g1); sp_line(s, 8, 4, 8, 14, p->acc2); }
        else if (w == 4) { for (int i = 0; i < 3; i++) for (int y = 2 + i * 2; y < 16; y++) sp_set(s, 4 + i * 4 + (int)(1.5f * sinf(y * 0.7f + i)), y, i == 1 ? C(0x2a9a5a) : C(0x1a7a4a)); }
        else if (w == 5) { sp_line(s, 8, 15, 8, 4, p->g3); sp_line(s, 8, 8, 4, 4, p->g3); sp_line(s, 8, 6, 12, 2, p->g3); sp_line(s, 8, 10, 12, 8, p->g3); }
        else if (w == 6) { sp_ellipse(s, 8, 9, 6, 6, p->t0); sp_ellipse(s, 8, 9, 3, 3, 0); for (int a = 0; a < 8; a++) sp_rect(s, 8 + (int)(7 * cosf(a * .785f)) - 1, 9 + (int)(7 * sinf(a * .785f)) - 1, 2, 2, p->t0); }
        else { sp_tri(s, 8, 1, 5, 15, 11, 15, p->t1); sp_tri(s, 8, 1, 7, 15, 9, 15, p->t2); }
        sp_shade(s, 0.2f, 0.25f);
        /* hanging from ceiling */
        s = &tDeco[w][D_HANG][v]; *s = sp_new(16, 16);
        if (w == 0 || w == 4) { for (int y = 0; y < 10 + v * 4; y++) { sp_set(s, 6 + (int)(1.5f * sinf(y * .6f)), y, p->t1); if (y % 3 == 0) sp_set(s, 7 + (int)(1.5f * sinf(y * .6f)), y, p->t2); } }
        else if (w == 1) { sp_tri(s, 4, 0, 10, 0, 7, 12 + v * 3, C(0xc8eaff)); sp_line(s, 6, 0, 7, 10, C(0xffffff)); }
        else if (w == 2 || w == 5 || w == 7) { sp_tri(s, 3, 0, 12, 0, 7, 11 + v * 4, p->g2); }
        else if (w == 6) { for (int y = 0; y < 14; y += 2) { sp_rect(s, 7, y, 2, 1, p->g3); sp_rect(s, 6, y + 1, 1, 1, p->g3); sp_rect(s, 9, y + 1, 1, 1, p->g3); } }
        else { for (int y = 0; y < 12; y++) sp_set(s, 8, y, C(0xffffff)); }
        sp_outline(s, 0);
        /* big feature: tree stump, crystals, statue... */
        s = &tDeco[w][D_FEATURE][v]; *s = sp_new(16, 16);
        if (w == 0) { if (v) { sp_ellipse(s, 8, 12, 6, 4, C(0xd0503a)); sp_rect(s, 6, 12, 4, 4, C(0xf0e0c8)); sp_set(s, 5, 10, C(0xffffff)); sp_set(s, 10, 11, C(0xffffff)); } else { sp_rect(s, 3, 6, 10, 10, C(0x6a4428)); sp_rect(s, 3, 5, 10, 2, C(0xc8a060)); sp_ellipse(s, 8, 6, 3, 1, C(0x8a6438)); } }
        else if (w == 1 || w == 7) { sp_tri(s, 5, 16, 9, 16, 7, 2, p->acc); sp_tri(s, 9, 16, 13, 16, 11, 7, p->acc); sp_tri(s, 2, 16, 6, 16, 3, 9, lighten(p->acc, 0.3f)); }
        else if (w == 2) { sp_rect(s, 4, 4, 8, 12, C(0x3a2a28)); sp_rect(s, 5, 5, 6, 3, p->acc2); }
        else if (w == 3) { sp_rect(s, 5, 2, 6, 14, C(0xe8dcc0)); sp_rect(s, 4, 1, 8, 2, C(0xfff8e0)); sp_rect(s, 7, 4, 1, 11, C(0xc8b898)); }
        else if (w == 4) { for (int i = 0; i < 4; i++) sp_thick(s, 8, 15, 3 + i * 3.3f, 4 + (i & 1) * 3, 0.8f, p->acc); }
        else if (w == 5) { sp_rect(s, 6, 3, 4, 13, C(0x2a2236)); sp_ellipse(s, 8, 4, 4, 3, C(0x3a2a4a)); sp_set(s, 7, 4, p->acc2); sp_set(s, 9, 4, p->acc2); }
        else { sp_ellipse(s, 8, 9, 7, 7, p->b1); sp_ellipse(s, 8, 9, 2, 2, p->acc); sp_rect(s, 7, 3, 2, 5, p->t2); }
        sp_shade(s, 0.25f, 0.3f); sp_outline(s, C(0x0a0610));
        /* lamp */
        s = &tDeco[w][D_LAMP][v]; *s = sp_new(16, 16);
        if (w == 6) { sp_rect(s, 7, 0, 2, 8, p->g3); sp_ellipse(s, 8, 10, 3, 3, C(0xfff0a0)); }
        else if (w == 0 || w == 4) { sp_ellipse(s, 8, 8, 3, 4, p->acc == C(0xf6d860) ? C(0xc8ffb0) : C(0x9af0ff)); sp_set(s, 8, 6, C(0xffffff)); for (int y = 12; y < 16; y++) sp_set(s, 8, y, p->t0); }
        else { sp_tri(s, 5, 15, 11, 15, 8, 4, p->acc); sp_set(s, 8, 9, C(0xffffff)); }
        sp_outline(s, C(0x0a0610));
    }
}
static void art_tiles(void) {
    for (int w = 0; w < 8; w++) {
        for (int e = 0; e < 16; e++) { for (int v = 0; v < 3; v++) gen_solid(&tSolid[w][e][v], w, e, v); gen_brick(&tBrick[w][e], w, e); }
        for (int i = 0; i < 3; i++) gen_oneway(&tOne[w][i], w, i);
        gen_spike(&tSpike[w], w); gen_break(&tBreak[w], w); gen_burn(&tBurn[w], w); gen_crumble(&tCrumble[w], w); gen_spring(&tSpring[w], w); gen_door(&tDoor[w], w);
        gen_deco(w);
    }
    gen_specials();
}

/* ---------- parallax backgrounds (512 wide, tile horizontally) ---------- */
#define BGW 512
static Sprite bgFar[8], bgMid[8], bgNear[8];
static float ridge(int x, int seed, float sc, float amp) {
    float v = 0, a = amp, f = sc;
    for (int o = 0; o < 4; o++) { v += a * sinf(x * f * 6.2831853f / BGW + hash2(o, seed, 3) * 6.28f); a *= 0.5f; f *= 2; }
    return v;
}
static void bg_fill_col(Sprite *s, int x, int top, u32 c, u32 hi, u32 fog, int fogStart) {
    for (int y = imax(0, top); y < s->h; y++) {
        u32 cc = y <= top + 1 ? hi : c;
        if (fogStart > 0 && y > fogStart) { float t = clampf((y - fogStart) / 60.f, 0, 1); if (dith(x, y, t * 0.7f)) cc = fog; }
        s->px[y * s->w + x] = cc;
    }
}
static void draw_tree(Sprite *s, int x, int base, int h, u32 trunk, u32 leaf, u32 leafHi, int kind) {
    sp_rect(s, x - 1, base - h, 3, h, trunk);
    if (kind == 0) { /* round canopy */
        sp_ellipse(s, x, base - h, h * 0.45f, h * 0.38f, leaf);
        sp_ellipse(s, x - h * 0.15f, base - h - h * 0.12f, h * 0.25f, h * 0.2f, leafHi);
    } else if (kind == 1) { /* pine */
        for (int i = 0; i < 4; i++) sp_tri(s, x - h * 0.3f + i * 2, base - h * 0.3f - i * h * 0.18f, x + h * 0.3f - i * 2, base - h * 0.3f - i * h * 0.18f, x, base - h * 0.55f - i * h * 0.18f, i == 3 ? leafHi : leaf);
    } else { /* dead twisted tree */
        sp_line(s, x, base - h, x - h / 3, base - h - h / 3, trunk); sp_line(s, x, base - h * 2 / 3, x + h / 3, base - h, trunk);
        sp_line(s, x - h / 6, base - h - h / 6, x - h / 3 - 3, base - h - h / 6, trunk);
    }
}
static void draw_gear(Sprite *s, float cx, float cy, float r, u32 c, u32 hole) {
    sp_ellipse(s, cx, cy, r, r, c);
    int teeth = (int)(r * 0.8f) + 6;
    for (int t = 0; t < teeth; t++) {
        float a = t * 6.2831853f / teeth;
        sp_ellipse(s, cx + cosf(a) * (r + 2), cy + sinf(a) * (r + 2), 2.2f, 2.2f, c);
    }
    sp_ellipse(s, cx, cy, r * 0.35f, r * 0.35f, hole);
}
static void art_backgrounds(void) {
    for (int w = 0; w < 8; w++) {
        const WPal *p = &WP[w];
        Sprite *f = &bgFar[w], *m = &bgMid[w], *n = &bgNear[w];
        *f = sp_new(BGW, SH); *m = sp_new(BGW, SH); *n = sp_new(BGW, SH);
        Rng r = {(u32)(w * 7919 + 17)};
        /* far layer: mountain / cloud ridges */
        for (int x = 0; x < BGW; x++) {
            int top;
            switch (w) {
            case 0: top = 110 + (int)ridge(x, w, 2, 22); break;
            case 1: top = 95 + (int)(ridge(x, w, 3, 30) - fabsf(ridge(x, w + 9, 5, 10))); break;
            case 2: top = 120 + (int)ridge(x, w, 2, 18); break;
            case 3: top = 150 + (int)ridge(x, w, 4, 12); break;
            case 4: top = 120 + (int)ridge(x, w, 2, 15); break;
            case 5: top = 100 + (int)ridge(x, w, 3, 25); break;
            case 6: top = 110 + (int)ridge(x, w, 2, 8); break;
            default: top = 140 + (int)ridge(x, w, 3, 20); break;
            }
            bg_fill_col(f, x, top, p->far, p->farHi, p->sky2, top + 20);
        }
        if (w == 1) for (int x = 0; x < BGW; x++) for (int y = 0; y < SH; y++) { u32 c = f->px[y * BGW + x]; if (c == p->far && hash2(x / 2, y / 3, 8) > 0.7f && y < 130) f->px[y * BGW + x] = p->farHi; }
        if (w == 2) { /* volcano cone with lava streak */
            for (int k = 0; k < 2; k++) { int vx = 120 + k * 260; sp_tri(f, vx - 90, SH, vx + 90, SH, vx, 60, p->far); sp_rect(f, vx - 8, 60, 16, 4, p->acc2); for (int y = 64; y < 150; y++) sp_set(f, vx + (int)(6 * sinf(y * 0.1f)), y, p->acc2); }
        }
        if (w == 6) for (int k = 0; k < 5; k++) draw_gear(f, rni(&r, 0, BGW), rni(&r, 70, 150), rni(&r, 20, 40), p->farHi, p->sky1);
        if (w == 7) for (int k = 0; k < 9; k++) { int cx = rni(&r, 0, BGW), cy = rni(&r, 50, 150), rw = rni(&r, 18, 40); sp_ellipse(f, cx, cy, rw, 5, p->farHi); sp_tri(f, cx - rw, cy, cx + rw, cy, cx, cy + rw, p->far); }
        if (w == 3) for (int k = 0; k < 14; k++) { int cx = rni(&r, 0, BGW), cy = rni(&r, 90, 160); for (int b = 0; b < 5; b++) sp_ellipse(f, cx + b * 9 - 18, cy - (b % 2) * 5, 12, 9, b % 2 ? p->farHi : C(0xe8eefc)); }
        /* mid layer */
        switch (w) {
        case 0:
            for (int x = 0; x < BGW; x++) bg_fill_col(m, x, 160 + (int)ridge(x, 41, 3, 8), p->mid, p->midHi, 0, 0);
            for (int k = 0; k < 22; k++) { int x = (k * 23 + rni(&r, 0, 12)) % BGW; draw_tree(m, x, 165, rni(&r, 30, 55), C(0x2a3a2a), p->mid, p->midHi, 0); }
            /* waterfall */
            for (int y = 60; y < 165; y++) for (int x = 300; x < 312; x++) sp_set(m, x, y, (x + y / 2) % 5 == 0 ? C(0xffffff) : C(0x9ad8f0));
            sp_rect(m, 292, 50, 28, 12, p->mid);
            break;
        case 1:
            for (int x = 0; x < BGW; x++) bg_fill_col(m, x, 165 + (int)ridge(x, 42, 2, 6), C(0xdce8fa), C(0xffffff), 0, 0);
            for (int t = 0; t < 2; t++) { /* ice castle */
                int cx = 140 + t * 256;
                sp_rect(m, cx - 30, 110, 60, 60, p->mid); sp_rect(m, cx - 40, 90, 14, 80, p->mid); sp_rect(m, cx + 26, 90, 14, 80, p->mid); sp_rect(m, cx - 6, 70, 12, 50, p->midHi);
                sp_tri(m, cx - 42, 90, cx - 24, 90, cx - 33, 68, p->midHi); sp_tri(m, cx + 24, 90, cx + 42, 90, cx + 33, 68, p->midHi); sp_tri(m, cx - 8, 70, cx + 8, 70, cx, 48, C(0xffffff));
                for (int wy = 0; wy < 3; wy++) sp_rect(m, cx - 20 + wy * 16, 125, 5, 8, C(0x2a3a64));
            }
            for (int k = 0; k < 12; k++) draw_tree(m, rni(&r, 0, BGW), 172, rni(&r, 26, 40), C(0x3a4a5a), C(0x4a6a8a), C(0xeef4ff), 1);
            break;
        case 2:
            for (int x = 0; x < BGW; x++) bg_fill_col(m, x, 140 + (int)fabsf(ridge(x, 43, 4, 30)), p->mid, p->midHi, 0, 0);
            for (int k = 0; k < 4; k++) { int x = rni(&r, 20, BGW - 20); for (int y = 100; y < SH; y++) for (int i = -2; i <= 2; i++) sp_set(m, x + i + (int)(2 * sinf(y * 0.2f)), y, i == 0 ? p->acc : p->acc2); }
            break;
        case 3:
            for (int k = 0; k < 7; k++) { /* floating islands with waterfalls */
                int cx = k * 73 + rni(&r, 0, 30), cy = rni(&r, 60, 130), rw = rni(&r, 18, 34);
                sp_tri(m, cx - rw, cy, cx + rw, cy, cx + rni(&r, -5, 5), cy + rw + 10, p->mid);
                sp_rect(m, cx - rw, cy - 3, rw * 2, 4, C(0x52c464));
                if (k & 1) for (int y = cy + 4; y < cy + 70; y++) sp_set(m, cx + 4, y, (y & 3) ? C(0xd0ecff) : C(0xffffff));
                draw_tree(m, cx - rw / 2, cy - 2, 12, C(0x6a5a4a), C(0x3aa45a), C(0x7ae07a), 0);
            }
            break;
        case 4:
            for (int x = 0; x < BGW; x++) bg_fill_col(m, x, 170 + (int)ridge(x, 44, 3, 6), p->mid, p->midHi, 0, 0);
            for (int k = 0; k < 8; k++) { /* ruined columns and domes */
                int cx = k * 64 + rni(&r, 0, 30), h = rni(&r, 40, 100);
                sp_rect(m, cx, 170 - h, 12, h, p->midHi); sp_rect(m, cx - 2, 170 - h, 16, 4, p->midHi);
                if (k % 3 == 0) sp_ellipse(m, cx + 30, 140, 24, 20, p->mid);
            }
            for (int k = 0; k < 16; k++) { int x = rni(&r, 0, BGW); for (int y = 130 + rni(&r, 0, 30); y < SH; y++) sp_set(m, x + (int)(2 * sinf(y * 0.15f + k)), y, C(0x1a5a4a)); }
            break;
        case 5:
            for (int x = 0; x < BGW; x++) bg_fill_col(m, x, 150 + (int)ridge(x, 45, 3, 10), p->mid, p->midHi, 0, 0);
            for (int k = 0; k < 3; k++) { int cx = 80 + k * 170; sp_rect(m, cx - 25, 80, 50, 80, p->mid); for (int s2 = -1; s2 <= 1; s2++) { sp_rect(m, cx + s2 * 25 - 4, 50, 8, 40, p->mid); sp_tri(m, cx + s2 * 25 - 7, 50, cx + s2 * 25 + 7, 50, cx + s2 * 25, 28, p->midHi); } sp_rect(m, cx - 4, 110, 8, 10, C(0x7a3aa0)); }
            for (int k = 0; k < 10; k++) draw_tree(m, rni(&r, 0, BGW), 158, rni(&r, 25, 45), p->midHi, 0, 0, 2);
            break;
        case 6:
            for (int k = 0; k < 6; k++) draw_gear(m, k * 90 + rni(&r, 0, 30), rni(&r, 80, 160), rni(&r, 16, 32), p->mid, 0);
            for (int k = 0; k < 6; k++) { int x = rni(&r, 0, BGW); sp_rect(m, x, 0, 8, SH, p->midHi); sp_rect(m, x + 2, 0, 2, SH, lighten(p->midHi, 0.2f)); }
            break;
        default:
            for (int k = 0; k < 10; k++) { int cx = rni(&r, 0, BGW), cy = rni(&r, 40, 170), rw = rni(&r, 8, 22); sp_rect(m, cx - rw, cy, rw * 2, 3, p->midHi); sp_tri(m, cx - rw, cy + 3, cx + rw, cy + 3, cx, cy + rw * 2, p->mid); }
            /* the citadel */
            sp_rect(m, 230, 40, 50, 140, p->mid); sp_rect(m, 210, 70, 16, 110, p->mid); sp_rect(m, 284, 70, 16, 110, p->mid);
            sp_tri(m, 226, 40, 284, 40, 255, 5, p->mid);
            for (int y = 50; y < 170; y += 14) sp_rect(m, 252, y, 6, 6, C(0xc8a0ff));
            break;
        }
        /* near layer */
        switch (w) {
        case 0: for (int x = 0; x < BGW; x++) bg_fill_col(n, x, 196 + (int)ridge(x, 51, 4, 6), p->nearc, p->nearHi, 0, 0);
            for (int k = 0; k < 8; k++) { int x = k * 64 + rni(&r, 0, 20); sp_rect(n, x, 0, 10, 200, C(0x1a2a1c)); sp_rect(n, x + 2, 0, 2, 200, C(0x2a3a2a)); sp_ellipse(n, x + 5, 0, 30, 18, p->nearc); }
            break;
        case 1: for (int x = 0; x < BGW; x++) bg_fill_col(n, x, 200 + (int)ridge(x, 52, 3, 5), C(0xc8d8f0), C(0xffffff), 0, 0); break;
        case 2: for (int x = 0; x < BGW; x++) bg_fill_col(n, x, 190 + (int)fabsf(ridge(x, 53, 5, 14)), p->nearc, p->acc2, 0, 0); break;
        case 3: for (int k = 0; k < 10; k++) { int cx = rni(&r, 0, BGW), cy = rni(&r, 175, 210); for (int b = 0; b < 4; b++) sp_ellipse(n, cx + b * 12, cy - (b & 1) * 6, 14, 10, C(0xffffff)); } break;
        case 4: for (int k = 0; k < 14; k++) { int x = rni(&r, 0, BGW); for (int y = 150; y < SH; y++) { sp_set(n, x + (int)(3 * sinf(y * 0.1f + k)), y, C(0x0f4a3a)); sp_set(n, x + 1 + (int)(3 * sinf(y * 0.1f + k)), y, C(0x1a6a4a)); } } break;
        case 5: for (int k = 0; k < 6; k++) { int x = rni(&r, 0, BGW); for (int y = 0; y < SH; y++) { int dx = (int)(6 * sinf(y * 0.05f + k)); sp_set(n, x + dx, y, C(0x1a0a28)); sp_set(n, x + dx + 1, y, C(0x1a0a28)); if (y % 9 == 0) sp_rect(n, x + dx - 3, y, 3, 1, C(0x1a0a28)); } } break;
        case 6: for (int k = 0; k < 5; k++) { int x = rni(&r, 0, BGW); for (int y = 0; y < 120; y += 4) { sp_rect(n, x, y, 4, 3, C(0x2a2018)); sp_rect(n, x + 1, y + 3, 2, 1, C(0x1a140c)); } } break;
        default: for (int k = 0; k < 12; k++) { int cx = rni(&r, 0, BGW), cy = rni(&r, 160, 216); sp_tri(n, cx - 6, cy + 30, cx + 6, cy + 30, cx, cy - 20, C(0x2a1a4a)); sp_tri(n, cx - 2, cy + 30, cx + 2, cy + 30, cx, cy - 18, C(0x5a3a9a)); } break;
        }
    }
}

/* ---------- Kael (player) ---------- */
static const char KAEL_KEYS[] = ".ohHdsSewcCtTlbgpPBK";
static const u32 KAEL_COLS[] = {0, C(0x1a1020), C(0xc8602a), C(0xf09a50), C(0x86381e), C(0xf6c8a0), C(0xd09070), C(0x1a1020), C(0xffffff), C(0xe8404a), C(0xa0203a),
                                C(0x3a78d0), C(0x28489a), C(0x70acf0), C(0x6a4020), C(0x80f8ff), C(0x3a3050), C(0x262038), C(0x7a4a26), C(0x4a2a18)};
static const char *K_HEAD[11] = {
    "......oooo......", "....ooHHHhoo....", "...oHHhhhhhho...", "..odhhhhhhhhho..", "..odhhhhhhhhhho.", "..odhhhsshhshho.",
    "..odhhssssssso..", "...odsssswesso..", "...odSssssssso..", "....oSSssSsso...", "......ooooo....."};
static const char *K_BODY[2][7] = {
    {"....oCcccco.....", "...otTcccttto...", "..olttttttttlo..", "..osTtttttttso..", "...oTtttttTo....", "...obbbgbbbo....", "...oppppppo....."},
    {"..s.oCcccco.s...", "..sotTcccttos...", "...ottttttto....", "...oTttttttTo...", "...oTtttttTo....", "...obbbgbbbo....", "...oppppppo....."}};
static const char *K_LEGS[7][5] = {
    {"...oppoopppo....", "...oPpo.oPpo....", "...oBBo.oBBo....", "..oBBKo.oBBKo...", "..oooo..oooo...."}, /* stand */
    {"...oppo.oppo....", "..oPpo...oPpo...", "..oBBo...oBBo...", ".oBBKo...oBBKo..", ".oooo.....oooo.."}, /* stride */
    {"....oppppo......", "....oPpPpo......", "....oBBBBo......", "...oBBKBBKo.....", "...oooooooo....."}, /* passing */
    {"...oppo.oppo....", "...oPpo..oPpo...", "..oBBo....oBBo..", "..oBKo....oBKo..", "..ooo......ooo.."}, /* stride 2 */
    {"...opppppo......", "...oPpoPpo......", "..oBBooBBo......", "..oKoo.oKo......", "................"}, /* jump tuck */
    {"..oppo..oppo....", "..oPpo..oPpo....", "..oBBo..oBBo....", "..oBBo..oBBo....", "..oooo..oooo...."}, /* fall */
    {"...oppppppo.....", "..oPpo..oPpo....", ".oBBo....oBBo...", ".oKo......oKo...", "................"}, /* glide/swim */
};
enum { KA_IDLE0, KA_IDLE1, KA_RUN0, KA_RUN1, KA_RUN2, KA_RUN3, KA_JUMP, KA_FALL, KA_ATK, KA_HURT, KA_GLIDE, KA_DASH, KA_N };
static Sprite kael[KA_N];
static void build_kael_frame(Sprite *out, int body, int legs, int bob) {
    const char *rows[23];
    for (int i = 0; i < 11; i++) rows[i] = K_HEAD[i];
    for (int i = 0; i < 7; i++) rows[11 + i] = K_BODY[body][i];
    for (int i = 0; i < 5; i++) rows[18 + i] = K_LEGS[legs][i];
    Sprite s = sp_str(rows, 23, KAEL_KEYS, KAEL_COLS);
    *out = sp_new(16, 24);
    for (int y = 0; y < 23; y++) for (int x = 0; x < 16; x++) {
        int sy = y + 1 + bob;
        if (y >= 18) sy = y + 1; /* legs don't bob */
        if (sy >= 0 && sy < 24) out->px[sy * 16 + x] = s.px[y * 16 + x] ? s.px[y * 16 + x] : out->px[sy * 16 + x];
    }
    free(s.px);
}
static void art_kael(void) {
    build_kael_frame(&kael[KA_IDLE0], 0, 0, 0);
    build_kael_frame(&kael[KA_IDLE1], 0, 0, 1);
    build_kael_frame(&kael[KA_RUN0], 0, 1, 0);
    build_kael_frame(&kael[KA_RUN1], 0, 2, -1);
    build_kael_frame(&kael[KA_RUN2], 0, 3, 0);
    build_kael_frame(&kael[KA_RUN3], 0, 2, -1);
    build_kael_frame(&kael[KA_JUMP], 1, 4, 0);
    build_kael_frame(&kael[KA_FALL], 1, 5, 0);
    build_kael_frame(&kael[KA_ATK], 0, 1, 0);
    build_kael_frame(&kael[KA_HURT], 1, 5, 0);
    build_kael_frame(&kael[KA_GLIDE], 1, 6, 0);
    build_kael_frame(&kael[KA_DASH], 0, 6, 1);
}

/* ---------- NPC sprites (16x24) ---------- */
enum { NPC_FENN, NPC_HALVARD, NPC_IGNIS, NPC_NEREA, NPC_MARA, NPC_N };
static Sprite npcSpr[NPC_N][2];
static void art_npcs(void) {
    for (int f = 0; f < 2; f++) {
        Sprite *s;
        /* Fenn — fox merchant with huge backpack */
        s = &npcSpr[NPC_FENN][f]; *s = sp_new(20, 26);
        sp_rect(s, 1, 8, 8, 12, C(0x7a5030)); sp_rect(s, 2, 9, 6, 3, C(0xa87040)); /* pack */
        sp_ellipse(s, 11, 16, 5, 6, C(0xe8782a)); sp_ellipse(s, 11, 18, 3, 3, C(0xfff0dc));
        sp_ellipse(s, 12, 8 + f, 5, 4.5f, C(0xe8782a)); sp_tri(s, 8, 6 + f, 10, 6 + f, 8.5f, 1 + f, C(0xe8782a)); sp_tri(s, 13, 5 + f, 15, 5 + f, 14.5f, 0 + f, C(0xe8782a));
        sp_ellipse(s, 15, 10 + f, 2.5f, 1.6f, C(0xfff0dc)); sp_set(s, 17, 9 + f, C(0x1a1020));
        sp_rect(s, 8, 21, 2, 4, C(0x3a2a1a)); sp_rect(s, 12, 21, 2, 4, C(0x3a2a1a));
        sp_ellipse(s, 4, 22, 3, 2, C(0xe8782a)); sp_set(s, 2, 23, C(0xffffff));
        sp_shade(s, 0.2f, 0.25f); sp_set(s, 13, 8 + f, C(0x1a1020)); sp_set(s, 13, 7 + f, C(0xffffff)); sp_outline(s, C(0x1a1020));
        /* Halvard — knight of the frozen guard */
        s = &npcSpr[NPC_HALVARD][f]; *s = sp_new(20, 26);
        sp_rect(s, 5, 11, 10, 10, C(0x6a86b8)); sp_rect(s, 6, 12, 8, 2, C(0x9ab8e8));
        sp_ellipse(s, 10, 7, 5, 5, C(0x8aa4d0)); sp_rect(s, 8, 6, 6, 2, C(0x1a2038)); sp_tri(s, 7, 2, 13, 2, 8 + f, -3, C(0x3a8ae0));
        sp_rect(s, 6, 21, 3, 4, C(0x3a4a6a)); sp_rect(s, 11, 21, 3, 4, C(0x3a4a6a));
        sp_rect(s, 15, 6 - f, 2, 18, C(0xc8d8f0)); sp_rect(s, 13, 14, 6, 2, C(0x8a6a3a));
        sp_rect(s, 3, 12, 3, 8, C(0x2a4a8a));
        sp_shade(s, 0.25f, 0.3f); sp_outline(s, C(0x0a0c18));
        /* Ignis — old fire keeper */
        s = &npcSpr[NPC_IGNIS][f]; *s = sp_new(20, 26);
        sp_tri(s, 3, 25, 17, 25, 10, 9, C(0xa02a2a)); sp_rect(s, 6, 12, 8, 3, C(0xd84a3a));
        sp_ellipse(s, 10, 7, 4, 4, C(0xe8b88a)); sp_tri(s, 6, 9, 14, 9, 10, 17, C(0xf0f0f0)); sp_rect(s, 6, 3, 8, 2, C(0xdcdcdc));
        sp_set(s, 11, 6, C(0x1a1020)); sp_set(s, 8, 6, C(0x1a1020));
        sp_rect(s, 16, 4, 2, 21, C(0x6a4020)); sp_ellipse(s, 17, 3 - f, 2, 3, C(0xffb02e)); sp_set(s, 17, 3 - f, C(0xffffff));
        sp_shade(s, 0.2f, 0.3f); sp_outline(s, C(0x1a0a0a));
        /* Nerea — queen of the sunken kingdom */
        s = &npcSpr[NPC_NEREA][f]; *s = sp_new(20, 26);
        sp_ellipse(s, 10, 19, 4, 6, C(0x2ab0a0)); sp_tri(s, 6, 25, 14, 25, 10 + (f ? 2 : -2), 20, C(0x1a8a8a)); sp_tri(s, 4, 26, 16, 26, 10, 23, C(0x6ae0d0));
        sp_rect(s, 7, 10, 6, 6, C(0xf0c8b0)); sp_ellipse(s, 10, 7, 4, 4, C(0xf0c8b0));
        sp_ellipse(s, 9, 7, 5, 6, C(0x8a4ad0)); sp_ellipse(s, 11, 8, 3, 3, C(0xf0c8b0)); sp_set(s, 12, 8, C(0x1a1020));
        sp_tri(s, 6, 3, 14, 3, 10, -1, C(0xffd84a)); sp_set(s, 10, 1, C(0xff7a9a));
        sp_shade(s, 0.2f, 0.25f); sp_outline(s, C(0x0a1020));
        /* Mara — village elder */
        s = &npcSpr[NPC_MARA][f]; *s = sp_new(20, 26);
        sp_tri(s, 4, 25, 16, 25, 10, 10, C(0x5a6a3a)); sp_ellipse(s, 10, 8, 4, 4, C(0xe0b090)); sp_ellipse(s, 10, 6, 5, 4, C(0xc8c8d0));
        sp_rect(s, 3, 6 + f, 1, 19, C(0x7a5a3a)); sp_set(s, 11, 8, C(0x1a1020));
        sp_shade(s, 0.2f, 0.25f); sp_outline(s, C(0x101010));
    }
}

/* ---------- enemies: 24 species ---------- */
typedef struct { int beh, hp, stomp, w, h, shoot; float speed; const char *name; } Species;
static const Species SPECIES[24] = {
    {B_WALKER, 1, 1, 14, 12, 0, 0.5f, "Spruitslijm"}, {B_FLYER, 1, 1, 14, 12, 0, 0.8f, "Doornbij"}, {B_WALKER, 2, 1, 16, 12, 0, 0.35f, "Mosschild"},
    {B_WALKER, 2, 1, 16, 12, 0, 1.0f, "Sneeuwwolfje"}, {B_SWOOPER, 1, 1, 14, 10, 0, 1.2f, "IJsvleermuis"}, {B_TURRET, 2, 0, 14, 16, PR_ICICLE, 0, "Rijpspuwer"},
    {B_WALKER, 2, 0, 16, 10, 0, 0.4f, "Magmaslak"}, {B_FLYER, 2, 1, 14, 14, PR_EFIRE, 0.6f, "Vuurduiveltje"}, {B_JUMPER, 1, 0, 14, 12, 0, 0, "Lavavis"},
    {B_WALKER, 1, 1, 16, 12, 0, 0.5f, "Wolkenpluis"}, {B_FLYER, 1, 1, 12, 12, 0, 1.0f, "Windgeest"}, {B_SWOOPER, 2, 1, 16, 12, 0, 1.6f, "Stormvalk"},
    {B_WALKER, 2, 1, 16, 10, 0, 0.6f, "Rifkrab"}, {B_FLYER, 1, 0, 12, 14, 0, 0.4f, "Gloeikwal"}, {B_SWIMMER, 2, 0, 14, 14, 0, 0.7f, "Kogelvis"},
    {B_CHASER, 2, 1, 14, 14, 0, 0.7f, "Schim"}, {B_WALKER, 3, 1, 14, 18, 0, 0.5f, "Schaduwsoldaat"}, {B_TURRET, 3, 0, 16, 16, PR_EORB, 0, "Waakoog"},
    {B_WALKER, 2, 1, 14, 16, 0, 0.6f, "Klokwerkrobot"}, {B_FLYER, 2, 1, 14, 12, PR_EORB, 0.7f, "Tandwieldrone"}, {B_TURRET, 3, 0, 16, 14, PR_GEAR, 0, "Kanontoren"},
    {B_CHASER, 3, 1, 14, 16, 0, 0.9f, "Leegtegeest"}, {B_TURRET, 4, 0, 14, 18, PR_VOIDORB, 0, "Kristalwachter"}, {B_WALKER, 4, 1, 16, 18, 0, 0.7f, "Leegteridder"},
};
static Sprite enemySpr[24][2];
static void eyes(Sprite *s, int x, int y, int big) {
    sp_rect(s, x, y, big ? 2 : 1, 2, C(0xffffff)); sp_set(s, x + (big ? 1 : 0), y + 1, C(0x100810));
    sp_rect(s, x + 3, y, big ? 2 : 1, 2, C(0xffffff)); sp_set(s, x + 3 + (big ? 1 : 0), y + 1, C(0x100810));
}
static void art_enemies(void) {
    for (int sp = 0; sp < 24; sp++)
        for (int f = 0; f < 2; f++) {
            Sprite *s = &enemySpr[sp][f];
            *s = sp_new(24, 24);
            float b = f ? 1 : 0;
            switch (sp) {
            case 0: sp_ellipse(s, 12, 17 + b * 0.5f, 7 + b, 6 - b, C(0x5ac85a)); sp_line(s, 12, 11, 12, 7, C(0x2a7a2a)); sp_ellipse(s, 10, 7, 2.5f, 1.5f, C(0x8af06a)); sp_ellipse(s, 14.5f, 6, 2.5f, 1.5f, C(0x8af06a)); break;
            case 1: sp_ellipse(s, 12, 13, 6, 5, C(0xf4c430)); for (int i = -4; i <= 4; i += 3) sp_rect(s, 12 + i, 9, 1, 9, C(0x2a2020)); sp_ellipse(s, 9, 6 + b * 2, 4, 2.5f, C(0xe0f4ff)); sp_ellipse(s, 15, 6 + b * 2, 4, 2.5f, C(0xe0f4ff)); sp_tri(s, 5, 13, 7, 12, 3, 14, C(0x2a2020)); break;
            case 2: sp_ellipse(s, 12, 15, 8, 6, C(0x3a8a3a)); sp_rect(s, 4, 15, 16, 6, 0); sp_ellipse(s, 12, 15, 8, 5, C(0x3a8a3a)); sp_rect(s, 4, 18, 16, 3, C(0x5a3a2a)); for (int i = 0; i < 3; i++) sp_rect(s, 6 + i * 5, 21, 2, 2 - (int)b * (i & 1), C(0x2a1a10)); sp_ellipse(s, 20, 17, 3, 3, C(0x5a3a2a)); break;
            case 3: sp_ellipse(s, 11, 15, 7, 5, C(0xf0f4ff)); sp_ellipse(s, 18, 11, 4, 4, C(0xf0f4ff)); sp_tri(s, 16, 8, 18, 8, 16, 4, C(0xf0f4ff)); sp_tri(s, 19, 8, 21, 8, 20, 4, C(0xf0f4ff)); sp_ellipse(s, 21, 12, 2, 1.5f, C(0xc8d8f0)); sp_rect(s, 6 + (int)b, 19, 2, 4, C(0xc8d8f0)); sp_rect(s, 14 - (int)b, 19, 2, 4, C(0xc8d8f0)); sp_ellipse(s, 4, 12, 3, 2, C(0xf0f4ff)); break;
            case 4: sp_ellipse(s, 12, 12, 4, 4, C(0x4a6ab0)); sp_tri(s, 8, 11, 1, 8 + b * 6, 3, 15, C(0x7a9ae0)); sp_tri(s, 16, 11, 23, 8 + b * 6, 21, 15, C(0x7a9ae0)); sp_tri(s, 9, 9, 11, 9, 10, 6, C(0x4a6ab0)); sp_tri(s, 13, 9, 15, 9, 14, 6, C(0x4a6ab0)); break;
            case 5: sp_tri(s, 4, 22, 20, 22, 12, 4, C(0x9ad8f8)); sp_tri(s, 8, 22, 16, 22, 12, 8, C(0xd8f4ff)); sp_rect(s, 9, 12, 6, 3, C(0x1a3a6a)); sp_rect(s, 11 + (int)b, 13, 2, 1, C(0xffffff)); break;
            case 6: sp_ellipse(s, 12, 18, 9, 4, C(0x2a1a1a)); for (int i = 0; i < 4; i++) sp_ellipse(s, 6 + i * 4, 15 - b, 2, 2, C(0xff8a2a)); sp_ellipse(s, 20, 17, 2.5f, 3, C(0x3a2a2a)); break;
            case 7: sp_ellipse(s, 12, 13, 5, 5, C(0xe0402a)); sp_tri(s, 8, 9, 10, 9, 7, 4, C(0x7a1a10)); sp_tri(s, 14, 9, 16, 9, 17, 4, C(0x7a1a10)); sp_tri(s, 7, 13, 2, 9 + b * 4, 4, 15, C(0xff8a4a)); sp_tri(s, 17, 13, 22, 9 + b * 4, 20, 15, C(0xff8a4a)); sp_tri(s, 10, 18, 14, 18, 12, 22, C(0xe0402a)); break;
            case 8: sp_ellipse(s, 12, 13, 8, 5, C(0xff6a1e)); sp_tri(s, 3, 13, 0, 8, 0, 18, C(0xffb02e)); sp_tri(s, 10, 9, 16, 9, 12, 4 + b, C(0xffd84a)); sp_rect(s, 17, 14, 3, 1, C(0x5a1a0a)); break;
            case 9: for (int i = 0; i < 4; i++) sp_ellipse(s, 6 + i * 4, 14 - (i & 1) * 2 + b * (i & 1), 4, 4, C(0xffffff)); sp_ellipse(s, 12, 17, 8, 3, C(0xdce4f4)); break;
            case 10: for (int i = 0; i < 3; i++) { float a = b * 1.2f + i * 2.1f; sp_ellipse(s, 12 + cosf(a) * 5, 12 + sinf(a) * 5, 2.5f, 2.5f, C(0xd8f4ff)); } sp_ellipse(s, 12, 12, 4, 4, C(0x9ad8f0)); break;
            case 11: sp_ellipse(s, 12, 13, 6, 4, C(0x8a5a3a)); sp_tri(s, 8, 12, 0, 6 + b * 8, 6, 15, C(0xb88a5a)); sp_tri(s, 16, 12, 24, 6 + b * 8, 18, 15, C(0xb88a5a)); sp_ellipse(s, 18, 10, 3, 3, C(0xf0e8d8)); sp_tri(s, 21, 10, 21, 12, 24, 11, C(0xffc84a)); break;
            case 12: sp_ellipse(s, 12, 16, 7, 5, C(0xe04a3a)); sp_ellipse(s, 4, 11 - b, 3, 2.5f, C(0xe04a3a)); sp_ellipse(s, 20, 11 + b, 3, 2.5f, C(0xe04a3a)); for (int i = 0; i < 3; i++) { sp_rect(s, 6 + i * 2, 20, 1, 3, C(0xa02a1a)); sp_rect(s, 14 + i * 2, 20, 1, 3, C(0xa02a1a)); } break;
            case 13: sp_ellipse(s, 12, 9, 7, 6, WITHA(C(0xff8ac8), 220)); sp_rect(s, 5, 9, 15, 6, 0); for (int i = 0; i < 4; i++) for (int y = 9; y < 20 + (int)b; y++) sp_set(s, 6 + i * 4 + (int)(sinf(y * 0.6f + i + b) * 1.2f), y, C(0xffb8e0)); break;
            case 14: sp_ellipse(s, 12, 12, 6 + b * 2, 6 + b * 2, C(0xf4d44a)); for (int a = 0; a < 8; a++) sp_set(s, 12 + (int)(cosf(a * .785f) * (9 + b * 2)), 12 + (int)(sinf(a * .785f) * (9 + b * 2)), C(0xa08a2a)); sp_tri(s, 4, 12, 1, 9, 1, 15, C(0xf4d44a)); break;
            case 15: sp_ellipse(s, 12, 10, 7, 7, WITHA(C(0x3a1a5a), 230)); for (int i = 0; i < 4; i++) sp_tri(s, 5 + i * 4, 10, 9 + i * 4, 10, 7 + i * 4 + (int)b, 21, WITHA(C(0x3a1a5a), 230)); sp_rect(s, 9, 9, 2, 2, C(0xff4a8a)); sp_rect(s, 14, 9, 2, 2, C(0xff4a8a)); break;
            case 16: sp_rect(s, 7, 6, 10, 12, C(0x2a2040)); sp_ellipse(s, 12, 5, 4, 4, C(0x2a2040)); sp_rect(s, 13, 4, 3, 1, C(0xff4a8a)); sp_rect(s, 3, 8, 5, 10, C(0x4a3a6a)); sp_rect(s, 8, 18, 3, 5, C(0x1a1428)); sp_rect(s, 13 + (int)b, 18, 3, 5, C(0x1a1428)); sp_rect(s, 17, 6, 2, 12, C(0xa08ac8)); break;
            case 17: sp_ellipse(s, 12, 12, 8, 8, C(0x3a2a5a)); sp_ellipse(s, 12, 12, 5, 4 - b, C(0xffffff)); sp_ellipse(s, 13, 12, 2, 2, C(0xc0303a)); for (int a = 0; a < 6; a++) sp_tri(s, 12 + cosf(a) * 7, 12 + sinf(a) * 7, 12 + cosf(a + .3f) * 7, 12 + sinf(a + .3f) * 7, 12 + cosf(a + .15f) * 11, 12 + sinf(a + .15f) * 11, C(0x2a1a4a)); break;
            case 18: sp_rect(s, 6, 7, 12, 11, C(0xb07a3a)); sp_rect(s, 8, 9, 8, 4, C(0x2a2a30)); sp_rect(s, 13, 10, 2, 2, C(0x4ae0ff)); sp_rect(s, 11, 3, 2, 4, C(0x74747e)); sp_ellipse(s, 12, 3, 2, 2, C(0xff6a3a)); sp_ellipse(s, 9, 20, 3, 3, C(0x50505c)); sp_ellipse(s, 15, 20, 3, 3, C(0x50505c)); sp_set(s, 9 + (int)b, 20, C(0x18181e)); sp_set(s, 15 - (int)b, 20, C(0x18181e)); break;
            case 19: draw_gear(s, 12, 13, 5, C(0xc49c44), 0); sp_rect(s, 4, 4, 16, 2, C(0x74747e)); sp_rect(s, 11, 5, 2, 4, C(0x74747e)); sp_rect(s, 4 + (int)b * 8, 3, 8, 1, C(0xd8d8e4)); sp_ellipse(s, 12, 13, 2, 2, C(0x4ae0ff)); break;
            case 20: sp_rect(s, 5, 12, 14, 10, C(0x50505c)); sp_ellipse(s, 12, 12, 6, 6, C(0x74747e)); sp_rect(s, 12, 9, 10, 5, C(0x34343e)); sp_rect(s, 20, 9, 2, 5, C(0x18181e)); sp_ellipse(s, 9, 11, 1.5f, 1.5f, b ? C(0xff6a3a) : C(0x7a2a1a)); break;
            case 21: sp_ellipse(s, 12, 10, 7, 7, WITHA(C(0x1a0a30), 240)); for (int i = 0; i < 3; i++) sp_tri(s, 5 + i * 5, 12, 10 + i * 5, 12, 8 + i * 5 - (int)b, 23, WITHA(C(0x2a1248), 220)); sp_rect(s, 8, 8, 3, 2, C(0xe4dcff)); sp_rect(s, 13, 8, 3, 2, C(0xe4dcff)); break;
            case 22: sp_tri(s, 12, 1, 4, 14, 20, 14, C(0x8676ff)); sp_tri(s, 4, 14, 20, 14, 12, 23, C(0x40329a)); sp_ellipse(s, 12, 13, 3, 3 - b, C(0xffffff)); sp_set(s, 12, 13, C(0xff4a8a)); break;
            case 23: sp_rect(s, 6, 6, 12, 13, C(0x282048)); sp_ellipse(s, 12, 5, 5, 4, C(0x443a72)); sp_rect(s, 9, 4, 7, 2, C(0xe4dcff)); sp_rect(s, 1, 4, 2, 16, C(0xb0a0ff)); sp_rect(s, 7, 19, 3, 4, C(0x15102a)); sp_rect(s, 14 - (int)b, 19, 3, 4, C(0x15102a)); sp_rect(s, 17, 8, 4, 9, C(0x40366a)); break;
            }
            sp_shade(s, 0.28f, 0.3f);
            /* faces on cute critters */
            if (sp == 0 || sp == 9) eyes(s, 9, 14 + (sp == 9 ? 0 : (int)b), 1);
            if (sp == 1 || sp == 7) eyes(s, 10, 12, 0);
            if (sp == 2 || sp == 6 || sp == 12) eyes(s, 18, 15, 0);
            if (sp == 3) eyes(s, 17, 10, 0);
            if (sp == 4) eyes(s, 10, 11, 0);
            if (sp == 8 || sp == 14) eyes(s, 15, 11, 0);
            if (sp == 10) eyes(s, 10, 11, 0);
            if (sp == 11) sp_set(s, 19, 9, C(0x100810));
            sp_outline(s, C(0x0e0814));
        }
}

/* ---------- items, objects and icons ---------- */
static Sprite sCoin[4], sShard, sHeart, sHeartE, sHeartBig, sCheck[2], sSign, sTorch[2], sPlat[8], sCrusher, sSaw[2], sIcicle, sBubble, sShrine, sPowerIcon[8], sLumi[2], sBigCoin;
static void art_items(void) {
    for (int f = 0; f < 4; f++) {
        int rx = (int[]){4, 3, 1, 3}[f];
        sCoin[f] = sp_new(10, 10);
        sp_ellipse(&sCoin[f], 5, 5, rx + 0.5f, 4.5f, C(0xf4c430));
        if (rx > 1) sp_ellipse(&sCoin[f], 5, 5, rx - 1.5f, 2.5f, C(0xffe27a));
        sp_rect(&sCoin[f], 5, 3, 1, 4, C(0xc8901a));
        sp_outline(&sCoin[f], C(0x5a3a0a));
    }
    sBigCoin = sp_new(16, 16); sp_ellipse(&sBigCoin, 8, 8, 6.5f, 6.5f, C(0xf4c430)); sp_ellipse(&sBigCoin, 8, 8, 4.5f, 4.5f, C(0xffe27a)); sp_tri(&sBigCoin, 8, 4, 5, 10, 11, 10, C(0xc8901a)); sp_outline(&sBigCoin, C(0x5a3a0a));
    sShard = sp_new(12, 16);
    sp_tri(&sShard, 6, 0, 1, 8, 11, 8, C(0xa8f0ff)); sp_tri(&sShard, 1, 8, 11, 8, 6, 15, C(0x4ab8e8)); sp_tri(&sShard, 6, 1, 4, 8, 6, 8, C(0xffffff));
    sp_outline(&sShard, C(0x0a2a4a));
    const char *heart[] = {".oo..oo.", "orrooRRo", "orrrrrRo", "orrrrrro", ".orrrro.", "..orro..", "...oo..."};
    const char *hk = ".orR"; u32 hc[] = {0, C(0x2a0a10), C(0xe8304a), C(0xffa0a8)};
    sHeart = sp_str(heart, 7, hk, hc);
    u32 hc2[] = {0, C(0x2a0a10), C(0x3a2a34), C(0x4a3a44)};
    sHeartE = sp_str(heart, 7, hk, hc2);
    sHeartBig = sp_new(16, 14); sp_ellipse(&sHeartBig, 5, 5, 4, 4, C(0xe8304a)); sp_ellipse(&sHeartBig, 11, 5, 4, 4, C(0xe8304a)); sp_tri(&sHeartBig, 1, 6, 15, 6, 8, 14, C(0xe8304a)); sp_shade(&sHeartBig, 0.4f, 0.25f); sp_outline(&sHeartBig, C(0x2a0a10));
    for (int k = 0; k < 2; k++) {
        sCheck[k] = sp_new(16, 32);
        sp_rect(&sCheck[k], 3, 24, 10, 8, C(0x6a6a7a)); sp_rect(&sCheck[k], 2, 22, 12, 3, C(0x9a9aaa));
        u32 cc = k ? C(0x8af8ff) : C(0x5a6a8a);
        sp_tri(&sCheck[k], 8, 2, 3, 12, 13, 12, cc); sp_tri(&sCheck[k], 3, 12, 13, 12, 8, 22, mulc(cc, 0.75f)); sp_tri(&sCheck[k], 8, 3, 6, 12, 8, 12, lighten(cc, 0.5f));
        sp_outline(&sCheck[k], C(0x101020));
    }
    sSign = sp_new(16, 16); sp_rect(&sSign, 7, 8, 2, 8, C(0x6a4020)); sp_rect(&sSign, 1, 2, 14, 8, C(0xb07a40)); sp_rect(&sSign, 3, 4, 10, 1, C(0x5a3a1a)); sp_rect(&sSign, 3, 6, 7, 1, C(0x5a3a1a)); sp_shade(&sSign, .2f, .2f); sp_outline(&sSign, C(0x1a1010));
    for (int k = 0; k < 2; k++) {
        sTorch[k] = sp_new(10, 18); sp_rect(&sTorch[k], 4, 8, 2, 10, C(0x5a3a20)); sp_rect(&sTorch[k], 2, 6, 6, 3, C(0x7a7a8a));
        if (k) { sp_ellipse(&sTorch[k], 5, 3, 3, 4, C(0xff8a2a)); sp_ellipse(&sTorch[k], 5, 4, 1.5f, 2, C(0xffe27a)); }
        sp_outline(&sTorch[k], C(0x101010));
    }
    for (int w = 0; w < 8; w++) {
        const WPal *p = &WP[w];
        sPlat[w] = sp_new(48, 10);
        u32 c1 = w == 3 ? C(0xf0f4ff) : (w == 6 ? p->t1 : p->b1), c2 = w == 3 ? C(0xffffff) : (w == 6 ? p->t2 : p->b2), c0 = w == 3 ? C(0xb8c8e8) : (w == 6 ? p->t0 : p->b0);
        sp_rect(&sPlat[w], 0, 0, 48, 8, c1); sp_rect(&sPlat[w], 0, 0, 48, 2, c2); sp_rect(&sPlat[w], 0, 6, 48, 2, c0);
        for (int x = 4; x < 48; x += 8) sp_set(&sPlat[w], x, 4, c0);
        sp_rect(&sPlat[w], 20, 8, 8, 2, c0);
        sp_outline(&sPlat[w], C(0x0a0610));
    }
    sCrusher = sp_new(32, 40);
    sp_rect(&sCrusher, 2, 0, 28, 32, C(0x50505c)); sp_rect(&sCrusher, 4, 2, 24, 4, C(0x74747e)); for (int i = 0; i < 4; i++) sp_tri(&sCrusher, 2 + i * 7, 32, 9 + i * 7, 32, 5.5f + i * 7, 39, C(0xb8b8c4));
    sp_rect(&sCrusher, 12, 12, 8, 8, C(0xff6a3a)); sp_shade(&sCrusher, 0.2f, 0.3f); sp_outline(&sCrusher, C(0x0a0a0e));
    for (int k = 0; k < 2; k++) {
        sSaw[k] = sp_new(26, 26);
        for (int t = 0; t < 10; t++) { float a = t * 0.628f + k * 0.314f; sp_tri(&sSaw[k], 13 + cosf(a - 0.25f) * 9, 13 + sinf(a - 0.25f) * 9, 13 + cosf(a + 0.25f) * 9, 13 + sinf(a + 0.25f) * 9, 13 + cosf(a) * 12.5f, 13 + sinf(a) * 12.5f, C(0xd8d8e4)); }
        sp_ellipse(&sSaw[k], 13, 13, 9, 9, C(0x9a9aa8)); sp_ellipse(&sSaw[k], 13, 13, 3, 3, C(0x30303a)); sp_line(&sSaw[k], 13 - (k ? 6 : 0), 13 - (k ? 0 : 6), 13 + (k ? 6 : 0), 13 + (k ? 0 : 6), C(0x6a6a78));
        sp_outline(&sSaw[k], C(0x0a0a0e));
    }
    sIcicle = sp_new(10, 18); sp_tri(&sIcicle, 1, 0, 9, 0, 5, 17, C(0xc8eaff)); sp_line(&sIcicle, 4, 0, 5, 12, C(0xffffff)); sp_outline(&sIcicle, C(0x1a3a6a));
    sBubble = sp_new(12, 12); for (int a = 0; a < 40; a++) sp_set(&sBubble, 6 + (int)(5 * cosf(a * 0.157f)), 6 + (int)(5 * sinf(a * 0.157f)), C(0xd0f4ff)); sp_rect(&sBubble, 3, 3, 2, 2, C(0xffffff));
    sShrine = sp_new(40, 32);
    sp_rect(&sShrine, 6, 20, 28, 12, C(0x8a8aa0)); sp_rect(&sShrine, 4, 18, 32, 4, C(0xb8b8cc)); sp_rect(&sShrine, 10, 8, 4, 12, C(0x9a9ab0)); sp_rect(&sShrine, 26, 8, 4, 12, C(0x9a9ab0));
    sp_rect(&sShrine, 8, 6, 8, 3, C(0xc8c8dc)); sp_rect(&sShrine, 24, 6, 8, 3, C(0xc8c8dc)); for (int i = 0; i < 5; i++) sp_rect(&sShrine, 9 + i * 5, 24, 3, 3, C(0x5a5a70));
    sp_shade(&sShrine, 0.2f, 0.3f); sp_outline(&sShrine, C(0x101018));
    /* Lumi — a little light spirit */
    for (int k = 0; k < 2; k++) {
        sLumi[k] = sp_new(14, 12);
        sp_ellipse(&sLumi[k], 7, 6, 4, 4, C(0xe8fcff));
        sp_ellipse(&sLumi[k], 2, 4 + k, 2.5f, 1.5f, WITHA(C(0xb8f0ff), 200)); sp_ellipse(&sLumi[k], 12, 4 + k, 2.5f, 1.5f, WITHA(C(0xb8f0ff), 200));
        sp_set(&sLumi[k], 6, 6, C(0x2a4a7a)); sp_set(&sLumi[k], 8, 6, C(0x2a4a7a)); sp_set(&sLumi[k], 7, 8, C(0xff9ab8));
    }
    /* power icons 12x12 */
    for (int i = 0; i < 8; i++) {
        Sprite *s = &sPowerIcon[i]; *s = sp_new(12, 12);
        u32 c = POWER_COL[i], d = mulc(POWER_COL[i], 0.6f), wh = C(0xffffff);
        switch (i) {
        case 0: sp_ellipse(s, 7, 5, 4, 3, c); sp_line(s, 2, 10, 8, 4, d); sp_line(s, 0, 6, 3, 6, wh); sp_line(s, 0, 8, 4, 8, wh); break;
        case 1: sp_line(s, 6, 0, 6, 11, c); sp_line(s, 1, 3, 11, 8, c); sp_line(s, 1, 8, 11, 3, c); sp_rect(s, 5, 5, 2, 2, wh); break;
        case 2: sp_ellipse(s, 6, 8, 4, 3.5f, c); sp_tri(s, 2, 8, 10, 8, 6, 0, c); sp_ellipse(s, 6, 8, 2, 2, C(0xffe27a)); break;
        case 3: for (int a = 0; a < 18; a++) sp_set(s, 6 + (int)(cosf(a * 0.6f) * a * 0.3f), 6 + (int)(sinf(a * 0.6f) * a * 0.3f), c); sp_line(s, 0, 10, 11, 10, d); break;
        case 4: sp_tri(s, 6, 0, 2, 7, 10, 7, c); sp_ellipse(s, 6, 7.5f, 4, 3.5f, c); sp_set(s, 4, 7, wh); sp_set(s, 4, 8, wh); break;
        case 5: sp_ellipse(s, 6, 6, 5, 5, c); sp_ellipse(s, 8, 5, 4, 4, 0); sp_set(s, 3, 5, wh); break;
        case 6: sp_rect(s, 2, 0, 8, 2, c); sp_rect(s, 2, 10, 8, 2, c); sp_tri(s, 3, 2, 9, 2, 6, 6, d); sp_tri(s, 3, 10, 9, 10, 6, 6, d); sp_rect(s, 5, 7, 2, 3, C(0xffe27a)); break;
        case 7: sp_ellipse(s, 6, 6, 3, 3, c); for (int a = 0; a < 8; a++) sp_set(s, 6 + (int)(cosf(a * .785f) * 5.5f), 6 + (int)(sinf(a * .785f) * 5.5f), c); sp_set(s, 6, 6, wh); break;
        }
        sp_outline(s, C(0x0a0612));
    }
}

/* ---------- portraits (40x40) ---------- */
static Sprite portrait[SPK_N];
static void face_base(Sprite *s, u32 skin, u32 hair, u32 eye, int style) {
    sp_rect(s, 0, 0, 40, 40, 0);
    sp_ellipse(s, 20, 36, 14, 8, style == 2 ? C(0x5a6a3a) : C(0x3a78d0));
    sp_ellipse(s, 20, 20, 10, 11, skin);
    if (style == 0) { /* Kael spiky hair */
        sp_ellipse(s, 19, 12, 12, 8, hair);
        for (int i = 0; i < 5; i++) sp_tri(s, 8 + i * 5, 12, 14 + i * 5, 12, 10 + i * 5 + 2, 3 + (i & 1) * 2, hair);
        sp_tri(s, 9, 12, 13, 12, 9, 24, hair);
    } else if (style == 2) { sp_ellipse(s, 20, 12, 12, 7, hair); sp_ellipse(s, 30, 22, 4, 10, hair); sp_ellipse(s, 10, 22, 4, 10, hair); }
    sp_rect(s, 14, 20, 3, 3, C(0xffffff)); sp_rect(s, 23, 20, 3, 3, C(0xffffff));
    sp_rect(s, 15, 20, 2, 3, eye); sp_rect(s, 24, 20, 2, 3, eye);
    sp_rect(s, 18, 27, 4, 1, mulc(skin, 0.6f));
}
static void art_portraits(void) {
    for (int i = 0; i < SPK_N; i++) portrait[i] = sp_new(40, 40);
    Sprite *s;
    s = &portrait[SPK_KAEL]; face_base(s, C(0xf6c8a0), C(0xc8602a), C(0x2a3a6a), 0); sp_rect(s, 8, 30, 24, 4, C(0xe8404a)); sp_ellipse(s, 20, 32, 6, 2, C(0x80f8ff)); sp_shade(s, .2f, .25f); sp_outline(s, C(0x1a1020));
    s = &portrait[SPK_MARA]; face_base(s, C(0xe0b090), C(0xc8c8d0), C(0x3a3a3a), 2); sp_rect(s, 13, 18, 6, 1, C(0x8a6a5a)); sp_rect(s, 22, 18, 6, 1, C(0x8a6a5a)); sp_shade(s, .2f, .25f); sp_outline(s, C(0x101010));
    s = &portrait[SPK_LUMI];
    sp_ellipse(s, 20, 20, 12, 12, C(0xe8fcff)); sp_ellipse(s, 7, 14, 7, 4, C(0xb8f0ff)); sp_ellipse(s, 33, 14, 7, 4, C(0xb8f0ff));
    sp_rect(s, 15, 18, 3, 4, C(0x2a4a7a)); sp_rect(s, 22, 18, 3, 4, C(0x2a4a7a)); sp_set(s, 15, 18, C(0xffffff)); sp_set(s, 22, 18, C(0xffffff));
    sp_rect(s, 13, 24, 3, 2, C(0xffb8d0)); sp_rect(s, 24, 24, 3, 2, C(0xffb8d0)); sp_rect(s, 19, 25, 2, 1, C(0x2a4a7a));
    sp_outline(s, C(0x4a9ac8));
    s = &portrait[SPK_MALGRATH];
    sp_tri(s, 4, 40, 36, 40, 20, 14, C(0x1a1030)); sp_ellipse(s, 20, 18, 10, 12, C(0x2a1a44)); sp_ellipse(s, 20, 20, 7, 8, C(0x8a8aa8));
    sp_tri(s, 10, 10, 14, 10, 8, 0, C(0x3a2a5a)); sp_tri(s, 26, 10, 30, 10, 32, 0, C(0x3a2a5a)); sp_rect(s, 15, 19, 4, 2, C(0xff3a6a)); sp_rect(s, 22, 19, 4, 2, C(0xff3a6a)); sp_rect(s, 17, 26, 6, 1, C(0x3a3a4a));
    sp_rect(s, 18, 30, 4, 4, C(0x8a6aff)); sp_shade(s, .15f, .3f); sp_outline(s, C(0x05030a));
    s = &portrait[SPK_FENN];
    sp_ellipse(s, 20, 36, 14, 8, C(0x7a5030)); sp_ellipse(s, 20, 22, 11, 10, C(0xe8782a)); sp_tri(s, 9, 16, 15, 14, 8, 2, C(0xe8782a)); sp_tri(s, 25, 14, 31, 16, 32, 2, C(0xe8782a));
    sp_tri(s, 10, 13, 13, 13, 10, 6, C(0x3a2010)); sp_tri(s, 27, 13, 30, 13, 30, 6, C(0x3a2010)); sp_ellipse(s, 20, 28, 7, 5, C(0xfff0dc)); sp_rect(s, 18, 25, 4, 2, C(0x1a1020));
    sp_rect(s, 13, 19, 3, 3, C(0x1a1020)); sp_rect(s, 24, 19, 3, 3, C(0x1a1020)); sp_set(s, 13, 19, C(0xffffff)); sp_set(s, 24, 19, C(0xffffff));
    sp_shade(s, .2f, .25f); sp_outline(s, C(0x1a1020));
    s = &portrait[SPK_HALVARD]; face_base(s, C(0xe8c0a0), C(0x7a6a5a), C(0x3a5aaa), 1);
    sp_ellipse(s, 20, 12, 12, 8, C(0x8aa4d0)); sp_rect(s, 8, 12, 24, 3, C(0x6a86b8)); sp_tri(s, 18, 4, 22, 4, 20, -4, C(0x3a8ae0)); sp_ellipse(s, 20, 30, 7, 4, C(0x9a7a5a)); sp_rect(s, 18, 27, 4, 1, C(0x5a3a2a));
    sp_shade(s, .2f, .25f); sp_outline(s, C(0x0a0c18));
    s = &portrait[SPK_IGNIS]; face_base(s, C(0xe8b88a), C(0xdcdcdc), C(0x5a2a1a), 1);
    sp_ellipse(s, 20, 11, 11, 6, C(0xdcdcdc)); sp_tri(s, 11, 24, 29, 24, 20, 40, C(0xf0f0f0)); sp_ellipse(s, 20, 36, 14, 5, C(0xa02a2a)); sp_rect(s, 13, 17, 6, 2, C(0xf0f0f0)); sp_rect(s, 22, 17, 6, 2, C(0xf0f0f0));
    sp_shade(s, .2f, .25f); sp_outline(s, C(0x1a0a0a));
    s = &portrait[SPK_NEREA]; face_base(s, C(0xf0c8b0), C(0x8a4ad0), C(0x1a8a8a), 2);
    sp_ellipse(s, 20, 13, 12, 7, C(0x8a4ad0)); sp_tri(s, 12, 8, 28, 8, 20, -2, C(0xffd84a)); sp_set(s, 20, 4, C(0xff7a9a)); sp_ellipse(s, 20, 36, 14, 6, C(0x2ab0a0));
    sp_shade(s, .2f, .25f); sp_outline(s, C(0x0a1020));
    s = &portrait[SPK_TREANT];
    sp_ellipse(s, 20, 22, 15, 17, C(0x5a3a22)); sp_ellipse(s, 20, 6, 18, 8, C(0x3a8a3a)); sp_ellipse(s, 12, 4, 7, 5, C(0x5ac85a));
    sp_ellipse(s, 14, 20, 3, 2, C(0xb8ff6a)); sp_ellipse(s, 26, 20, 3, 2, C(0xb8ff6a)); sp_rect(s, 14, 28, 12, 3, C(0x2a1a10)); for (int i = 0; i < 6; i++) sp_line(s, 7 + i * 5, 14, 9 + i * 5, 38, C(0x4a2e1a));
    sp_shade(s, .15f, .3f); sp_outline(s, C(0x140a06));
    s = &portrait[SPK_FROSTFANG];
    sp_ellipse(s, 20, 24, 16, 13, C(0xc8dcf4)); sp_tri(s, 6, 16, 14, 12, 6, 0, C(0xc8dcf4)); sp_tri(s, 26, 12, 34, 16, 34, 0, C(0xc8dcf4)); sp_ellipse(s, 20, 30, 9, 6, C(0xeef4ff));
    sp_rect(s, 12, 20, 4, 3, C(0x2a8aff)); sp_rect(s, 24, 20, 4, 3, C(0x2a8aff)); sp_tri(s, 15, 33, 18, 33, 16, 38, C(0xffffff)); sp_tri(s, 22, 33, 25, 33, 24, 38, C(0xffffff)); sp_rect(s, 17, 27, 6, 3, C(0x1a2a4a));
    sp_shade(s, .2f, .3f); sp_outline(s, C(0x0a1020));
    s = &portrait[SPK_GOLEM];
    sp_rect(s, 6, 8, 28, 30, C(0x3a2a28)); sp_rect(s, 10, 4, 20, 8, C(0x4a3a34)); for (int i = 0; i < 6; i++) sp_line(s, 6 + i * 5, 8, 9 + i * 4, 38, C(0xff6a1e));
    sp_rect(s, 12, 16, 5, 4, C(0xffe060)); sp_rect(s, 23, 16, 5, 4, C(0xffe060)); sp_rect(s, 14, 28, 12, 3, C(0xff8a2a)); sp_shade(s, .15f, .3f); sp_outline(s, C(0x0a0404));
    s = &portrait[SPK_STORMWING];
    sp_ellipse(s, 20, 24, 14, 14, C(0x5a6a9a)); sp_tri(s, 20, 22, 20, 30, 36, 26, C(0xffc84a)); sp_ellipse(s, 16, 18, 4, 4, C(0xffffff)); sp_rect(s, 17, 17, 2, 3, C(0x1a1020));
    for (int i = 0; i < 4; i++) sp_tri(s, 8 + i * 6, 12, 12 + i * 6, 12, 6 + i * 7, 0, C(0xd8e4ff)); sp_shade(s, .2f, .3f); sp_outline(s, C(0x101830));
    s = &portrait[SPK_LEVIATHAN];
    sp_ellipse(s, 20, 22, 18, 14, C(0x1a4a5a)); sp_rect(s, 4, 28, 32, 6, C(0x0a1a24)); for (int i = 0; i < 7; i++) sp_tri(s, 5 + i * 4.5f, 28, 8 + i * 4.5f, 28, 6.5f + i * 4.5f, 33, C(0xffffff));
    sp_ellipse(s, 28, 16, 4, 4, C(0xffe27a)); sp_rect(s, 28, 14, 1, 5, C(0x0a1a24)); sp_line(s, 20, 8, 26, 0, C(0x2a7a8a)); sp_ellipse(s, 27, 1, 2, 2, C(0x8af8ff)); sp_shade(s, .15f, .3f); sp_outline(s, C(0x020a10));
    s = &portrait[SPK_SKNIGHT];
    sp_ellipse(s, 20, 36, 15, 8, C(0x2a2040)); sp_ellipse(s, 20, 18, 11, 13, C(0x3a2a5a)); sp_rect(s, 11, 17, 18, 4, C(0x0a0612)); sp_rect(s, 14, 18, 3, 2, C(0xc47aff)); sp_rect(s, 23, 18, 3, 2, C(0xc47aff));
    sp_tri(s, 18, 6, 22, 6, 20, -2, C(0x6a3aa6)); sp_rect(s, 19, 22, 2, 8, C(0x2a1a44)); sp_shade(s, .2f, .3f); sp_outline(s, C(0x05030a));
    s = &portrait[SPK_CHRONOS];
    sp_ellipse(s, 20, 20, 17, 17, C(0xc49c44)); sp_ellipse(s, 20, 20, 13, 13, C(0xf0e8d0)); for (int a = 0; a < 12; a++) sp_set(s, 20 + (int)(cosf(a * .5236f) * 11), 20 + (int)(sinf(a * .5236f) * 11), C(0x3a2a1a));
    sp_line(s, 20, 20, 20, 10, C(0x3a2a1a)); sp_line(s, 20, 20, 27, 22, C(0x3a2a1a)); sp_ellipse(s, 20, 20, 2, 2, C(0x4ae0ff)); sp_shade(s, .2f, .3f); sp_outline(s, C(0x1a1208));
}

static void art_init(void) {
    art_tiles(); art_backgrounds(); art_kael(); art_npcs(); art_enemies(); art_items(); art_portraits();
}
