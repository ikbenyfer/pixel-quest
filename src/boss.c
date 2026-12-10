/* The eight bosses. Each has phases, several attack patterns, a weak moment and a power requirement. */
typedef struct {
    int active, id, hp, maxhp, phase, st, t, sub, vuln, hurt, dead, deadT, invT, lastHit, atkCount, aura, hintT, introDone;
    float x, y, w, h, vx, vy, tx, ty, a1, a2;
    int dir;
    float hist[64][2];
    int histN;
} Boss;
static Boss B;
static const char *BOSS_NAMES[8] = {"DE OERBOOM", "FROSTFANG, HET IJSBEEST", "INFERNO GOLEM", "STORMWING", "ABYSSAL LEVIATHAN", "DE SCHADUWRIDDER", "CHRONOS ENGINE", "MALGRATH - DE GEVALLEN BEWAKER"};
static const int BOSS_HP[8] = {24, 24, 30, 28, 22, 30, 34, 20};
static Sprite bTreant[2], bWolf[2], bGolem, bBird[2], bLevHead[2], bKnight[2], bClock, bMal[2], bMalBig;

/* ---------- boss art ---------- */
static void art_bosses(void) {
    for (int k = 0; k < 2; k++) {
        Sprite *s = &bTreant[k]; *s = sp_new(72, 92);
        sp_rect(s, 22, 30, 28, 62, C(0x5a3a22)); sp_ellipse(s, 36, 88, 22, 6, C(0x4a2e1a));
        for (int r = 0; r < 4; r++) sp_thick(s, 36, 82, 10 + r * 17, 91, 2.5f, C(0x4a2e1a));
        sp_ellipse(s, 36, 22, 34, 22, C(0x2f7a34)); sp_ellipse(s, 22, 14, 14, 10, C(0x4aa84a)); sp_ellipse(s, 50, 16, 12, 9, C(0x3f9a44)); sp_ellipse(s, 36, 8, 12, 7, C(0x6ad05a));
        for (int i = 0; i < 6; i++) sp_line(s, 25 + i * 4, 34, 26 + i * 4, 90, C(0x4a2e1a));
        sp_ellipse(s, 30, 44, 3, 2, C(0xb8ff6a)); sp_ellipse(s, 43, 44, 3, 2, C(0xb8ff6a));
        sp_rect(s, 29, 52, 15, 3, C(0x1a0e08));
        if (k) { sp_ellipse(s, 36, 66, 8, 10, C(0x1a0e08)); sp_ellipse(s, 36, 66, 5, 7, C(0x8af06a)); sp_ellipse(s, 35, 64, 2, 3, C(0xffffff)); }
        sp_shade(s, 0.18f, 0.3f); sp_outline(s, C(0x140a06));
        s = &bWolf[k]; *s = sp_new(84, 56);
        sp_ellipse(s, 38, 30, 26, 15, C(0xd8e6f8)); sp_ellipse(s, 64, 22, 14, 12, C(0xd8e6f8)); sp_ellipse(s, 76, 26, 8, 6, C(0xc0d4ee));
        sp_tri(s, 58, 14, 64, 12, 58, 0, C(0xd8e6f8)); sp_tri(s, 66, 12, 72, 14, 72, 0, C(0xd8e6f8));
        for (int i = 0; i < 6; i++) sp_tri(s, 16 + i * 8, 18, 22 + i * 8, 16, 18 + i * 8, 4 + (i & 1) * 3, C(0x9ac8f0));
        int l = k ? 5 : -5;
        sp_rect(s, 18 + l, 40, 7, 15, C(0xc0d4ee)); sp_rect(s, 30 - l, 40, 7, 15, C(0xb0c4e0)); sp_rect(s, 48 + l, 40, 7, 15, C(0xc0d4ee)); sp_rect(s, 58 - l, 40, 7, 15, C(0xb0c4e0));
        sp_ellipse(s, 10, 26, 10, 5, C(0xd8e6f8));
        sp_rect(s, 66, 19, 5, 3, C(0x2a8aff)); sp_tri(s, 72, 30, 75, 30, 73, 36, C(0xffffff)); sp_tri(s, 77, 30, 80, 30, 78, 35, C(0xffffff));
        sp_shade(s, 0.2f, 0.3f); sp_outline(s, C(0x0a1020));
        s = &bBird[k]; *s = sp_new(100, 60);
        sp_ellipse(s, 50, 32, 18, 12, C(0x5a6a9a)); sp_ellipse(s, 68, 24, 9, 8, C(0x6a7aaa)); sp_tri(s, 75, 22, 75, 28, 86, 26, C(0xffc84a));
        if (k) { sp_tri(s, 40, 28, 2, 50, 30, 40, C(0x8a9ad8)); sp_tri(s, 58, 28, 98, 52, 70, 40, C(0x8a9ad8)); }
        else { sp_tri(s, 40, 28, 4, 2, 32, 36, C(0x8a9ad8)); sp_tri(s, 58, 28, 96, 4, 66, 36, C(0x8a9ad8)); }
        sp_tri(s, 32, 34, 18, 44, 24, 30, C(0x4a5a8a)); sp_rect(s, 70, 21, 3, 3, C(0xffffff)); sp_set(s, 71, 22, C(0x1a1020));
        sp_shade(s, 0.25f, 0.3f); sp_outline(s, C(0x101830));
        s = &bLevHead[k]; *s = sp_new(56, 40);
        sp_ellipse(s, 26, 20, 24, 15, C(0x1a5a6a)); sp_tri(s, 30, 22, 56, 14 - k * 6, 56, 30 + k * 6, C(0x0a1a24));
        for (int i = 0; i < 4; i++) { sp_tri(s, 38 + i * 4, 16 - k * 3, 41 + i * 4, 16 - k * 3, 40 + i * 4, 21, C(0xffffff)); sp_tri(s, 38 + i * 4, 28 + k * 3, 41 + i * 4, 28 + k * 3, 40 + i * 4, 23, C(0xffffff)); }
        sp_ellipse(s, 30, 12, 5, 4, C(0xffe27a)); sp_rect(s, 31, 10, 1, 5, C(0x0a1a24));
        sp_line(s, 24, 6, 34, -2, C(0x2a7a8a)); for (int i = 0; i < 5; i++) sp_tri(s, 8 + i * 6, 8, 12 + i * 6, 7, 9 + i * 6, 0, C(0x2a8a9a));
        sp_shade(s, 0.2f, 0.3f); sp_outline(s, C(0x020a10));
        s = &bKnight[k]; *s = sp_new(36, 40);
        sp_rect(s, 12, 12, 12, 16, C(0x2a2040)); sp_ellipse(s, 18, 9, 6, 6, C(0x3a2a5a)); sp_rect(s, 13, 8, 10, 3, C(0x0a0612)); sp_rect(s, 18, 8, 3, 2, C(0xc47aff));
        sp_tri(s, 8, 12, 28, 12, 18, 38, WITHA(C(0x1a1028), 255)); sp_rect(s, 13, 28, 4, 10, C(0x1a1428)); sp_rect(s, 19, 28, 4, 10, C(0x1a1428));
        if (k) sp_thick(s, 22, 18, 35, 10, 1, C(0xc8b0ff)); else sp_thick(s, 24, 20, 30, 36, 1, C(0xc8b0ff));
        sp_tri(s, 16, 4, 20, 4, 18, -2, C(0x6a3aa6));
        sp_shade(s, 0.25f, 0.3f); sp_outline(s, C(0x05030a));
        s = &bMal[k]; *s = sp_new(36, 56);
        sp_tri(s, 2, 55, 34, 55, 18, 12, C(0x1a1030)); sp_tri(s, 8, 55, 28, 55, 18, 18, C(0x2a1a44));
        sp_ellipse(s, 18, 12, 7, 8, C(0x2a1a44)); sp_ellipse(s, 18, 13, 4, 5, C(0x8a8aa8)); sp_rect(s, 15, 12, 2, 1, C(0xff3a6a)); sp_rect(s, 19, 12, 2, 1, C(0xff3a6a));
        sp_tri(s, 10, 8, 13, 6, 8, -2, C(0x3a2a5a)); sp_tri(s, 23, 6, 26, 8, 28, -2, C(0x3a2a5a));
        sp_rect(s, 17, 24, 2, 8, C(0x8a6aff)); sp_ellipse(s, k ? 4 : 32, 26, 3, 3, C(0xb0a0ff));
        sp_shade(s, 0.2f, 0.3f); sp_outline(s, C(0x05030a));
    }
    Sprite *s = &bGolem; *s = sp_new(76, 88);
    sp_rect(s, 18, 22, 40, 44, C(0x3a2a28)); sp_rect(s, 24, 6, 28, 20, C(0x4a3a34)); sp_rect(s, 4, 26, 14, 30, C(0x3a2a28)); sp_rect(s, 58, 26, 14, 30, C(0x3a2a28));
    sp_rect(s, 22, 66, 12, 22, C(0x2e2224)); sp_rect(s, 42, 66, 12, 22, C(0x2e2224));
    for (int i = 0; i < 7; i++) sp_line(s, 18 + i * 6, 22 + (i & 1) * 6, 22 + i * 5, 64, C(0xff6a1e));
    sp_rect(s, 29, 12, 6, 4, C(0xffe060)); sp_rect(s, 41, 12, 6, 4, C(0xffe060)); sp_ellipse(s, 38, 42, 8, 8, C(0xff8a2a)); sp_ellipse(s, 38, 42, 4, 4, C(0xffe060));
    sp_shade(s, 0.15f, 0.3f); sp_outline(s, C(0x0a0404));
    s = &bClock; *s = sp_new(120, 120);
    draw_gear(s, 60, 60, 52, C(0x8a6a2a), 0); sp_ellipse(s, 60, 60, 48, 48, C(0xc49c44)); sp_ellipse(s, 60, 60, 40, 40, C(0xf0e8d0));
    for (int a = 0; a < 12; a++) { float an = a * 0.5236f; sp_thick(s, 60 + cosf(an) * 33, 60 + sinf(an) * 33, 60 + cosf(an) * 38, 60 + sinf(an) * 38, 1, C(0x3a2a1a)); }
    sp_shade(s, 0.15f, 0.25f); sp_outline(s, C(0x1a1208));
    s = &bMalBig; *s = sp_new(96, 104);
    sp_tri(s, 0, 104, 96, 104, 48, 20, C(0x120a24)); sp_tri(s, 14, 104, 82, 104, 48, 34, C(0x2a1a44));
    sp_ellipse(s, 48, 28, 16, 18, C(0x2a1a44)); sp_ellipse(s, 48, 30, 10, 12, C(0x9a9ab8)); sp_rect(s, 40, 28, 6, 3, C(0xff3a6a)); sp_rect(s, 51, 28, 6, 3, C(0xff3a6a));
    sp_tri(s, 30, 16, 38, 12, 22, -2, C(0x3a2a5a)); sp_tri(s, 58, 12, 66, 16, 74, -2, C(0x3a2a5a));
    for (int i = 0; i < 8; i++) sp_ellipse(s, 14 + i * 10, 70 + (i & 1) * 6, 3, 3, POWER_COL[i]);
    sp_shade(s, 0.2f, 0.3f); sp_outline(s, C(0x05030a));
}

static float AX(void) { return (float)(L.arenaX * TS); }
#define FLOORY (15.f * TS)

static float clonesX[3];
static void boss_init(int w) {
    memset(&B, 0, sizeof B);
    for (int c = 0; c < 3; c++) clonesX[c] = -9999;
    B.active = 1; B.id = w; B.hp = B.maxhp = BOSS_HP[w]; B.dir = -1; B.lastHit = -99999;
    float ax = AX();
    switch (w) {
    case 0: B.w = 40; B.h = 84; B.x = ax + 300; B.y = FLOORY - 84; break;
    case 1: B.w = 70; B.h = 44; B.x = ax + 280; B.y = FLOORY - 44; break;
    case 2: B.w = 52; B.h = 80; B.x = ax + 290; B.y = FLOORY - 84; break;
    case 3: B.w = 40; B.h = 24; B.x = ax + 260; B.y = 7 * TS; break;
    case 4: B.w = 44; B.h = 28; B.x = ax + 300; B.y = 9 * TS; for (int i = 0; i < 64; i++) { B.hist[i][0] = B.x; B.hist[i][1] = B.y; } break;
    case 5: B.w = 16; B.h = 34; B.x = ax + 300; B.y = FLOORY - 34; break;
    case 6: B.w = 30; B.h = 30; B.x = ax + 192 - 15; B.y = 7 * TS - 6; break;
    case 7: B.w = 20; B.h = 44; B.x = ax + 290; B.y = 9 * TS; B.aura = 0; B.vuln = 0; break;
    }
    music_play(w == 7 ? TR_FINAL : TR_BOSS0 + w);
    sfx(SFX_ROAR); shake(30, 3);
}
static void boss_hint(const char *s) { if (B.hintT <= 0) { char buf[160]; snprintf(buf, sizeof buf, "Lumi: %s", s); toast(buf); B.hintT = 300; } }
static void boss_kill(void) {
    B.dead = 1; B.deadT = 0; B.vuln = 0;
    sfx(SFX_BOOM); shake(60, 4); flashT = 20; flashC = C(0xffffff);
    for (int i = 0; i < MAX_PROJ; i++) if (projs[i].enemy) projs[i].alive = 0;
    for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type == E_CRUSHER && ents[i].flag == 1) { ents[i].alive = 0; burst(ents[i].x + 16, ents[i].y + 20, 12, C(0xd8c080), 2, PT_SMOKE, 0); }
}
static void boss_take(int dmg) {
    if (B.invT > 0 || B.dead) return;
    B.hp -= dmg; B.hurt = 10; B.invT = 12;
    sfx(SFX_BOSSHIT); shake(6, 2); hitstop = 3;
    burst(B.x + B.w / 2, B.y + B.h / 2, 10, C(0xffffff), 2.5f, PT_SPARK, 1);
    P.nova = imin(100, P.nova + 6);
    if (B.id == 7) {
        if (B.phase == 0 && B.hp <= 0) { B.phase = 1; B.hp = B.maxhp = 28; B.vuln = 0; B.st = 0; B.t = 0; B.aura = irnd(0, 6); flashT = 20; flashC = C(0xc47aff); sfx(SFX_ROAR); toast("Malgrath roept de gestolen krachten op!"); return; }
        if (B.phase == 1 && B.hp <= 0) {
            B.phase = 2; B.hp = B.maxhp = 16; B.vuln = 0; B.st = 0; B.t = 0; flashT = 30; flashC = C(0xffffff); sfx(SFX_ROAR);
            /* the floor collapses into the void: only light- and shadow-bridges remain */
            int a = L.arenaX;
            for (int x = a + 4; x < a + 20; x++) for (int y = 15; y < LH; y++) set_tile(x, y, T_EMPTY);
            for (int x = a + 5; x < a + 19; x += 4) { set_tile(x, 13, (x / 4) % 2 ? T_LIGHTPLAT : T_SHPLAT); set_tile(x + 1, 13, (x / 4) % 2 ? T_LIGHTPLAT : T_SHPLAT); }
            for (int x = a + 9; x < a + 15; x++) set_tile(x, 10, T_LIGHTPLAT);
            P.safeX = (float)(AX() + 2 * TS); P.safeY = FLOORY - P.h;
            toast("De vloer stort in! Gebruik licht- en schaduwbruggen. Vul je Aether Nova [V]!");
            return;
        }
    }
    if (B.hp <= 0) { B.hp = 0; boss_kill(); }
}
/* central place deciding what a hit does for each boss */
static void boss_hit(int dmg, int kind, int melee) {
    if (!B.active || B.dead) return;
    int w = B.id;
    switch (w) {
    case 0: if (B.vuln) boss_take(kind == -2 ? dmg * 2 : dmg); else { sfx(SFX_CLANK); boss_hint("Zijn schors is te hard. Wacht tot zijn kern open gaat - en dash erin!"); } break;
    case 1:
        if (kind == PR_ICE && B.st == 4) { B.st = 5; B.t = 0; B.vuln = 1; sfx(SFX_FREEZE); toast("Frostfang is bevroren!"); burst(B.x + 35, B.y + 22, 20, C(0xc8f0ff), 3, PT_SQ, 0); }
        else if (B.vuln) boss_take(kind == PR_FIRE ? dmg + 1 : dmg);
        else if (kind == PR_ICE) { sfx(SFX_CLANK); boss_hint("Bevries hem als hij versuft is na een aanval tegen de muur!"); }
        else { sfx(SFX_CLANK); boss_hint("Zijn vacht is te dik. Laat hem tegen de muur rennen en bevries hem dan!"); }
        break;
    case 2:
        if (kind == PR_ICE) { if (!B.vuln) { B.vuln = 1; B.sub = B.phase ? 170 : 260; sfx(SFX_FREEZE); burst(B.x + 26, B.y + 40, 20, C(0xc8f0ff), 3, PT_SMOKE, 0); toast("Het pantser koelt af!"); } }
        else if (B.vuln) boss_take(kind == PR_FIRE ? 3 : dmg);
        else { sfx(SFX_CLANK); boss_hint("Hij gloeit te heet! Koel zijn pantser eerst af met IJs."); }
        break;
    case 3: boss_take(B.st == 3 ? dmg * 2 : dmg); break;
    case 4: if (B.vuln) boss_take(dmg); else { sfx(SFX_CLANK); boss_hint("Ontwijk zijn uitval - daarna is zijn oog kwetsbaar!"); } break;
    case 5:
        if (P.shiftT > 0) boss_take(dmg);
        else { sfx(SFX_CLANK); boss_hint("Hij is pure schaduw... gebruik Shadow Shift om hem te raken!"); }
        break;
    case 6: if (timeStopT > 0) boss_take(dmg); else { sfx(SFX_CLANK); boss_hint("De kern zit achter de wijzers. Zet de tijd stil!"); } break;
    case 7:
        if (B.phase == 0) {
            if (kind == PR_LIGHT && !B.vuln) { B.vuln = 1; B.sub = 200; sfx(SFX_BREAK); flashT = 8; flashC = C(0xfff6b0); toast("Het schaduwschild breekt!"); }
            else if (B.vuln) boss_take(dmg);
            else { sfx(SFX_CLANK); boss_hint("Zijn schaduwschild... alleen Licht kan het breken!"); }
        } else if (B.phase == 1) {
            int broke = 0;
            if (!B.vuln) {
                switch (B.aura) {
                case 0: broke = kind == PR_ICE; break;               /* fire aura → ice */
                case 1: broke = kind == PR_FIRE; break;              /* ice aura → fire */
                case 2: broke = kind == -2; break;                   /* thorn aura → nature dash */
                case 3: broke = melee; break;                        /* wind: reach him in the sky */
                case 4: broke = P.shieldT > 0 || 0; break; /* water bubble → barrier touch */
                case 5: broke = P.shiftT > 0; break;                 /* shadow → shadow shift */
                case 6: broke = timeStopT > 0; break;                /* time → time control */
                }
                if (broke) { B.vuln = 1; B.sub = 170; sfx(SFX_BREAK); flashT = 8; flashC = POWER_COL[B.aura == 0 ? 1 : B.aura == 1 ? 2 : B.aura == 2 ? 0 : B.aura == 3 ? 3 : B.aura == 4 ? 4 : B.aura == 5 ? 5 : 6]; toast("Aura gebroken!"); }
                else {
                    static const char *hints[7] = {"Een vuuraura! Blus hem met IJs!", "Een ijsaura - smelt het met Vuur!", "Doornen... breek erdoor met Nature Dash!", "Hij zweeft hoog - spring met Wind en raak hem!", "Een waterbel. Raak hem aan met je Waterschild!", "Hij verdwijnt in schaduw - gebruik Shadow Shift!", "Hij is te snel - zet de tijd stil!"};
                    sfx(SFX_CLANK); boss_hint(hints[B.aura]);
                }
            } else boss_take(dmg);
        } else {
            if (kind == PR_NOVA) { B.vuln = 1; B.sub = 240; boss_take(dmg); }
            else if (B.vuln) boss_take(dmg);
            else { sfx(SFX_CLANK); boss_hint("Alleen de AETHER NOVA kan hem nog raken! Laad op en druk V!"); }
        }
        break;
    }
}
static int boss_overlap(float x, float y, float w, float h) {
    if (!B.active || B.dead) return 0;
    float bx = B.x, by = B.y, bw = B.w, bh = B.h;
    if (B.id == 0) { bx = B.x + 6; by = B.y + 40; bw = 28; bh = 30; }
    return x < bx + bw && x + w > bx && y < by + bh && y + h > by;
}
static void boss_melee(float x, float y, float w, float h, int id) {
    if (!boss_overlap(x, y, w, h)) return;
    if (id <= -1000) { if (B.invT > 0) return; boss_hit(P.dashMode == PW_FIRE ? 3 : 2, -2, 1); B.lastHit = id; return; }
    if (id == B.lastHit) return;
    B.lastHit = id;
    boss_hit(1, PR_SLASH, 1);
}
static int boss_proj(Proj *p) {
    if (!boss_overlap(p->x - p->w / 2, p->y - p->h / 2, p->w, p->h)) return 0;
    if (p->pierce && B.invT > 0) return 0;
    boss_hit(p->dmg, p->kind, 0);
    return 1;
}
static void boss_damage(int dmg, int kind) { if (B.active && !B.dead) { if (B.id == 7 || kind != PR_NOVA) boss_hit(dmg, kind, 0); else boss_take(dmg); } }

static Proj *eproj(int kind, float x, float y, float vx, float vy, int life, float w, float h) {
    Proj *p = proj_add(kind, x, y, vx, vy, 1);
    if (p) { p->life = p->max = life; p->w = w; p->h = h; }
    return p;
}
static void aim(float x, float y, float spd, float *vx, float *vy) {
    float dx = P.x + 5 - x, dy = P.y + 10 - y, d = sqrtf(dx * dx + dy * dy) + 0.01f;
    *vx = dx / d * spd; *vy = dy / d * spd;
}

/* ---------- per-boss AI ---------- */
static void ai_treant(void) {
    B.phase = B.hp <= B.maxhp / 2;
    float spd = B.phase ? 1.4f : 1.f;
    B.t++;
    switch (B.st) {
    case 0: if (B.t > 60 / spd) { B.st = 1 + (B.atkCount % 3); B.t = 0; B.atkCount++; if (B.atkCount % 3 == 0) { B.st = 4; } } break;
    case 1: /* roots */
        if (B.t == 1) { B.tx = P.x + 5; sfx(SFX_WARN); }
        if (B.t < 45) { if (B.t % 4 == 0) for (int k = -1; k <= (B.phase ? 1 : -1); k++) spawn_part(B.tx + k * 60 + frnd2() * 8, FLOORY - 2, 0, -1, 0, 12, C(0x8af06a), PT_SQ, 2, 0); }
        if (B.t == 45) { for (int k = -1; k <= (B.phase ? 1 : -1); k++) eproj(PR_ROOT, B.tx + k * 60, FLOORY - 24, 0, 0, 40, 14, 48); sfx(SFX_BREAK); shake(8, 2); }
        if (B.t > 80) { B.st = 0; B.t = 0; }
        break;
    case 2: /* acorns */
        if (B.t % 14 == 0 && B.t <= (B.phase ? 70 : 42)) { float vx = (P.x - (B.x + 10)) / 60.f + frnd2() * 0.6f; Proj *p = eproj(PR_ACORN, B.x + 10, B.y + 20, vx, -5, 180, 8, 8); if (p) p->g = 0.17f; sfx(SFX_SHOOT); }
        if (B.t > 90) { B.st = 0; B.t = 0; }
        break;
    case 3: /* stomp shockwave */
        if (B.t == 30) { eproj(PR_WAVE, B.x, FLOORY - 6, -3.2f * spd, 0, 160, 14, 12); if (B.phase) eproj(PR_WAVE, B.x, FLOORY - 6, -2.2f, 0, 200, 14, 12); sfx(SFX_BOOM); shake(12, 3); }
        if (B.t > 70) { B.st = 0; B.t = 0; }
        break;
    case 4: /* core opens */
        B.vuln = 1;
        if (B.t == 1) { sfx(SFX_WARN); toast("De kern van de Oerboom ligt open!"); }
        if (B.t > 170) { B.vuln = 0; B.st = 0; B.t = 0; }
        break;
    }
    if (B.phase && gframe % 100 == 0) { Proj *p = eproj(PR_BRANCH, AX() + 30 + frnd() * 320, 5 * TS, 0, 0, 200, 16, 10); if (p) p->g = 0.12f; }
}
static void ai_wolf(void) {
    B.phase = B.hp <= B.maxhp / 2;
    B.t++;
    float ax = AX();
    switch (B.st) {
    case 0: B.vx = 0; B.dir = P.x < B.x + 35 ? -1 : 1; if (B.t > (B.phase ? 40 : 70)) { B.st = (B.atkCount % 3 == 2) ? 6 : (B.atkCount % 3 == 1 ? 7 : 1); B.atkCount++; B.t = 0; } break;
    case 1: /* growl telegraph */ if (B.t == 1) sfx(SFX_ROAR); B.x += (B.t & 2) ? 1 : -1; if (B.t > 40) { B.st = 2; B.t = 0; } break;
    case 2: /* charge */
        B.vx = B.dir * (B.phase ? 5.5f : 4.5f); B.x += B.vx;
        if (gframe % 3 == 0) spawn_part(B.x + 35, FLOORY - 2, -B.vx * 0.2f, -1, 0.1f, 20, C(0xffffff), PT_SNOW, 2, 0);
        if (B.x < ax + 4 || B.x + B.w > ax + SW - 4) {
            B.x = clampf(B.x, ax + 4, ax + SW - 4 - B.w);
            B.st = 4; B.t = 0; sfx(SFX_BOOM); shake(20, 4);
        }
        break;
    case 4: /* stunned against wall */
        if (gframe % 10 == 0) spawn_part(B.x + 35 + frnd2() * 10, B.y - 4, 0, -0.5f, 0, 20, C(0xffe27a), PT_STAR, 1, 1);
        if (B.t > (B.phase ? 100 : 140)) { B.st = 0; B.t = 0; B.dir = -B.dir; }
        break;
    case 5: /* frozen solid: vulnerable */
        if (B.t > 200) { B.st = 0; B.t = 0; B.vuln = 0; burst(B.x + 35, B.y + 22, 24, C(0xc8f0ff), 3, PT_SQ, 0); sfx(SFX_ROAR); if (B.phase) { B.st = 1; } }
        break;
    case 6: /* ice breath */
        if (B.t > 20 && B.t < 90 && B.t % 4 == 0) { Proj *p = eproj(PR_BREATH, B.dir > 0 ? B.x + 80 : B.x, B.y + 18, B.dir * 3.2f, frnd2() * 0.6f, 40, 12, 12); (void)p; if (B.t % 12 == 0) sfx(SFX_WIND); }
        if (B.t > 110) { B.st = 0; B.t = 0; }
        break;
    case 7: /* howl, then charge */
        if (B.t == 10) { sfx(SFX_ROAR); shake(30, 2); }
        if (B.t % 6 == 0) spawn_part(B.x + 35 + frnd2() * 20, B.y + frnd2() * 6, frnd2(), -1, 0, 30, C(0xe8f8ff), PT_SNOW, 2, 0);
        if (B.t > 50) { B.st = 1; B.t = 0; }
        break;
    }
}
static void ai_golem(void) {
    B.phase = B.hp <= B.maxhp / 2;
    B.t++;
    float ax = AX();
    if (B.vuln && --B.sub <= 0) { B.vuln = 0; sfx(SFX_FIRE); toast("Het pantser gloeit weer op!"); }
    switch (B.st) {
    case 0: if (B.t > (B.phase ? 50 : 80)) { B.st = 1 + B.atkCount % 3; B.atkCount++; B.t = 0; if (B.phase && B.atkCount % 4 == 0) B.st = 4; } break;
    case 1: /* fist slam → fire pillars marching outward */
        if (B.t == 30) { sfx(SFX_BOOM); shake(14, 3); }
        if (B.t >= 30 && B.t < 30 + 8 * 10 && (B.t - 30) % 10 == 0) { int k = (B.t - 30) / 10; eproj(PR_PILLAR, B.x - 10 - k * 36, FLOORY - 28, 0, 0, 30, 14, 56); }
        if (B.t > 130) { B.st = 0; B.t = 0; }
        break;
    case 2: /* magma balls */
        if (B.t % 20 == 0 && B.t <= 60) { Proj *p = eproj(PR_MAGMA, B.x + 10, B.y + 10, -1.5f - frnd() * 2.5f, -5.5f, 200, 12, 12); if (p) p->g = 0.18f; sfx(SFX_FIRE); }
        if (B.t > 100) { B.st = 0; B.t = 0; }
        break;
    case 3: /* fire rain */
        if (B.t % 8 == 0 && B.t < 90) { Proj *p = eproj(PR_EFIRE, ax + 16 + frnd() * 350, 3 * TS, 0, 2.5f, 160, 6, 6); (void)p; }
        if (B.t > 110) { B.st = 0; B.t = 0; }
        break;
    case 4: /* lava surge: floor burns, go to the platforms */
        if (B.t == 1) { sfx(SFX_WARN); toast("Lavagolf! Spring op de platforms!"); }
        if (B.t < 60 && B.t % 3 == 0) spawn_part(ax + frnd() * SW, FLOORY - 1, 0, -1.5f, 0, 20, C(0xff8a2a), PT_EMBER, 2, 1);
        if (B.t == 60) for (int k = 0; k < 11; k++) eproj(PR_PILLAR, ax + 24 + k * 32, FLOORY - 16, 0, 0, 70, 30, 32);
        if (B.t > 150) { B.st = 0; B.t = 0; }
        break;
    }
}
static void ai_bird(void) {
    B.phase = B.hp <= B.maxhp / 2;
    B.t++;
    float ax = AX();
    switch (B.st) {
    case 0: /* hover */
        B.tx = ax + 60 + (sinf(gframe * 0.01f) * 0.5f + 0.5f) * 260; B.ty = 5 * TS + sinf(gframe * 0.04f) * 12;
        B.x += (B.tx - B.x) * 0.03f; B.y += (B.ty - B.y) * 0.05f;
        B.dir = P.x > B.x + 20 ? 1 : -1;
        if (B.t > (B.phase ? 70 : 100)) { B.st = 1 + B.atkCount % 3; B.atkCount++; B.t = 0; }
        break;
    case 1: /* feather volley */
        if (B.t % 18 == 0 && B.t <= 54) { for (int k = -2; k <= 2; k++) { float vx, vy; aim(B.x + 20, B.y + 12, 3, &vx, &vy); float a = atan2f(vy, vx) + k * 0.18f; eproj(PR_FEATHER, B.x + 20, B.y + 12, cosf(a) * 3, sinf(a) * 3, 160, 8, 6); } sfx(SFX_SHOOT); }
        if (B.t > 80) { B.st = 0; B.t = 0; }
        break;
    case 2: /* dive bomb */
        if (B.t == 1) { B.tx = P.x - 15; sfx(SFX_WARN); }
        if (B.t < 40) { B.y -= 1; if (gframe % 3 == 0) spawn_part(B.tx + 20, FLOORY - 2, frnd2(), 0, 0, 10, C(0x000000), PT_SQ, 2, 0); }
        else { float dx = B.tx - B.x, dy = FLOORY - B.h - B.y; B.x += dx * 0.12f; B.y += fmaxf(dy * 0.15f, 3); if (B.y >= FLOORY - B.h - 1) { B.y = FLOORY - B.h; B.st = 3; B.t = 0; sfx(SFX_BOOM); shake(16, 3); burst(B.x + 20, FLOORY, 20, C(0xffffff), 3, PT_SMOKE, 0); } }
        break;
    case 3: /* stuck in the ground: double damage */
        if (B.t == 1) toast("Stormwing zit vast - val aan!");
        if (B.t > 110) { B.st = 0; B.t = 0; }
        break;
    case 4: break;
    }
    if (B.st == 0 && B.atkCount % 3 == 2 && B.t == 50) { eproj(PR_TORNADO, B.x < ax + 192 ? ax + 10 : ax + SW - 10, FLOORY - 24, B.x < ax + 192 ? 1.6f : -1.6f, 0, 260, 18, 48); sfx(SFX_WIND); }
    if (B.phase && gframe % 400 < 120) { P.vx += (gframe % 800 < 400 ? 0.12f : -0.12f); if (gframe % 3 == 0) spawn_part(gframe % 800 < 400 ? camx : camx + SW, camy + frnd() * SH, gframe % 800 < 400 ? 4 : -4, 0, 0, 100, C(0xffffff), PT_DOT, 1, 1); }
}
static void ai_leviathan(void) {
    B.phase = B.hp <= B.maxhp / 2;
    B.t++;
    float ax = AX();
    switch (B.st) {
    case 0: /* swim in a figure eight */
        B.a1 += B.phase ? 0.025f : 0.018f;
        B.tx = ax + 170 + sinf(B.a1) * 130; B.ty = 9 * TS + sinf(B.a1 * 2) * 50;   /* stays inside the screen */
        B.x += (B.tx - B.x) * 0.05f; B.y += (B.ty - B.y) * 0.05f;
        B.dir = B.tx > B.x ? 1 : -1;
        if (B.t > (B.phase ? 160 : 220)) { B.st = 1 + B.atkCount % 3; B.atkCount++; B.t = 0; }
        if (B.t % 120 == 60) { float vx, vy; aim(B.x + 22, B.y + 14, B.phase ? 1.9f : 1.6f, &vx, &vy); eproj(PR_INK, B.x + 22, B.y + 14, vx, vy, 200, 8, 8); sfx(SFX_SHOOT); }
        break;
    case 1: /* swim to the far side of the screen (never off screen), then wind up with glowing eyes */
        if (B.t == 1) { B.sub = P.x < ax + 192 ? 1 : -1; B.ty = clampf(P.y - 10, 5 * TS, 13 * TS); }
        B.tx = B.sub > 0 ? ax + SW - 50 : ax + 6;
        B.x += (B.tx - B.x) * 0.08f; B.y += (B.ty - B.y) * 0.08f;
        B.dir = -B.sub;
        if (B.t == 50) sfx(SFX_WARN);
        if (B.t == (B.phase ? 110 : 130)) { B.st = 2; B.t = 0; sfx(SFX_ROAR); }
        break;
    case 2: /* lunge across, in a straight line you were shown */
        B.x += B.dir * (B.phase ? 5.0f : 4.2f);
        if ((B.dir < 0 && B.x < ax + 8) || (B.dir > 0 && B.x > ax + SW - 52)) { B.st = 3; B.t = 0; B.vuln = 1; toast("Het oog van de Leviathan - nu!"); }
        break;
    case 3: /* exhausted, eye exposed */
        B.y += sinf(B.t * 0.1f) * 0.3f;
        if (B.t > 240) { B.st = 0; B.t = 0; B.vuln = 0; }
        break;
    case 4: break;
    }
    if (B.st == 0 && B.atkCount % 3 == 2 && B.t > 60 && B.t < 220) { /* whirlpool */
        float cx = ax + 192, cy = 10 * TS;
        P.vx += signf(cx - P.x) * 0.035f; P.vy += signf(cy - P.y) * 0.025f;
        if (gframe % 2 == 0) { float a = gframe * 0.2f; spawn_part(cx + cosf(a) * 60, cy + sinf(a) * 40, -sinf(a) * 2, cosf(a) * 1.4f, 0, 30, C(0xa0e0ff), PT_BUBBLE, 1, 0); }
        if (fabsf(P.x - cx) < 18 && fabsf(P.y - cy) < 18) hurt_player(1, cx);
    }
    for (int i = 63; i > 0; i--) { B.hist[i][0] = B.hist[i - 1][0]; B.hist[i][1] = B.hist[i - 1][1]; }
    B.hist[0][0] = B.x; B.hist[0][1] = B.y;
}
static void ai_knight(void) {
    B.phase = B.hp <= B.maxhp / 2;
    B.t++;
    float ax = AX();
    if (B.phase && L.dark < 200) L.dark += 2;
    switch (B.st) {
    case 0:
        B.dir = P.x < B.x ? -1 : 1;
        if (B.t > (B.phase ? 50 : 80)) { B.st = 1; B.t = 0; }
        break;
    case 1: /* teleport with clones */
        if (B.t == 1) { burst(B.x + 8, B.y + 17, 16, C(0x6a3aa6), 2, PT_SMOKE, 0); sfx(SFX_SHADOW); }
        if (B.t == 20) {
            int n = B.phase ? 3 : 2;
            float spots[4] = {ax + 40, ax + 140, ax + 240, ax + 330};
            int real = irnd(0, n);
            B.x = spots[real];
            int c = 0;
            for (int k = 0; k <= n && c < 3; k++) if (k != real) clonesX[c++] = spots[k];
            for (; c < 3; c++) clonesX[c] = -9999;
            B.sub = n;
        }
        if (B.t > 40) { B.st = 2 + B.atkCount % 3; B.atkCount++; B.t = 0; }
        break;
    case 2: /* dash slash */
        if (B.t < 30) { B.dir = P.x < B.x ? -1 : 1; if (B.t == 1) sfx(SFX_WARN); }
        else if (B.t < 60) { B.x += B.dir * 6; B.x = clampf(B.x, ax + 8, ax + SW - 24); if (B.t % 3 == 0) spawn_part(B.x + 8, B.y + 17, 0, 0, 0, 16, C(0x6a3aa6), PT_SMOKE, 2, 0); }
        else { B.st = 0; B.t = 0; }
        break;
    case 3: /* shadow waves */
        if (B.t == 20 || (B.phase && B.t == 50)) { eproj(PR_SHADOWWAVE, B.x + 8, FLOORY - 10, -3, 0, 140, 10, 20); eproj(PR_SHADOWWAVE, B.x + 8, FLOORY - 10, 3, 0, 140, 10, 20); sfx(SFX_SHADOW); for (int c = 0; c < 3; c++) if (clonesX[c] > -999) { eproj(PR_SHADOWWAVE, clonesX[c] + 8, FLOORY - 10, -2.5f, 0, 140, 10, 20); eproj(PR_SHADOWWAVE, clonesX[c] + 8, FLOORY - 10, 2.5f, 0, 140, 10, 20); } }
        if (B.t > 80) { B.st = 0; B.t = 0; }
        break;
    case 4: /* spikes from darkness under the player */
        if (B.t == 1) { B.tx = P.x + 5; sfx(SFX_WARN); }
        if (B.t < 40 && B.t % 3 == 0) spawn_part(B.tx + frnd2() * 10, FLOORY - 2, 0, -0.6f, 0, 14, C(0xc47aff), PT_SQ, 2, 0);
        if (B.t == 40) { eproj(PR_SPIKE, B.tx, FLOORY - 16, 0, 0, 40, 16, 32); sfx(SFX_BREAK); }
        if (B.t > 70) { B.st = 0; B.t = 0; }
        break;
    }
    /* clones can be struck down by anything */
    for (int c = 0; c < 3; c++) {
        if (clonesX[c] < -999) continue;
        for (int i = 0; i < MAX_PROJ; i++) { Proj *p = &projs[i]; if (p->alive && !p->enemy && fabsf(p->x - clonesX[c] - 8) < 12 && p->y > FLOORY - 40) { p->alive = p->pierce; clonesX[c] = -9999; burst(p->x, p->y, 12, C(0x6a3aa6), 2, PT_SMOKE, 0); sfx(SFX_SHADOW); break; } }
        if (clonesX[c] > -999 && P.attackT >= 4 && fabsf(P.x + 5 + P.dir * 12 - clonesX[c] - 8) < 16 && P.y > FLOORY - 50) { burst(clonesX[c] + 8, FLOORY - 17, 12, C(0x6a3aa6), 2, PT_SMOKE, 0); clonesX[c] = -9999; sfx(SFX_SHADOW); }
    }
}
static void ai_chronos(void) {
    B.phase = B.hp <= B.maxhp / 2;
    float ax = AX();
    int frozen = timeStopT > 0;
    if (frozen && (gframe % 5)) return;
    B.t++;
    B.a1 += B.phase ? 0.035f : 0.025f; /* pendulum phase */
    B.vuln = frozen;
    switch (B.st) {
    case 0: if (B.t > (B.phase ? 70 : 110)) { B.st = 1 + B.atkCount % 2; B.atkCount++; B.t = 0; } break;
    case 1: /* clock-hand laser sweep */
        if (B.t == 1) { B.a2 = 0.2f; sfx(SFX_WARN); }
        if (B.t > 40) B.a2 += 0.022f;
        if (B.t > 40 && B.a2 < 2.95f) {
            for (int k = 0; k < (B.phase ? 2 : 1); k++) {
                float a = k ? 3.14159f - B.a2 : B.a2;
                for (int r = 50; r < 300; r += 10) { Proj *p = eproj(PR_LASER, ax + 192 + cosf(a) * r, 7 * TS + 10 + sinf(a) * r, 0, 0, 2, 8, 8); (void)p; }
            }
            if (gframe % 6 == 0) sfx(SFX_TICK);
        }
        if (B.a2 >= 2.95f) { B.st = 0; B.t = 0; }
        break;
    case 2: /* rolling gears */
        if (B.t % 25 == 0 && B.t <= 75) { Proj *p = eproj(PR_GEAR, ax + 192, 7 * TS + 40, (frnd() < 0.5f ? -1 : 1) * (1.5f + frnd()), -2, 400, 10, 10); if (p) p->g = 0.2f; sfx(SFX_CLANK); }
        if (B.t > 110) { B.st = 0; B.t = 0; }
        break;
    }
    /* pendulum blade is a moving hazard */
    float pa = sinf(B.a1) * 1.1f;
    float px = ax + 192 + sinf(pa) * 110, py = 7 * TS + 10 + cosf(pa) * 110;
    eproj(PR_PILLAR, px, py, 0, 0, 2, 26, 20);
    if (B.phase && gframe % 300 == 0) { int x = (int)(ax / TS) + irnd(2, 20); Ent *e = ent_new(E_CRUSHER, x * TS, 5 * TS, 32, 40); if (e) { e->oy = e->y; e->a = 15 * TS; e->t = 0; e->flag = 1; } }
}
static void ai_malgrath(void) {
    B.t++;
    float ax = AX();
    if (B.vuln && --B.sub <= 0) { B.vuln = 0; if (B.phase == 1) { B.aura = (B.aura + irnd(1, 6)) % 7; toast("Malgrath wisselt van aura!"); } }
    if (B.phase == 0) {
        /* float, teleport, void orbs, rifts */
        B.tx = ax + 60 + (sinf(gframe * 0.012f) * 0.5f + 0.5f) * 260; B.ty = 8 * TS + sinf(gframe * 0.05f) * 14;
        B.x += (B.tx - B.x) * 0.03f; B.y += (B.ty - B.y) * 0.05f;
        if (B.t % 120 == 60) { for (int k = 0; k < 3; k++) { float vx, vy; aim(B.x + 10, B.y + 20, 1.6f, &vx, &vy); Proj *p = eproj(PR_VOIDORB, B.x + 10, B.y + 20, vx + k * 0.4f - 0.4f, vy, 240, 8, 8); if (p) p->a = 1; } sfx(SFX_SHADOW); }
        if (B.t % 200 == 100) { B.a2 = P.x + 5; sfx(SFX_WARN); }
        if (B.t % 200 == 150) { eproj(PR_RIFT, B.a2, 9 * TS, 0, 0, 50, 18, 6 * TS); sfx(SFX_BOOM); shake(8, 2); }
    } else if (B.phase == 1) {
        int a = B.aura;
        float hover = a == 3 ? 5.5f * TS : 8 * TS;
        float sp = (a == 6 && timeStopT == 0) ? 0.12f : 0.03f;
        B.tx = ax + 60 + (sinf(gframe * (a == 6 && timeStopT == 0 ? 0.05f : 0.012f)) * 0.5f + 0.5f) * 260; B.ty = hover + sinf(gframe * 0.05f) * 10;
        if (timeStopT > 0 && (gframe % 4)) {} else { B.x += (B.tx - B.x) * sp; B.y += (B.ty - B.y) * 0.05f; }
        if (a == 4 && P.shieldT > 0 && boss_overlap(P.x - 4, P.y - 4, P.w + 8, P.h + 8) && !B.vuln) boss_hit(0, 0, 0);
        if (B.t % 110 == 55) {
            static const int pk[7] = {PR_EFIRE, PR_ICICLE, PR_ACORN, PR_FEATHER, PR_INK, PR_SHADOWWAVE, PR_GEAR};
            for (int k = -1; k <= 1; k++) { float vx, vy; aim(B.x + 10, B.y + 20, 2.2f, &vx, &vy); Proj *p = eproj(pk[a], B.x + 10, B.y + 20, vx + k * 0.6f, vy, 220, 8, 8); if (p && (pk[a] == PR_SHADOWWAVE)) { p->h = 12; } }
            sfx(SFX_SHOOT);
        }
        if (B.t % 260 == 200) { B.a2 = P.x + 5; sfx(SFX_WARN); }
        if (B.t % 260 == 240) { eproj(PR_RIFT, B.a2, 9 * TS, 0, 0, 50, 18, 6 * TS); sfx(SFX_BOOM); }
    } else {
        /* final phase: the fallen guardian, nova charges by itself */
        B.tx = ax + 192 - 10; B.ty = 5 * TS + sinf(gframe * 0.03f) * 8;
        B.x += (B.tx - B.x) * 0.03f; B.y += (B.ty - B.y) * 0.03f;
        if (gframe % 5 == 0 && P.nova < 100) P.nova++;
        if (B.t % 90 == 45) { for (int k = 0; k < 6; k++) { float a = k * 1.047f + gframe * 0.01f; eproj(PR_VOIDORB, B.x + 10, B.y + 30, cosf(a) * 1.4f, sinf(a) * 1.4f, 260, 8, 8); } sfx(SFX_SHADOW); }
        if (B.t % 240 == 120) { B.a2 = P.x + 5; sfx(SFX_WARN); }
        if (B.t % 240 == 170) { eproj(PR_RIFT, B.a2, 9 * TS, 0, 0, 50, 18, 6 * TS); sfx(SFX_BOOM); }
        lightRevealT = imax(lightRevealT, gframe % 600 < 420 ? 2 : 0);
    }
}

static void boss_outro(void);
static void boss_update(void) {
    if (!B.active) return;
    if (B.hurt > 0) B.hurt--;
    if (B.invT > 0) B.invT--;
    if (B.hintT > 0) B.hintT--;
    if (B.dead) {
        B.deadT++;
        if (B.deadT % 6 == 0 && B.deadT < 120) { burst(B.x + frnd() * B.w, B.y + frnd() * B.h, 10, frnd() < 0.5f ? C(0xffffff) : POWER_COL[B.id], 3, PT_SPARK, 1); sfx(SFX_BOOM); }
        if (B.deadT == 130) { flashT = 30; flashC = C(0xffffff); }
        if (B.deadT == 160) { B.active = 0; boss_outro(); }
        return;
    }
    if (timeStopT > 0 && B.id != 6 && (gframe % 3)) return;
    switch (B.id) {
    case 0: ai_treant(); break;
    case 1: ai_wolf(); break;
    case 2: ai_golem(); break;
    case 3: ai_bird(); break;
    case 4: ai_leviathan(); break;
    case 5: ai_knight(); break;
    case 6: ai_chronos(); break;
    case 7: ai_malgrath(); break;
    }
    /* body contact */
    if (!P.dead && P.shiftT == 0 && B.id != 6 && !(B.id == 1 && B.st == 5) && boss_overlap(P.x + 1, P.y + 2, P.w - 2, P.h - 2) && P.dashT == 0)
        hurt_player(1, B.x + B.w / 2);
    if (B.id == 6 && !P.dead && boss_overlap(P.x, P.y, P.w, P.h) && !timeStopT) hurt_player(1, B.x + B.w / 2);
    add_light(B.x + B.w / 2, B.y + B.h / 2, 90, 0.9f);
}

/* ---------- drawing ---------- */
static void draw_hit(const Sprite *s, int x, int y, int flip) {
    if (B.hurt > 0 && (B.hurt & 2)) blit_ex(s, x, y, flip, 255, 1, C(0xffffff), 0);
    else blit(s, x, y, flip);
}
static void boss_draw(void) {
    if (!B.active) return;
    int x = (int)B.x - camx, y = (int)B.y - camy;
    float ax = AX();
    if (B.dead && (B.deadT / 4) % 2) return;
    switch (B.id) {
    case 0: {
        int sway = (int)(sinf(gframe * 0.03f) * 2);
        draw_hit(&bTreant[B.vuln], x - 16 + sway, y - 8, 0);
        int armY = y + 30 + (B.st == 3 && B.t < 30 ? -B.t / 2 : 0);
        for (int s2 = -1; s2 <= 1; s2 += 2) { int ex = x + 20 + s2 * 34, ey = armY + 10 + (int)(sinf(gframe * 0.05f + s2) * 4); line(x + 20 + s2 * 10, armY, ex, ey, C(0x4a2e1a)); line(x + 20 + s2 * 10, armY + 1, ex, ey + 1, C(0x5a3a22)); line(x + 20 + s2 * 10, armY + 2, ex, ey + 2, C(0x4a2e1a)); }
        if (B.vuln) glow(x + 20, y + 58, 22, C(0x8af06a), 0.6f + 0.2f * sinf(gframe * 0.2f));
        if (B.st == 1 && B.t < 45) for (int k = -1; k <= (B.phase ? 1 : -1); k++) rect_add((int)(B.tx + k * 60) - 7 - camx, (int)FLOORY - 4 - camy, 14, 4, WITHA(C(0x8af06a), 120 + (gframe * 20 % 100)));
        break; }
    case 1: {
        int fr = B.st == 2 ? (gframe / 5) % 2 : 0;
        int fl = B.dir > 0;
        if (B.st == 5) { blit_ex(&bWolf[0], x - 7, y - 10, fl, 255, 2, C(0xa8e8ff), 0.65f); rectl(x - 4, y - 8, 78, 52, C(0xffffff)); rect_add(x - 4, y - 8, 78, 52, WITHA(C(0x8ae8ff), 50)); }
        else draw_hit(&bWolf[fr], x - 7, y - 10, fl);
        if (B.st == 4) for (int k = 0; k < 3; k++) { float a = gframe * 0.1f + k * 2.1f; pset(x + 35 + (int)(cosf(a) * 14), y - 6 + (int)(sinf(a) * 4), C(0xffe27a)); }
        if (B.st == 1) glow(fl ? x + 66 : x + 4, y + 12, 10, C(0x2a8aff), 0.8f);
        break; }
    case 2: {
        int bob = (int)(sinf(gframe * 0.04f) * 2);
        if (B.vuln) blit_ex(&bGolem, x - 12, y - 4 + bob, 0, 255, 2, C(0x8a9aaa), 0.6f); else draw_hit(&bGolem, x - 12, y - 4 + bob, 0);
        if (!B.vuln) { glow(x + 26, y + 38, 40, C(0xff5a1e), 0.5f); add_light(B.x + 26, B.y + 40, 80, 1); }
        if (B.st == 1 && B.t < 30) { int fy = y + 20 - B.t; circf(x - 14, fy, 10, C(0x3a2a28)); ring(x - 14, fy, 10, C(0x0a0404)); }
        break; }
    case 3: {
        int fr = (gframe / 8) % 2;
        if (B.st == 3) fr = 1;
        draw_hit(&bBird[fr], x - 30, y - 18, B.dir > 0 ? 0 : 1);
        if (B.st == 2 && B.t < 40) { int sx = (int)B.tx - camx; for (int k = 0; k < 3; k++) ring(sx + 20, (int)FLOORY - camy - 2, 6 + k * 4 + (gframe % 8), WITHA(C(0xff4a4a), 160)); }
        break; }
    case 4: {
        for (int i = 60; i >= 4; i -= 6) { int sx = (int)B.hist[i][0] - camx + 22, sy = (int)B.hist[i][1] - camy + 14; int r = 12 - i / 8; circf(sx, sy, r, C(0x1a5a6a)); circf(sx - 2, sy - 3, r / 2, C(0x2a7a8a)); ring(sx, sy, r, C(0x020a10)); if (i % 12 == 0) pset(sx, sy - r - 1, C(0x8af8ff)); }
        draw_hit(&bLevHead[B.st == 2 ? 1 : 0], x - 6, y - 6, B.dir < 0);
        glow(x + (B.dir < 0 ? 34 : 18) - 6, y + 6, 10, C(0x8af8ff), 0.6f);
        if (B.vuln) glow(x + 22, y + 6, 18, C(0xffe27a), 0.6f + 0.3f * sinf(gframe * 0.3f));
        if (B.st == 1 && B.t > 50) {   /* wind-up: glowing eyes and the lane it will lunge through */
            glow(x + 22, y + 6, 16, C(0xffe27a), 0.5f + 0.3f * sinf(gframe * 0.4f));
            if ((gframe / 6) % 2) rect_add(0, (int)B.ty - camy + 4, SW, 20, WITHA(C(0xff4a4a), 40));
        }
        break; }
    case 5: {
        int fr = B.st == 2 && B.t >= 30 ? 1 : 0;
        int vis = P.shiftT > 0 ? 255 : 170;
        for (int c = 0; c < 3; c++) if (clonesX[c] > -999 && B.st >= 2) blit_ex(&bKnight[fr], (int)clonesX[c] - camx - 10, y - 4, P.x < clonesX[c], 170, 0, 0, 0);
        if (B.hurt && (B.hurt & 2)) blit_ex(&bKnight[fr], x - 10, y - 4, B.dir < 0, 255, 1, C(0xffffff), 0);
        else blit_ex(&bKnight[fr], x - 10, y - 4, B.dir < 0, vis, 0, 0, 0);
        if (P.shiftT > 0) glow(x + 8, y + 16, 22, C(0xc47aff), 0.6f);
        if (B.st == 4 && B.t < 40) rect_add((int)B.tx - 8 - camx, (int)FLOORY - 3 - camy, 16, 3, WITHA(C(0xc47aff), 180));
        break; }
    case 6: {
        int cx = (int)(ax + 192) - camx, cy = 7 * TS + 10 - camy;
        blit(&bClock, cx - 60, cy - 60, 0);
        float ha = gframe * 0.01f, ma = gframe * 0.06f;
        if (timeStopT > 0) { ha = 0.3f; ma = 1.2f; }
        line(cx, cy, cx + (int)(cosf(ha) * 22), cy + (int)(sinf(ha) * 22), C(0x3a2a1a)); line(cx, cy, cx + (int)(cosf(ma) * 34), cy + (int)(sinf(ma) * 34), C(0x3a2a1a));
        /* shutters / core */
        if (B.vuln) { glow(cx, cy, 24, C(0x4ae0ff), 0.8f); circf(cx, cy, 12, C(0x4ae0ff)); circf(cx, cy, 6, C(0xffffff)); }
        else { circf(cx, cy, 13, C(0x6a5030)); line(cx - 13, cy, cx + 13, cy, C(0x3a2a1a)); line(cx, cy - 13, cx, cy + 13, C(0x3a2a1a)); }
        if (B.hurt && (B.hurt & 2)) circf(cx, cy, 12, C(0xffffff));
        float pa = sinf(B.a1) * 1.1f;
        int px = cx + (int)(sinf(pa) * 110), py = cy + (int)(cosf(pa) * 110);
        line(cx, cy, px, py, C(0x8a6a2a)); line(cx + 1, cy, px + 1, py, C(0xc49c44));
        for (int k = -13; k <= 13; k++) { int hgt = 10 - abs(k) * 10 / 14; rectf(px + k, py - hgt / 2, 1, hgt, k < 0 ? C(0xd8d8e4) : C(0x9a9aa8)); }
        ring(px, py, 3, C(0x3a2a1a));
        break; }
    case 7: {
        if (B.phase == 2) {
            glow(x + 10, y + 40, 70, C(0x6a2aff), 0.5f);
            blit(&bMalBig, x - 38, y - 30, 0);
            if (B.vuln) glow(x + 10, y + 30, 30, C(0xffffff), 0.5f);
            else ring(x + 10, y + 30, 46 + (int)(sinf(gframe * 0.1f) * 3), WITHA(C(0xc47aff), 200));
        } else {
            int fr = (gframe / 20) % 2;
            int alpha = (B.phase == 1 && B.aura == 5 && P.shiftT == 0) ? 60 : 255;
            if (B.hurt && (B.hurt & 2)) blit_ex(&bMal[fr], x - 8, y - 6, P.x < B.x, 255, 1, C(0xffffff), 0);
            else blit_ex(&bMal[fr], x - 8, y - 6, P.x < B.x, alpha, 0, 0, 0);
            if (!B.vuln) {
                u32 ac = B.phase == 0 ? C(0x6a3aa6) : (u32[]){C(0xff5a1e), C(0x8ae8ff), C(0x6ee06a), C(0xe8f8ff), C(0x3aa8ff), C(0xa86aff), C(0xf4d47a)}[B.aura];
                ring(x + 10, y + 22, 24 + (int)(sinf(gframe * 0.15f) * 2), WITHA(ac, 220));
                ring(x + 10, y + 22, 26, WITHA(ac, 90));
                glow(x + 10, y + 22, 30, ac, 0.35f);
                if (B.phase == 1 && B.aura == 2) for (int k = 0; k < 8; k++) { float a = k * 0.785f + gframe * 0.02f; line(x + 10 + (int)(cosf(a) * 20), y + 22 + (int)(sinf(a) * 20), x + 10 + (int)(cosf(a) * 28), y + 22 + (int)(sinf(a) * 28), C(0x3a8a3a)); }
            }
        }
        add_light(B.x + 10, B.y + 20, 70, 0.8f);
        break; }
    }
}
static void boss_draw_proj(Proj *p, int x, int y) {
    switch (p->kind) {
    case PR_ROOT: for (int k = 0; k < 48; k += 2) { int w = 7 - k / 8; rectf(x - w, y + 24 - k, w * 2, 2, k % 6 ? C(0x5a3a22) : C(0x3a8a3a)); } break;
    case PR_WAVE: for (int k = 0; k < 12; k++) rect_add(x - 7 + k / 2, y + 6 - k, 14 - k, 1, WITHA(C(0xb8a070), 200)); circf(x, y + 4, 4, C(0x7a5a3a)); break;
    case PR_BRANCH: rectf(x - 8, y - 2, 16, 4, C(0x5a3a22)); rectf(x - 6, y - 4, 4, 3, C(0x3f9a44)); rectf(x + 3, y - 5, 4, 3, C(0x3f9a44)); break;
    case PR_BREATH: glow(x, y, 10, C(0xc8f0ff), 0.6f); circf(x, y, 4 + (p->t / 8), WITHA(C(0xe8f8ff), 120)); break;
    case PR_PILLAR: if (B.id == 6 && p->max == 2) break; for (int k = 0; k < (int)p->h; k += 2) { int w = (int)p->w / 2 + (int)(sinf(k * 0.4f + gframe * 0.5f) * 2); rect_add(x - w, y + (int)p->h / 2 - k, w * 2, 2, WITHA(k < p->h / 2 ? C(0xffd84a) : C(0xff5a1e), 200)); } add_light(p->x, p->y, 40, 1); break;
    case PR_TORNADO: for (int k = 0; k < 48; k += 2) { int w = 4 + k / 4; int off = (int)(sinf(gframe * 0.4f + k * 0.3f) * 3); rect_add(x - w + off, y + 24 - k, w * 2, 1, WITHA(C(0xe8f8ff), 150)); } break;
    case PR_LASER: rect_add(x - 4, y - 4, 8, 8, WITHA(C(0xff4a2a), 200)); padd(x, y, C(0xffffff)); break;
    case PR_RIFT: for (int k = 0; k < (int)p->h; k += 2) { int w = 6 + (int)(sinf(k * 0.2f + gframe * 0.3f) * 3); rectf(x - w, y - (int)p->h / 2 + k, w * 2, 2, k % 4 ? C(0x1a0a30) : C(0x8a4ad8)); } glow(x, y, 40, C(0x6a2aff), 0.4f); break;
    default: circf(x, y, 3, C(0xffffff)); break;
    }
}
static void boss_draw_bar(void) {
    if (!B.active || !L.bossStarted) return;
    int w = 196, x = SW - w - 12, y = SH - 22;
    panel(x - 6, y - 12, w + 12, 26, C(0x1a1020), C(0x5a4a7a), C(0x8a7aaa));
    if (B.id == 7) draw_text(x, y - 9, "MALGRATH", C(0xffe8c8)); else draw_text_c(x + w / 2, y - 9, BOSS_NAMES[B.id], C(0xffe8c8));
    rectf(x, y, w, 6, C(0x2a1020));
    int f = B.maxhp ? w * B.hp / B.maxhp : 0;
    u32 bc = B.id == 7 ? (B.phase == 0 ? C(0x8a4ad8) : B.phase == 1 ? C(0xe8404a) : C(0xffffff)) : C(0xe8404a);
    rectf(x, y, f, 6, bc); rectf(x, y, f, 2, lighten(bc, 0.4f));
    if (B.vuln) rect_add(x, y, f, 6, WITHA(C(0xffffff), 60 + (gframe * 8 % 80)));
    if (B.id == 7) { char s[24]; snprintf(s, sizeof s, "FASE %d/3", B.phase + 1); draw_text(x + w - text_w(s), y - 9, s, C(0xb0a0ff)); }
}
