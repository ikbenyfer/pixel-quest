/* Lumi's helper bot.
   A planning bot that plays a level with the real player physics and controls.
   It works in small "moves" (walk, jump, jump+dash, use a power, wait for a platform...).
   Before each move it tries every move it is allowed to make on a saved copy of the
   whole game, and picks the one that gets furthest without falling into a hazard.
   The same code is used for two things:
     - in the game: after 5 deaths in a level, Lumi can play the level for you;
     - in the autotest: every level is played with only the powers you own at that point. */

typedef struct { int mask, frames; } BotSeg;   /* frames < 0: hold until landed, at most -frames */
#define BB(k) (1 << (k))
#define BSEL(p) BB(K_P1 + (p))
enum { BOT_MAXSEG = 16, BOT_MACROS = 48 };

typedef struct {
    Level L; Ent ents[MAX_ENT]; int nents;
    Player P; Proj projs[MAX_PROJ]; Part parts[MAX_PART]; Boss B; SaveData SD;
    int pcd[PW_N];
    int timeStopT, lightRevealT, hitstop, flashT, shakeT, state, gframe, hz;
    int clearRequested, levelCoins, levelShard, levelSecrets, levelFrames, dialogActive, npcTalkCD, bannerT, fadeT, toastT;
    float cpX, cpY, camfx, camfy, lumiX, lumiY; int camx, camy;
    u32 rng;
    int kd[K_N], kp[K_N];
} BotSnap;
static BotSnap bsBase, bsBest;

static void bot_save(BotSnap *s) {
    s->L = L; memcpy(s->ents, ents, sizeof ents); s->nents = nents;
    s->P = P; memcpy(s->projs, projs, sizeof projs); memcpy(s->parts, parts, sizeof parts); s->B = B; s->SD = SD;
    memcpy(s->pcd, pcd, sizeof pcd);
    s->timeStopT = timeStopT; s->lightRevealT = lightRevealT; s->hitstop = hitstop; s->flashT = flashT; s->shakeT = shakeT;
    s->state = state; s->gframe = gframe; s->hz = PQ_hazard;
    s->clearRequested = clearRequested; s->levelCoins = levelCoins; s->levelShard = levelShard; s->levelSecrets = levelSecrets; s->levelFrames = levelFrames;
    s->dialogActive = dialogActive; s->npcTalkCD = npcTalkCD; s->bannerT = bannerT; s->fadeT = fadeT; s->toastT = toastT;
    s->cpX = cpX; s->cpY = cpY; s->camfx = camfx; s->camfy = camfy; s->lumiX = lumiX; s->lumiY = lumiY; s->camx = camx; s->camy = camy;
    s->rng = rng_s; memcpy(s->kd, kdown, sizeof kdown); memcpy(s->kp, kprev, sizeof kprev);
}
static void bot_load(const BotSnap *s) {
    L = s->L; memcpy(ents, s->ents, sizeof ents); nents = s->nents;
    P = s->P; memcpy(projs, s->projs, sizeof projs); memcpy(parts, s->parts, sizeof parts); B = s->B; SD = s->SD;
    memcpy(pcd, s->pcd, sizeof pcd);
    timeStopT = s->timeStopT; lightRevealT = s->lightRevealT; hitstop = s->hitstop; flashT = s->flashT; shakeT = s->shakeT;
    state = s->state; gframe = s->gframe; PQ_hazard = s->hz;
    clearRequested = s->clearRequested; levelCoins = s->levelCoins; levelShard = s->levelShard; levelSecrets = s->levelSecrets; levelFrames = s->levelFrames;
    dialogActive = s->dialogActive; npcTalkCD = s->npcTalkCD; bannerT = s->bannerT; fadeT = s->fadeT; toastT = s->toastT;
    cpX = s->cpX; cpY = s->cpY; camfx = s->camfx; camfy = s->camfy; lumiX = s->lumiX; lumiY = s->lumiY; camx = s->camx; camy = s->camy;
    rng_s = s->rng; memcpy(kdown, s->kd, sizeof kdown); memcpy(kprev, s->kp, sizeof kprev);
}

/* the moves; returns the number of segments, 0 when the move needs a power we don't have */
static int bot_macro(int id, BotSeg *o) {
    const int R = BB(K_RIGHT), Lf = BB(K_LEFT), J = BB(K_JUMP), D = BB(K_DASH), PW = BB(K_POWER), U = BB(K_UP), DN = BB(K_DOWN);
    int n = 0;
    #define SEG(m, f) (o[n].mask = (m), o[n].frames = (f), n++)
    switch (id) {
    case 0: SEG(R, 10); break;
    case 1: SEG(R, 26); break;
    case 2: SEG(J | R, 24); SEG(R, -90); break;                        /* full jump */
    case 3: SEG(J | R, 5); SEG(R, -90); break;                         /* hop */
    case 4: SEG(J, 24); SEG(R, -90); break;                            /* jump straight up, then drift */
    case 5: case 6: case 7:                                           /* jump + dash */
        if (!has_power(PW_DASH)) return 0;
        SEG(BSEL(PW_DASH) | R, 1); SEG(J | R, 4 + (id - 5) * 7); SEG(D | R, 1); SEG(R, 14); SEG(R, -90); break;
    case 8: if (!has_power(PW_DASH)) return 0; SEG(BSEL(PW_DASH) | R, 1); SEG(D | R, 1); SEG(R, 14); SEG(R, -90); break;
    case 9: if (!has_power(PW_WIND)) return 0; SEG(J | R, 14); SEG(R, 2); SEG(J | R, 50); SEG(R, -120); break;      /* double jump + glide */
    case 10: if (!has_power(PW_WIND) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_DASH) | R, 1); SEG(J | R, 14); SEG(R, 2); SEG(J | R, 10); SEG(D | R, 1); SEG(R, 14); SEG(R, -100); break;
    case 11: SEG(J | R, 100); SEG(R, -100); break;                     /* ride an updraft */
    case 12: SEG(J, 70); SEG(J | R, 40); SEG(R, -100); break;
    case 13: SEG(0, 45); break;                                        /* wait for a platform */
    case 14: SEG(0, 90); SEG(J | R, 22); SEG(R, -90); break;
    case 15: SEG(0, 30); SEG(J | R, 22); SEG(R, -90); break;
    case 16: if (!has_power(PW_ICE)) return 0; SEG(BSEL(PW_ICE), 1); SEG(PW, 1); SEG(0, 30); SEG(R, 30); SEG(R, -60); break;
    case 17: if (!has_power(PW_ICE)) return 0; SEG(BSEL(PW_ICE) | R, 1); SEG(J | R, 16); SEG(DN | PW | R, 1); SEG(R, -40); SEG(J | R, 22); SEG(R, -90); break;
    case 18: if (!has_power(PW_ICE)) return 0; SEG(BSEL(PW_ICE), 1); SEG(PW, 1); SEG(0, 12); SEG(PW, 1); SEG(0, 20); SEG(R, 40); SEG(R, -60); break;
    case 19: if (!has_power(PW_FIRE)) return 0; SEG(BSEL(PW_FIRE), 1); SEG(PW, 1); SEG(0, 75); SEG(R, 24); SEG(R, -60); break;
    case 20: if (!has_power(PW_FIRE) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_FIRE) | R, 1); SEG(D | R, 1); SEG(R, 14); SEG(0, 75); SEG(R, 24); SEG(R, -60); break;
    case 21: if (!has_power(PW_WIND)) return 0; SEG(BSEL(PW_WIND), 1); SEG(PW | R, 1); SEG(R, 30); SEG(J | R, 40); SEG(R, -120); break;
    case 22: if (!has_power(PW_WIND) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_WIND) | R, 1); SEG(J | R, 10); SEG(D | U | R, 1); SEG(R | U, 14); SEG(J | R, 40); SEG(R, -120); break;
    case 23: if (!has_power(PW_WATER)) return 0; SEG(BSEL(PW_WATER) | R, 1); SEG(J | R, 8); SEG(R, 3); SEG(J | R, 8); SEG(R, 3); SEG(J | R, 8); SEG(R, 3); SEG(J | R, 8); SEG(R, -60); break;
    case 24: if (!has_power(PW_WATER)) return 0; SEG(BSEL(PW_WATER) | R, 1); SEG(PW | R, 1); SEG(R, 40); SEG(R, -60); break;
    case 25: SEG(R, 30); SEG(J | R, 10); SEG(R, 30); SEG(J | R, 10); SEG(R, -60); break;   /* swim along */
    case 26: if (!has_power(PW_SHADOW)) return 0; SEG(BSEL(PW_SHADOW), 1); SEG(PW, 1); SEG(R, 60); SEG(R, -60); break;
    case 27: if (!has_power(PW_SHADOW)) return 0; SEG(BSEL(PW_SHADOW), 1); SEG(PW, 1); SEG(J | R, 24); SEG(R, 30); SEG(R, -90); break;
    case 28: if (!has_power(PW_SHADOW) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_SHADOW) | R, 1); SEG(D | R, 1); SEG(R, 20); SEG(R, -60); break;
    case 29: if (!has_power(PW_TIME)) return 0; SEG(BSEL(PW_TIME), 1); SEG(PW, 1); SEG(R, 50); SEG(R, -60); break;
    case 30: if (!has_power(PW_TIME)) return 0; SEG(BSEL(PW_TIME), 1); SEG(PW, 1); SEG(J | R, 24); SEG(R, 20); SEG(R, -90); break;
    case 31: if (!has_power(PW_TIME) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_TIME) | R, 1); SEG(J | R, 8); SEG(D | R, 1); SEG(R, 22); SEG(R, -90); break;
    case 32: if (!has_power(PW_LIGHT)) return 0; SEG(BSEL(PW_LIGHT), 1); SEG(PW, 1); SEG(0, 20); SEG(R, 30); SEG(R, -60); break;
    case 33: if (!has_power(PW_LIGHT)) return 0; SEG(BSEL(PW_LIGHT), 1); SEG(PW, 1); SEG(0, 8); SEG(J | R, 24); SEG(R, 20); SEG(R, -90); break;
    case 34: if (!has_power(PW_LIGHT) || !has_power(PW_DASH)) return 0; SEG(BSEL(PW_LIGHT) | R, 1); SEG(D | R, 1); SEG(R, 20); SEG(R, -60); break;
    /* backing up a little, used only when stuck */
    case 35: SEG(Lf, 14); SEG(0, 2); break;
    case 36: SEG(Lf, 30); SEG(0, 2); break;
    case 37: SEG(J | Lf, 24); SEG(Lf, -90); break;
    case 38: SEG(DN, 20); SEG(R, -60); break;
    case 39: SEG(BB(K_ATTACK) | R, 1); SEG(R, 12); SEG(BB(K_ATTACK) | R, 1); SEG(R, 12); break;
    /* swimming up and out of water by tapping jump / holding up */
    case 40: for (int k = 0; k < 5; k++) { SEG(J | U | R, 1); SEG(U | R, 7); } SEG(J | R, 20); SEG(R, -80); break;
    case 41: for (int k = 0; k < 5; k++) { SEG(J | U, 1); SEG(U, 7); } SEG(J | R, 20); SEG(R, -80); break;
    case 42: SEG(U | R, 50); SEG(J | R, 20); SEG(R, -80); break;
    /* careful small steps (slippery ice, spikes close together) */
    case 43: SEG(R, 4); SEG(0, 20); break;
    case 44: SEG(J, 1); SEG(J | R, 10); SEG(0, -90); break;
    case 45: SEG(J | R, 14); SEG(Lf, 6); SEG(0, -90); break;
    /* hop back onto a spring and steer forward during the bounce */
    case 46: SEG(J | Lf, 10); SEG(Lf, 6); SEG(R, 70); SEG(R, -90); break;
    case 47: SEG(Lf, 12); SEG(R, 70); SEG(R, -90); break;
    }
    if (n && n < BOT_MAXSEG) SEG(0, -120);   /* always finish on the ground */
    #undef SEG
    return n;
}

static int bot_goal(void) { return state == ST_CLEAR || state == ST_POWER || (L.isBoss && L.bossStarted); }

/* one simulated frame with the given buttons; 1 = goal reached, -1 = hit a hazard */
static int bot_frame(int mask) {
    memcpy(kprev, kdown, sizeof kdown);
    for (int k = 0; k < K_N; k++) kdown[k] = (mask >> k) & 1;
    int hz = PQ_hazard;
    update_play();
    if (dialogActive) { dialogActive = 0; dialog_after(dlgAfter); }
    if (bot_goal()) return 1;
    if (PQ_hazard != hz || P.dead) return -1;
    return 0;
}
static int bot_settled(void) { return (P.onground && P.dashT == 0 && fabsf(P.vx) < 0.35f) || P.inWater; }

/* run a whole move in simulation; returns 1 goal, -1 hazard, 0 fine */
static int bot_run(const BotSeg *sg, int n) {
    for (int s = 0; s < n; s++) {
        int f = sg[s].frames < 0 ? -sg[s].frames : sg[s].frames;
        for (int i = 0; i < f; i++) {
            int r = bot_frame(sg[s].mask);
            if (r) return r;
            if (sg[s].frames < 0 && i > 2 && bot_settled()) break;
        }
    }
    return 0;
}

static u8 botVisits[LW_MAX * LH];
static int bot_cell(void) { int tx = (int)((P.x + P.w / 2) / TS), ty = (int)((P.y + P.h - 1) / TS); return ty * LW_MAX + tx; }

/* pick the best next move from the current state; returns its id, -1 if stuck. */
static int bot_plan(int *goalOut) {
    simMute++;
    bot_save(&bsBase);
    float x0 = P.x;
    int best = -1; float bestScore = -1e9f;
    BotSeg sg[BOT_MAXSEG];
    for (int pass = 0; pass < 2 && best < 0; pass++) {
        for (int id = 0; id < BOT_MACROS; id++) {
            int backup = id >= 35 && id <= 39;
            if (backup != pass) continue;
            int n = bot_macro(id, sg);
            if (!n) continue;
            bot_load(&bsBase);
            int r = bot_run(sg, n);
            if (r < 0) continue;
            float score;
            if (r > 0) score = 1e6f - id;
            else {
                if (!bot_settled()) continue;
                int c = bot_cell();
                int visits = (c >= 0 && c < LW_MAX * LH) ? botVisits[c] : 0;
                float dx = P.x - x0;
                if (pass == 0) { if (dx < 3) continue; score = dx - visits * 48.f - id * 0.01f; }
                else score = 50 - visits * 30.f - fabsf(dx) * 0.01f;   /* somewhere new */
            }
            if (score > bestScore) { bestScore = score; best = id; bot_save(&bsBest); if (r > 0) break; }
        }
    }
    bot_load(&bsBase);
    simMute--;
    if (goalOut) *goalOut = bestScore >= 1e5f;
    return best;
}
static void bot_mark_visited(void) { int c = bot_cell(); if (c >= 0 && c < LW_MAX * LH && botVisits[c] < 250) botVisits[c]++; }
static void bot_reset(void) { memset(botVisits, 0, sizeof botVisits); }

/* ---------- live play: Lumi drives Kael ---------- */
static BotSeg botSeg[BOT_MAXSEG];
static int botN, botS, botF, botStuck, botBossT;

static void bot_start(void) { botMode = 1; botUsed = 1; botN = botS = botF = 0; botStuck = 0; botBossT = 0; bot_reset(); toast("Lumi neemt het over! Druk op Esc om zelf verder te spelen."); }
static void bot_stop(void) { botMode = 0; botN = 0; memset(kdown, 0, sizeof kdown); }

/* Lumi fights a boss with the eight powers (same rules the real attacks follow) */
static void bot_boss_assist(void) {
    if (!B.active || B.dead) return;
    botBossT++;
    if (botBossT % 24) return;
    float bx = B.x + B.w / 2, by = B.y + B.h / 2;
    for (int k = 0; k < 10; k++) spawn_part(lumiX + (bx - lumiX) * k / 10.f, lumiY + (by - lumiY) * k / 10.f, frnd2(), frnd2(), 0, 18, C(0x9af0ff), PT_SPARK, 2, 1);
    int f = botBossT / 24;
    switch (f % 8) {
    case 0: boss_hit(1, PR_SLASH, 1); break;
    case 1: boss_hit(2, -2, 1); break;
    case 2: boss_hit(1, PR_ICE, 0); break;
    case 3: boss_hit(2, PR_FIRE, 0); break;
    case 4: boss_hit(3, PR_LIGHT, 0); break;
    case 5: P.shiftT = imax(P.shiftT, 2); boss_hit(1, PR_SLASH, 1); break;
    case 6: { int keep = timeStopT; timeStopT = imax(timeStopT, 2); boss_hit(1, PR_SLASH, 1); timeStopT = keep; } break;
    case 7: { int keep = P.shieldT; P.shieldT = imax(P.shieldT, 2); boss_hit(1, PR_SLASH, 1); P.shieldT = keep; } break;
    }
    if (B.id == 7 && B.phase == 2 && !B.vuln) { P.nova = 100; boss_damage(14, PR_NOVA); P.nova = 0; }
}

/* called every frame instead of reading the keyboard */
static void bot_drive_inner(void);
static int botKeys[K_N];
static void bot_drive(void) {
    if (dialogActive) { dialogActive = 0; dialog_after(dlgAfter); }
    memcpy(kprev, botKeys, sizeof kprev);
    memset(kdown, 0, sizeof kdown);
    bot_drive_inner();
    memcpy(botKeys, kdown, sizeof kdown);
}
static void bot_drive_inner(void) {
    if (P.dead || hitstop > 0) return;
    if (L.isBoss && L.bossStarted) { bot_boss_assist(); return; }
    if (botS >= botN) {
        bot_mark_visited();
        int goal = 0, id = bot_plan(&goal);
        if (id < 0) {
            if (++botStuck > 3) { bot_stop(); toast("Lumi: \"Hier kom ik niet verder... probeer jij het?\""); }
            return;
        }
        botStuck = 0;
        botN = bot_macro(id, botSeg); botS = 0; botF = 0;
    }
    BotSeg *s = &botSeg[botS];
    for (int k = 0; k < K_N; k++) kdown[k] = (s->mask >> k) & 1;
    botF++;
    int f = s->frames < 0 ? -s->frames : s->frames;
    if (botF >= f || (s->frames < 0 && botF > 2 && bot_settled())) { botS++; botF = 0; }
}

/* explain why no move works (autotest output) */
static void bot_diag(FILE *f) {
    simMute++;
    bot_save(&bsBase);
    BotSeg sg[BOT_MAXSEG];
    fprintf(f, "     at x=%.1f y=%.1f onground=%d inWater=%d dash=%d powers=", P.x, P.y, P.onground, P.inWater, P.dashT);
    for (int k = 0; k < 8; k++) fputc(SD.powers[k] ? '1' + k : '-', f);
    fputc('\n', f);
    for (int id = 0; id < BOT_MACROS; id++) {
        int n = bot_macro(id, sg);
        if (!n) continue;
        bot_load(&bsBase);
        int fr = 0, r = 0;
        for (int s = 0; s < n && !r; s++) {
            int fN = sg[s].frames < 0 ? -sg[s].frames : sg[s].frames;
            for (int i = 0; i < fN; i++) { r = bot_frame(sg[s].mask); fr++; if (r || (sg[s].frames < 0 && i > 2 && bot_settled())) break; }
        }
        fprintf(f, "     move %2d: %s after %3d frames, dx %+6.1f dy %+6.1f settled %d\n", id, r > 0 ? "GOAL" : r < 0 ? "HAZARD" : "ok", fr, P.x - bsBase.P.x, P.y - bsBase.P.y, bot_settled());
    }
    bot_load(&bsBase);
    simMute--;
}

/* ---------- offline playtest of one level (autotest) ---------- */
static int bot_playtest(int *framesOut, float *stuckX, float *stuckY) {
    bot_reset();
    botMode = 1;
    int frames = 0, steps = 0, stuck = 0, done = 0;
    BotSeg sg[BOT_MAXSEG];
    while (steps++ < 900 && frames < 60 * 60 * 20) {
        if (bot_goal()) { done = 1; break; }
        bot_mark_visited();
        int goal = 0, id = bot_plan(&goal);
        if (id < 0) { if (++stuck > 2) break; continue; }
        stuck = 0;
        int n = bot_macro(id, sg);
        simMute++;
        for (int s = 0; s < n; s++) {
            int f = sg[s].frames < 0 ? -sg[s].frames : sg[s].frames, r = 0;
            for (int i = 0; i < f; i++) { r = bot_frame(sg[s].mask); frames++; if (r || (sg[s].frames < 0 && i > 2 && bot_settled())) break; }
            if (r) break;
        }
        simMute--;
    }
    botMode = 0;
    if (bot_goal()) done = 1;
    *framesOut = frames; *stuckX = P.x; *stuckY = P.y;
    return done;
}
