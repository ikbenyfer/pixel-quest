/* Level data + deterministic level generator (8 worlds x 5 levels) */
static Level L;
static Ent ents[MAX_ENT];
static int nents;

static inline int tile_at(int tx, int ty) {
    if (tx < 0 || tx >= L.w) return T_SOLID;
    if (ty < 0) return L.t[tx] == T_SOLID || L.t[tx] == T_BRICK ? T_SOLID : T_EMPTY;
    if (ty >= LH) return T_EMPTY;
    return L.t[ty * LW_MAX + tx];
}
static inline void set_tile(int tx, int ty, int v) { if (tx >= 0 && tx < L.w && ty >= 0 && ty < LH) { L.t[ty * LW_MAX + tx] = (u8)v; L.tmr[ty * LW_MAX + tx] = 0; } }
static inline int deco_at(int tx, int ty) { return (tx < 0 || tx >= L.w || ty < 0 || ty >= LH) ? 0 : L.deco[ty * LW_MAX + tx]; }

static Ent *ent_new(int type, float x, float y, float w, float h) {
    for (int i = 0; i < MAX_ENT; i++)
        if (!ents[i].alive) {
            Ent *e = &ents[i];
            memset(e, 0, sizeof *e);
            e->type = (u8)type; e->alive = 1; e->x = e->ox = x; e->y = e->oy = y; e->w = w; e->h = h; e->dir = -1;
            if (i >= nents) nents = i + 1;
            return e;
        }
    return NULL;
}

/* ---------- generator ---------- */
static Rng GR;
static int gx, gy, gW, gIdx;
static int gAvail[PW_N];
static int gShardPlaced, gSecretsLeft, gCeil;

static void col(int x, int top) {
    for (int y = 0; y < LH; y++) set_tile(x, y, y >= top ? T_SOLID : T_EMPTY);
    if (gCeil > 0) for (int y = 0; y < gCeil && y < top - 3; y++) set_tile(x, y, T_SOLID);
}
static void coin(int tx, int ty) { ent_new(E_COIN, tx * TS + 3, ty * TS + 3, 10, 10); L.coinsTotal++; }
static void coin_row(int x0, int n, int ty) { for (int i = 0; i < n; i++) coin(x0 + i, ty); }
static void enemy_at(int sp, int tx, int groundRow) {
    const Species *s = &SPECIES[sp];
    Ent *e = ent_new(E_ENEMY, tx * TS + (16 - s->w) / 2.f, groundRow * TS - s->h, (float)s->w, (float)s->h);
    if (!e) return;
    e->sp = (u8)sp; e->hp = s->hp; e->dir = -1; e->p1 = s->speed; e->t = rni(&GR, 0, 120);
    if (s->beh == B_FLYER || s->beh == B_SWOOPER || s->beh == B_CHASER) { e->y -= rni(&GR, 24, 48); e->oy = e->y; }
    if (s->beh == B_JUMPER) { e->y = (LH - 1) * TS; e->oy = e->y; e->vy = 0; }
}
static void deco_ground(int x, int row) {
    if (row <= 0 || tile_at(x, row - 1) != T_EMPTY) return;
    float r = rnf(&GR);
    int d = r < 0.3f ? D_TUFT : r < 0.42f ? D_FLOWER : r < 0.5f ? D_ROCK : r < 0.6f ? D_BUSH : r < 0.63f ? D_FEATURE : r < 0.65f ? D_LAMP : 0;
    if (d) L.deco[(row - 1) * LW_MAX + x] = (u8)(d | (rnc(&GR, .5f) ? 0x80 : 0));
}
static int world_sp(int k) { return gW * 3 + k; }
static int walker_sp(void) { static const int wk[8][2] = {{0, 2}, {3, 3}, {6, 6}, {9, 9}, {12, 12}, {16, 15}, {18, 18}, {23, 21}}; return wk[gW][rni(&GR, 0, 1)]; }
static int flyer_sp(void) { static const int fl[8][2] = {{1, 1}, {4, 4}, {7, 7}, {10, 11}, {13, 13}, {15, 15}, {19, 19}, {21, 21}}; return fl[gW][rni(&GR, 0, 1)]; }
static int turret_sp(void) { static const int tu[8] = {2, 5, 7, 11, 14, 17, 20, 22}; return tu[gW]; }

static void seg_flat(int n, int enemies) {
    int x0 = gx;
    for (int i = 0; i < n; i++, gx++) { col(gx, gy); deco_ground(gx, gy); }
    if (enemies) for (int k = 0; k < enemies; k++) enemy_at(walker_sp(), x0 + 2 + rni(&GR, 0, imax(0, n - 4)), gy);
    if (rnc(&GR, 0.45f)) coin_row(x0 + 1, imin(n - 2, rni(&GR, 3, 5)), gy - 2 - rni(&GR, 0, 1));
}
static void seg_step(void) {
    int d = rni(&GR, -2, 2); if (d == 0) d = 1;
    gy = clampi(gy + d, 7, 15);
    seg_flat(rni(&GR, 3, 5), rnc(&GR, 0.4f));
}
static void pit_col(int x) {
    for (int y = 0; y < LH; y++) set_tile(x, y, T_EMPTY);
    if (gCeil > 0) for (int y = 0; y < gCeil; y++) set_tile(x, y, T_SOLID);
    if (gW == 2) { set_tile(x, LH - 1, T_LAVA); set_tile(x, LH - 2, T_LAVA); }
}
static void seg_gap(void) {
    int w = rni(&GR, 2, 3);
    for (int i = 0; i < w; i++) pit_col(gx + i);
    for (int i = 0; i < w; i++) coin(gx + i, gy - 3 - (i == w / 2));
    if (gW == 2 && rnc(&GR, 0.6f)) enemy_at(8, gx + w / 2, LH - 1);
    gx += w;
    gy = clampi(gy + rni(&GR, -1, 1), 7, 15);
    seg_flat(rni(&GR, 3, 4), 0);
}
static void seg_platforms(void) {
    int n = rni(&GR, 8, 13), x = gx, end = gx + n, prevRow = gy;
    for (int i = 0; i < n; i++) pit_col(gx + i);
    x = gx + rni(&GR, 2, 3);
    while (x < end - 2) {
        int pw = rni(&GR, 2, 3), row = clampi(prevRow + rni(&GR, -2, 1), 5, 15);
        int solidp = rnc(&GR, 0.35f);
        for (int i = 0; i < pw && x + i < end - 1; i++) { set_tile(x + i, row, solidp ? T_BRICK : T_ONEWAY); if (rnc(&GR, 0.5f)) coin(x + i, row - 1); }
        if (rnc(&GR, 0.25f)) enemy_at(flyer_sp(), x, row - 1);
        prevRow = row;
        x += pw + rni(&GR, 1, 3);
    }
    gx = end;
    gy = clampi(prevRow + rni(&GR, 0, 1), 7, 15);
    seg_flat(3, 0);
}
static void seg_moving(void) {
    int n = rni(&GR, 9, 13);
    for (int i = 0; i < n; i++) pit_col(gx + i);
    Ent *e = ent_new(E_MPLAT, (gx + 1) * TS, gy * TS, 48, 8);
    if (e) { e->p1 = (float)((n - 4) * TS); e->p2 = 0.7f + rnf(&GR) * 0.4f; e->a = 0; }
    coin_row(gx + 3, n - 5, gy - 3);
    gx += n;
    seg_flat(3, 0);
}
static void seg_crumble(void) {
    int n = rni(&GR, 6, 8);
    for (int i = 0; i < n; i++) { pit_col(gx + i); set_tile(gx + i, gy, T_CRUMBLE); }
    coin_row(gx + 1, n - 2, gy - 2);
    gx += n;
    seg_flat(3, 0);
}
static void seg_spring(void) {
    if (gy < 12) { gy = clampi(gy + 3, 7, 15); }
    seg_flat(2, 0);
    set_tile(gx, gy - 1, T_SPRING); col(gx, gy); set_tile(gx, gy - 1, T_SPRING); gx++;
    seg_flat(1, 0);
    int hi = gy - 6;
    int n = rni(&GR, 5, 8);
    for (int i = 0; i < n; i++, gx++) { col(gx, hi); deco_ground(gx, hi); }
    coin_row(gx - n + 1, n - 2, hi - 2);
    if (rnc(&GR, 0.5f)) enemy_at(walker_sp(), gx - n / 2, hi);
    for (int s = 0; s < 3; s++) { hi += 2; for (int i = 0; i < 2; i++, gx++) col(gx, hi); }
    gy = hi;
}
static void seg_spikes(void) {
    int n = rni(&GR, 8, 11), x0 = gx;
    seg_flat(n, 0);
    int ice = L.slippery;
    for (int x = x0 + 2; x < x0 + n - 2; x += ice ? rni(&GR, 5, 6) : rni(&GR, 3, 5)) { int w = ice ? 1 : rni(&GR, 1, 2); for (int i = 0; i < w && x + i < x0 + n - 1; i++) { set_tile(x + i, gy - 1, T_SPIKE); L.deco[(gy - 1) * LW_MAX + x + i] = 0; } }
}
static void seg_enemies(void) { seg_flat(rni(&GR, 8, 11), rni(&GR, 1, 3)); if (rnc(&GR, 0.4f)) enemy_at(flyer_sp(), gx - 4, gy - 1); }
static void seg_turret(void) {
    seg_flat(2, 0);
    int hi = clampi(gy - 2, 7, 15);
    for (int i = 0; i < 4; i++, gx++) { col(gx, hi); }
    enemy_at(turret_sp(), gx - 2, hi);
    seg_flat(3, 0);
}
static void seg_pool(int cold) {
    int n = cold ? 3 : rni(&GR, 5, 8);
    if (gy > 13) gy = 13;
    seg_flat(1, 0);
    int bot = imin(gy + 3, LH - 1);
    for (int i = 0; i < n; i++, gx++) {
        col(gx, bot);
        for (int y = gy; y < bot; y++) set_tile(gx, y, cold ? T_COLDWATER : T_WATER);
        if (i == n / 2 && !cold && rnc(&GR, 0.6f)) { Ent *e = ent_new(E_ENEMY, gx * TS, (gy + 1) * TS, 14, 14); if (e) { e->sp = (u8)(gW == 4 ? 14 : 14); e->hp = 2; e->p1 = 0.6f; e->oy = e->y; } }
    }
    seg_flat(2, 0);
}
static void seg_cave(int n) {
    int save = gCeil; gCeil = imax(1, gy - 5);
    for (int i = 0; i < n; i++, gx++) {
        col(gx, gy); deco_ground(gx, gy);
        if (rnc(&GR, 0.3f)) L.deco[gCeil * LW_MAX + gx] = (u8)(D_HANG | (rnc(&GR, .5f) ? 0x80 : 0));
        if (gW == 1 && rnc(&GR, 0.12f) && i > 1) { Ent *e = ent_new(E_ICICLE, gx * TS + 3, gCeil * TS, 10, 16); if (e) e->oy = e->y; }
    }
    enemy_at(walker_sp(), gx - n / 2, gy);
    gCeil = save;
}
static void seg_geyser(void) {
    int x0 = gx;
    seg_flat(rni(&GR, 7, 9), 0);
    for (int x = x0 + 2; x < gx - 1; x += 3) { Ent *e = ent_new(E_GEYSER, x * TS, gy * TS - 2, 16, 4); if (e) { e->t = rni(&GR, 0, 150); e->a = gy; } }
}
static void seg_saws(void) {
    int x0 = gx, n = rni(&GR, 9, 12);
    seg_flat(n, 0);
    for (int x = x0 + 3; x < x0 + n - 2; x += 4) { Ent *e = ent_new(E_SAW, x * TS - 5, (gy - 3) * TS, 26, 26); if (e) { e->p1 = 40 + rnf(&GR) * 24; e->p2 = 0.03f + rnf(&GR) * 0.02f; e->p3 = rnf(&GR) * 6.28f; e->a = rni(&GR, 0, 1); } }
}
static void seg_gust(void) {
    int x0 = gx;
    seg_flat(rni(&GR, 10, 12), 1);
    Ent *e = ent_new(E_GUST, x0 * TS, 0, (gx - x0) * TS, gy * TS);
    if (e) { e->dir = rnc(&GR, .5f) ? -1 : 1; e->t = rni(&GR, 0, 200); }
}
static void seg_updraft_bonus(void) {
    /* optional updraft to a coin stash (no requirement) */
    int x0 = gx;
    seg_flat(4, 0);
    for (int y = 2; y < gy; y++) set_tile(x0 + 1, y, T_UPDRAFT), set_tile(x0 + 2, y, T_UPDRAFT);
    for (int i = 0; i < 4; i++) set_tile(x0 + 3 + i, 4, T_ONEWAY);
    coin_row(x0 + 3, 4, 3);
}
/* ----- secrets ----- */
static void place_reward(int tx, int ty) {
    if (!gShardPlaced) { Ent *e = ent_new(E_SHARD, tx * TS + 2, ty * TS - 2, 12, 16); if (e) { e->oy = e->y; } gShardPlaced = 1; L.hasShard = 1; }
    else { Ent *e = ent_new(E_BIGCOIN, tx * TS, ty * TS, 16, 16); if (e) e->oy = e->y; }
}
static void seg_secret_room(void) {
    if (gy > 12) gy = 12;
    seg_flat(2, 0);
    int x0 = gx, n = 8;
    for (int i = 0; i < n; i++, gx++) {
        col(gx, gy);
        if (i >= 1 && i <= 6) { set_tile(gx, gy + 1, T_EMPTY); set_tile(gx, gy + 2, T_EMPTY); }
        L.aux[gy * LW_MAX + gx] = 0;
    }
    set_tile(x0 + 1, gy, T_FALSE); set_tile(x0 + 2, gy, T_FALSE);
    set_tile(x0 + 1, gy + 2, T_SPRING);
    for (int i = 3; i <= 6; i++) coin(x0 + i, gy + 2);
    place_reward(x0 + 5, gy + 1);
    L.deco[(gy + 2) * LW_MAX + x0 + 6] = D_LAMP;
    seg_flat(2, 0);
}
static void seg_secret_sky(void) {
    int x0 = gx;
    seg_flat(10, 0);
    int row = gy - 2;
    int xs[4] = {x0 + 1, x0 + 4, x0 + 7, x0 + 4};
    for (int k = 0; k < 4 && row > 2; k++) {
        for (int i = 0; i < 2; i++) set_tile(xs[k] + i, row, T_ONEWAY);
        row -= 2;
    }
    row += 2;
    if (row >= 2) { for (int i = 0; i < 3; i++) coin(xs[3] - 1 + i, row - 1); place_reward(xs[3] + 2, row - 1); set_tile(xs[3] + 2, row, T_ONEWAY); set_tile(xs[3] + 3, row, T_ONEWAY); }
}
static void seg_secret_wall(void) {
    /* a cave pocket hidden behind a fake wall */
    if (gy < 9) gy = 9;
    seg_flat(2, 0);
    col(gx, gy - 1); gx++;
    col(gx, gy - 2); gx++;
    int x0 = gx, top = gy - 4;
    for (int i = 0; i < 7; i++, gx++) col(gx, top);
    for (int i = 1; i < 6; i++) { set_tile(x0 + i, gy - 1, T_EMPTY); set_tile(x0 + i, gy - 2, T_EMPTY); }
    set_tile(x0 + 6, gy - 1, T_FALSE); set_tile(x0 + 6, gy - 2, T_FALSE);
    coin_row(x0 + 1, 3, gy - 1);
    place_reward(x0 + 2, gy - 2);
    L.deco[(gy - 1) * LW_MAX + x0 + 4] = D_LAMP;
    seg_flat(4, 0);
}
static void seg_secret(void) {
    int k = rni(&GR, 0, 2);
    if (gW == 4 && L.flood > 0) k = 1;
    if (k == 0) seg_secret_room(); else if (k == 1) seg_secret_sky(); else seg_secret_wall();
}
/* ----- power gates ----- */
static void wall_cols(int x, int n, int openTop, int openBot, int fillTile) {
    for (int i = 0; i < n; i++) {
        col(x + i, gy);
        for (int y = 0; y < openTop; y++) set_tile(x + i, y, T_SOLID);
        for (int y = openTop; y <= openBot; y++) set_tile(x + i, y, fillTile);
    }
}
static void sign_at(int tx, int ty, int power) { Ent *e = ent_new(E_SIGN, tx * TS, ty * TS - 16, 16, 16); if (e) e->a = power; }
static void gate(int p) {
    if (gy < 8) { gy = 8; seg_flat(2, 0); }
    switch (p) {
    case PW_DASH:
        if (rnc(&GR, 0.5f)) { seg_flat(4, 0); sign_at(gx - 2, gy, p); wall_cols(gx, 2, gy - 3, gy - 1, T_BREAK); gx += 2; seg_flat(3, 0); }
        else { seg_flat(4, 0); sign_at(gx - 3, gy, p); int n = 6; for (int i = 0; i < n; i++) pit_col(gx + i); coin_row(gx + 1, n - 2, gy - 1); gx += n; seg_flat(3, 0); }
        break;
    case PW_ICE: {
        seg_flat(4, 0); sign_at(gx - 2, gy, p);
        if (gy > 13) gy = 13;
        int n = rni(&GR, 8, 10), bot = imin(gy + 4, LH - 1);
        for (int i = 0; i < n; i++, gx++) { col(gx, bot); for (int y = gy; y < bot; y++) set_tile(gx, y, T_COLDWATER); }
        coin_row(gx - n + 2, n - 4, gy - 2);
        seg_flat(3, 0);
    } break;
    case PW_FIRE:
        seg_flat(5, 0);
        if (rnc(&GR, 0.5f)) { sign_at(gx - 3, gy, p); wall_cols(gx, 2, gy - 3, gy - 1, T_BURN); gx += 2; }
        else {
            Ent *t = ent_new(E_TORCH, (gx - 3) * TS + 3, gy * TS - 18, 10, 18);
            if (t) { t->b = gx; t->c = gx + 1; t->oy = t->y; }
            wall_cols(gx, 2, gy - 4, gy - 1, T_DOOR); gx += 2;
        }
        seg_flat(3, 0);
        break;
    case PW_WIND: {
        if (gy < 12) { gy = 12; seg_flat(3, 0); }
        seg_flat(3, 0); sign_at(gx - 3, gy, p);
        int top = gy - 7;
        for (int i = 0; i < 2; i++) { col(gx, gy); for (int y = top - 2; y < gy; y++) set_tile(gx, y, T_UPDRAFT); gx++; }
        gy = top;
        seg_flat(5, 0);
        coin_row(gx - 4, 3, gy - 2);
        for (int s = 0; s < 3; s++) { gy += 2; for (int i = 0; i < 2; i++, gx++) col(gx, gy); }
        seg_flat(2, 0);
    } break;
    case PW_WATER: {
        if (gy > 11) gy = 11;
        seg_flat(4, 0); sign_at(gx - 2, gy, p);
        int len = 24, bot = imin(gy + 5, LH - 1);
        for (int i = 0; i < len; i++, gx++) {
            col(gx, bot);
            int open = i < 2 || i >= len - 2;
            for (int y = open ? gy : gy + 1; y < bot; y++) set_tile(gx, y, T_WATER);
            if (!open) for (int y = 0; y <= gy; y++) set_tile(gx, y, T_SOLID);
            else for (int y = 0; y < gy; y++) set_tile(gx, y, T_EMPTY);
            if (i % 6 == 3) coin(gx, gy + 2);
        }
        Ent *e = ent_new(E_ENEMY, (gx - 12) * TS, (gy + 2) * TS, 14, 14); if (e) { e->sp = 14; e->hp = 2; e->p1 = 0.6f; e->oy = e->y; }
        seg_flat(3, 0);
    } break;
    case PW_SHADOW:
        seg_flat(4, 0); sign_at(gx - 2, gy, p);
        if (rnc(&GR, 0.5f)) { wall_cols(gx, 2, gy - 3, gy - 1, T_SHWALL); gx += 2; seg_flat(3, 0); }
        else {
            int n = rni(&GR, 9, 11);
            for (int i = 0; i < n; i++) pit_col(gx + i);
            for (int x = gx + 1; x < gx + n - 1; x += 3) { set_tile(x, gy, T_SHPLAT); set_tile(x + 1, gy, T_SHPLAT); }
            gx += n; seg_flat(3, 0);
        }
        break;
    case PW_TIME:
        seg_flat(4, 0); sign_at(gx - 2, gy, p);
        if (rnc(&GR, 0.55f)) {
            int n = 11, ceil = gy - 4, x0 = gx;
            for (int i = 0; i < n; i++, gx++) { col(gx, gy); for (int y = 0; y < ceil; y++) set_tile(gx, y, T_SOLID); }
            for (int k = 0; k < 3; k++) { Ent *e = ent_new(E_CRUSHER, (x0 + 2 + k * 3) * TS, ceil * TS, 32, 40); if (e) { e->oy = e->y; e->a = gy * TS; e->t = k * 23; } }
            seg_flat(3, 0);
        } else {
            int n = 12;
            for (int i = 0; i < n; i++) pit_col(gx + i);
            Ent *e = ent_new(E_MPLAT, (gx + 1) * TS, gy * TS, 48, 8);
            if (e) { e->p1 = (float)((n - 4) * TS); e->p2 = 4.2f; e->a = 1; }
            gx += n; seg_flat(3, 0);
        }
        break;
    case PW_LIGHT:
        seg_flat(4, 0); sign_at(gx - 2, gy, p);
        if (rnc(&GR, 0.5f)) { wall_cols(gx, 2, gy - 3, gy - 1, T_VOID); gx += 2; seg_flat(3, 0); }
        else {
            int n = rni(&GR, 11, 13), row = gy;
            for (int i = 0; i < n; i++) pit_col(gx + i);
            for (int x = gx + 2; x < gx + n - 1; x += 3) { row = clampi(row + rni(&GR, -1, 1), 6, 15); set_tile(x, row, T_LIGHTPLAT); set_tile(x + 1, row, T_LIGHTPLAT); }
            gx += n; gy = clampi(row, 7, 15); seg_flat(3, 0);
        }
        break;
    }
}

/* ----- co-op puzzles: pressure plates (one player holds, the other passes) ----- */
static int gGroup;
static void plate_at(int tx, int ty, int g) { Ent *e = ent_new(E_PLATE, tx * TS, ty * TS - 4, 16, 4); if (e) e->a = g; }
static void coop_gate(void) {           /* a gate from floor to ceiling, a plate on both sides */
    int g = gGroup++ & 63;
    if (gy < 8) { gy = 8; seg_flat(2, 0); }
    seg_flat(6, 0);
    plate_at(gx - 4, gy, g);
    for (int i = 0; i < 2; i++) {
        col(gx + i, gy);
        for (int y = 0; y < gy; y++) { set_tile(gx + i, y, T_DOOR); L.aux[y * LW_MAX + gx + i] = (u8)(100 + g); }
    }
    gx += 2;
    seg_flat(6, 0);
    plate_at(gx - 4, gy, g);
    coin_row(gx - 3, 2, gy - 2);
}
static void coop_bridge(void) {         /* a wide pit; the bridge is only there while a plate is held */
    int g = gGroup++ & 63;
    if (gy < 8) { gy = 8; seg_flat(2, 0); }
    seg_flat(5, 0);
    plate_at(gx - 3, gy, g);
    int n = 13;
    for (int i = 0; i < n; i++) { pit_col(gx + i); set_tile(gx + i, gy, T_DOOR); L.aux[gy * LW_MAX + gx + i] = (u8)(200 + g); }
    coin_row(gx + 3, n - 6, gy - 2);
    gx += n;
    seg_flat(5, 0);
    plate_at(gx - 3, gy, g);
}
static void coop_double(void) {         /* gate whose plate sits on a high ledge reached from the other side's plate bridge */
    coop_bridge();
    seg_flat(2, 0);
    coop_gate();
}

static void checkpoint_here(void) {
    seg_flat(3, 0);
    ent_new(E_CHECKPOINT, (gx - 2) * TS, (gy - 2) * TS, 16, 32);
}
static void npc_here(int who, int dlg) {
    seg_flat(4, 0);
    Ent *e = ent_new(E_NPC, (gx - 3) * TS - 2, gy * TS - 26, 20, 26);
    if (e) { e->a = who; e->b = dlg; }
}

/* world-specific segment selection */
static void random_segment(void) {
    float r = rnf(&GR);
    int w = gW, idx = gIdx;
    if (w == 0) {
        if (idx == 2 && r < 0.35f) { seg_cave(rni(&GR, 10, 16)); return; }
        if (r < 0.15f) seg_gap(); else if (r < 0.3f) seg_platforms(); else if (r < 0.42f) seg_enemies(); else if (r < 0.52f) seg_step();
        else if (r < 0.6f) seg_spring(); else if (r < 0.7f) seg_crumble(); else if (r < 0.8f) seg_pool(0); else if (r < 0.88f) seg_moving(); else seg_spikes();
    } else if (w == 1) {
        if (r < 0.15f) seg_gap(); else if (r < 0.3f) seg_platforms(); else if (r < 0.42f) seg_enemies(); else if (r < 0.52f) seg_cave(rni(&GR, 8, 12));
        else if (r < 0.62f) seg_pool(1); else if (r < 0.72f) seg_spikes(); else if (r < 0.8f) seg_moving(); else if (r < 0.88f) seg_turret(); else seg_step();
    } else if (w == 2) {
        if (r < 0.22f) seg_gap(); else if (r < 0.36f) seg_platforms(); else if (r < 0.48f) seg_geyser(); else if (r < 0.58f) seg_enemies();
        else if (r < 0.66f) seg_moving(); else if (r < 0.76f) seg_turret(); else if (r < 0.86f) seg_crumble(); else seg_step();
    } else if (w == 3) {
        if (r < 0.22f) seg_platforms(); else if (r < 0.34f) seg_gap(); else if (r < 0.46f) seg_moving(); else if (r < 0.56f) seg_gust();
        else if (r < 0.66f) seg_enemies(); else if (r < 0.74f) seg_updraft_bonus(); else if (r < 0.84f) seg_spring(); else seg_crumble();
    } else if (w == 4) {
        if (r < 0.2f) seg_enemies(); else if (r < 0.35f) seg_platforms(); else if (r < 0.48f) seg_step(); else if (r < 0.6f) seg_gap();
        else if (r < 0.7f) seg_spikes(); else if (r < 0.8f) seg_turret(); else seg_moving();
    } else if (w == 5) {
        if (r < 0.2f) seg_enemies(); else if (r < 0.34f) seg_platforms(); else if (r < 0.46f) seg_gap(); else if (r < 0.56f) seg_cave(rni(&GR, 10, 14));
        else if (r < 0.68f) seg_turret(); else if (r < 0.78f) seg_spikes(); else if (r < 0.88f) seg_crumble(); else seg_step();
    } else if (w == 6) {
        if (r < 0.2f) seg_saws(); else if (r < 0.34f) seg_moving(); else if (r < 0.46f) seg_platforms(); else if (r < 0.58f) seg_enemies();
        else if (r < 0.68f) seg_turret(); else if (r < 0.78f) seg_gap(); else if (r < 0.88f) seg_spikes(); else seg_step();
    } else {
        if (r < 0.16f) seg_platforms(); else if (r < 0.28f) seg_gap(); else if (r < 0.4f) seg_enemies(); else if (r < 0.5f) seg_moving();
        else if (r < 0.6f) seg_turret(); else if (r < 0.7f) seg_saws(); else if (r < 0.8f) seg_geyser(); else if (r < 0.9f) seg_crumble(); else seg_spikes();
    }
}

/* NPC appearances: world, level, speaker, dialog id (see story.c) */
static const int NPC_TABLE[][4] = {
    {0, 1, NPC_FENN, 0}, {1, 0, NPC_FENN, 1}, {1, 3, NPC_FENN, 2}, {2, 0, NPC_IGNIS, 3}, {2, 2, NPC_FENN, 4}, {3, 1, NPC_HALVARD, 5},
    {3, 3, NPC_FENN, 6}, {4, 0, NPC_NEREA, 7}, {4, 2, NPC_FENN, 8}, {5, 1, NPC_HALVARD, 9}, {5, 3, NPC_FENN, 10}, {6, 0, NPC_IGNIS, 11},
    {6, 3, NPC_FENN, 12}, {7, 0, NPC_HALVARD, 13}, {7, 2, NPC_NEREA, 14}, {7, 3, NPC_FENN, 15}, {0, 3, NPC_FENN, 16}, {2, 3, NPC_IGNIS, 17},
};

static void finish_level(int shrine) {
    seg_flat(4, 0);
    if (shrine) { seg_flat(6, 0); Ent *e = ent_new(E_SHRINE, (gx - 5) * TS - 12, gy * TS - 32, 40, 32); if (e) e->a = gW; }
    seg_flat(5, 0);
    Ent *ex = ent_new(E_EXIT, (gx - 3) * TS, gy * TS - 40, 24, 40);
    if (ex && shrine) ex->flag = 1; /* hidden until power collected */
    for (int i = 0; i < 4; i++, gx++) col(gx, gy);
    L.w = imin(gx, LW_MAX);
    for (int x = L.w - 1; x < L.w; x++) for (int y = 0; y < LH; y++) set_tile(x, y, T_SOLID);
}

static void gen_boss_arena(void);

static void post_process(void) {
    /* flood levels */
    if (L.flood > 0) for (int y = L.flood; y < LH; y++) for (int x = 0; x < L.w; x++) if (L.t[y * LW_MAX + x] == T_EMPTY || L.t[y * LW_MAX + x] == T_UPDRAFT) L.t[y * LW_MAX + x] = T_WATER;
    /* bricks for ruins / castles: replace solid interior of tall columns in some levels */
    int bricky = (gW == 0 && gIdx == 3) || (gW == 1 && gIdx >= 3) || (gW == 2 && gIdx == 3) || (gW == 3 && gIdx == 2) || (gW == 4 && gIdx >= 1) || (gW == 5 && gIdx >= 2) || gW == 7;
    if (bricky)
        for (int x = 0; x < L.w; x++) {
            int sx = x / 12;
            if (hash2(sx, gIdx, gW) < 0.5f) continue;
            for (int y = 0; y < LH; y++) if (L.t[y * LW_MAX + x] == T_SOLID && y > 0 && L.t[(y - 1) * LW_MAX + x] != T_EMPTY && L.t[(y - 1) * LW_MAX + x] != T_WATER) L.t[y * LW_MAX + x] = T_BRICK;
        }
}

static void gen_level(int w, int idx) {
    memset(&L, 0, sizeof L);
    memset(ents, 0, sizeof ents); nents = 0;
    L.world = w; L.idx = idx; L.w = LW_MAX; L.h = LH;
    gW = w; gIdx = idx; gCeil = 0; gShardPlaced = 0;
    GR.s = 0x1234567u + (u32)w * 7919u + (u32)idx * 104729u;
    if (coopMode) GR.s = 0xC0DE5EEDu + (u32)w * 15485863u + (u32)idx * 32452843u;
    gGroup = 0;
    for (int i = 0; i < 20; i++) rn(&GR);
    for (int p = 0; p < PW_N; p++) gAvail[p] = p < w || (p == w && idx >= 1);
    if (coopMode) for (int p = 0; p < PW_N; p++) gAvail[p] = p <= w;
    for (int i = 0; i < LW_MAX * LH; i++) L.t[i] = T_EMPTY;
    L.weather = w; L.dark = 0;
    if (w == 0 && idx == 2) L.dark = 170;
    if (w == 2) L.dark = idx == 2 ? 150 : 70;
    if (w == 4) L.dark = idx == 2 ? 160 : 60;
    if (w == 5) L.dark = idx == 2 ? 215 : 170;
    if (w == 6) L.dark = 60;
    if (w == 7) L.dark = 150;
    if (w == 1) { L.slippery = 1; L.cold = 1; L.blizzard = idx == 2; }
    if (w == 4) L.flood = (int[]){15, 12, 5, 10}[imin(idx, 3)];
    if (idx == 4 && !coopMode) { gen_boss_arena(); return; }
    int len = (int[]){150, 190, 215, 230}[imin(idx, 3)] + w * 6;
    if (coopMode) len += 60;
    gx = 0; gy = 13;
    seg_flat(8, 0);
    L.spawnX = 3 * TS; L.spawnY = gy * TS - 20;
    /* gate plan */
    int plan[12], np = 0;
    if (idx == 0) { if (w >= 1) plan[np++] = rni(&GR, 0, w - 1); if (w >= 4) plan[np++] = rni(&GR, 0, w - 1); }
    else if (idx == 1) { plan[np++] = w; plan[np++] = w; if (w >= 1) plan[np++] = rni(&GR, 0, w - 1); }
    else if (idx == 2) { plan[np++] = w; plan[np++] = w; plan[np++] = w; if (w >= 2) plan[np++] = rni(&GR, 0, w - 1); }
    else {
        plan[np++] = w;
        if (w == 6) { plan[np++] = PW_ICE; plan[np++] = PW_DASH; plan[np++] = PW_WIND; plan[np++] = PW_TIME; }
        else for (int k = 0; k < imin(w + 1, 4); k++) plan[np++] = rni(&GR, 0, w);
        plan[np++] = w;
    }
    if (coopMode) {   /* co-op plan: power gates of this world mixed with puzzles for two (codes 100+) */
        np = 0;
        int nc = 2 + idx, npw = 2 + (idx + w) / 3, total = nc + npw;
        for (int k = 0; k < total && np < 12; k++) {
            if (k % 2 == 0 && nc > 0) { plan[np++] = 100 + (k / 2 + idx + w) % 3; nc--; }
            else if (npw > 0) { plan[np++] = (k % 3 == 1) ? w : rni(&GR, 0, w); npw--; }
            else if (nc > 0) { plan[np++] = 100 + (k + w) % 3; nc--; }
        }
    }
    gSecretsLeft = idx == 3 ? 3 : (idx == 0 ? 1 : 2);
    if (coopMode) gSecretsLeft = 1;
    int nextGate = 0, cps = 0, npcDone = 0;
    int nTable = (int)(sizeof NPC_TABLE / sizeof NPC_TABLE[0]);
    while (gx < len - 20) {
        float prog = (float)gx / len;
        if (np && nextGate < np && prog > 0.12f + 0.75f * nextGate / np) {
            if (idx == 3 && w == 6 && !coopMode && nextGate >= 1 && nextGate <= 4) { gate(plan[nextGate]); nextGate++; continue; } /* chained puzzle */
            int gp = plan[nextGate++];
            if (gp == 100) coop_gate(); else if (gp == 101) coop_bridge(); else if (gp == 102) coop_double();
            else if (gp == PW_LIGHT && coopMode) { seg_flat(4, 0); sign_at(gx - 2, gy, gp); wall_cols(gx, 2, gy - 3, gy - 1, T_VOID); gx += 2; seg_flat(3, 0); }
            else gate(gp);
            seg_flat(2, 0); continue;
        }
        if (cps < 2 && prog > (cps + 1) / 3.f) { checkpoint_here(); cps++; continue; }
        if (!npcDone && prog > 0.2f && !coopMode) {
            npcDone = 1;
            for (int i = 0; i < nTable; i++) if (NPC_TABLE[i][0] == w && NPC_TABLE[i][1] == idx) { npc_here(NPC_TABLE[i][2], NPC_TABLE[i][3]); break; }
            continue;
        }
        if (gSecretsLeft > 0 && prog > 0.25f + (3 - gSecretsLeft) * 0.22f && rnc(&GR, 0.5f)) { seg_secret(); gSecretsLeft--; continue; }
        if (w == 4 && idx == 0 && rnc(&GR, 0.12f)) { Ent *b = ent_new(E_BUBBLE, gx * TS, (L.flood + 1) * TS, 12, 12); if (b) b->oy = b->y; }
        random_segment();
    }
    /* any puzzle that did not fit yet comes before the exit */
    while (np && nextGate < np && gx < LW_MAX - 60) {
        int gp = plan[nextGate++];
        if (gp == 100) coop_gate(); else if (gp == 101) coop_bridge(); else if (gp == 102) coop_double(); else gate(gp);
        seg_flat(3, 0);
    }
    while (gSecretsLeft-- > 0) seg_secret();
    if (!gShardPlaced) seg_secret();
    finish_level(idx == 0 && !coopMode);
    post_process();
    if (w == 4 && L.flood > 0) for (int x = 6; x < L.w - 6; x += 18) { Ent *b = ent_new(E_BUBBLE, x * TS, (LH - 3) * TS, 12, 12); if (b) b->oy = b->y; }
}

/* ---------- boss arenas ---------- */
static void gen_boss_arena(void) {
    int w = gW;
    gx = 0; gy = 15;
    seg_flat(8, 0);
    L.spawnX = 3 * TS; L.spawnY = gy * TS - 20;
    seg_enemies(); seg_flat(3, 0);
    checkpoint_here();
    seg_flat(6, 0);
    L.arenaX = gx;
    for (int i = 0; i < 24; i++, gx++) col(gx, 15);
    int a = L.arenaX;
    switch (w) {
    case 0: for (int i = 0; i < 4; i++) { set_tile(a + 2 + i, 12, T_ONEWAY); set_tile(a + 18 + i, 12, T_ONEWAY); } break;
    case 1: for (int x = a; x < a + 24; x++) for (int y = 0; y < 5; y++) set_tile(x, y, T_SOLID);
        for (int i = 0; i < 4; i++) { set_tile(a + 5 + i, 12, T_ONEWAY); set_tile(a + 15 + i, 12, T_ONEWAY); } break;
    case 2: for (int i = 0; i < 3; i++) { set_tile(a + 4 + i, 12, T_ONEWAY); set_tile(a + 17 + i, 12, T_ONEWAY); set_tile(a + 10 + i, 9, T_ONEWAY); set_tile(a + 11 + i, 9, T_ONEWAY); }
        for (int x = a + 1; x < a + 3; x++) { set_tile(x, 15, T_LAVA); set_tile(x, 16, T_SOLID); }
        for (int x = a + 21; x < a + 23; x++) { set_tile(x, 15, T_LAVA); set_tile(x, 16, T_SOLID); }
        break;
    case 3: for (int y = 3; y < 15; y++) { set_tile(a + 1, y, T_UPDRAFT); set_tile(a + 2, y, T_UPDRAFT); set_tile(a + 21, y, T_UPDRAFT); set_tile(a + 22, y, T_UPDRAFT); }
        for (int i = 0; i < 4; i++) { set_tile(a + 5 + i, 6, T_ONEWAY); set_tile(a + 15 + i, 6, T_ONEWAY); set_tile(a + 10 + i, 10, T_ONEWAY); }
        break;
    case 4: for (int x = a; x < a + 24; x++) { for (int y = 0; y < 4; y++) set_tile(x, y, T_SOLID); for (int y = 4; y < 15; y++) set_tile(x, y, T_WATER); } break;
    case 5: for (int i = 0; i < 3; i++) { set_tile(a + 4 + i, 12, T_SHPLAT); set_tile(a + 17 + i, 12, T_SHPLAT); set_tile(a + 10 + i, 9, T_SHPLAT); set_tile(a + 11 + i, 9, T_SHPLAT); } break;
    case 6: for (int i = 0; i < 4; i++) { set_tile(a + 3 + i, 12, T_ONEWAY); set_tile(a + 17 + i, 12, T_ONEWAY); } break;
    case 7: for (int i = 0; i < 3; i++) { set_tile(a + 3 + i, 12, T_ONEWAY); set_tile(a + 18 + i, 12, T_ONEWAY); } break;
    }
    for (int i = 0; i < 4; i++, gx++) col(gx, 15);
    L.w = gx;
    for (int y = 0; y < LH; y++) set_tile(L.w - 1, y, T_SOLID);
    L.isBoss = 1;
    if (w == 4) for (int x = 0; x < L.arenaX; x++) for (int y = 13; y < 15; y++) if (tile_at(x, y) == T_EMPTY) set_tile(x, y, T_WATER);
}

/* ---------- reachability validator (autotest) ---------- */
static int stand_ok(int x, int y) {
    int a = tile_at(x, y), b = tile_at(x, y - 1);
    int pass_a = !(a == T_SOLID || a == T_BRICK || a == T_ICE || a == T_DOOR || a == T_CRUMBLE || a == T_SPRING || a == T_ONEWAY || a == T_LIGHTPLAT || a == T_SHPLAT);
    int pass_b = !(b == T_SOLID || b == T_BRICK);
    if (!pass_a || !pass_b) return 0;
    if (a == T_WATER || a == T_COLDWATER) return 1;
    int u = tile_at(x, y + 1);
    return u == T_SOLID || u == T_BRICK || u == T_ONEWAY || u == T_ICE || u == T_CRUMBLE || u == T_SPRING || u == T_LIGHTPLAT || u == T_SHPLAT || u == T_BREAK || u == T_BURN || u == T_VOID || u == T_COLDWATER || u == T_WATER || u == T_DOOR;
}
static u8 vseen[LW_MAX * LH];
static int validate_level(char *msg, int msglen) {
    u8 *seen = vseen;
    static int qx[LW_MAX * LH], qy[LW_MAX * LH];
    memset(vseen, 0, sizeof vseen);
    /* moving platform paths and frozen pools count as ground */
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive) continue;
        if (e->type == E_MPLAT) { int ty = (int)(e->y / TS); for (int x = (int)(e->ox / TS); x <= (int)((e->ox + e->p1 + 48) / TS); x++) if (x >= 0 && x < L.w && ty > 0) seen[(ty - 1) * LW_MAX + x] = 2; }
    }
    int sx = (int)(L.spawnX / TS), sy = (int)((L.spawnY + 19) / TS);
    while (sy < LH - 1 && !stand_ok(sx, sy)) sy++;
    int qh = 0, qt = 0;
    qx[qt] = sx; qy[qt++] = sy; seen[sy * LW_MAX + sx] = 1;
    while (qh < qt) {
        int x = qx[qh], y = qy[qh++];
        int up = 6, reach = 8;
        if (tile_at(x, y + 1) == T_SPRING) up = 9;
        for (int yy = y; yy >= 0 && tile_at(x, yy) == T_UPDRAFT; yy--) up = imax(up, y - yy + 4);
        if (tile_at(x, y - 1) == T_UPDRAFT || tile_at(x, y) == T_UPDRAFT) up = 12;
        if (tile_at(x, y) == T_WATER || tile_at(x, y) == T_COLDWATER) up = 8;
        for (int dx = -reach; dx <= reach; dx++)
            for (int dy = -up; dy <= 12; dy++) {
                int nx = x + dx, ny = y + dy;
                if (nx < 0 || nx >= L.w || ny < 1 || ny >= LH) continue;
                u8 *s = &seen[ny * LW_MAX + nx];
                if (*s == 1) continue;
                if (*s == 2 || stand_ok(nx, ny)) { *s = 1; qx[qt] = nx; qy[qt++] = ny; }
            }
    }
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive || (e->type != E_EXIT && e->type != E_SHRINE)) continue;
        int ex = (int)((e->x + e->w / 2) / TS), ey = (int)((e->y + e->h - 1) / TS);
        int ok = 0;
        for (int dx = -2; dx <= 2 && !ok; dx++) for (int dy = -2; dy <= 1 && !ok; dy++) { int nx = ex + dx, ny = ey + dy; if (nx >= 0 && nx < L.w && ny >= 0 && ny < LH && seen[ny * LW_MAX + nx] == 1) ok = 1; }
        if (!ok) { snprintf(msg, msglen, "%s at tile %d,%d unreachable", e->type == E_EXIT ? "exit" : "shrine", ex, ey); return 0; }
    }
    if (L.isBoss) { int ax = L.arenaX + 4; if (!seen[14 * LW_MAX + ax]) { snprintf(msg, msglen, "arena unreachable"); return 0; } }
    snprintf(msg, msglen, "ok (%d tiles wide, %d coins, %d reachable cells)", L.w, L.coinsTotal, qt);
    return 1;
}
