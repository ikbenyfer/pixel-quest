/* "Samen spelen": online co-op, separate from the story mode.
   - one player makes a room (4-letter code), the other joins with that code
   - only games with the same build number can play together (same levels, same rules)
   - 32 co-op levels (8 worlds x 4) with the normal powers, and puzzles for two:
     pressure plates that open gates or make bridges appear while someone stands on them
   - the level is done when BOTH players stand at the exit */


typedef struct { int magic; u8 done[8][4]; int best[8][4]; } CoopSave;
static CoopSave CS;
static char coopPath[512];
static void coop_save_write(void) { if (!testMode) { CS.magic = 0x5051434f; blob_write(coopPath, &CS, sizeof CS); } }
static void coop_save_read(void) { CoopSave t; if (blob_read(coopPath, &t, sizeof t) && t.magic == 0x5051434f) CS = t; }
static int coop_unlocked(int w, int l) {
    if (w == 0 && l == 0) return 1;
    if (CS.done[w][l]) return 1;
    if (l > 0) return CS.done[w][l - 1];
    return CS.done[w - 1][3];
}

/* ---------- state ---------- */
enum { CO_MENU, CO_HOSTWAIT, CO_TYPE, CO_JOINWAIT, CO_SELECT };
static int coopStep, coopSel, coopHost, coopW, coopL, coopPeerBuild, coopPeerSeen, coopPeerAlive;
static char coopCode[8], coopTyped[8], coopMsg[96];
static int coopKeyEnter, coopKeyEsc; static char coopPick = 'A';
static NetConn coopNet;
static SaveData coopSDBackup;
static int coopInLevel, coopTeleCD, coopPauseSel, coopSendT, coopHelloT;
static Uint32 coopLastHeard;

/* the partner as last reported */
typedef struct {
    int lvl, dir, anim, flags, hp, dashMode, dashT, attackT;
    float x, y, vx, vy, dx, dy;   /* dx,dy: drawn position (smoothed) */
} Peer;
static Peer PR;
enum { PF_DEAD = 1, PF_EXIT = 2, PF_SHIFT = 4, PF_GROUND = 8 };

#pragma pack(push, 1)
typedef struct { u8 type; int build; u8 host, lvl, inLevel; } MsgHello;
typedef struct { u8 type, lvl; float x, y; short vx, vy; signed char dir; u8 anim, flags, hp, dashMode, dashT, attackT; } MsgState;
typedef struct { u8 type, lvl; short a, b; } MsgEvt;
#pragma pack(pop)

/* on the wire numbers are little endian, so the Xbox 360 (big endian) can play with a PC or the website */
#include <stddef.h>
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
static void sw32(u8 *b) { u8 t = b[0]; b[0] = b[3]; b[3] = t; t = b[1]; b[1] = b[2]; b[2] = t; }
static void sw16(u8 *b) { u8 t = b[0]; b[0] = b[1]; b[1] = t; }
#else
static void sw32(u8 *b) { (void)b; }
static void sw16(u8 *b) { (void)b; }
#endif
static void wire_hello(MsgHello *m) { sw32((u8 *)m + offsetof(MsgHello, build)); }
static void wire_state(MsgState *m) { u8 *b = (u8 *)m; sw32(b + offsetof(MsgState, x)); sw32(b + offsetof(MsgState, y)); sw16(b + offsetof(MsgState, vx)); sw16(b + offsetof(MsgState, vy)); }
static void wire_evt(MsgEvt *m) { u8 *b = (u8 *)m; sw16(b + offsetof(MsgEvt, a)); sw16(b + offsetof(MsgEvt, b)); }

static int coop_lvl_id(void) { return coopInLevel ? L.world * 4 + L.idx : 255; }
static int coop_peer_here(void) { return coopPeerAlive && PR.lvl == coop_lvl_id() && coopInLevel; }

/* ---------- sending ---------- */
static void coop_send_evt(u8 type, int a, int b) {
    if (!coopMode) return;
    MsgEvt m = {type, (u8)coop_lvl_id(), (short)a, (short)b};
    wire_evt(&m);
    net_publish(&coopNet, &m, sizeof m);
}
static void coop_evt_break(int tx, int ty) { coop_send_evt('B', tx, ty); }
static void coop_evt_doors(int x0, int x1) { coop_send_evt('D', x0, x1); }
static void coop_evt_kill(int idx) { coop_send_evt('K', idx, 0); }
static void coop_send_hello(void) {
    MsgHello m = {'H', PQ_BUILD, (u8)coopHost, (u8)coop_lvl_id(), (u8)coopInLevel};
    wire_hello(&m);
    net_publish(&coopNet, &m, sizeof m);
}
static void coop_send_state(void) {
    MsgState m;
    memset(&m, 0, sizeof m);
    m.type = 'S'; m.lvl = (u8)coop_lvl_id(); m.x = P.x; m.y = P.y;
    m.vx = (short)(P.vx * 100); m.vy = (short)(P.vy * 100); m.dir = (signed char)P.dir; m.anim = (u8)P.anim;
    m.flags = (u8)((P.dead ? PF_DEAD : 0) | (coopAtExitNow ? PF_EXIT : 0) | (P.shiftT > 0 ? PF_SHIFT : 0) | (P.onground ? PF_GROUND : 0));
    m.hp = (u8)imax(0, P.hp); m.dashMode = (u8)P.dashMode; m.dashT = (u8)imax(0, P.dashT); m.attackT = (u8)imax(0, P.attackT);
    wire_state(&m);
    net_publish(&coopNet, &m, sizeof m);
}

/* ---------- receiving ---------- */
static void coop_start_level(int w, int l);
static void coop_on_msg(const u8 *d, int n) {
    if (n < 1) return;
    coopLastHeard = SDL_GetTicks();
    switch (d[0]) {
    case 'H': {
        if (n < (int)sizeof(MsgHello)) return;
        MsgHello m; memcpy(&m, d, sizeof m); wire_hello(&m);
        coopPeerBuild = m.build; coopPeerSeen = 1;
        if (m.build != PQ_BUILD) return;
        if (!coopPeerAlive) { coopPeerAlive = 1; sfx(SFX_SECRET); toast("Je maatje is er!"); }
        PR.lvl = m.inLevel ? m.lvl : 255;
        break; }
    case 'S': {
        if (n < (int)sizeof(MsgState) || coopPeerBuild != PQ_BUILD) return;
        MsgState m; memcpy(&m, d, sizeof m); wire_state(&m);
        int jump = PR.lvl != m.lvl || fabsf(PR.x - m.x) > 160 || fabsf(PR.y - m.y) > 160;
        PR.lvl = m.lvl; PR.x = m.x; PR.y = m.y; PR.vx = m.vx / 100.f; PR.vy = m.vy / 100.f;
        PR.dir = m.dir; PR.anim = m.anim; PR.flags = m.flags; PR.hp = m.hp; PR.dashMode = m.dashMode; PR.dashT = m.dashT; PR.attackT = m.attackT;
        if (jump) { PR.dx = PR.x; PR.dy = PR.y; }
        coopPeerAlive = 1;
        break; }
    case 'B': case 'D': case 'K': {
        if (n < (int)sizeof(MsgEvt) || !coopInLevel) return;
        MsgEvt m; memcpy(&m, d, sizeof m); wire_evt(&m);
        if (m.lvl != coop_lvl_id()) return;
        netApplying = 1;
        if (m.type == 'B') { if (tile_at(m.a, m.b) == T_BREAK || tile_at(m.a, m.b) == T_BURN || tile_at(m.a, m.b) == T_VOID) break_tile(m.a, m.b); }
        else if (m.type == 'D') open_doors(m.a, m.b);
        else if (m.a >= 0 && m.a < nents && ents[m.a].alive && ents[m.a].type == E_ENEMY) enemy_kill(&ents[m.a]);
        netApplying = 0;
        break; }
    case 'L': /* host starts a level */
        if (n >= 3 && !coopHost && d[1] < 8 && d[2] < 4) coop_start_level(d[1], d[2]);
        break;
    case 'C': /* host: we both reached the exit */
        if (n >= 3 && !coopHost && coopInLevel && d[1] == L.world && d[2] == L.idx && state == ST_PLAY) { clearRequested = 1; level_clear(); }
        break;
    case 'M': /* host went back to the level list */
        if (!coopHost && coopInLevel) { coopInLevel = 0; state = ST_COOP; coopStep = CO_SELECT; music_play(TR_MAP); toast("De host kiest een nieuw level."); }
        break;
    case 'U': /* progress from the host, so both see the same unlocked levels */
        if (n >= 3 && !coopHost && d[1] < 8 && d[2] < 4) { CS.done[d[1]][d[2]] = 1; coop_save_write(); }
        break;
    case 'Q':
        coopPeerAlive = 0; toast("Je maatje is vertrokken.");
        break;
    }
}

/* ---------- connection ---------- */
static void coop_topics(char *sub, char *pub, int n) {
    snprintf(sub, n, "pixelquest-coop/%s/%s", coopCode, coopHost ? "to-host" : "to-guest");
    snprintf(pub, n, "pixelquest-coop/%s/%s", coopCode, coopHost ? "to-guest" : "to-host");
}
static void coop_connect(void) {
    char sub[64], pub[64];
    coop_topics(sub, pub, 64);
    coopPeerAlive = 0; coopPeerSeen = 0; coopPeerBuild = 0; coopHelloT = 0;
    PR.lvl = 255;
    net_open(&coopNet, sub, pub, coop_on_msg);
    coopLastHeard = SDL_GetTicks();
}
static void coop_enter_mode(void) {
    if (coopMode) return;
    coopSDBackup = SD;
    coopMode = 1;
}
static void coop_leave(void) {
    if (coopNet.st == NC_READY) { u8 q = 'Q'; net_publish(&coopNet, &q, 1); }
    net_close(&coopNet);
    if (coopMode) { SD = coopSDBackup; coopMode = 0; }
    coopInLevel = 0; coopPeerAlive = 0;
    memset(coopOpen, 0, sizeof coopOpen);
    state = ST_TITLE; menuSel = 0; music_play(TR_TITLE);
}
static void coop_start_level(int w, int l) {
    if (coopHost) { u8 m[3] = {'L', (u8)w, (u8)l}; net_publish(&coopNet, m, 3); }
    /* the co-op profile: every power up to and including this world */
    memset(&SD, 0, sizeof SD);
    SD.magic = 0x50514538; SD.version = 1; SD.maxhp = 5; SD.cpW = -1; SD.seenIntro = 1;
    for (int k = 0; k < 8; k++) SD.powers[k] = k <= w;
    SD.sel = w; for (int k = 0; k < 8; k++) SD.flags[10] |= (u8)(1 << k);   /* no combo pop-ups */
    coopW = w; coopL = l;
    coopInLevel = 1;
    load_level(w, l, -1);
    P.sel = w;
    bannerT = 150;
    PR.lvl = 255;
}
/* called every frame from update() */
static void coop_pump(void) {
    if (coopNet.st == NC_OFF) return;
    net_pump(&coopNet);
    if (coopNet.st != NC_READY) return;
    if (SDL_GetTicks() - (Uint32)coopHelloT >= 1000) { coopHelloT = (int)SDL_GetTicks(); coop_send_hello(); }
    if (coopPeerAlive && SDL_GetTicks() - coopLastHeard > 12000) { coopPeerAlive = 0; toast("Geen contact met je maatje..."); }
    if (coopInLevel && (state == ST_PLAY || state == ST_PAUSE || state == ST_CLEAR) && ++coopSendT >= 3) { coopSendT = 0; coop_send_state(); }
    /* smooth the partner's drawn position */
    PR.dx += (PR.x + PR.vx * 2 - PR.dx) * 0.4f; PR.dy += (PR.y + PR.vy * 2 - PR.dy) * 0.4f;
}

/* ---------- in the level ---------- */
static int coop_partner_over(float x, float y, float w, float h) {
    if (!coop_peer_here() || (PR.flags & PF_DEAD)) return 0;
    return PR.x < x + w && PR.x + 10 > x && PR.y < y + h && PR.y + 20 > y;
}
/* before objects update: reset plate state; after: keep a gate open while you are inside it */
static void coop_frame_begin(void) {
    memset(coopOpen, 0, sizeof coopOpen);
    if (coopAssume) memset(coopOpen, 1, sizeof coopOpen);
    coopAtExitNow = 0;
}
static void coop_frame_end(void) {
    int x0 = (int)(P.x / TS), x1 = (int)((P.x + P.w - 0.01f) / TS), y0 = (int)(P.y / TS), y1 = (int)((P.y + P.h - 0.01f) / TS);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
        if (tile_at(x, y) == T_DOOR) { int a = L.aux[y * LW_MAX + x]; if (a >= 100 && a < 200) coopOpen[a - 100] = 1; }
    if (!coopMode || !coopInLevel) return;
    if (coopTeleCD > 0) coopTeleCD--;
    /* T: jump to your partner (handy when one of you is far behind) */
    if (PRESSED(K_TELE) && coopTeleCD == 0 && coop_peer_here() && (PR.flags & PF_GROUND) && !(PR.flags & PF_DEAD) && !P.dead) {
        burst(P.x + 5, P.y + 10, 16, C(0x9af0ff), 2.5f, PT_SPARK, 1);
        P.x = PR.x; P.y = PR.y; P.vx = P.vy = 0; P.safeX = P.x; P.safeY = P.y;
        burst(P.x + 5, P.y + 10, 16, C(0x9af0ff), 2.5f, PT_SPARK, 1); sfx(SFX_LIGHT);
        coopTeleCD = 180;
    }
    /* level done when both stand at the exit; the host decides */
    if (coopAtExitNow && !clearRequested && state == ST_PLAY) {
        int peerOk = !coopPeerAlive || (coop_peer_here() && (PR.flags & PF_EXIT));
        if (coopHost && peerOk) {
            u8 m[3] = {'C', (u8)L.world, (u8)L.idx}; net_publish(&coopNet, m, 3);
            clearRequested = 1; level_clear();
        } else if (!coopHost && !coopPeerAlive) { clearRequested = 1; level_clear(); }
    }
}
static void coop_after_clear(void) {
    CS.done[L.world][L.idx] = 1;
    if (!CS.best[L.world][L.idx] || levelFrames < CS.best[L.world][L.idx]) CS.best[L.world][L.idx] = levelFrames;
    coop_save_write();
    if (coopHost) { u8 m[3] = {'U', (u8)L.world, (u8)L.idx}; net_publish(&coopNet, m, 3); }
    coopInLevel = 0;
    state = ST_COOP; coopStep = CO_SELECT;
    /* move the cursor to the next level */
    if (coopHost) { if (L.idx < 3) { coopW = L.world; coopL = L.idx + 1; } else if (L.world < 7) { coopW = L.world + 1; coopL = 0; } }
    music_play(TR_MAP);
}

/* ---------- drawing ---------- */
static void coop_draw_partner(void) {
    if (!coop_peer_here() || (PR.flags & PF_DEAD)) return;
    int x = (int)PR.dx - 3 - camx, y = (int)(PR.dy + 20) - 24 - camy;
    int anim = clampi(PR.anim, 0, KA_N - 1), flip = PR.dir < 0;
    if (x < -40 || x > SW + 40 || y < -40 || y > SH + 40) return;
    const Sprite *s = &kael[anim];
    if (PR.flags & PF_SHIFT) blit_ex(s, x, y, flip, 120, 2, C(0x6a3aa6), 0.6f);
    else blit_ex(s, x, y, flip, 255, 2, C(0x4a9aff), 0.45f);
    if (PR.dashT > 0) for (int k = 1; k <= 2; k++) blit_ex(s, x - PR.dir * k * 7, y, flip, 70 - k * 25, 1, C(0x6ab0ff), 0);
    if (PR.attackT > 0) { int ax = PR.dir > 0 ? x + 14 : x - 12; rect_add(ax, y + 8, 14, 3, WITHA(C(0xd8f0ff), 140)); }
    draw_text_c(x + 8, y - 9, "Maatje", C(0x9ac8ff));
    add_light(PR.dx + 5, PR.dy + 10, 60, 0.8f);
}
static void coop_hud(void) {
    char s[96];
    int on = coopPeerAlive;
    snprintf(s, sizeof s, "Samen: %s", !on ? "maatje offline" : coop_peer_here() ? "maatje hier" : "maatje laadt...");
    draw_text_sh(6, 30, s, on ? C(0x9ac8ff) : C(0xe8707a));
    if (coopAtExitNow && coopPeerAlive && !(coop_peer_here() && (PR.flags & PF_EXIT))) draw_text_c(SW / 2, 40, "Wacht bij de uitgang op je maatje...", C(0xfff0a0));
    /* arrow towards the partner when off screen */
    if (coop_peer_here() && !(PR.flags & PF_DEAD)) {
        int px = (int)PR.dx + 5 - camx, py = (int)PR.dy + 10 - camy;
        if (px < 0 || px > SW || py < 0 || py > SH) {
            int ax = clampi(px, 8, SW - 8), ay = clampi(py, 50, SH - 30);
            circf(ax, ay, 4, C(0x4a9aff)); circf(ax, ay, 2, C(0xd8f0ff));
            draw_text_c(ax, ay + 6, "[T]", C(0x9ac8ff));
        }
    }
}

/* ---------- pause menu in co-op ---------- */
static const char *COOP_PAUSE[3] = {"Verder spelen", "Terug naar levelkeuze", "Stoppen met samen spelen"};
static void coop_pause_update(void) {
    menu_nav(&coopPauseSel, 3);
    if (PRESSED(K_PAUSE) || (PRESSED(K_BACK) && !PRESSED(K_CONFIRM))) { state = ST_PLAY; return; }
    if (!PRESSED(K_CONFIRM)) return;
    sfx(SFX_SELECT);
    if (coopPauseSel == 0) state = ST_PLAY;
    else if (coopPauseSel == 1) {
        if (coopHost) { u8 m = 'M'; net_publish(&coopNet, &m, 1); }
        coopInLevel = 0; state = ST_COOP; coopStep = CO_SELECT; music_play(TR_MAP);
    } else coop_leave();
}
static void coop_pause_draw(void) {
    dim_screen(140);
    panel(SW / 2 - 100, 50, 200, 80, C(0x161028), C(0x4a9aff), C(0x9ac8ff));
    draw_text_c(SW / 2, 58, "PAUZE (het spel loopt door voor je maatje)", C(0xfff0c0));
    for (int i = 0; i < 3; i++) draw_text_c(SW / 2, 78 + i * 14, COOP_PAUSE[i], i == coopPauseSel ? C(0xfff0a0) : C(0xd8d0f0));
    if (!coopHost && coopPauseSel == 1) draw_text_c(SW / 2, 136, "(alleen de host kiest het level)", C(0x9a90b8));
}

/* ---------- autotest helpers ---------- */
static int netTestA, netTestB;
static void net_test_a(const u8 *d, int n) { if (n >= (int)sizeof(MsgHello) && d[0] == 'H') netTestA = 1; }
static void net_test_b(const u8 *d, int n) { if (n >= (int)sizeof(MsgHello) && d[0] == 'H') netTestB = 1; }

/* ---------- lobby ---------- */
static void coop_open_lobby(void) {
    state = ST_COOP; coopStep = CO_MENU; coopSel = 0; coopMsg[0] = 0;
    coop_save_read();
    music_play(TR_MAP);
}
static void coop_key(int sc) {   /* typing the room code */
    if (coopStep != CO_TYPE) return;
    int n = (int)strlen(coopTyped);
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z && n < 4) { coopTyped[n] = (char)('A' + sc - SDL_SCANCODE_A); coopTyped[n + 1] = 0; sfx(SFX_MOVE); }
    if (sc == SDL_SCANCODE_BACKSPACE && n > 0) coopTyped[n - 1] = 0;
    if ((sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) && n == 4) coopKeyEnter = 1;
    if (sc == SDL_SCANCODE_ESCAPE) coopKeyEsc = 1;
}
static void coop_lobby_update(void) {
    int back = coopStep == CO_TYPE ? coopKeyEsc : (PRESSED(K_PAUSE) || (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)));
    int typedEnter = coopKeyEnter;
    coopKeyEnter = coopKeyEsc = 0;
    switch (coopStep) {
    case CO_MENU:
        menu_nav(&coopSel, 3);
        if (back) { state = ST_TITLE; menuSel = 0; music_play(TR_TITLE); return; }
        if (PRESSED(K_CONFIRM)) {
            sfx(SFX_SELECT);
            if (coopSel == 0) {
                static const char L4[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";
                for (int i = 0; i < 4; i++) coopCode[i] = L4[rnd() % 24];
                coopCode[4] = 0; coopHost = 1; coopW = 0; coopL = 0;
                coop_enter_mode(); coop_connect(); coopStep = CO_HOSTWAIT;
            } else if (coopSel == 1) { coopTyped[0] = 0; coopKeyEnter = 0; coopStep = CO_TYPE; }
            else { state = ST_TITLE; menuSel = 0; music_play(TR_TITLE); }
        }
        break;
    case CO_TYPE: {
        if (GPRESSED(K_BACK) && !coopTyped[0]) back = 1;
        if (back) { coopStep = CO_MENU; return; }
        int n = (int)strlen(coopTyped);
        if (GPRESSED(K_UP) || GPRESSED(K_DOWN)) {
            static const char L4[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";
            int cur = 0; for (int i = 0; i < 24; i++) if (L4[i] == coopPick) cur = i;
            cur = (cur + (GPRESSED(K_UP) ? 23 : 1)) % 24; coopPick = L4[cur]; sfx(SFX_MOVE);
        }
        if (!coopPick) coopPick = 'A';
        if ((GPRESSED(K_RIGHT) || GPRESSED(K_CONFIRM)) && n < 4) { coopTyped[n] = coopPick; coopTyped[n + 1] = 0; sfx(SFX_SELECT); }
        else if (GPRESSED(K_CONFIRM) && n == 4) typedEnter = 1;
        else if ((GPRESSED(K_LEFT) || GPRESSED(K_BACK)) && n > 0) { coopTyped[n - 1] = 0; sfx(SFX_MOVE); }
        }
        if (typedEnter && strlen(coopTyped) == 4) {
            memcpy(coopCode, coopTyped, 5); coopHost = 0;
            coop_enter_mode(); coop_connect(); coopStep = CO_JOINWAIT; sfx(SFX_SELECT);
        }
        break;
    case CO_HOSTWAIT: case CO_JOINWAIT:
        if (back) { coop_leave(); coop_open_lobby(); return; }
        if (coopPeerAlive) { coopStep = CO_SELECT; coop_send_hello(); }
        break;
    case CO_SELECT:
        if (back) { coop_leave(); coop_open_lobby(); return; }
        if (coopHost) {
            if (PRESSED(K_LEFT) && coopL > 0) { coopL--; sfx(SFX_MOVE); }
            if (PRESSED(K_RIGHT) && coopL < 3 && coop_unlocked(coopW, coopL + 1)) { coopL++; sfx(SFX_MOVE); }
            if (PRESSED(K_UP) && coopW > 0) { coopW--; coopL = 0; sfx(SFX_MOVE); }
            if (PRESSED(K_DOWN) && coopW < 7 && coop_unlocked(coopW + 1, 0)) { coopW++; coopL = 0; sfx(SFX_MOVE); }
            if (PRESSED(K_CONFIRM) && coop_unlocked(coopW, coopL)) {
                if (!coopPeerAlive) { sfx(SFX_CLANK); toast("Wacht tot je maatje er is."); }
                else { sfx(SFX_SELECT); coop_start_level(coopW, coopL); }
            }
        }
        break;
    }
    if (coopNet.st == NC_ERROR && coopStep != CO_MENU && coopStep != CO_TYPE) snprintf(coopMsg, sizeof coopMsg, "%s", coopNet.err);
}
static void coop_lobby_draw(void) {
    draw_title(); dim_screen(190);
    panel(20, 10, SW - 40, SH - 20, C(0x161028), C(0x4a9aff), C(0xd8f0ff));
    draw_text_big_c(SW / 2, 18, "SAMEN SPELEN", C(0x9ac8ff), C(0x0a1430), 2);
    char s[128];
    switch (coopStep) {
    case CO_MENU: {
        static const char *it[3] = {"Spel maken (jij bent de host)", "Meedoen met een code", "Terug"};
        for (int i = 0; i < 3; i++) draw_text_c(SW / 2, 64 + i * 16, it[i], i == coopSel ? C(0xfff0a0) : C(0xe0d8f8));
        draw_text_c(SW / 2, 126, "32 nieuwe levels voor twee spelers, met dezelfde krachten.", C(0xb8b0d0));
        draw_text_c(SW / 2, 138, "Drukplaten openen poorten en bruggen - help elkaar erdoor!", C(0xb8b0d0));
        draw_text_c(SW / 2, 150, "Website en Windows-app kunnen samen spelen bij dezelfde build.", C(0x8a80a8));
        snprintf(s, sizeof s, "Jouw versie: %s build %d", PQ_VERSION, PQ_BUILD); draw_text_c(SW / 2, 170, s, C(0x8a80a8));
        break; }
    case CO_TYPE:
        draw_text_c(SW / 2, 60, "Typ de code van je maatje:", C(0xe0d8f8));
        for (int i = 0; i < 4; i++) {
            int bx = SW / 2 - 44 + i * 22;
            panel(bx, 78, 18, 22, C(0x221a3a), C(0x6a5a9a), C(0x9a8ac8));
            if (coopTyped[i]) { char c[2] = {coopTyped[i], 0}; draw_text_big_c(bx + 9, 82, c, C(0xfff0a0), C(0x1a0a2a), 2); }
            else if (i == (int)strlen(coopTyped)) {
                char c[2] = {coopPick, 0};
                draw_text_big_c(bx + 9, 82, c, (gframe / 15) % 2 ? C(0x8a80a8) : C(0x5a5070), C(0x1a0a2a), 2);
                if ((gframe / 20) % 2) rectf(bx + 5, 98, 8, 2, C(0xfff0a0));
            }
        }
        draw_text_c(SW / 2, 104, "Controller / scherm: omhoog/omlaag = letter, rechts of A = volgende", C(0x8a80a8));
        draw_text_c(SW / 2, 118, "[Enter] of A verbinden   [Backspace] wissen   [Esc] terug", C(0x9a90b8));
        break;
    case CO_HOSTWAIT: case CO_JOINWAIT:
        if (coopStep == CO_HOSTWAIT) {
            draw_text_c(SW / 2, 54, "Geef deze code aan je maatje:", C(0xe0d8f8));
            draw_text_big_c(SW / 2, 68, coopCode, C(0xfff0a0), C(0x1a0a2a), 4);
        } else { snprintf(s, sizeof s, "Code %s", coopCode); draw_text_big_c(SW / 2, 64, s, C(0xfff0a0), C(0x1a0a2a), 2); }
        {
            const char *st = coopNet.st == NC_READY ? (coopStep == CO_HOSTWAIT ? "Verbonden. Wachten op je maatje..." : "Verbonden. Zoeken naar de host...")
                           : coopNet.st == NC_ERROR ? coopMsg : "Verbinden met de server...";
            draw_text_c(SW / 2, 112, st, coopNet.st == NC_ERROR ? C(0xe8707a) : C(0xb8b0d0));
        }
        if (coopPeerSeen && coopPeerBuild != PQ_BUILD) {
            snprintf(s, sizeof s, "Je maatje heeft build %d, jij build %d.", coopPeerBuild, PQ_BUILD); draw_text_c(SW / 2, 130, s, C(0xe8707a));
            draw_text_c(SW / 2, 142, "Werk allebei bij naar de nieuwste versie om samen te spelen.", C(0xe8707a));
        }
        draw_text_c(SW / 2, SH - 26, "[Esc] annuleren", C(0x9a90b8));
        break;
    case CO_SELECT: {
        snprintf(s, sizeof s, "Kamer %s  -  %s  -  %s", coopCode, coopHost ? "jij bent host" : "de host kiest", coopPeerAlive ? "maatje online" : "maatje offline");
        draw_text_c(SW / 2, 38, s, coopPeerAlive ? C(0x9ac8ff) : C(0xe8707a));
        for (int w = 0; w < 8; w++) {
            int y = 52 + w * 17, open = coop_unlocked(w, 0);
            snprintf(s, sizeof s, "%d %s", w + 1, WP[w].name);
            draw_text_sh(30, y + 2, s, open ? POWER_COL[w] : C(0x5a5070));
            for (int l = 0; l < 4; l++) {
                int bx = 160 + l * 50, sel = coopHost && w == coopW && l == coopL, un = coop_unlocked(w, l);
                panel(bx, y, 46, 14, sel ? C(0x3a2a5a) : C(0x1e1632), sel ? C(0xfff0a0) : C(0x4a3a6a), C(0x6a5a8a));
                snprintf(s, sizeof s, "%d-%d%s", w + 1, l + 1, CS.done[w][l] ? " *" : "");
                draw_text_c(bx + 23, y + 3, s, un ? (CS.done[w][l] ? C(0x8af07a) : C(0xe0d8f8)) : C(0x5a5070));
            }
        }
        if (coopHost) { snprintf(s, sizeof s, "%s  -  [Enter] starten", COOP_NAMES[coopW][coopL]); draw_text_c(SW / 2, SH - 26, s, C(0xfff6e0)); }
        else draw_text_c(SW / 2, SH - 26, "Wacht tot de host een level kiest...", C(0xfff6e0));
        break; }
    }
    if (toastT > 0) { toastT--; int w = imin(SW - 20, text_w(toastMsg) + 16); panel(SW / 2 - w / 2, SH - 46, w, 18, C(0x221a3a), C(0x4a9aff), C(0xffffff)); draw_text_c(SW / 2, SH - 41, toastMsg, C(0xfff0c0)); }
}
