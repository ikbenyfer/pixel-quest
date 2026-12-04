/* Gameplay: player, powers, enemies, objects, projectiles, particles, camera, world rendering, lighting */
static Player P;
static Proj projs[MAX_PROJ];
static Part parts[MAX_PART];
static int partHead;
static Light lights[MAX_LIGHT];
static int nlights;
static SaveData SD;
static Settings ST;
static int state, prevState;
static int timeStopT, lightRevealT, shakeT, hitstop, flashT;
static float shakeM;
static u32 flashC;
static int levelCoins, levelShard, levelFrames, levelSecrets;
static float cpX, cpY;
static int toastT;
static char toastMsg[128];
static float lumiX, lumiY;
static float camfx, camfy, camLook, camGroundY;
static int bannerT;
static int pcd[PW_N];
static const int PCD_MAX[PW_N] = {34, 22, 20, 45, 30, 360, 480, 50};
static int dialogActive;
static int npcTalkCD;
static int swingId;
static int clearRequested;

/* ---------- helpers ---------- */
static void shake(int t, float m) { if (!ST.shake || simMute) return; if (t > shakeT) shakeT = t; if (m > shakeM) shakeM = m; }
static void toast(const char *s) { if (simMute) return; snprintf(toastMsg, sizeof toastMsg, "%s", s); toastT = 150; }
static void add_light(float x, float y, float r, float i) {
    if (nlights >= MAX_LIGHT) return;
    float sx = x - camx, sy = y - camy;
    if (sx < -r || sy < -r || sx > SW + r || sy > SH + r) return;
    lights[nlights].x = sx; lights[nlights].y = sy; lights[nlights].r = r; lights[nlights].i = i; nlights++;
}
static void spawn_part(float x, float y, float vx, float vy, float g, int life, u32 c, int kind, int size, int add) {
    Part *p = &parts[partHead]; partHead = (partHead + 1) % MAX_PART;
    p->x = x; p->y = y; p->vx = vx; p->vy = vy; p->g = g; p->life = p->max = life; p->c = c; p->kind = (u8)kind; p->size = (u8)size; p->add = (u8)add; p->screen = 0;
}
static void burst(float x, float y, int n, u32 c, float spd, int kind, int add) {
    for (int i = 0; i < n; i++) {
        float a = frnd() * 6.2831853f, s = spd * (0.3f + frnd() * 0.7f);
        spawn_part(x, y, cosf(a) * s, sinf(a) * s - spd * 0.3f, 0.08f, 20 + irnd(0, 20), c, kind, irnd(1, 2), add);
    }
}
static int has_power(int p) { return SD.powers[p]; }
static int all_powers(void) { for (int i = 0; i < 8; i++) if (!SD.powers[i]) return 0; return 1; }

/* ---------- solidity ---------- */
static int shadow_pass(void) { return P.shiftT > 0 || (P.dashT > 0 && P.dashMode == PW_SHADOW); }
/* returns 0 none, 1 solid, 2 one-way top */
static int solid_for(int tx, int ty, int who) {
    int t = tile_at(tx, ty);
    switch (t) {
    case T_SOLID: case T_BRICK: case T_BREAK: case T_BURN: case T_ICE: case T_VOID: case T_SPRING: return 1;
    case T_DOOR: {   /* co-op: aux 100+g = gate (open while a plate of group g is held), 200+g = bridge (only there while held) */
        int a = (tx >= 0 && tx < L.w && ty >= 0 && ty < LH) ? L.aux[ty * LW_MAX + tx] : 0;
        if (a >= 200) return coopOpen[(a - 200) & 63] ? 1 : 0;
        if (a >= 100) return coopOpen[(a - 100) & 63] ? 0 : 1;
        return 1; }
    case T_FALSE: return who ? 1 : 0;
    case T_CRUMBLE: return (tx >= 0 && tx < L.w && ty >= 0 && ty < LH && L.aux[ty * LW_MAX + tx] == 2) ? 0 : 2;
    case T_SHWALL: return (who == 0 && shadow_pass()) ? 0 : 1;
    case T_SHPLAT: return (who == 0 && P.shiftT > 0) ? 2 : 0;
    case T_LIGHTPLAT: return lightRevealT > 0 ? 2 : 0;
    case T_ONEWAY: return 2;
    }
    return 0;
}
static int box_solid(float x, float y, float w, float h, int who) {
    int x0 = (int)floorf(x / TS), x1 = (int)floorf((x + w - 0.01f) / TS), y0 = (int)floorf(y / TS), y1 = (int)floorf((y + h - 0.01f) / TS);
    for (int ty = y0; ty <= y1; ty++) for (int tx = x0; tx <= x1; tx++) if (solid_for(tx, ty, who) == 1) return 1;
    return 0;
}
static int box_tile(float x, float y, float w, float h, int tile) {
    int x0 = (int)floorf(x / TS), x1 = (int)floorf((x + w - 0.01f) / TS), y0 = (int)floorf(y / TS), y1 = (int)floorf((y + h - 0.01f) / TS);
    for (int ty = y0; ty <= y1; ty++) for (int tx = x0; tx <= x1; tx++) if (tile_at(tx, ty) == tile) return 1;
    return 0;
}
static int is_water(int t) { return t == T_WATER || t == T_COLDWATER; }

/* generic body movement with tile collision. returns bit1 = hit wall, bit2 = landed, bit4 = hit ceiling */
static int move_body(float *x, float *y, float w, float h, float *vx, float *vy, int who, int dropThrough) {
    int res = 0;
    *x += *vx;
    if (box_solid(*x, *y, w, h, who)) {
        if (*vx > 0) *x = floorf((*x + w) / TS) * TS - w - 0.001f;
        else if (*vx < 0) *x = (floorf(*x / TS) + 1) * TS;
        if (box_solid(*x, *y, w, h, who)) *x -= *vx; /* safety */
        *vx = 0; res |= 1;
    }
    float oldBottom = *y + h;
    *y += *vy;
    if (*vy > 0) {
        int x0 = (int)floorf(*x / TS), x1 = (int)floorf((*x + w - 0.01f) / TS), ty = (int)floorf((*y + h - 0.01f) / TS);
        for (int tx = x0; tx <= x1; tx++) {
            int s = solid_for(tx, ty, who);
            if (s == 1 || (s == 2 && !dropThrough && oldBottom <= ty * TS + 0.5f)) { *y = ty * TS - h; *vy = 0; res |= 2; break; }
        }
    } else if (*vy < 0) {
        if (box_solid(*x, *y, w, h, who)) { *y = (floorf(*y / TS) + 1) * TS; *vy = 0; res |= 4; }
    }
    return res;
}

/* ---------- projectiles ---------- */
static Proj *proj_add(int kind, float x, float y, float vx, float vy, int enemy) {
    for (int i = 0; i < MAX_PROJ; i++)
        if (!projs[i].alive) {
            Proj *p = &projs[i];
            memset(p, 0, sizeof *p);
            p->alive = 1; p->kind = (u8)kind; p->x = x; p->y = y; p->vx = vx; p->vy = vy; p->enemy = (u8)enemy;
            p->w = 8; p->h = 8; p->life = 120; p->dmg = 1; p->max = 120;
            return p;
        }
    return NULL;
}

/* ---------- tile interactions ---------- */
static void freeze_water_at(int tx, int ty, int spread) {
    for (int dx = -spread; dx <= spread; dx++) {
        int x = tx + dx;
        if (is_water(tile_at(x, ty)) && !is_water(tile_at(x, ty - 1))) {
            set_tile(x, ty, T_ICE);
            for (int k = 0; k < 3; k++) spawn_part(x * TS + frnd() * 16, ty * TS, frnd2(), -frnd() * 1.5f, 0.05f, 30, C(0xe8f8ff), PT_SQ, 1, 0);
        }
    }
}
static int PQ_worldRev;
static void break_tile(int tx, int ty) {
    int t = tile_at(tx, ty);
    PQ_worldRev++;
    u32 c = t == T_VOID ? C(0x8a4ad8) : t == T_BURN ? C(0x7a4a22) : C(0x8a7a60);
    set_tile(tx, ty, T_EMPTY);
    for (int k = 0; k < 6; k++) spawn_part(tx * TS + 8, ty * TS + 8, frnd2() * 2.5f, -frnd() * 3, 0.2f, 40, c, PT_SQ, 2, 0);
    if (coopMode && !netApplying && !simMute) coop_evt_break(tx, ty);
}
static void ignite_tile(int tx, int ty) {
    if (tile_at(tx, ty) != T_BURN) return;
    int i = ty * LW_MAX + tx;
    if (L.aux[i] == 0) { L.aux[i] = 1; L.tmr[i] = 40; sfx(SFX_BURN); }
}
static void reveal_false(int tx, int ty) {
    int found = 0;
    for (int y = imax(0, ty - 3); y <= imin(LH - 1, ty + 3); y++)
        for (int x = imax(0, tx - 3); x <= imin(L.w - 1, tx + 3); x++)
            if (L.t[y * LW_MAX + x] == T_FALSE && !L.aux[y * LW_MAX + x]) { L.aux[y * LW_MAX + x] = 1; found = 1; }
    if (found) { sfx(SFX_SECRET); toast("Geheim gebied gevonden!"); levelSecrets++; }
}
static void open_doors(int x0, int x1) {
    PQ_worldRev++;
    if (coopMode && !netApplying && !simMute) coop_evt_doors(x0, x1);
    for (int x = x0; x <= x1; x++) for (int y = 0; y < LH; y++) if (tile_at(x, y) == T_DOOR && L.aux[y * LW_MAX + x] < 100) { set_tile(x, y, T_EMPTY); burst(x * TS + 8, y * TS + 8, 4, C(0x9a92a0), 2, PT_SQ, 0); }
    sfx(SFX_DOOR); shake(10, 2);
}

/* ---------- enemies ---------- */
static void enemy_kill(Ent *e) {
    e->alive = 0;
    if (coopMode && !netApplying && !simMute) coop_evt_kill((int)(e - ents));
    burst(e->x + e->w / 2, e->y + e->h / 2, 14, C(0xffffff), 2.5f, PT_SPARK, 1);
    burst(e->x + e->w / 2, e->y + e->h / 2, 8, enemySpr[e->sp][0].px[12 * 24 + 12] ? enemySpr[e->sp][0].px[12 * 24 + 12] : C(0xaaaaaa), 2, PT_SQ, 0);
    sfx(SFX_STOMP);
    if (frnd() < 0.35f) { Ent *c = ent_new(E_COIN, e->x + e->w / 2 - 5, e->y, 10, 10); if (c) { c->vy = -3; c->flag = 1; c->oy = c->y; } }
    else if (frnd() < 0.08f) { Ent *h = ent_new(E_HEART, e->x + e->w / 2 - 4, e->y, 8, 7); if (h) { h->vy = -3; h->flag = 1; } }
    P.nova = imin(100, P.nova + 4);
}
static void enemy_hit(Ent *e, int dmg, int kind) {
    if (!e->alive || e->hurt > 0) return;
    if (e->frozen > 0 && kind != PR_ICE) { e->frozen = 0; sfx(SFX_BREAK); burst(e->x + e->w / 2, e->y + e->h / 2, 10, C(0xc8f0ff), 2.5f, PT_SQ, 0); enemy_kill(e); return; }
    if (kind == PR_ICE) { e->frozen = 260; sfx(SFX_FREEZE); burst(e->x + e->w / 2, e->y + e->h / 2, 8, C(0xc8f0ff), 1.5f, PT_SQ, 0); return; }
    e->hp -= dmg; e->hurt = 12;
    e->vx = signf(e->x - P.x) * 2;
    if (kind == PR_FIRE) burst(e->x + e->w / 2, e->y + e->h / 2, 6, C(0xff8a2a), 1.5f, PT_EMBER, 1);
    if (e->hp <= 0) enemy_kill(e); else sfx(SFX_BOSSHIT);
    P.nova = imin(100, P.nova + 2);
}
static int tslow(void) { return timeStopT > 0 && (gframe & 3); }
static void enemy_shoot(Ent *e, int kind) {
    float cx = e->x + e->w / 2, cy = e->y + e->h / 2;
    float dx = P.x + P.w / 2 - cx, dy = P.y + P.h / 2 - cy, d = sqrtf(dx * dx + dy * dy) + 0.01f;
    if (d > 220 || P.shiftT > 0) return;
    Proj *p;
    if (kind == PR_ICICLE) { p = proj_add(PR_ICICLE, cx, cy, signf(dx) * 1.8f, -3.5f, 1); if (p) p->g = 0.15f; }
    else if (kind == PR_GEAR) { p = proj_add(PR_GEAR, cx, cy, signf(dx) * 2.2f, 0, 1); if (p) { p->g = 0.2f; p->life = 200; } }
    else { p = proj_add(kind, cx, cy, dx / d * 1.8f, dy / d * 1.8f, 1); if (p) p->life = 180; }
    sfx(SFX_SHOOT);
}
static void update_enemy(Ent *e) {
    const Species *s = &SPECIES[e->sp];
    if (e->hurt > 0) e->hurt--;
    if (e->frozen > 0) { e->frozen--; if (e->frozen == 0) burst(e->x + e->w / 2, e->y + e->h / 2, 6, C(0xc8f0ff), 1, PT_SQ, 0); return; }
    if (tslow()) return;
    e->t++;
    float px = P.x + P.w / 2, py = P.y + P.h / 2, ex = e->x + e->w / 2, ey = e->y + e->h / 2;
    int seen = !P.dead && P.shiftT == 0 && fabsf(px - ex) < 160 && fabsf(py - ey) < 110;
    switch (s->beh) {
    case B_WALKER: {
        float spd = s->speed;
        if (e->hurt) spd = 0;
        e->vx = e->dir * spd;
        e->vy = fminf(e->vy + 0.3f, 5);
        float vx = e->vx;
        int r = move_body(&e->x, &e->y, e->w, e->h, &e->vx, &e->vy, 1, 0);
        if (r & 1) e->dir = -e->dir;
        if (r & 2) {
            int ax = (int)floorf((e->x + (vx > 0 ? e->w + 2 : -2)) / TS), ay = (int)floorf((e->y + e->h + 2) / TS);
            if (!solid_for(ax, ay, 1)) e->dir = -e->dir;
        }
        if (e->y > LH * TS + 40) e->alive = 0;
        break; }
    case B_FLYER:
        e->x = e->ox + sinf(e->t * 0.015f * s->speed) * 48;
        e->y = e->oy + sinf(e->t * 0.05f) * 8;
        e->dir = cosf(e->t * 0.015f * s->speed) > 0 ? 1 : -1;
        if (s->shoot && e->t % 170 == 0 && seen) enemy_shoot(e, s->shoot);
        break;
    case B_SWOOPER:
        if (e->st == 0) {
            e->x = e->ox + sinf(e->t * 0.02f) * 30; e->y = e->oy + sinf(e->t * 0.07f) * 4;
            if (seen && py > ey && fabsf(px - ex) < 90 && e->t > 60) { e->st = 1; e->vx = (px - ex) / 40.f; e->vy = (py - ey) / 40.f; e->a = 40; }
        } else if (e->st == 1) { e->x += e->vx; e->y += e->vy; if (--e->a <= 0) { e->st = 2; e->a = 60; } }
        else { e->x += (e->ox - e->x) * 0.04f; e->y += (e->oy - e->y) * 0.04f; if (--e->a <= 0) { e->st = 0; e->t = 0; } }
        e->dir = (px > ex) ? 1 : -1;
        break;
    case B_CHASER:
        if (seen) { e->vx += signf(px - ex) * 0.05f; e->vy += signf(py - ey) * 0.04f; }
        else { e->vx += signf(e->ox - e->x) * 0.02f; e->vy += signf(e->oy - e->y) * 0.02f; }
        e->vx = clampf(e->vx * 0.98f, -s->speed, s->speed); e->vy = clampf(e->vy * 0.98f, -s->speed, s->speed);
        e->x += e->vx; e->y += e->vy + sinf(e->t * 0.08f) * 0.3f;
        e->dir = e->vx > 0 ? 1 : -1;
        break;
    case B_TURRET:
        e->dir = px > ex ? 1 : -1;
        e->vy = fminf(e->vy + 0.3f, 5); { float vx = 0; move_body(&e->x, &e->y, e->w, e->h, &vx, &e->vy, 1, 0); }
        if (e->t % 140 == 0 && seen) enemy_shoot(e, s->shoot);
        break;
    case B_JUMPER:
        if (e->st == 0) { e->y = e->oy; if (e->t % 150 == 0 && fabsf(px - ex) < 140) { e->st = 1; e->vy = -7.8f; sfx(SFX_SPLASH); } }
        else { e->vy += 0.22f; e->y += e->vy; if (e->y >= e->oy) { e->y = e->oy; e->st = 0; e->vy = 0; } }
        e->dir = e->vy < 0 ? -1 : 1;
        break;
    case B_SWIMMER: {
        int inw = is_water(tile_at((int)(ex / TS), (int)(ey / TS)));
        if (inw && seen && is_water(tile_at((int)(px / TS), (int)(py / TS)))) { e->vx += signf(px - ex) * 0.03f; e->vy += signf(py - ey) * 0.03f; }
        else { e->vx = e->dir * 0.5f; e->vy = sinf(e->t * 0.05f) * 0.3f; }
        e->vx = clampf(e->vx, -1.1f, 1.1f); e->vy = clampf(e->vy, -1, 1);
        float nx = e->x + e->vx, ny = e->y + e->vy;
        if (!is_water(tile_at((int)((nx + e->w / 2) / TS), (int)((ny + e->h / 2) / TS))) || box_solid(nx, ny, e->w, e->h, 1)) { e->dir = -e->dir; e->vx = -e->vx; e->vy = -e->vy; }
        else { e->x = nx; e->y = ny; }
        if (e->vx) e->dir = e->vx > 0 ? 1 : -1;
        break; }
    }
}

/* ---------- player ---------- */
static void player_reset(float x, float y) {
    int sel = SD.sel, nova = P.nova;
    memset(&P, 0, sizeof P);
    P.x = x; P.y = y; P.w = 10; P.h = 20; P.dir = 1; P.hp = SD.maxhp; P.breath = 300; P.sel = sel; P.nova = nova;
    P.safeX = x; P.safeY = y; P.platIdx = -1;
    lumiX = x - 12; lumiY = y - 10;
    memset(pcd, 0, sizeof pcd);
}
static void player_die(void) {
    if (P.dead) return;
    P.dead = 1; P.deadT = 0; P.hp = 0; levelDeaths++;
    sfx(SFX_DIE); shake(20, 3);
    burst(P.x + 5, P.y + 10, 24, C(0xffffff), 3, PT_SPARK, 1);
    SD.deaths++;
}
static void hurt_player(int dmg, float fromx) {
    if (P.dead || P.inv > 0 || state != ST_PLAY || botMode) return;
    if (P.shieldT > 0) { P.shieldT = 0; P.inv = 40; sfx(SFX_SPLASH); burst(P.x + 5, P.y + 10, 16, C(0x8ae0ff), 2.5f, PT_BUBBLE, 0); return; }
    P.hp -= dmg; P.inv = 90; P.hurtT = 18;
    P.vx = (P.x + 5 < fromx ? -1 : 1) * 2.5f; P.vy = -3.2f; P.dashT = 0;
    sfx(SFX_HURT); shake(10, 2.5f); hitstop = 4;
    if (P.hp <= 0) player_die();
}
static void respawn_safe(void) {
    P.x = P.safeX; P.y = P.safeY; P.vx = P.vy = 0; P.dashT = 0;
    burst(P.x + 5, P.y + 10, 12, C(0xb8f0ff), 2, PT_SPARK, 1);
}
static int PQ_hazard; /* counts pits/lava/spike hits, used by the playtest bot */
static void fall_hazard(void) {
    PQ_hazard++;
    hurt_player(1, P.x + 5);
    if (!P.dead) respawn_safe();
}
static void start_dash(int mode) {
    if (P.dashT > 0 || pcd[PW_DASH] > 0 || (!P.onground && P.dashUsed)) return;
    if (!has_power(PW_DASH)) return;
    if (mode != PW_DASH && !has_power(mode)) mode = PW_DASH;
    P.dashMode = mode;
    P.dashT = mode == PW_TIME ? 20 : 13;
    P.dashDX = (float)P.dir; P.dashDY = 0;
    if (mode == PW_WIND && DOWN(K_UP)) { P.dashDX = DOWN(K_LEFT) ? -0.6f : DOWN(K_RIGHT) ? 0.6f : 0; P.dashDY = -1; }
    else if (DOWN(K_LEFT)) P.dashDX = -1; else if (DOWN(K_RIGHT)) P.dashDX = 1;
    if (P.dashDX) P.dir = P.dashDX > 0 ? 1 : -1;
    if (!P.onground) P.dashUsed = 1;
    pcd[PW_DASH] = PCD_MAX[PW_DASH];
    sfx(SFX_DASH); shake(4, 1);
    static const char *combo[8] = {0, "COMBO: Vorstdash! (bevriest water)", "COMBO: Vlamdash! (verbrandt obstakels)", "COMBO: Stormdash! (omhoog sturen)", "COMBO: Golfdash!", "COMBO: Fasedash! (door schaduwmuren)", "COMBO: Chronodash! (verder)", "COMBO: Stralende dash! (breekt leegte)"};
    if (mode != PW_DASH && combo[mode] && !(SD.flags[10] & (1 << mode))) { SD.flags[10] |= (u8)(1 << mode); toast(combo[mode]); }
}
static void use_power(int p) {
    if (!has_power(p) || pcd[p] > 0) return;
    float cx = P.x + P.w / 2, cy = P.y + 9;
    Proj *pr;
    switch (p) {
    case PW_DASH: start_dash(PW_DASH); return;
    case PW_ICE:
        if (DOWN(K_DOWN) && !P.onground && !P.iceplatUsed) {
            int tx = (int)(cx / TS), ty = (int)((P.y + P.h + 2) / TS);
            for (int dx = -1; dx <= 1; dx++) if (tile_at(tx + dx, ty) == T_EMPTY || is_water(tile_at(tx + dx, ty))) { set_tile(tx + dx, ty, T_ICE); L.aux[ty * LW_MAX + tx + dx] = 3; L.tmr[ty * LW_MAX + tx + dx] = 300; }
            P.iceplatUsed = 1; P.vy = 0; sfx(SFX_FREEZE); burst(cx, P.y + P.h + 4, 12, C(0xe8f8ff), 2, PT_SQ, 0);
        } else {
            pr = proj_add(PR_ICE, cx + P.dir * 6, cy, P.dir * 5.f, 0, 0);
            if (pr) { pr->life = 40; pr->dmg = 1; }
            sfx(SFX_ICE);
        }
        break;
    case PW_FIRE:
        pr = proj_add(PR_FIRE, cx + P.dir * 6, cy, P.dir * 5.f, 0, 0);
        if (pr) { pr->life = 50; pr->dmg = 2; pr->w = 10; pr->h = 10; }
        sfx(SFX_FIRE);
        break;
    case PW_WIND:
        if (!P.onground && P.windUsed) return;
        P.vy = -6.6f; if (!P.onground) P.windUsed = 1;
        for (int i = 0; i < nents; i++) { Ent *e = &ents[i]; if (e->alive && e->type == E_ENEMY && fabsf(e->x - P.x) < 70 && fabsf(e->y - P.y) < 50) { e->x += signf(e->x - P.x) * 20; if (SPECIES[e->sp].beh == B_FLYER) e->ox += signf(e->x - P.x) * 20; } }
        for (int i = 0; i < MAX_PROJ; i++) if (projs[i].alive && projs[i].enemy && fabsf(projs[i].x - cx) < 70 && fabsf(projs[i].y - cy) < 60) { projs[i].vx = signf(projs[i].x - cx) * 4; projs[i].vy = -2; projs[i].enemy = 0; }
        for (int i = 0; i < 16; i++) spawn_part(cx + frnd2() * 10, P.y + P.h, frnd2() * 3, frnd() * 1.5f, 0, 25, C(0xe8f8ff), PT_RING, 1, 1);
        sfx(SFX_WIND);
        break;
    case PW_WATER:
        if (P.inWater) {
            float dx = (DOWN(K_RIGHT) - DOWN(K_LEFT)), dy = (DOWN(K_DOWN) - DOWN(K_UP));
            if (!dx && !dy) dx = (float)P.dir;
            float d = sqrtf(dx * dx + dy * dy);
            P.vx = dx / d * 5; P.vy = dy / d * 5; P.surgeT = 16;
            burst(cx, cy, 10, C(0xd0f4ff), 1.5f, PT_BUBBLE, 0);
        } else { P.shieldT = 240; burst(cx, cy, 14, C(0x8ae0ff), 2, PT_BUBBLE, 0); }
        sfx(SFX_WATER);
        break;
    case PW_SHADOW: P.shiftT = 190; sfx(SFX_SHADOW); burst(cx, cy, 16, C(0xa86aff), 2, PT_SMOKE, 0); break;
    case PW_TIME: timeStopT = 260; sfx(SFX_TIME); flashT = 8; flashC = C(0xf4d47a); break;
    case PW_LIGHT:
        pr = proj_add(PR_LIGHT, cx + P.dir * 6, cy, P.dir * 8.f, 0, 0);
        if (pr) { pr->life = 36; pr->dmg = 3; pr->pierce = 1; pr->w = 16; pr->h = 6; }
        lightRevealT = 420; sfx(SFX_LIGHT);
        break;
    }
    pcd[p] = PCD_MAX[p];
}

static void player_update(void) {
    if (P.dead) {
        P.deadT++;
        if (P.deadT == 90) {
            on_player_respawn();
        }
        return;
    }
    Player *p = &P;
    int left = DOWN(K_LEFT), right = DOWN(K_RIGHT);
    if (p->frozenCtl > 0) { p->frozenCtl--; left = right = 0; }
    /* power selection */
    for (int k = 0; k < 8; k++) if (PRESSED(K_P1 + k) && has_power(k)) { p->sel = k; SD.sel = k; sfx(SFX_MOVE); }
    if (PRESSED(K_NEXT) || PRESSED(K_PREV)) {
        int d = PRESSED(K_NEXT) ? 1 : -1;
        for (int k = 1; k <= 8; k++) { int c = (p->sel + d * k + 16) % 8; if (has_power(c)) { p->sel = c; SD.sel = c; sfx(SFX_MOVE); break; } }
    }
    /* environment probes */
    float cx = p->x + p->w / 2;
    int headTile = tile_at((int)(cx / TS), (int)((p->y + 4) / TS));
    int bodyTile = tile_at((int)(cx / TS), (int)((p->y + p->h / 2) / TS));
    int wasWater = p->inWater;
    p->inWater = is_water(bodyTile);
    if (p->inWater != wasWater && fabsf(p->vy) > 1) { sfx(SFX_SPLASH); for (int i = 0; i < 10; i++) spawn_part(cx, floorf((p->y + p->h / 2) / TS) * TS, frnd2() * 2, -frnd() * 3, 0.15f, 30, C(0xc8f0ff), PT_SQ, 1, 0); }
    int mastery = has_power(PW_WATER);
    /* breath */
    if (is_water(headTile) && !mastery) {
        p->breath--;
        if (p->breath <= 0) { p->breath = 0; if (gframe % 60 == 0) hurt_player(1, p->x + 5); }
        if (gframe % 30 == 0) spawn_part(cx + p->dir * 4, p->y + 2, 0, -0.6f, 0, 50, C(0xd0f4ff), PT_BUBBLE, 2, 0);
    } else p->breath = imin(300, p->breath + 4);
    /* cold water hurts */
    if (bodyTile == T_COLDWATER) { if (++p->coldT % 35 == 0) hurt_player(1, p->x + 5); } else p->coldT = 0;

    /* attack */
    if (p->attackCD > 0) p->attackCD--;
    if (p->attackT > 0) p->attackT--;
    if (PRESSED(K_ATTACK) && p->attackCD == 0 && !p->dashT) { p->attackT = 14; p->attackCD = 19; swingId++; sfx(SFX_SLASH); }
    /* powers */
    if (PRESSED(K_POWER)) { if (p->sel == PW_DASH) start_dash(PW_DASH); else use_power(p->sel); }
    if (PRESSED(K_DASH)) start_dash(p->sel);
    if (PRESSED(K_NOVA) && all_powers() && p->nova >= 100) {
        p->nova = 0; sfx(SFX_NOVA); flashT = 30; flashC = C(0xffffff); shake(40, 5);
        for (int i = 0; i < nents; i++) { Ent *e = &ents[i]; if (e->alive && e->type == E_ENEMY && e->x > camx - 16 && e->x < camx + SW + 16) { e->frozen = 0; e->hp = 0; enemy_kill(e); } }
        boss_damage(14, PR_NOVA);
        for (int i = 0; i < 60; i++) spawn_part(cx, p->y + 10, frnd2() * 6, frnd2() * 6, 0, 60, POWER_COL[i % 8], PT_SPARK, 2, 1);
    }

    /* horizontal movement */
    int under = tile_at((int)(cx / TS), (int)((p->y + p->h + 1) / TS));
    p->onIce = p->onground && under == T_ICE;
    float maxr = 2.1f, acc = p->onground ? (p->onIce ? 0.08f : 0.3f) : 0.26f, fric = p->onground ? (p->onIce ? 0.035f : 0.32f) : 0.2f;
    if (p->inWater) { maxr = mastery ? 2.5f : 1.1f; acc = 0.15f; fric = 0.08f; }
    if (p->dashT > 0) {
        p->dashT--;
        float sp = p->dashMode == PW_TIME ? 6.f : 6.5f;
        p->vx = p->dashDX * sp; p->vy = p->dashDY * sp;
        if (p->dashDY < 0) p->vy = -5.5f;
        if (gframe % 2 == 0) {
            u32 dc = p->dashMode ? POWER_COL[p->dashMode] : C(0x8af07a);
            spawn_part(cx, p->y + 10 + frnd2() * 6, -p->dashDX * 1, 0, 0, 18, dc, p->dashMode == PW_FIRE ? PT_EMBER : PT_SPARK, 2, 1);
        }
        /* dash breaks things ahead */
        float bx = p->dashDX > 0 ? p->x + p->w : p->x - 8;
        int tx = (int)floorf((bx + p->vx) / TS);
        for (int ty = (int)floorf(p->y / TS); ty <= (int)floorf((p->y + p->h - 1) / TS); ty++) {
            int t = tile_at(tx, ty);
            if (t == T_BREAK) { break_tile(tx, ty); sfx(SFX_BREAK); shake(6, 2); }
            if (t == T_BURN && p->dashMode == PW_FIRE) { /* a flame dash burns straight through */
                for (int yy = 0; yy < LH; yy++) for (int xx = tx; xx <= tx + 1; xx++) if (tile_at(xx, yy) == T_BURN) { break_tile(xx, yy); burst(xx * TS + 8, yy * TS + 8, 6, C(0xff8a2a), 2, PT_EMBER, 1); }
                sfx(SFX_BURN); shake(6, 2);
            }
            if (t == T_VOID && p->dashMode == PW_LIGHT) { break_tile(tx, ty); sfx(SFX_BREAK); }
        }
        if (p->dashMode == PW_FIRE)
            for (int k = 0; k < nents; k++) { Ent *e = &ents[k]; if (e->alive && e->type == E_TORCH && !e->flag && fabsf(e->x + 5 - cx) < 22 && fabsf(e->y + 9 - (p->y + 10)) < 24) { e->flag = 1; sfx(SFX_FIRE); open_doors(e->b, e->c); toast("De fakkel ontsteekt - de poort gaat open!"); } }
        if (p->dashMode == PW_ICE) freeze_water_at((int)(cx / TS), (int)((p->y + p->h + 2) / TS), 1);
        if (p->dashMode == PW_LIGHT) lightRevealT = imax(lightRevealT, 120);
        if (p->dashT == 0) { p->vx *= 0.4f; if (p->dashDY < 0) p->vy = -2; }
        /* don't end a shadow dash inside a wall */
        if (p->dashT == 0 && p->dashMode == PW_SHADOW && box_tile(p->x, p->y, p->w, p->h, T_SHWALL)) p->dashT = 1;
    } else if (p->surgeT > 0) {
        p->surgeT--;
    } else if (p->hurtT > 0) {
        p->hurtT--;
    } else {
        if (left && !right) { p->vx -= acc; if (p->vx < -maxr) p->vx += fminf(fric, -maxr - p->vx); p->dir = -1; }
        else if (right && !left) { p->vx += acc; if (p->vx > maxr) p->vx -= fminf(fric, p->vx - maxr); p->dir = 1; }
        else { if (fabsf(p->vx) <= fric) p->vx = 0; else p->vx -= signf(p->vx) * fric; }
        p->vx = clampf(p->vx, -maxr - 1, maxr + 1);
    }
    /* wind gusts / blizzard */
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive || e->type != E_GUST || e->st == 0) continue;
        if (p->x + p->w > e->x && p->x < e->x + e->w) p->vx += e->dir * (p->onground ? 0.12f : 0.2f);
    }
    if (L.blizzard && (gframe % 600) > 360) p->vx -= p->onground ? 0.1f : 0.16f;

    /* vertical: jump, gravity, glide, swim */
    if (PRESSED(K_JUMP)) p->jumpbuf = 7;
    else if (p->jumpbuf > 0) p->jumpbuf--;
    if (p->onground) { p->coyote = 6; p->airjumps = 1; p->windUsed = 0; p->dashUsed = 0; p->iceplatUsed = 0; }
    else if (p->coyote > 0) p->coyote--;
    p->glide = 0;
    int dropThrough = DOWN(K_DOWN) && PRESSED(K_JUMP) && p->onground;
    if (p->inWater) {
        if (p->dashT == 0 && p->surgeT == 0) {
            p->vy += 0.09f;
            if (DOWN(K_UP)) p->vy -= 0.14f;
            if (DOWN(K_DOWN)) p->vy += 0.08f;
            if (p->jumpbuf > 0) {
                p->jumpbuf = 0;
                int surface = !is_water(tile_at((int)(cx / TS), (int)((p->y - 2) / TS)));
                p->vy = surface ? -5.6f : (mastery ? -3.0f : -2.3f);
                sfx(SFX_WATER);
            }
            p->vy = clampf(p->vy, mastery ? -3.4f : -2.6f, mastery ? 2.2f : 1.3f);
            if (mastery && (left || right) && fabsf(p->vx) < 2.5f) p->vx += (right - left) * 0.08f;
        }
    } else if (p->dashT == 0) {
        if (p->jumpbuf > 0 && !dropThrough) {
            if (p->coyote > 0) { p->vy = -5.4f; p->coyote = 0; p->jumpbuf = 0; p->jumpheld = 1; sfx(SFX_JUMP); for (int i = 0; i < 4; i++) spawn_part(cx, p->y + p->h, frnd2(), -frnd() * 0.5f, 0, 14, C(0xe8e0d0), PT_SMOKE, 1, 0); }
            else if (has_power(PW_WIND) && p->airjumps > 0) { p->vy = -4.8f; p->airjumps = 0; p->jumpbuf = 0; p->jumpheld = 1; sfx(SFX_WIND); for (int i = 0; i < 10; i++) spawn_part(cx, p->y + p->h, frnd2() * 2, frnd() * 0.6f, 0, 20, C(0xe8f8ff), PT_RING, 1, 1); }
        }
        if (!DOWN(K_JUMP) && p->jumpheld && p->vy < -1.8f) { p->vy = -1.8f; p->jumpheld = 0; }   /* let go early: small hop */
        if (p->vy >= 0) p->jumpheld = 0;
        p->vy += (p->jumpheld && p->vy < 0) ? 0.27f : 0.34f;   /* holding jump floats you higher */
        if (has_power(PW_WIND) && DOWN(K_JUMP) && p->vy > 0.5f && !p->onground) { p->glide = 1; p->vy = fminf(p->vy, 0.75f); if (gframe % 6 == 0) spawn_part(cx + frnd2() * 6, p->y + 2, -p->vx * 0.3f, 0.3f, 0, 20, C(0xe8f8ff), PT_DOT, 1, 1); }
        if (box_tile(p->x, p->y, p->w, p->h, T_UPDRAFT) && has_power(PW_WIND) && DOWN(K_JUMP)) { p->glide = 1; p->vy = fmaxf(p->vy - 0.75f, -3.8f); }
        if (p->vy > 5.5f) p->vy = 5.5f;
    }
    /* move with moving platform */
    if (p->platIdx >= 0 && ents[p->platIdx].alive) { p->x += ents[p->platIdx].vx; p->y += ents[p->platIdx].vy; if (box_solid(p->x, p->y, p->w, p->h, 0)) { p->x -= ents[p->platIdx].vx; } }
    p->wasground = p->onground;
    float oldBottom = p->y + p->h, oldvy = p->vy;
    int r = move_body(&p->x, &p->y, p->w, p->h, &p->vx, &p->vy, 0, dropThrough);
    p->onground = (r & 2) != 0;
    p->platIdx = -1;
    /* platforms & frozen enemies */
    if (p->vy >= 0) {
        for (int i = 0; i < nents; i++) {
            Ent *e = &ents[i];
            if (!e->alive) continue;
            int plat = e->type == E_MPLAT || (e->type == E_ENEMY && e->frozen > 0);
            if (!plat) continue;
            if (p->x + p->w > e->x && p->x < e->x + e->w && oldBottom <= e->y + 2 && p->y + p->h >= e->y) {
                p->y = e->y - p->h; p->vy = 0; p->onground = 1; if (e->type == E_MPLAT) p->platIdx = i;
                r |= 2;
            }
        }
    }
    if (p->onground && !p->wasground && oldvy > 2.5f) { sfx(SFX_LAND); p->landT = 6; for (int i = 0; i < 5; i++) spawn_part(cx, p->y + p->h, frnd2() * 1.5f, -frnd() * 0.6f, 0, 16, C(0xe8e0d0), PT_SMOKE, 1, 0); }
    /* tiles under feet */
    if (p->onground) {
        int fy = (int)floorf((p->y + p->h + 1) / TS);
        for (int fx = (int)floorf(p->x / TS); fx <= (int)floorf((p->x + p->w - 1) / TS); fx++) {
            int t = tile_at(fx, fy);
            if (t == T_SPRING) { p->vy = -8.6f; p->onground = 0; L.tmr[fy * LW_MAX + fx] = 12; sfx(SFX_SPRING); p->airjumps = 1; p->windUsed = 0; p->dashUsed = 0; break; }
            if (t == T_CRUMBLE && L.aux[fy * LW_MAX + fx] == 0) { L.aux[fy * LW_MAX + fx] = 1; L.tmr[fy * LW_MAX + fx] = 28; }
        }
        int ok = p->platIdx < 0;
        for (int fx = (int)floorf(p->x / TS); fx <= (int)floorf((p->x + p->w - 1) / TS) && ok; fx++) { int t = tile_at(fx, fy); if (!(t == T_SOLID || t == T_BRICK) || (L.aux[fy * LW_MAX + fx] == 3)) ok = 0; }
        if (ok && !box_tile(p->x - 8, p->y, p->w + 16, p->h + 2, T_SPIKE)) { p->safeX = p->x; p->safeY = p->y; }
    }
    /* hazards */
    if (box_tile(p->x + 2, p->y + 8, p->w - 4, p->h - 8, T_SPIKE)) { PQ_hazard++; hurt_player(1, p->x + 5 - p->dir * 8); if (!P.dead) p->vy = -4.5f; }
    if (box_tile(p->x + 1, p->y + 4, p->w - 2, p->h - 4, T_LAVA)) { burst(cx, p->y + p->h, 12, C(0xff8a2a), 2, PT_EMBER, 1); fall_hazard(); }
    if (p->y > LH * TS + 24) fall_hazard();
    if (p->x < 0) p->x = 0;
    if (box_tile(p->x, p->y, p->w, p->h, T_FALSE)) reveal_false((int)(cx / TS), (int)((p->y + p->h / 2) / TS));
    /* timers */
    if (p->inv > 0) p->inv--;
    if (p->landT > 0) p->landT--;
    if (p->shiftT > 0) { p->shiftT--; if (p->shiftT == 0 && box_tile(p->x, p->y, p->w, p->h, T_SHWALL)) p->shiftT = 1; }
    if (p->shieldT > 0) p->shieldT--;
    for (int k = 0; k < PW_N; k++) if (pcd[k] > 0 && !(k == PW_SHADOW && p->shiftT > 0) && !(k == PW_TIME && timeStopT > 0)) pcd[k]--;
    /* animation */
    p->animT++;
    if (!p->onground && !p->inWater) p->anim = p->glide ? KA_GLIDE : (p->vy < 0 ? KA_JUMP : KA_FALL);
    else if (p->inWater) p->anim = KA_GLIDE;
    else if (fabsf(p->vx) > 0.3f) { p->anim = KA_RUN0 + (p->animT / 6) % 4; if ((p->animT % 12) == 0) { sfx(SFX_TICK); } }
    else p->anim = (p->animT / 30) % 2 ? KA_IDLE1 : KA_IDLE0;
    if (p->dashT > 0) p->anim = KA_DASH;
    if (p->attackT > 0) p->anim = KA_ATK;
    if (p->hurtT > 0) p->anim = KA_HURT;
}

/* player attack hitbox resolution */
static void player_attacks(void) {
    Player *p = &P;
    if (p->dead) return;
    int active = p->attackT >= 4 && p->attackT <= 12;
    float ax = p->dir > 0 ? p->x + p->w - 2 : p->x - 20, ay = p->y + 1, aw = 22, ah = 18;
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive) continue;
        if (e->type == E_ENEMY) {
            int ov = p->x < e->x + e->w && p->x + p->w > e->x && p->y < e->y + e->h && p->y + p->h > e->y;
            if (active && e->c != swingId && ax < e->x + e->w && ax + aw > e->x && ay < e->y + e->h && ay + ah > e->y) { e->c = swingId; enemy_hit(e, 1, PR_SLASH); hitstop = 2; }
            if (!ov || e->frozen > 0) continue;
            const Species *s = &SPECIES[e->sp];
            if (p->dashT > 0) { enemy_hit(e, p->dashMode == PW_FIRE ? 4 : 2, p->dashMode == PW_ICE ? PR_ICE : PR_SLASH); continue; }
            if (p->shiftT > 0) continue;
            if (s->stomp && p->vy > 0.5f && p->y + p->h - e->y < 10) { enemy_hit(e, 2, PR_SLASH); p->vy = DOWN(K_JUMP) ? -6.2f : -4.2f; p->airjumps = 1; p->dashUsed = 0; continue; }
            if (e->hurt == 0) hurt_player(1, e->x + e->w / 2);
        }
    }
    if (active) boss_melee(ax, ay, aw, ah, swingId);
    if (p->dashT > 0) boss_melee(p->x - 2, p->y, p->w + 4, p->h, -1000 - p->dashT);
}

/* ---------- objects ---------- */
static void level_clear(void);
static void shrine_touch(Ent *e);
static void npc_talk(Ent *e);
static void update_objects(void) {
    Player *p = &P;
    float pcx = p->x + p->w / 2, pcy = p->y + p->h / 2;
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive) continue;
        int ov = !p->dead && p->x < e->x + e->w && p->x + p->w > e->x && p->y < e->y + e->h && p->y + p->h > e->y;
        switch (e->type) {
        case E_ENEMY: update_enemy(e); break;
        case E_COIN: case E_HEART:
            if (e->flag) { e->vy += 0.2f; float vx = 0; if (move_body(&e->x, &e->y, e->w, e->h, &vx, &e->vy, 1, 0) & 2) e->flag = 0; }
            if (ov) {
                e->alive = 0;
                if (e->type == E_COIN) { levelCoins++; P.nova = imin(100, P.nova + 1); sfx(SFX_COIN); for (int k = 0; k < 6; k++) spawn_part(e->x + 5, e->y + 5, frnd2() * 1.5f, -frnd() * 2, 0.05f, 20, C(0xffe27a), PT_SPARK, 1, 1); }
                else { p->hp = imin(SD.maxhp, p->hp + 1); sfx(SFX_HEAL); }
            }
            break;
        case E_BIGCOIN:
            e->y = e->oy + sinf(gframe * 0.06f) * 2;
            if (ov) { e->alive = 0; levelCoins += 10; sfx(SFX_SHARD); burst(e->x + 8, e->y + 8, 16, C(0xffe27a), 2.5f, PT_SPARK, 1); toast("Schatkist! +10 munten"); }
            break;
        case E_SHARD:
            e->y = e->oy + sinf(gframe * 0.05f) * 3;
            add_light(e->x + 6, e->y + 8, 34, 0.8f);
            if (gframe % 8 == 0) spawn_part(e->x + 6 + frnd2() * 6, e->y + 8 + frnd2() * 8, 0, -0.3f, 0, 30, C(0xa8f0ff), PT_STAR, 1, 1);
            if (ov) { e->alive = 0; levelShard = 1; sfx(SFX_SHARD); burst(e->x + 6, e->y + 8, 30, C(0xa8f0ff), 3, PT_SPARK, 1); toast("Lumenscherf gevonden!"); flashT = 10; flashC = C(0xa8f0ff); }
            break;
        case E_PLATE: {
            int on = (ov || coop_partner_over(e->x, e->y - 6, e->w, e->h + 6)) && !coopAssume;
            if (on) { if (!e->st) { sfx(SFX_CLANK); } e->st = 1; e->t = 25; }
            else if (e->t > 0) e->t--;
            else e->st = 0;
            if (e->st || coopAssume) coopOpen[e->a & 63] = 1;
            break; }
        case E_CHECKPOINT:
            if (e->flag) add_light(e->x + 8, e->y + 10, 44, 0.8f);
            if (ov && !e->flag) {
                e->flag = 1; cpX = e->x + 3; cpY = e->y + e->h - P.h; p->hp = SD.maxhp;
                sfx(SFX_CHECK); burst(e->x + 8, e->y + 8, 20, C(0x8af8ff), 2.5f, PT_SPARK, 1); toast("Checkpoint - voortgang opgeslagen");
                SD.cpW = L.world; SD.cpL = L.idx; SD.cpI = i; save_write();
            }
            break;
        case E_EXIT:
            if (e->flag) break;
            add_light(e->x + 12, e->y + 20, 60, 1);
            if (gframe % 4 == 0) spawn_part(e->x + 12 + frnd2() * 10, e->y + 20 + frnd2() * 16, 0, -0.5f, 0, 40, C(0xfff0a0), PT_STAR, 1, 1);
            if (ov && coopMode) coopAtExitNow = 1;
            else if (ov && !clearRequested) { clearRequested = 1; level_clear(); }
            break;
        case E_SHRINE:
            add_light(e->x + 20, e->y, 60, 1);
            if (!e->flag && gframe % 3 == 0) spawn_part(e->x + 20 + frnd2() * 8, e->y - 6 + frnd2() * 8, frnd2() * 0.3f, -0.4f, 0, 40, POWER_COL[e->a], PT_SPARK, 1, 1);
            if (ov && !e->flag) shrine_touch(e);
            break;
        case E_NPC:
            if (fabsf(pcx - (e->x + e->w / 2)) < 28 && fabsf(pcy - (e->y + e->h / 2)) < 30) {
                e->st = 1;
                if (!e->flag && !p->dead) { e->flag = 1; npc_talk(e); }
                else if (PRESSED(K_UP) && npcTalkCD == 0) npc_talk(e);
            } else e->st = 0;
            e->dir = pcx < e->x + e->w / 2 ? -1 : 1;
            break;
        case E_SIGN: e->st = fabsf(pcx - (e->x + 8)) < 36 && fabsf(pcy - (e->y + 8)) < 40; break;
        case E_MPLAT: {
            float ox = e->x, oy = e->y;
            if (timeStopT == 0) {
                e->p3 += e->p2 * (e->a ? 1 : 1);
                float range = e->p1;
                float ph = fmodf(e->p3, range * 2);
                float pos = ph < range ? ph : range * 2 - ph;
                if (e->a == 0) pos = range * (0.5f - 0.5f * cosf(e->p3 / range * 3.14159f));
                e->x = e->ox + pos;
            }
            e->vx = e->x - ox; e->vy = e->y - oy;
            break; }
        case E_CRUSHER: {
            int slow = timeStopT > 0;
            if (slow && (gframe % 7)) break;
            e->t++;
            int cyc = e->t % 110;
            float downY = e->a - 40, upY = e->oy;
            if (cyc < 14) e->y = upY;
            else if (cyc < 22) { e->y = upY + (downY - upY) * (cyc - 14) / 8.f; if (cyc == 21 && fabsf(e->x - p->x) < 260) { sfx(SFX_BOOM); shake(5, 1.5f); } }
            else if (cyc < 70) e->y = downY;
            else e->y = downY + (upY - downY) * (cyc - 70) / 40.f;
            if (ov) hurt_player(2, e->x + 16);
            break; }
        case E_SAW:
            if (timeStopT > 0 && (gframe % 7)) break;
            e->p3 += e->p2;
            if (e->a == 0) { e->x = e->ox + cosf(e->p3) * e->p1 * 0.6f; e->y = e->oy + sinf(e->p3) * e->p1 * 0.4f; }
            else { e->x = e->ox + sinf(e->p3) * e->p1; }
            if (!p->dead && PQ_dist(pcx, pcy, e->x + 13, e->y + 13) < 16) hurt_player(1, e->x + 13);
            break;
        case E_TORCH:
            if (e->flag) { add_light(e->x + 5, e->y + 3, 50, 1); if (gframe % 5 == 0) spawn_part(e->x + 5, e->y + 1, frnd2() * 0.3f, -0.6f, 0, 25, C(0xff9a3a), PT_EMBER, 1, 1); }
            break;
        case E_GEYSER: {
            if (timeStopT > 0 && (gframe % 5)) break;
            e->t++;
            int cyc = e->t % 200;
            e->st = cyc >= 60 && cyc < 120;
            if (cyc < 60 && cyc > 20 && gframe % 6 == 0) spawn_part(e->x + 8, e->y, frnd2() * 0.5f, -1, 0, 20, C(0xff8a2a), PT_EMBER, 1, 1);
            if (e->st) {
                for (int k = 0; k < 2; k++) spawn_part(e->x + 4 + frnd() * 8, e->y, frnd2() * 0.4f, -4 - frnd() * 2, 0.02f, 18, frnd() < 0.5f ? C(0xffd84a) : C(0xff5a1e), PT_EMBER, 3, 1);
                add_light(e->x + 8, e->y - 30, 50, 1);
                if (!p->dead && p->x + p->w > e->x + 2 && p->x < e->x + 14 && p->y + p->h > e->y - 72 && p->y < e->y) hurt_player(1, e->x + 8);
            }
            break; }
        case E_ICICLE:
            if (e->st == 0) { if (!p->dead && fabsf(pcx - (e->x + 5)) < 26 && p->y > e->y) { e->st = 1; e->t = 0; sfx(SFX_CLANK); } }
            else if (e->st == 1) { e->x = e->ox + ((e->t & 2) ? 1 : -1); if (++e->t > 18) { e->st = 2; e->vy = 0; e->x = e->ox; } }
            else if (e->st == 2) {
                e->vy = fminf(e->vy + 0.35f, 6); e->y += e->vy;
                if (ov) hurt_player(1, e->x + 5);
                if (box_solid(e->x + 2, e->y + 10, 6, 6, 1)) { e->st = 3; e->t = 0; burst(e->x + 5, e->y + 14, 10, C(0xc8eaff), 2, PT_SQ, 0); sfx(SFX_BREAK); }
            } else if (++e->t > 300) { e->st = 0; e->y = e->oy; }
            break;
        case E_BUBBLE:
            e->y = e->oy + sinf(gframe * 0.04f + i) * 6;
            if (ov && e->st == 0) { p->breath = 300; e->st = 1; e->t = 0; sfx(SFX_WATER); burst(e->x + 6, e->y + 6, 8, C(0xd0f4ff), 1.5f, PT_BUBBLE, 0); }
            if (e->st && ++e->t > 240) e->st = 0;
            break;
        case E_GUST:
            e->t++;
            e->st = (e->t % 300) > 150;
            if (e->st && gframe % 3 == 0) spawn_part(e->dir > 0 ? e->x : e->x + e->w, e->y + frnd() * e->h, e->dir * (3 + frnd() * 2), 0, 0, (int)(e->w / 4), C(0xe8f8ff), PT_DOT, 1, 1);
            break;
        }
    }
}

/* ---------- tiles over time ---------- */
static void update_tiles(void) {
    int x0 = imax(0, camx / TS - 6), x1 = imin(L.w - 1, (camx + SW) / TS + 6);
    for (int y = 0; y < LH; y++)
        for (int x = x0; x <= x1; x++) {
            int i = y * LW_MAX + x;
            u8 t = L.t[i];
            if (t == T_CRUMBLE) {
                if (L.aux[i] == 1) { if (--L.tmr[i] <= 0) { L.aux[i] = 2; L.tmr[i] = 260; for (int k = 0; k < 5; k++) spawn_part(x * TS + frnd() * 16, y * TS + 4, frnd2(), 0, 0.2f, 40, WP[L.world].b1, PT_SQ, 2, 0); sfx(SFX_BREAK); } }
                else if (L.aux[i] == 2) { if (--L.tmr[i] <= 0 && !(P.x < (x + 1) * TS && P.x + P.w > x * TS && P.y < (y + 1) * TS && P.y + P.h > y * TS)) L.aux[i] = 0; }
            } else if (t == T_BURN && L.aux[i] == 1) {
                if (gframe % 3 == 0) spawn_part(x * TS + frnd() * 16, y * TS + 12, frnd2() * 0.4f, -1.2f, 0, 26, frnd() < 0.5f ? C(0xffb02e) : C(0xff5a1e), PT_EMBER, 2, 1);
                add_light(x * TS + 8, y * TS + 8, 40, 1);
                L.tmr[i]--;
                if (L.tmr[i] == 30) { ignite_tile(x - 1, y); ignite_tile(x + 1, y); ignite_tile(x, y - 1); ignite_tile(x, y + 1); }
                if (L.tmr[i] <= 0) { break_tile(x, y); }
            } else if (t == T_ICE && L.aux[i] == 3) {
                if (--L.tmr[i] <= 0) { set_tile(x, y, T_EMPTY); L.aux[i] = 0; burst(x * TS + 8, y * TS + 8, 6, C(0xe8f8ff), 1.5f, PT_SQ, 0); }
            } else if (t == T_SPRING && L.tmr[i] > 0) L.tmr[i]--;
            else if (t == T_UPDRAFT && has_power(PW_WIND) && (gframe + x * 7 + y * 3) % 40 == 0) spawn_part(x * TS + frnd() * 16, y * TS + 16, 0, -2.2f, 0, 20, C(0xe8f8ff), PT_DOT, 1, 1);
            else if (t == T_UPDRAFT && (gframe + x * 7 + y * 3) % 90 == 0) spawn_part(x * TS + frnd() * 16, y * TS + 16, 0, -1.2f, 0, 20, C(0xc8d8f0), PT_DOT, 1, 1);
        }
}

/* ---------- projectiles update ---------- */
static void update_projs(void) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Proj *p = &projs[i];
        if (!p->alive) continue;
        if (p->enemy && timeStopT > 0 && (gframe & 3)) continue;
        p->t++;
        p->vy += p->g;
        p->x += p->vx; p->y += p->vy;
        if (--p->life <= 0) { p->alive = 0; continue; }
        float cx = p->x, cy = p->y;
        int tx = (int)floorf(cx / TS), ty = (int)floorf(cy / TS);
        if (!p->enemy) {
            int t = tile_at(tx, ty);
            if (p->kind == PR_ICE) {
                freeze_water_at(tx, (int)floorf((cy + 12) / TS), 0);
                if (is_water(t)) freeze_water_at(tx, ty, 0);
                if (gframe % 2 == 0) spawn_part(cx, cy, 0, 0, 0, 14, C(0xc8f0ff), PT_SQ, 1, 0);
            }
            if (p->kind == PR_FIRE) {
                if (t == T_BURN) { ignite_tile(tx, ty); p->alive = 0; continue; }
                if (gframe % 2 == 0) spawn_part(cx, cy, -p->vx * 0.2f, -0.3f, 0, 16, C(0xffb02e), PT_EMBER, 2, 1);
                add_light(cx, cy, 30, 0.9f);
                for (int k = 0; k < nents; k++) { Ent *e = &ents[k]; if (e->alive && e->type == E_TORCH && !e->flag && fabsf(e->x + 5 - cx) < 10 && fabsf(e->y + 9 - cy) < 14) { e->flag = 1; sfx(SFX_FIRE); open_doors(e->b, e->c); toast("De fakkel ontsteekt - de poort gaat open!"); } }
                if (is_water(t)) { p->alive = 0; burst(cx, cy, 6, C(0xd0d0d0), 1, PT_SMOKE, 0); continue; }
            }
            if (p->kind == PR_LIGHT) {
                add_light(cx, cy, 40, 1);
                if (t == T_VOID || t == T_BREAK || t == T_BURN) { break_tile(tx, ty); sfx(SFX_BREAK); }
                spawn_part(cx - p->vx * 0.5f, cy, 0, 0, 0, 10, C(0xfff6b0), PT_SPARK, 1, 1);
            }
            if (solid_for(tx, ty, 1) == 1) { p->alive = 0; burst(cx, cy, 6, p->kind == PR_FIRE ? C(0xff8a2a) : p->kind == PR_ICE ? C(0xc8f0ff) : C(0xfff6b0), 1.5f, PT_SPARK, 1); continue; }
            /* hit enemies */
            for (int k = 0; k < nents; k++) {
                Ent *e = &ents[k];
                if (!e->alive || e->type != E_ENEMY) continue;
                if (cx > e->x - 3 && cx < e->x + e->w + 3 && cy > e->y - 3 && cy < e->y + e->h + 3) {
                    if (p->pierce && e->hurt) continue;
                    enemy_hit(e, p->dmg, p->kind);
                    if (!p->pierce) { p->alive = 0; break; }
                }
            }
            if (p->alive && boss_proj(p)) { if (!p->pierce) p->alive = 0; }
        } else {
            if (p->kind != PR_LASER && p->kind != PR_PILLAR && p->kind != PR_TORNADO && p->kind != PR_WAVE && p->kind != PR_ROOT && p->kind != PR_RIFT && p->kind != PR_BREATH && solid_for(tx, ty, 1) == 1 && p->t > 2) {
                if (p->kind == PR_GEAR) { p->vy = -fabsf(p->vy) * 0.5f; p->y -= 4; if (fabsf(p->vy) < 1) p->vy = -2.5f; }
                else { p->alive = 0; burst(cx, cy, 5, C(0xffffff), 1, PT_SQ, 0); continue; }
            }
            if (p->kind == PR_EFIRE || p->kind == PR_MAGMA) add_light(cx, cy, 26, 0.8f);
            if (p->kind == PR_VOIDORB || p->kind == PR_EORB) add_light(cx, cy, 20, 0.6f);
            /* hit player */
            if (!P.dead && P.shiftT == 0 && P.inv == 0) {
                float hw = p->w / 2, hh = p->h / 2;
                if (cx + hw > P.x + 1 && cx - hw < P.x + P.w - 1 && cy + hh > P.y + 2 && cy - hh < P.y + P.h) {
                    if (P.shieldT > 0) { P.shieldT = 0; p->alive = 0; sfx(SFX_SPLASH); burst(cx, cy, 10, C(0x8ae0ff), 2, PT_BUBBLE, 0); P.inv = 30; continue; }
                    hurt_player(p->dmg, cx);
                    if (p->kind != PR_LASER && p->kind != PR_PILLAR && p->kind != PR_BREATH && p->kind != PR_TORNADO && p->kind != PR_ROOT) p->alive = 0;
                }
            }
        }
        if (p->x < camx - 64 || p->x > camx + SW + 64 || p->y > LH * TS + 64 || p->y < -200) p->alive = 0;
    }
}

/* ---------- particles ---------- */
static void update_parts(void) {
    for (int i = 0; i < MAX_PART; i++) {
        Part *p = &parts[i];
        if (p->life <= 0) continue;
        p->life--;
        p->vy += p->g;
        if (p->kind == PT_LEAF) p->vx = sinf((p->max - p->life) * 0.08f + i) * 0.6f + p->vy * 0.1f;
        if (p->kind == PT_SNOW) p->vx += sinf((p->max - p->life) * 0.05f + i) * 0.02f;
        if (p->kind == PT_BUBBLE) p->vx = sinf((p->max - p->life) * 0.15f + i) * 0.3f;
        p->x += p->vx; p->y += p->vy;
        if (p->kind == PT_SMOKE) { p->vx *= 0.94f; p->vy *= 0.94f; }
    }
}
static void draw_parts(int front) {
    for (int i = 0; i < MAX_PART; i++) {
        Part *p = &parts[i];
        if (p->life <= 0) continue;
        int isScreen = p->screen;
        if ((front && !isScreen) || (!front && isScreen)) continue;
        int x = (int)p->x - (isScreen ? 0 : camx), y = (int)p->y - (isScreen ? 0 : camy);
        if (x < -8 || y < -8 || x > SW + 8 || y > SH + 8) continue;
        float t = (float)p->life / p->max;
        u32 c = p->c;
        int a = (int)(255 * fminf(1, t * 2));
        switch (p->kind) {
        case PT_DOT: case PT_SQ: case PT_SHARDP: rectf(x, y, p->size, p->size, WITHA(c, a)); break;
        case PT_SPARK: case PT_EMBER: if (p->add) { rect_add(x, y, p->size, p->size, WITHA(c, a)); if (p->size > 1 && t > 0.5f) padd(x, y, WITHA(C(0xffffff), a / 2)); } else rectf(x, y, p->size, p->size, WITHA(c, a)); break;
        case PT_LEAF: rectf(x, y, 2, 1, WITHA(c, a)); pset(x + ((p->life / 8) & 1), y + 1, WITHA(c, a)); break;
        case PT_SNOW: rectf(x, y, p->size, p->size, WITHA(c, a)); break;
        case PT_RAIN: line(x, y, x - 1, y + 4, WITHA(c, 140)); break;
        case PT_BUBBLE: ring(x, y, p->size, WITHA(c, a)); break;
        case PT_SMOKE: { int r = p->size + (p->max - p->life) / 8; circf(x, y, r, WITHA(c, a / 3)); } break;
        case PT_RING: { int r = 1 + (p->max - p->life) / 3; ring(x, y, r, WITHA(c, a / 2)); } break;
        case PT_STAR: padd(x, y, WITHA(c, a)); padd(x - 1, y, WITHA(c, a / 3)); padd(x + 1, y, WITHA(c, a / 3)); padd(x, y - 1, WITHA(c, a / 3)); padd(x, y + 1, WITHA(c, a / 3)); break;
        }
    }
}
static void weather_spawn(void) {
    int w = L.world;
    float r = frnd();
    #define SPART(xx, yy, vx, vy, g, life, c, kind, size, add) do { spawn_part(xx, yy, vx, vy, g, life, c, kind, size, add); parts[(partHead + MAX_PART - 1) % MAX_PART].screen = 1; } while (0)
    switch (w) {
    case 0: if (L.idx == 2) { if (r < 0.15f) SPART(frnd() * SW, frnd() * SH, frnd2() * 0.3f, frnd2() * 0.3f, 0, 120, C(0xc8ff7a), PT_STAR, 1, 1); }
        else if (L.idx == 3 && r < 0.6f) SPART(frnd() * (SW + 40), -4, -1.2f, 5, 0, 60, C(0x9ab8d8), PT_RAIN, 1, 0);
        else if (r < 0.05f) SPART(frnd() * SW, -4, 0, 0.6f, 0, 300, frnd() < 0.5f ? C(0x7ad65a) : C(0xc8e05a), PT_LEAF, 1, 0); break;
    case 1: if (r < (L.blizzard ? 0.9f : 0.3f)) SPART(frnd() * (SW + 80), -4, L.blizzard && (gframe % 600) > 360 ? -3.5f : -0.3f, 0.6f + frnd() * 0.8f, 0, 400, C(0xffffff), PT_SNOW, frnd() < 0.3f ? 2 : 1, 0); break;
    case 2: if (r < 0.25f) SPART(frnd() * SW, SH + 2, frnd2() * 0.3f, -0.6f - frnd(), 0, 300, frnd() < 0.5f ? C(0xffb02e) : C(0xff5a1e), PT_EMBER, 1, 1);
        if (r > 0.92f) SPART(frnd() * SW, -2, 0.2f, 0.4f, 0, 400, C(0x6a5a5a), PT_DOT, 1, 0); break;
    case 3: if (r < 0.04f) SPART(SW + 4, frnd() * SH, -2 - frnd() * 2, 0, 0, 200, C(0xffffff), PT_DOT, 1, 1); break;
    case 4: if (r < 0.12f) SPART(frnd() * SW, SH + 2, 0, -0.5f - frnd() * 0.5f, 0, 400, C(0xa0e0ff), PT_BUBBLE, 1, 0);
        if (r > 0.95f) SPART(frnd() * SW, frnd() * SH, 0, -0.1f, 0, 200, C(0x8af8ff), PT_STAR, 1, 1); break;
    case 5: if (r < 0.1f) SPART(frnd() * SW, frnd() * SH, frnd2() * 0.2f, -0.2f, 0, 200, C(0x8a4ac8), PT_SMOKE, 2, 0); break;
    case 6: if (r < 0.06f) SPART(frnd() * SW, -2, frnd2(), 1, 0.05f, 120, C(0xffd84a), PT_SPARK, 1, 1); break;
    case 7: if (r < 0.2f) SPART(frnd() * SW, frnd() * SH, 0, -0.15f, 0, 200, frnd() < 0.5f ? C(0xb0a0ff) : C(0xffffff), PT_STAR, 1, 1); break;
    }
    #undef SPART
}

/* ---------- camera ---------- */
static void camera_update(int snap) {
    float tx, ty;
    if (L.isBoss && L.bossStarted) { tx = (float)(L.arenaX * TS); ty = (float)(LH * TS - SH); }
    else {
        /* look ahead only while really running one way; ease slowly so tapping A/D doesn't swing the view */
        float want = fabsf(P.vx) > 1.2f ? signf(P.vx) * 26.f : camLook;
        camLook += (want - camLook) * 0.025f;
        if (snap) camLook = 0;
        tx = P.x + P.w / 2 - SW / 2 + camLook;
        /* vertical: follow the ground you stand on; while jumping only follow when you get near the screen edge */
        float py = P.y + P.h / 2;
        if (P.onground || P.inWater || snap) camGroundY = py;
        else if (py < camGroundY - 56) camGroundY = py + 56;
        else if (py > camGroundY + 24) camGroundY = py - 24;
        ty = camGroundY - SH / 2 - 10;
        tx = clampf(tx, 0, (float)(L.w * TS - SW));
        if (L.isBoss && !L.bossStarted) tx = fminf(tx, (float)(L.arenaX * TS));
        ty = clampf(ty, 0, (float)(LH * TS - SH));
    }
    if (snap) { camfx = tx; camfy = ty; }
    camfx += (tx - camfx) * 0.1f;
    camfy += (ty - camfy) * 0.08f;
    camx = (int)camfx; camy = (int)camfy;
    if (shakeT > 0) { shakeT--; camx += (int)(frnd2() * shakeM); camy += (int)(frnd2() * shakeM); if (shakeT == 0) shakeM = 0; }
}

/* ---------- rendering ---------- */
static void draw_sky(int w) {
    const WPal *p = &WP[w];
    grad_rows(0, SH / 2, p->sky0, p->sky1);
    grad_rows(SH / 2, SH, p->sky1, p->sky2);
    int t = gframe;
    switch (w) {
    case 0: glow(300 - camx / 40, 40, 40, C(0xfff4c0), 0.7f); circf(300 - camx / 40, 40, 12, C(0xfffbe8)); break;
    case 1: for (int x = 0; x < SW; x++) { int y = 30 + (int)(10 * sinf(x * 0.02f + t * 0.01f)); for (int k = 0; k < 18; k++) if (dith(x, y + k, (18 - k) / 30.f)) padd(x, y + k, WITHA(k < 9 ? C(0x5af0b0) : C(0x8a6af0), 90)); } break;
    case 2: glow(SW / 2, SH, 160, C(0xff5a1e), 0.35f); break;
    case 3: glow(80, 60, 50, C(0xfff0c0), 0.8f); circf(80, 60, 14, C(0xffffff)); break;
    case 4: for (int k = 0; k < 6; k++) { int x0 = (k * 70 - camx / 10 + t / 4) % (SW + 60) - 30; for (int y = 0; y < 140; y++) for (int dx = 0; dx < 10; dx++) if (dith(x0 + dx + y / 3, y, 0.15f * (1 - y / 140.f))) padd(x0 + dx + y / 3, y, WITHA(C(0x8af0ff), 60)); } break;
    case 5: circf(290, 46, 18, C(0xd8c8f0)); circf(296, 42, 16, p->sky0); glow(290, 46, 50, C(0x8a4ad0), 0.4f); break;
    case 6: { int cx = 190 - camx / 30, cy = 70; ring(cx, cy, 46, C(0x5a4428)); ring(cx, cy, 45, C(0x6a5030)); for (int a = 0; a < 12; a++) pset(cx + (int)(40 * cosf(a * .5236f)), cy + (int)(40 * sinf(a * .5236f)), C(0x8a6a3a));
        float ha = t * 0.002f, ma = t * 0.02f; line(cx, cy, cx + (int)(22 * cosf(ha)), cy + (int)(22 * sinf(ha)), C(0x8a6a3a)); line(cx, cy, cx + (int)(36 * cosf(ma)), cy + (int)(36 * sinf(ma)), C(0x8a6a3a)); } break;
    case 7: for (int k = 0; k < 120; k++) { int sx = (int)(hash2(k, 1, 7) * SW * 2 - camx / 20) % SW; if (sx < 0) sx += SW; int sy = (int)(hash2(k, 2, 7) * SH); padd(sx, sy, WITHA(C(0xffffff), (int)(120 + 120 * sinf(t * 0.05f + k)))); }
        glow(SW / 2 + 60, 50, 60, C(0x8a2aff), 0.5f); ring(SW / 2 + 60, 50, 14, C(0xd8a8ff)); break;
    }
}
static void draw_layer(const Sprite *s, float fx, int yoff) {
    int ox = (int)(camx * fx) % BGW, oy = yoff - (int)(camy * fx * 0.5f);
    for (int k = -1; k < 2; k++) blit(s, k * BGW - ox, oy, 0);
}
static int solidish(int t) { return t == T_SOLID || t == T_BRICK || t == T_FALSE || t == T_BREAK || t == T_DOOR || t == T_VOID || t == T_BURN; }
static void draw_tile(int x, int y, int sx, int sy) {
    int i = y * LW_MAX + x, t = L.t[i], w = L.world;
    switch (t) {
    case T_SOLID: case T_FALSE: {
        int e = 0;
        if (y > 0 && !solidish(tile_at(x, y - 1))) e |= 1;
        if (!solidish(tile_at(x - 1, y))) e |= 2;
        if (!solidish(tile_at(x + 1, y))) e |= 4;
        if (y < LH - 1 && !solidish(tile_at(x, y + 1))) e |= 8;
        int v = (int)(hash2(x, y, 3) * 3);
        if (t == T_FALSE && L.aux[i]) blit_ex(&tSolid[w][e][v], sx, sy, 0, 110, 0, 0, 0);
        else blit(&tSolid[w][e][v], sx, sy, 0);
        break; }
    case T_BRICK: {
        int e = 0;
        if (y > 0 && !solidish(tile_at(x, y - 1))) e |= 1;
        if (!solidish(tile_at(x - 1, y))) e |= 2;
        if (!solidish(tile_at(x + 1, y))) e |= 4;
        if (y < LH - 1 && !solidish(tile_at(x, y + 1))) e |= 8;
        blit(&tBrick[w][e], sx, sy, 0); break; }
    case T_ONEWAY: { int l = tile_at(x - 1, y) == T_ONEWAY, r = tile_at(x + 1, y) == T_ONEWAY; blit(&tOne[w][!l ? 0 : !r ? 2 : 1], sx, sy, 0); break; }
    case T_SPIKE: blit(&tSpike[w], sx, sy, 0); break;
    case T_BREAK: blit(&tBreak[w], sx, sy, 0); break;
    case T_BURN: blit(&tBurn[w], sx + (L.aux[i] ? (gframe & 2) - 1 : 0), sy, 0); if (L.aux[i]) rect_add(sx, sy, 16, 16, WITHA(C(0xff5a1e), 60 + (gframe * 7 % 40))); break;
    case T_ICE: blit(&tIce, sx, sy, 0); if (L.aux[i] == 3 && L.tmr[i] < 60 && (gframe & 4)) rect_add(sx, sy, 16, 16, WITHA(C(0xffffff), 60)); break;
    case T_CRUMBLE: if (L.aux[i] == 2) break; blit(&tCrumble[w], sx + (L.aux[i] == 1 ? irnd(-1, 1) : 0), sy, 0); break;
    case T_SPRING: { int sq = L.tmr[i] > 0 ? 3 : 0; blit(&tSpring[w], sx, sy + sq, 0); break; }
    case T_DOOR:
        if (L.aux[i] >= 100) {   /* co-op gate / bridge, tinted blue; see-through when you can pass */
            int g = (L.aux[i] % 100) & 63, solid = L.aux[i] >= 200 ? coopOpen[g] : !coopOpen[g];
            blit_ex(&tDoor[w], sx, sy, 0, solid ? 255 : 55, 2, C(0x4a9aff), 0.45f);
            if (!solid && (gframe / 6 + x + y) % 7 == 0) padd(sx + 8, sy + 8, WITHA(C(0x9ac8ff), 180));
        } else blit(&tDoor[w], sx, sy, 0);
        break;
    case T_VOID: blit(&tVoid, sx, sy, 0); if ((gframe + x * 5 + y * 3) % 40 < 3) rect_add(sx, sy, 16, 16, WITHA(C(0x8a4ad8), 70)); break;
    case T_SHWALL: blit_ex(&tShwall, sx, sy, 0, shadow_pass() ? 90 : 255, 0, 0, 0); if ((gframe / 4 + x + y) % 9 == 0) padd(sx + (gframe % 16), sy + (x * 7 % 16), WITHA(C(0xc47aff), 160)); break;
    case T_SHPLAT:
        if (P.shiftT > 0) blit(&tShplat, sx, sy, 0);
        else for (int k = 0; k < 16; k += 3) pset(sx + k, sy, WITHA(C(0x8a5ac0), 120));
        break;
    case T_LIGHTPLAT:
        if (lightRevealT > 0) { blit_ex(&tLightplat, sx, sy, 0, lightRevealT < 90 && (gframe & 4) ? 120 : 255, 0, 0, 0); glow(sx + 8, sy + 3, 14, C(0xfff0a0), 0.3f); }
        else if ((gframe / 6 + x * 3) % 20 == 0) padd(sx + 8, sy + 2, WITHA(C(0xfff0a0), 140));
        break;
    }
}
static void draw_tiles(void) {
    int x0 = imax(0, camx / TS), x1 = imin(L.w - 1, (camx + SW) / TS), y0 = imax(0, camy / TS), y1 = imin(LH - 1, (camy + SH) / TS);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int sx = x * TS - camx, sy = y * TS - camy;
            u8 d = L.deco[y * LW_MAX + x];
            if (d) { int k = d & 0x7F, v = (d & 0x80) ? 1 : 0; if (k < D_COUNT && k != D_TUFT && k != D_FLOWER) blit(&tDeco[L.world][k][v], sx, sy, 0); if (k == D_LAMP) add_light(x * TS + 8, y * TS + 8, 44, 0.9f); }
            if (L.t[y * LW_MAX + x]) draw_tile(x, y, sx, sy);
        }
}
static void draw_front_deco(void) {
    int x0 = imax(0, camx / TS), x1 = imin(L.w - 1, (camx + SW) / TS), y0 = imax(0, camy / TS), y1 = imin(LH - 1, (camy + SH) / TS);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            u8 d = L.deco[y * LW_MAX + x];
            int k = d & 0x7F;
            if (k == D_TUFT || k == D_FLOWER) {
                int sway = (int)(sinf(gframe * 0.03f + x) * 1.2f);
                Sprite *s = &tDeco[L.world][k][(d & 0x80) ? 1 : 0];
                for (int j = 0; j < 16; j++) for (int i2 = 0; i2 < 16; i2++) { u32 c = s->px[j * 16 + i2]; if (CA(c)) pset(x * TS - camx + i2 + (j < 10 ? sway : 0), y * TS - camy + j, c); }
            }
        }
}
static void draw_liquids(void) {
    int x0 = imax(0, camx / TS), x1 = imin(L.w - 1, (camx + SW) / TS), y0 = imax(0, camy / TS), y1 = imin(LH - 1, (camy + SH) / TS);
    const WPal *wp = &WP[L.world];
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = L.t[y * LW_MAX + x];
            int sx = x * TS - camx, sy = y * TS - camy;
            if (t == T_WATER || t == T_COLDWATER) {
                u32 c = t == T_COLDWATER ? C(0x6ab8e8) : wp->water;
                int surf = !is_water(tile_at(x, y - 1)) && tile_at(x, y - 1) != T_ICE && solid_for(x, y - 1, 1) != 1;
                rectf(sx, sy, 16, 16, WITHA(c, L.world == 4 ? 90 : 140));
                if (surf) for (int i = 0; i < 16; i++) { int wy = (int)(sinf((x * 16 + i) * 0.25f + gframe * 0.08f) * 1.2f); pset(sx + i, sy + 1 + wy, WITHA(t == T_COLDWATER ? C(0xffffff) : wp->waterHi, 220)); pset(sx + i, sy + 2 + wy, WITHA(wp->waterHi, 90)); }
                if (t == T_COLDWATER && hash2(x, y, gframe / 20) > 0.92f) padd(sx + irnd(0, 15), sy + irnd(0, 15), WITHA(C(0xffffff), 140));
            } else if (t == T_LAVA) {
                int surf = tile_at(x, y - 1) != T_LAVA;
                for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
                    float n = sinf((x * 16 + i) * 0.2f + gframe * 0.05f) + sinf((y * 16 + j) * 0.3f - gframe * 0.04f);
                    u32 c = n > 1.2f ? C(0xffe060) : n > 0.2f ? C(0xff8a2a) : C(0xe04a1a);
                    if (surf && j < 2) c = C(0xfff0a0);
                    pset(sx + i, sy + j + (surf ? (int)(sinf(gframe * 0.1f + i * 0.4f + x) * 1) : 0), c);
                }
                if (surf) { add_light(x * TS + 8, y * TS, 46, 1); if (frnd() < 0.01f) spawn_part(x * TS + frnd() * 16, y * TS, frnd2() * 0.4f, -1.5f, 0.05f, 30, C(0xffb02e), PT_EMBER, 2, 1); }
            }
        }
}
static void draw_lumi(void) {
    float tx = P.x + P.w / 2 - P.dir * 14, ty = P.y - 12 + sinf(gframe * 0.06f) * 3;
    lumiX += (tx - lumiX) * 0.08f; lumiY += (ty - lumiY) * 0.08f;
    int x = (int)lumiX - camx, y = (int)lumiY - camy;
    glow(x, y, 22, C(0x9af0ff), 0.6f);
    blit(&sLumi[(gframe / 8) % 2], x - 7, y - 6, P.dir < 0);
    add_light(lumiX, lumiY, 52, 0.9f);
    if (gframe % 10 == 0) spawn_part(lumiX + frnd2() * 3, lumiY + 3, frnd2() * 0.2f, 0.2f, 0, 30, C(0xb8f0ff), PT_STAR, 1, 1);
}
static void draw_player(void) {
    Player *p = &P;
    if (p->dead) return;
    int x = (int)p->x - 3 - camx, y = (int)(p->y + p->h) - 24 - camy;
    /* shadow on ground */
    if (p->onground) rectf(x + 3, y + 23, 10, 1, WITHA(C(0x000000), 70));
    if (p->inv > 0 && (p->inv / 3) % 2) return;
    const Sprite *s = &kael[p->anim];
    int flip = p->dir < 0;
    /* scarf trail */
    int sx = flip ? x + 11 : x + 4, sy = y + 12;
    for (int k = 0; k < 4; k++) { int wv = (int)(sinf(gframe * 0.25f + k) * (fabsf(p->vx) > 0.5f || !p->onground ? 1.5f : 0.5f)); rectf(sx + (flip ? k * 2 : -k * 2) - 1, sy + k / 2 + wv, 2, 2, k == 3 ? C(0xa0203a) : C(0xe8404a)); }
    if (p->shiftT > 0) blit_ex(s, x, y, flip, 120, 2, C(0x6a3aa6), 0.6f);
    else if (p->dashT > 0 && p->dashMode) blit_ex(s, x, y, flip, 255, 2, POWER_COL[p->dashMode], 0.35f);
    else blit(s, x, y, flip);
    if (p->dashT > 0) for (int k = 1; k <= 3; k++) blit_ex(s, x - (int)(p->dashDX * k * 7), y - (int)(p->dashDY * k * 7), flip, 90 - k * 25, 1, p->dashMode ? POWER_COL[p->dashMode] : C(0x8af07a), 0);
    /* sword slash */
    if (p->attackT > 0) {
        int f = 14 - p->attackT;
        int cx = x + 8 + p->dir * 6, cy = y + 13;
        for (int a = -60; a <= 70; a += 6) {
            float ang = (a + f * 10 - 50) * 3.14159f / 180.f;
            for (int r = 10; r < 20; r++) {
                int px = cx + (int)(cosf(ang) * r) * p->dir, py = cy + (int)(sinf(ang) * r);
                if (r > 16 && f > 2 && f < 11) padd(px, py, WITHA(C(0xe8fcff), 200 - r * 6));
            }
        }
        int hx = cx + p->dir * 4, hy = cy - 2;
        float ang = (f * 14 - 70) * 3.14159f / 180.f;
        line(hx, hy, hx + (int)(cosf(ang) * 13) * p->dir, hy + (int)(sinf(ang) * 13), C(0xd8f4ff));
        line(hx, hy + 1, hx + (int)(cosf(ang) * 12) * p->dir, hy + 1 + (int)(sinf(ang) * 12), C(0x8ab8e0));
        rectf(hx - 1, hy - 1, 3, 3, C(0x80f8ff));
    }
    if (p->shieldT > 0) { ring(x + 8, y + 14, 15, WITHA(C(0x8ae0ff), 150 + (int)(60 * sinf(gframe * 0.2f)))); glow(x + 8, y + 14, 18, C(0x3aa8ff), 0.25f); }
    if (p->glide) { line(x - 2, y + 2, x + 18, y + 2, C(0xe8f8ff)); line(x, y + 1, x + 16, y + 1, WITHA(C(0xffffff), 150)); }
    if (P.breath < 300 && is_water(tile_at((int)((P.x + 5) / TS), (int)((P.y + 4) / TS))) && !has_power(PW_WATER)) {
        int n = (P.breath + 59) / 60;
        for (int k = 0; k < 5; k++) ring(x + k * 5 - 3, y - 8, 2, k < n ? C(0xd0f4ff) : WITHA(C(0x5a6a7a), 120));
    }
}
static void draw_entity(Ent *e) {
    int x = (int)e->x - camx, y = (int)e->y - camy;
    if (x < -64 || x > SW + 64 || y < -64 || y > SH + 64) return;
    switch (e->type) {
    case E_COIN: blit(&sCoin[(gframe / 6 + (int)e->ox) % 4], x, y, 0); break;
    case E_BIGCOIN: glow(x + 8, y + 8, 16, C(0xffd84a), 0.4f); blit(&sBigCoin, x, y, 0); break;
    case E_PLATE: {
        int d = e->st ? 2 : 0;
        rectf(x - 1, y + 3, 18, 2, C(0x2a2438));
        rectf(x + 1, y + d, 14, 4 - d, e->st ? C(0x6ae0ff) : C(0x4a9aff));
        rectf(x + 2, y + d, 12, 1, C(0xd8f0ff));
        if (e->st) glow(x + 8, y, 14, C(0x6ae0ff), 0.5f);
        break; }
    case E_HEART: blit(&sHeart, x, y, 0); break;
    case E_SHARD: glow(x + 6, y + 8, 18, C(0x8af8ff), 0.6f); blit(&sShard, x, y, 0); break;
    case E_CHECKPOINT: if (e->flag) glow(x + 8, y + 8, 20, C(0x8af8ff), 0.5f + 0.2f * sinf(gframe * 0.1f)); blit(&sCheck[e->flag], x, y, 0); break;
    case E_EXIT: {
        if (e->flag) break;
        int cx = x + 12, cy = y + 20;
        glow(cx, cy, 34, C(0xfff0a0), 0.5f);
        for (int r = 4; r < 18; r += 3) { float a = gframe * 0.05f + r; ring(cx, cy, r, WITHA(r % 2 ? C(0xfff6b0) : C(0xa8f0ff), 200)); pset(cx + (int)(cosf(a) * r), cy + (int)(sinf(a) * r), C(0xffffff)); }
        rectf(x, y + 36, 24, 4, C(0x8a8aa0));
        break; }
    case E_SHRINE: {
        blit(&sShrine, x, y, 0);
        if (!e->flag) {
            int oy = y - 10 + (int)(sinf(gframe * 0.05f) * 3);
            glow(x + 20, oy, 30, POWER_COL[e->a], 0.7f);
            circf(x + 20, oy, 6, POWER_COL[e->a]); circf(x + 19, oy - 1, 3, C(0xffffff));
            blit(&sPowerIcon[e->a], x + 14, oy - 22, 0);
        }
        break; }
    case E_NPC: {
        Sprite *s = &npcSpr[e->a][(gframe / 30) % 2];
        rectf(x + 4, y + e->h - 1, e->w - 8, 1, WITHA(C(0), 70));
        blit(s, x, y, e->dir < 0);
        if (e->st && !dialogActive) { int by = y - 10 + (int)(sinf(gframe * 0.15f) * 2); draw_text_sh(x + 2, by, "\x5e", C(0xfff0a0)); }
        break; }
    case E_SIGN: blit(&sSign, x, y, 0); blit(&sPowerIcon[e->a], x + 2, y - 14 + (int)(sinf(gframe * 0.08f) * 2), 0); break;
    case E_MPLAT: blit(&sPlat[L.world], x, y, 0); if (timeStopT > 0) rect_add(x, y, 48, 8, WITHA(C(0xf4d47a), 60)); break;
    case E_CRUSHER: { int top = (int)e->oy - camy; for (int yy = top - 32; yy < y; yy += 4) rectf(x + 14, yy, 4, 3, C(0x34343e)); blit(&sCrusher, x, y, 0); if (timeStopT > 0) rect_add(x, y, 32, 40, WITHA(C(0xf4d47a), 50)); break; }
    case E_SAW: { int ox = (int)e->ox - camx + 13, oy = (int)e->oy - camy + 13; if (e->a == 0) line(ox, oy, x + 13, y + 13, C(0x50505c)); else line(ox - (int)e->p1, oy, ox + (int)e->p1, oy, C(0x50505c)); blit(&sSaw[(gframe / 3) % 2], x, y, 0); if (timeStopT > 0) rect_add(x, y, 26, 26, WITHA(C(0xf4d47a), 50)); break; }
    case E_TORCH: blit(&sTorch[e->flag], x, y, 0); if (e->flag) glow(x + 5, y + 3, 18, C(0xff9a3a), 0.6f); break;
    case E_GEYSER:
        rectf(x + 2, y, 12, 4, C(0x3a2a28)); rectf(x + 4, y, 8, 2, C(0x1a0a0a));
        if (e->st) { for (int yy = 0; yy < 72; yy += 2) { int w2 = 4 + (int)(2 * sinf(yy * 0.3f + gframe * 0.4f)); rect_add(x + 8 - w2, y - yy, w2 * 2, 2, WITHA(yy < 36 ? C(0xffd84a) : C(0xff5a1e), 200 - yy * 2)); } }
        break;
    case E_ICICLE: if (e->st < 3) blit(&sIcicle, x, y, 0); break;
    case E_BUBBLE: if (!e->st) { blit(&sBubble, x, y, 0); glow(x + 6, y + 6, 10, C(0xd0f4ff), 0.3f); } break;
    case E_ENEMY: {
        const Sprite *s = &enemySpr[e->sp][(gframe / 12 + (int)e->ox) % 2];
        int ox = x + (int)(e->w - 24) / 2, oy = y + (int)e->h - 24 + (SPECIES[e->sp].beh == B_FLYER || SPECIES[e->sp].beh == B_CHASER || SPECIES[e->sp].beh == B_SWOOPER || SPECIES[e->sp].beh == B_SWIMMER ? (int)(24 - e->h) / 2 : 0);
        if (SPECIES[e->sp].beh == B_JUMPER && e->st == 0) break;
        if (e->frozen > 0) { blit_ex(s, ox, oy, e->dir > 0, 255, 2, C(0xa8e8ff), 0.6f); rectf(x - 1, y - 1, (int)e->w + 2, (int)e->h + 2, WITHA(C(0xc8f0ff), 110)); rectl(x - 1, y - 1, (int)e->w + 2, (int)e->h + 2, C(0xffffff)); }
        else if (e->hurt > 0 && (e->hurt & 2)) blit_ex(s, ox, oy, e->dir > 0, 255, 1, C(0xffffff), 0);
        else blit(s, ox, oy, e->dir > 0);
        if (e->sp == 6 || e->sp == 7 || e->sp == 8) add_light(e->x + e->w / 2, e->y + e->h / 2, 28, 0.6f);
        if (e->sp == 15 || e->sp == 17 || e->sp >= 21) add_light(e->x + e->w / 2, e->y + e->h / 2, 18, 0.4f);
        break; }
    }
}
static void draw_proj(Proj *p) {
    int x = (int)p->x - camx, y = (int)p->y - camy;
    switch (p->kind) {
    case PR_ICE: glow(x, y, 8, C(0x8ae8ff), 0.5f); rectf(x - 4, y - 1, 8, 3, C(0xc8f0ff)); rectf(x - 2, y - 2, 4, 5, C(0xffffff)); break;
    case PR_FIRE: glow(x, y, 12, C(0xff7a2a), 0.7f); circf(x, y, 4, C(0xff8a2a)); circf(x, y, 2, C(0xffe27a)); break;
    case PR_LIGHT: glow(x, y, 14, C(0xfff6b0), 0.8f); rectf(x - 10, y - 1, 20, 3, C(0xffffff)); rect_add(x - 14, y - 2, 28, 5, WITHA(C(0xfff0a0), 140)); break;
    case PR_EORB: glow(x, y, 8, C(0xff4a8a), 0.5f); circf(x, y, 3, C(0xff7aaa)); pset(x, y, C(0xffffff)); break;
    case PR_VOIDORB: glow(x, y, 10, C(0x8a4aff), 0.6f); circf(x, y, 4, C(0x2a1248)); ring(x, y, 4, C(0xb0a0ff)); break;
    case PR_ICICLE: rectf(x - 2, y - 4, 4, 8, C(0xc8eaff)); pset(x, y + 4, C(0xffffff)); break;
    case PR_EFIRE: case PR_MAGMA: glow(x, y, 10, C(0xff5a1e), 0.6f); circf(x, y, p->kind == PR_MAGMA ? 6 : 3, C(0xff5a1e)); circf(x, y, p->kind == PR_MAGMA ? 3 : 1, C(0xffd84a)); break;
    case PR_ROCK: circf(x, y, 5, C(0x5a4a4a)); circf(x - 1, y - 1, 3, C(0x7a6a6a)); break;
    case PR_GEAR: circf(x, y, 5, C(0xc49c44)); circf(x, y, 2, C(0x30303a)); for (int a = 0; a < 6; a++) pset(x + (int)(cosf(a + gframe * 0.3f) * 6), y + (int)(sinf(a + gframe * 0.3f) * 6), C(0xf4d47a)); break;
    case PR_ACORN: circf(x, y, 4, C(0x8a5a2a)); rectf(x - 4, y - 5, 8, 3, C(0x5a3a1a)); break;
    case PR_FEATHER: line(x - 5, y, x + 5, y, C(0xd8e4ff)); line(x - 4, y - 1, x + 3, y - 1, C(0x8a9ad8)); break;
    case PR_INK: circf(x, y, 4, C(0x2a1a3a)); circf(x - 1, y - 1, 2, C(0x6a3a8a)); break;
    case PR_SPIKE: case PR_SHADOWWAVE: glow(x, y, 10, C(0xa86aff), 0.5f); for (int k = 0; k < (int)p->h; k += 2) rectf(x - (int)p->w / 2 + k / 4, y - (int)p->h / 2 + k, (int)p->w - k / 2, 2, k % 4 ? C(0x3a1a5e) : C(0xc47aff)); break;
    default: boss_draw_proj(p, x, y); break;
    }
}

/* ---------- lighting ---------- */
static u8 lmap[(SW / 2) * (SH / 2)];
static void apply_lighting(int dark) {
    if (dark <= 0) return;
    memset(lmap, 0, sizeof lmap);
    for (int i = 0; i < nlights; i++) {
        Light *l = &lights[i];
        int r = (int)(l->r / 2), cx = (int)(l->x / 2), cy = (int)(l->y / 2);
        float ir = 1.f / (r * r + 0.01f);
        for (int y = imax(0, cy - r); y < imin(SH / 2, cy + r); y++)
            for (int x = imax(0, cx - r); x < imin(SW / 2, cx + r); x++) {
                float d = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * ir;
                if (d >= 1) continue;
                int v = (int)((1 - d) * l->i * 255);
                u8 *m = &lmap[y * (SW / 2) + x];
                int nv = *m + v; *m = (u8)(nv > 255 ? 255 : nv);
            }
    }
    u32 dc = WP[L.world].dark;
    for (int y = 0; y < SH; y++)
        for (int x = 0; x < SW; x++) {
            int l = lmap[(y / 2) * (SW / 2) + x / 2];
            int a = dark * (255 - l) / 255;
            a = (a / 32) * 32 + (BAYER4[(y & 3) * 4 + (x & 3)] * 2 < (a % 32) ? 32 : 0);
            if (a <= 0) continue;
            if (a > 250) a = 250;
            fb[y * SW + x] = blendc(fb[y * SW + x], dc, (u32)a);
        }
}

static void draw_world(void) {
    nlights = 0;
    int w = L.world;
    draw_sky(w);
    draw_layer(&bgFar[w], 0.15f, 0);
    draw_layer(&bgMid[w], 0.35f, 8);
    draw_layer(&bgNear[w], 0.6f, 16);
    if (L.world == 4 || (L.world == 0 && L.idx == 2) || L.world == 5) rectf(0, 0, SW, SH, WITHA(WP[w].sky0, L.world == 4 ? 70 : 110));
    draw_tiles();
    for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type != E_ENEMY) draw_entity(&ents[i]);
    boss_draw();
    for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type == E_ENEMY) draw_entity(&ents[i]);
    draw_parts(0);
    if (!P.dead) draw_player();
    if (coopMode) coop_draw_partner();
    draw_lumi();
    for (int i = 0; i < MAX_PROJ; i++) if (projs[i].alive) draw_proj(&projs[i]);
    draw_liquids();
    draw_front_deco();
    add_light(P.x + 5, P.y + 10, lightRevealT > 0 ? 110 : 76, 1);
    if (P.shieldT > 0) add_light(P.x + 5, P.y + 10, 40, 0.5f);
    apply_lighting(L.dark);
    draw_parts(1);
    if (timeStopT > 0) {
        int a = timeStopT > 30 ? 40 : timeStopT;
        for (int i = 0; i < SW * SH; i++) { u32 c = fb[i]; int g = (CR(c) * 3 + CG(c) * 6 + CB(c)) / 10; fb[i] = blendc(c, RGB_(g + 20, g + 10, g - 10), (u32)(a * 4)); }
        int r = (260 - timeStopT) * 6; if (r < 400) ring((int)(P.x + 5) - camx, (int)(P.y + 10) - camy, r, WITHA(C(0xf4d47a), 120));
    }
}
