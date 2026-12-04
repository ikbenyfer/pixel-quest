/* Lumi's helper bot.
   A bot that plays a level with the real player physics and controls. It thinks in small
   "moves" (walk, jump, jump+dash, use a power, wait for a platform...), tries them on saved
   copies of the whole game, and searches for a route to the exit with backtracking.
   The same code is used for two things:
     - in the game: after 5 deaths in a level, Lumi can play the level for you;
     - in the autotest: every level is played with only the powers you own at that point. */

typedef struct { int mask, frames; } BotSeg;   /* frames < 0: hold until landed, at most -frames */
#define BB(k) (1 << (k))
#define BSEL(p) BB(K_P1 + (p))
enum { BOT_MAXSEG = 16, BOT_MACROS = 68 };
#define BEDGE (1 << 30)   /* segment flag: stop as soon as we stand at the edge of a drop */

/* everything the simulation can change (particles are cosmetic and handled separately) */
typedef struct {
    Level L; Ent *ents; int entsCap, nents;
    Player P; Proj projs[MAX_PROJ]; Boss B; SaveData SD;
    int pcd[PW_N];
    int timeStopT, lightRevealT, hitstop, flashT, shakeT, state, gframe, hz, wrev;
    int clearRequested, levelCoins, levelShard, levelSecrets, levelFrames, dialogActive, npcTalkCD, bannerT, fadeT, toastT;
    float cpX, cpY, camfx, camfy, lumiX, lumiY, camLook, camGroundY; int camx, camy;
    u32 rng;
    int kd[K_N], kp[K_N];
} BotSnap;

static void bot_save(BotSnap *s) {
    s->L = L;
    if (s->entsCap < nents || !s->ents) { free(s->ents); s->entsCap = imax(nents, 64); s->ents = (Ent *)malloc(sizeof(Ent) * s->entsCap); }
    memcpy(s->ents, ents, sizeof(Ent) * nents); s->nents = nents;
    s->P = P; memcpy(s->projs, projs, sizeof projs); s->B = B; s->SD = SD;
    memcpy(s->pcd, pcd, sizeof pcd);
    s->timeStopT = timeStopT; s->lightRevealT = lightRevealT; s->hitstop = hitstop; s->flashT = flashT; s->shakeT = shakeT;
    s->state = state; s->gframe = gframe; s->hz = PQ_hazard; s->wrev = PQ_worldRev;
    s->clearRequested = clearRequested; s->levelCoins = levelCoins; s->levelShard = levelShard; s->levelSecrets = levelSecrets; s->levelFrames = levelFrames;
    s->dialogActive = dialogActive; s->npcTalkCD = npcTalkCD; s->bannerT = bannerT; s->fadeT = fadeT; s->toastT = toastT;
    s->cpX = cpX; s->cpY = cpY; s->camfx = camfx; s->camfy = camfy; s->camLook = camLook; s->camGroundY = camGroundY; s->lumiX = lumiX; s->lumiY = lumiY; s->camx = camx; s->camy = camy;
    s->rng = rng_s; memcpy(s->kd, kdown, sizeof kdown); memcpy(s->kp, kprev, sizeof kprev);
}
static void bot_load(const BotSnap *s) {
    L = s->L;
    memcpy(ents, s->ents, sizeof(Ent) * s->nents);
    if (nents > s->nents) memset(ents + s->nents, 0, sizeof(Ent) * (nents - s->nents));
    nents = s->nents;
    P = s->P; memcpy(projs, s->projs, sizeof projs); B = s->B; SD = s->SD;
    memcpy(pcd, s->pcd, sizeof pcd);
    timeStopT = s->timeStopT; lightRevealT = s->lightRevealT; hitstop = s->hitstop; flashT = s->flashT; shakeT = s->shakeT;
    state = s->state; gframe = s->gframe; PQ_hazard = s->hz; PQ_worldRev = s->wrev;
    clearRequested = s->clearRequested; levelCoins = s->levelCoins; levelShard = s->levelShard; levelSecrets = s->levelSecrets; levelFrames = s->levelFrames;
    dialogActive = s->dialogActive; npcTalkCD = s->npcTalkCD; bannerT = s->bannerT; fadeT = s->fadeT; toastT = s->toastT;
    cpX = s->cpX; cpY = s->cpY; camfx = s->camfx; camfy = s->camfy; camLook = s->camLook; camGroundY = s->camGroundY; lumiX = s->lumiX; lumiY = s->lumiY; camx = s->camx; camy = s->camy;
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
    case 48: case 49: case 50: case 51: case 52:
        { int k = 3 + (id - 48) * 4; SEG(J | R, k); SEG(J, 26 - k); SEG(0, -100); } break;
    case 53: case 54: case 55:   /* short hop with a little steering */
        { int k = 3 + (id - 53) * 4; SEG(J | R, 6); SEG(R, k); SEG(0, -100); } break;
    /* dash and stop (don't run on into the pit / spikes behind a breakable wall) */
    case 56: if (!has_power(PW_DASH)) return 0; SEG(BSEL(PW_DASH) | R, 1); SEG(D | R, 1); SEG(0, 30); break;
    case 57: if (!has_power(PW_DASH)) return 0; SEG(BSEL(PW_DASH) | R, 1); SEG(J | R, 8); SEG(D | R, 1); SEG(0, 30); break;
    /* walk to the very edge, then jump (+dash) */
    case 58: case 59: if (!has_power(PW_DASH)) return 0;
        SEG(BSEL(PW_DASH) | R, 1); SEG(R | BEDGE, 80); SEG(J | R, id == 58 ? 8 : 16); SEG(D | R, 1); SEG(R, 14); SEG(R, -90); break;
    case 60: SEG(R | BEDGE, 80); SEG(J | R, 24); SEG(R, -90); break;
    case 61: if (!has_power(PW_WIND)) return 0; SEG(R | BEDGE, 80); SEG(J | R, 14); SEG(R, 2); SEG(J | R, 60); SEG(R, -120); break;
    /* shadow form, then a chain of hops across the shadow platforms */
    case 62: case 63: if (!has_power(PW_SHADOW)) return 0;
        SEG(BSEL(PW_SHADOW), 1); SEG(PW, 1);
        for (int k = 0; k < 5; k++) { SEG(J | R, id == 62 ? 10 : 22); SEG(R, id == 62 ? 20 : 12); }
        SEG(0, -90); break;
    /* walk back to a spring a few tiles behind, bounce, steer forward */
    case 64: case 65: SEG(Lf, id == 64 ? 26 : 44); SEG(Lf, 8); SEG(R, 70); SEG(R, -90); break;
    /* light dash and stop (break a void wall without flying into what is behind it) */
    case 66: case 67: if (!has_power(PW_LIGHT) || !has_power(PW_DASH)) return 0;
        SEG(BSEL(PW_LIGHT) | R, 1); if (id == 67) SEG(J | R, 6); SEG(D | R, 1); SEG(0, 30); break;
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
static int bot_at_edge(void) {
    if (!P.onground) return 0;
    int ty = (int)floorf((P.y + P.h + 1) / TS);
    int tx = (int)floorf((P.dir > 0 ? P.x + P.w + 3 : P.x - 3) / TS);
    return solid_for(tx, ty, 0) == 0 && solid_for(tx, ty + 1, 0) == 0;
}
static int bot_run(const BotSeg *sg, int n) {
    for (int s = 0; s < n; s++) {
        int f = sg[s].frames < 0 ? -sg[s].frames : sg[s].frames;
        for (int i = 0; i < f; i++) {
            if ((sg[s].mask & BEDGE) && bot_at_edge()) break;
            int r = bot_frame(sg[s].mask);
            if (r) return r;
            if (sg[s].frames < 0 && i > 2 && bot_settled()) break;
        }
    }
    return 0;
}
static int bot_cell(void) { int tx = (int)((P.x + P.w / 2) / TS), ty = (int)((P.y + P.h - 1) / TS); return (int)(((u32)(clampi(ty, 0, LH - 1) * LW_MAX + clampi(tx, 0, LW_MAX - 1)) * 7u + (u32)PQ_worldRev * 40503u) % (u32)(LW_MAX * LH)); }

/* ---------- search ----------
   Depth-first search with the most promising move first (furthest to the right) and
   backtracking: when a path runs into a dead end, Lumi goes back to the last choice and
   tries the next move. A cell visited 3 times is not entered again, so there are no loops. */
enum { BOT_MAXDEPTH = 700 };
typedef struct {
    BotSnap s;
    signed char alt[BOT_MACROS];
    short nalt, next, move, expanded;
    float x, y;
} BotNode;
static BotNode *bnodes[BOT_MAXDEPTH];
static int bdepth, bfound, bexpand, bmaxdepth, bvisitCap = 3;
static float bhorizon;
static u8 botVisits[LW_MAX * LH];
static int bpath[BOT_MAXDEPTH], bpathN;
static float bpathX[BOT_MAXDEPTH], bpathY[BOT_MAXDEPTH];

static BotNode *bot_node(int d) {
    if (!bnodes[d]) bnodes[d] = (BotNode *)malloc(sizeof(BotNode));
    return bnodes[d];
}
static void bot_search_begin(float horizonX, int maxDepth) {
    memset(botVisits, 0, sizeof botVisits);
    bfound = 0; bexpand = 0; bpathN = 0; bhorizon = horizonX; bmaxdepth = imin(maxDepth, BOT_MAXDEPTH);
    BotNode *n = bot_node(0);
    bot_save(&n->s); n->expanded = 0; n->move = -1; n->x = P.x; n->y = P.y;
    botVisits[bot_cell()]++;
    bdepth = 1;
}
static void bot_expand(BotNode *n) {
    BotSeg sg[BOT_MAXSEG];
    float sc[BOT_MACROS];
    int c0 = -1;
    bot_load(&n->s); c0 = bot_cell();
    n->nalt = 0; n->next = 0; n->expanded = 1; bexpand++;
    for (int id = 0; id < BOT_MACROS; id++) {
        int k = bot_macro(id, sg);
        if (!k) continue;
        bot_load(&n->s);
        int r = bot_run(sg, k);
        if (r < 0) continue;
        float s;
        if (r > 0) s = 1e6f;
        else {
            if (!bot_settled()) continue;
            int c = bot_cell();
            float dx = P.x - n->x;
            if (c == c0 && fabsf(dx) < 3 && fabsf(P.y - n->y) < 3 && id != 13 && id != 16 && id != 18 && id != 19 && id != 29 && id != 32) continue;   /* went nowhere */
            if (botVisits[c] >= bvisitCap) continue;
            s = dx - (P.y - n->y) * 0.15f - id * 0.001f;
        }
        sc[n->nalt] = s; n->alt[n->nalt++] = (signed char)id;
    }
    for (int i = 1; i < n->nalt; i++)   /* sort best first */
        for (int j = i; j > 0 && sc[j] > sc[j - 1]; j--) { float t = sc[j]; sc[j] = sc[j - 1]; sc[j - 1] = t; signed char a = n->alt[j]; n->alt[j] = n->alt[j - 1]; n->alt[j - 1] = a; }
}
/* do some search work; returns 1 = path found, -1 = gave up, 0 = not done yet */
static int bot_search_step(int frameBudget, int expandBudget) {
    BotSeg sg[BOT_MAXSEG];
    int startExp = bexpand;
    while (bexpand - startExp < expandBudget) {
        if (bdepth <= 0) return -1;
        BotNode *n = bnodes[bdepth - 1];
        if (!n->expanded) { bot_expand(n); continue; }
        if (n->next >= n->nalt) { bdepth--; continue; }   /* dead end: back up */
        int id = n->alt[n->next++];
        bot_load(&n->s);
        int k = bot_macro(id, sg);
        int r = bot_run(sg, k);
        if (r < 0) continue;
        if (bdepth >= bmaxdepth) return -1;
        BotNode *c = bot_node(bdepth);
        if (!c) return -1;
        bot_save(&c->s); c->expanded = 0; c->move = id; c->x = P.x; c->y = P.y;
        int cell = bot_cell(); if (botVisits[cell] < 250) botVisits[cell]++;
        bdepth++;
        if (r > 0 || P.x >= bhorizon) {
            bfound = 1; bpathN = 0;
            for (int d = 1; d < bdepth; d++) { bpath[bpathN] = bnodes[d]->move; bpathX[bpathN] = bnodes[d]->x; bpathY[bpathN] = bnodes[d]->y; bpathN++; }
            return 1;
        }
    }
    return 0;
}

/* explain the moves from the current state (autotest output) */
static void bot_diag(FILE *f) {
    static BotSnap base;
    simMute++;
    bot_save(&base);
    BotSeg sg[BOT_MAXSEG];
    fprintf(f, "     at x=%.1f y=%.1f onground=%d inWater=%d powers=", P.x, P.y, P.onground, P.inWater);
    for (int k = 0; k < 8; k++) fputc(SD.powers[k] ? '1' + k : '-', f);
    fputc('\n', f);
    for (int id = 0; id < BOT_MACROS; id++) {
        int n = bot_macro(id, sg);
        if (!n) continue;
        bot_load(&base);
        int r = bot_run(sg, n);
        fprintf(f, "     move %2d: %-6s dx %+7.1f dy %+7.1f settled %d hp %d dead %d hz %d state %d\n", id, r > 0 ? "GOAL" : r < 0 ? "HAZARD" : "ok", P.x - base.P.x, P.y - base.P.y, bot_settled(), P.hp, P.dead, PQ_hazard - base.hz, state);
    }
    bot_load(&base);
    simMute--;
}

/* ---------- live play: Lumi drives Kael ---------- */
enum { BOT_IDLE, BOT_THINK, BOT_EXEC };
static BotSeg botSeg[BOT_MAXSEG];
static int botPhase, botN, botS, botF, botStep, botFails, botBossT, botKeys[K_N];
static int botReplans, botGaveUp; static float botLastDev;   /* diagnostics for the autotest */
static BotSnap botLive;
static Part botParts[MAX_PART];
static void bot_start(void) { botMode = 1; botUsed = 1; SD.flags[11] = 1; botPhase = BOT_IDLE; botFails = 0; botBossT = 0; bvisitCap = 3; botReplans = 0; botGaveUp = 0; botLastDev = 0; toast("Lumi neemt het over! Druk op Esc om zelf verder te spelen."); }
static void bot_stop(void) { botMode = 0; botPhase = BOT_IDLE; memset(kdown, 0, sizeof kdown); }

/* Lumi fights a boss with the eight powers (same rules the real attacks follow) */
static void bot_boss_assist(void) {
    if (!B.active || B.dead) return;
    botBossT++;
    if (botBossT % 24) return;
    float bx = B.x + B.w / 2, by = B.y + B.h / 2;
    for (int k = 0; k < 10; k++) spawn_part(lumiX + (bx - lumiX) * k / 10.f, lumiY + (by - lumiY) * k / 10.f, frnd2(), frnd2(), 0, 18, C(0x9af0ff), PT_SPARK, 2, 1);
    sfx(SFX_LIGHT);
    switch ((botBossT / 24) % 8) {
    case 0: boss_hit(1, PR_SLASH, 1); break;
    case 1: boss_hit(2, -2, 1); break;
    case 2: boss_hit(1, PR_ICE, 0); break;
    case 3: boss_hit(2, PR_FIRE, 0); break;
    case 4: boss_hit(3, PR_LIGHT, 0); break;
    case 5: { int k = P.shiftT; P.shiftT = imax(k, 2); boss_hit(1, PR_SLASH, 1); P.shiftT = k; } break;
    case 6: { int k = timeStopT; timeStopT = imax(k, 2); boss_hit(1, PR_SLASH, 1); timeStopT = k; } break;
    case 7: { int k = P.shieldT; P.shieldT = imax(k, 2); boss_hit(1, PR_SLASH, 1); P.shieldT = k; } break;
    }
    if (B.id == 7 && B.phase == 2 && !B.vuln) { P.nova = 100; boss_damage(14, PR_NOVA); P.nova = 0; }
}

/* returns 1 when the game should run this frame, 0 while Lumi is thinking */
static int bot_drive(void) {
    if (dialogActive) { dialogActive = 0; dialog_after(dlgAfter); }
    memcpy(kprev, botKeys, sizeof kprev);
    memset(kdown, 0, sizeof kdown);
    int run = 1;
    if (P.dead || hitstop > 0) { }
    else if (L.isBoss && L.bossStarted) bot_boss_assist();
    else if (botPhase == BOT_IDLE) {
        memset(kprev, 0, sizeof kprev); memset(botKeys, 0, sizeof botKeys);
        bot_save(&botLive); memcpy(botParts, parts, sizeof parts);
        simMute++;
        /* tier 0/1: look 30 tiles ahead; tier 2: search all the way to the exit */
        if (botFails >= 2) bot_search_begin(1e9f, BOT_MAXDEPTH); else bot_search_begin(P.x + 30 * TS, 90);
        simMute--;
        bot_load(&botLive); memcpy(parts, botParts, sizeof parts);
        botPhase = BOT_THINK; run = 0;
    } else if (botPhase == BOT_THINK) {
        bot_save(&botLive); memcpy(botParts, parts, sizeof parts);
        simMute++;
        int r = bot_search_step(0, 1);
        if (r == 0 && bexpand > (botFails >= 2 ? 2500 : 600)) r = -1;   /* this tier took too long */
        simMute--;
        bot_load(&botLive); memcpy(parts, botParts, sizeof parts);
        run = 0;
        if (r > 0) { botPhase = BOT_EXEC; botStep = 0; botS = botN = 0; botFails = 0; }
        else if (r < 0) {
            /* nothing found within reach: allow revisits and try again, then give up */
            if (++botFails > 2) { botGaveUp = 1; bot_stop(); toast("Lumi: \"Hier kom ik niet verder... probeer jij het?\""); }
            else { botPhase = BOT_IDLE; bvisitCap = 8; }
        }
    }
    /* play the plan frame by frame exactly the way bot_run() simulated it (hitstop frames included) */
    if (botPhase == BOT_EXEC && run && !(L.isBoss && L.bossStarted) && !P.dead) {
        for (;;) {
            if (botS < botN) {
                const BotSeg *s = &botSeg[botS];
                int f = s->frames < 0 ? -s->frames : s->frames;
                if (botF >= f || (s->frames < 0 && botF > 3 && bot_settled()) || ((s->mask & BEDGE) && bot_at_edge())) { botS++; botF = 0; continue; }
                break;
            }
            if (botStep > 0) {   /* check we are where the plan said; otherwise plan again */
                float ex = bpathX[botStep - 1], ey = bpathY[botStep - 1];
                if (fabsf(P.x - ex) > 8 || fabsf(P.y - ey) > 8) { botReplans++; botLastDev = fabsf(P.x - ex) + fabsf(P.y - ey); botPhase = BOT_IDLE; bvisitCap = 3; goto done; }
            }
            if (botStep >= bpathN) { botPhase = BOT_IDLE; bvisitCap = 3; goto done; }
            botN = bot_macro(bpath[botStep++], botSeg); botS = 0; botF = 0;
        }
        for (int k = 0; k < K_N; k++) kdown[k] = (botSeg[botS].mask >> k) & 1;
        botF++;
    }
done:
    memcpy(botKeys, kdown, sizeof kdown);
    return run;
}

/* ---------- offline playtest of one level (autotest) ---------- */
static int bot_playtest(int *movesOut, int *expandsOut, float *stuckX, float *stuckY) {
    botMode = 1;
    simMute++;
    static BotSnap start;
    bot_save(&start);
    int r = 0, total = 0;
    float bestX = P.x, bestY = P.y;
    for (int tier = 0; tier < 2 && r <= 0; tier++) {
        bot_load(&start);
        bvisitCap = tier == 0 ? 3 : 8;
        bot_search_begin(1e9f, BOT_MAXDEPTH);
        r = 0;
        while (!r && bexpand < 1500) {
            r = bot_search_step(0, 50);
            for (int d = 0; d < bdepth; d++) if (bnodes[d]->x > bestX) { bestX = bnodes[d]->x; bestY = bnodes[d]->y; }
        }
        total += bexpand;
    }
    bexpand = total;
    if (r > 0) {
        /* replay the found path from the start to be sure it really works */
        bot_load(&bnodes[0]->s);
        BotSeg sg[BOT_MAXSEG];
        int ok = 1;
        for (int i = 0; i < bpathN && ok; i++) { int n = bot_macro(bpath[i], sg); int q = bot_run(sg, n); if (q < 0) ok = 0; if (q > 0) break; }
        if (!bot_goal()) ok = 0;
        r = ok ? 1 : -1;
    } else if (bdepth > 0) bot_load(&bnodes[0]->s);
    simMute--;
    botMode = 0;
    *movesOut = bpathN; *expandsOut = bexpand; *stuckX = bestX; *stuckY = bestY;
    return r > 0;
}
