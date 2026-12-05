/* Pixel Quest: The Eight Powers — main loop, state machine, saving, autotest
   Single translation unit build:  gcc main.c -lSDL2 -lm */
#include "common.h"
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
static int PQ_saveFlash;
static void on_player_respawn(void);
static void boss_melee(float x, float y, float w, float h, int id);
static int boss_proj(Proj *p);
static void boss_draw(void);
static void boss_draw_proj(Proj *p, int x, int y);
static void boss_draw_bar(void);
static void boss_update(void);
#include "gfx.c"
#include "audio.c"
#include "art.c"
#include "level.c"
#include "game.c"
#include "boss.c"
#include "story.c"
#include "ui.c"
#include "touch.c"

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static char savePath[512], setPath[512];
static int running = 1, testMode = 0;
static int seenStart[8][5], bossIntroSeen[8];
static int powerT, clearT, fadeT, confirmKind, confirmSel;
static int keepDeaths, botAskAt = 5, botAskSel;
static char timesPath[512];
static int blob_write(const char *path, const void *d, int n);
static int blob_read(const char *path, void *d, int n);
static int lastRank = -1, lastPB, timesPage;
static void fmt_time(char *o, int n, int frames) {
    int cs = (frames % 60) * 100 / 60, s = frames / 60;
    if (s >= 3600) snprintf(o, n, "%d:%02d:%02d.%02d", s / 3600, (s / 60) % 60, s % 60, cs);
    else snprintf(o, n, "%d:%02d.%02d", s / 60, s % 60, cs);
}
static int times_insert(int *t, int frames) {   /* returns rank 0..4, or -1 */
    int r = 0;
    while (r < 5 && t[r] && t[r] <= frames) r++;
    if (r >= 5) return -1;
    for (int k = 4; k > r; k--) t[k] = t[k - 1];
    t[r] = frames;
    return r;
}
static void times_write(void) { if (!testMode) { TM.magic = 0x50515452; blob_write(timesPath, &TM, sizeof TM); } }
static void times_read(void) { Times t; if (blob_read(timesPath, &t, sizeof t) && t.magic == 0x50515452) TM = t; }

/* ---------- save / settings ---------- */
/* Desktop: files in the user's app-data folder. Web: the browser's localStorage. */
#ifdef __EMSCRIPTEN__
EM_JS(void, js_save, (const char *key, const void *data, int n), {
    var s = ''; for (var i = 0; i < n; i++) s += ('0' + HEAPU8[data + i].toString(16)).slice(-2);
    try { localStorage.setItem(UTF8ToString(key), s); } catch (e) {}
});
EM_JS(int, js_load, (const char *key, void *data, int n), {
    var s = null; try { s = localStorage.getItem(UTF8ToString(key)); } catch (e) {}
    if (!s || s.length != n * 2) return 0;
    for (var i = 0; i < n; i++) HEAPU8[data + i] = parseInt(s.substr(i * 2, 2), 16);
    return 1;
});
EM_JS(void, js_remove, (const char *key), { try { localStorage.removeItem(UTF8ToString(key)); } catch (e) {} });
EM_JS(void, js_touch_init, (int *mask), { Module.pqTouch = mask; if (Module.pqTouchReady) Module.pqTouchReady(); });
static int blob_write(const char *path, const void *d, int n) { js_save(path, d, n); return 1; }
static int blob_read(const char *path, void *d, int n) { return js_load(path, d, n); }
static void blob_remove(const char *path) { js_remove(path); }
#else
static int blob_write(const char *path, const void *d, int n) { FILE *f = fopen(path, "wb"); if (!f) return 0; int ok = fwrite(d, n, 1, f) == 1; fclose(f); return ok; }
static int blob_read(const char *path, void *d, int n) { FILE *f = fopen(path, "rb"); if (!f) return 0; int ok = fread(d, n, 1, f) == 1; fclose(f); return ok; }
static void blob_remove(const char *path) { remove(path); }
#endif
static void save_write(void) {
    if (testMode || simMute || coopMode) return;
    SD.magic = 0x50514538; SD.version = 1;
    if (blob_write(savePath, &SD, sizeof SD)) PQ_saveFlash = 90;
}
static int save_read(SaveData *d) {
    SaveData t;
    if (!blob_read(savePath, &t, sizeof t) || t.magic != 0x50514538 || t.version != 1) return 0;
    *d = t; return 1;
}
static void settings_write(void) { if (!testMode) blob_write(setPath, &ST, sizeof ST); }
static void settings_read(void) {
    ST.music = 6; ST.sfx = 8; ST.shake = 1; ST.fullscreen = 0; ST.scale = 3; ST.timer = 0;
    Settings t;
    if (blob_read(setPath, &t, sizeof t) && t.scale >= 1 && t.scale <= 8 && t.music >= 0 && t.music <= 10) ST = t;
#ifdef __EMSCRIPTEN__
    ST.fullscreen = 0; ST.scale = 3;
#endif
}
static void new_game(void) {
    memset(&SD, 0, sizeof SD);
    SD.magic = 0x50514538; SD.version = 1; SD.maxhp = 4; SD.cpW = -1;
    memset(seenStart, 0, sizeof seenStart); memset(bossIntroSeen, 0, sizeof bossIntroSeen);
}

/* ---------- level flow ---------- */
static void load_level(int w, int l, int cpI) {
    gen_level(w, l);
    memset(projs, 0, sizeof projs);
    for (int i = 0; i < MAX_PART; i++) parts[i].life = 0;
    levelCoins = 0; levelShard = 0; levelFrames = 0; levelSecrets = 0; clearRequested = 0;
    if (!keepDeaths) { levelDeaths = 0; botAskAt = 5; botMode = 0; botUsed = 0; }
    timeStopT = lightRevealT = 0; hitstop = 0; flashT = 0; toastT = 0;
    memset(&B, 0, sizeof B);
    dialogActive = 0;
    cpX = (float)L.spawnX; cpY = (float)L.spawnY;
    if (cpI >= 0 && cpI < nents && ents[cpI].alive && ents[cpI].type == E_CHECKPOINT) { ents[cpI].flag = 1; cpX = ents[cpI].x + 3; cpY = ents[cpI].y + ents[cpI].h - 20; }
    player_reset(cpX, cpY);
    camera_update(1);
    music_play(1 + w);
    bannerT = 180; fadeT = 20;
    state = ST_PLAY;
    const Dialog *d = DLG_START[w][l];
    if (d && !coopMode && !seenStart[w][l] && cpI < 0 && !SD.done[w][l]) { seenStart[w][l] = 1; dialog_start(d, AF_NONE); bannerT = 0; }
}
static void on_player_respawn(void) {
    if (L.isBoss && L.bossStarted) {
        int cp = -1;
        for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type == E_CHECKPOINT && ents[i].flag) cp = i;
        int keepNova = P.nova;
        keepDeaths = 1; load_level(L.world, 4, cp); keepDeaths = 0;
        P.nova = keepNova; bannerT = 0;
    } else player_reset(cpX, cpY);
    P.inv = 60;
    if (!botMode && !testMode && !coopMode && levelDeaths >= botAskAt) { state = ST_BOTASK; botAskSel = 0; botAskAt = levelDeaths + 5; sfx(SFX_SELECT); }
}
static void level_clear(void) {
    state = ST_CLEAR; clearT = 0; sfx(SFX_CLEAR); music_play(TR_SILENT);
    lastRank = -1; lastPB = TM.lv[L.world][L.idx][0];
    if (!simMute && !testMode && !botUsed && !coopMode) { lastRank = times_insert(TM.lv[L.world][L.idx], levelFrames); if (lastRank >= 0) times_write(); board_submit(L.world * 5 + L.idx, levelFrames); }
}
static void finalize_clear(void) {
    int w = L.world, l = L.idx;
    SD.done[w][l] = 1;
    if (levelCoins > SD.best[w][l]) SD.best[w][l] = levelCoins;
    SD.coins += levelCoins; SD.totalCoins += levelCoins;
    if (levelShard && !SD.shard[w][l]) { SD.shard[w][l] = 1; SD.shards++; }
    if (l == 4 && SD.worldsCleared < w + 1) SD.worldsCleared = w + 1;
    SD.cpW = -1;
    save_write();
    state = ST_MAP; mapW = imin(w + (l == 4 ? 1 : 0), 7); if (!world_unlocked(mapW)) mapW = w;
    mapFocus = 1; mapL = l == 4 ? 0 : l + 1;
    if (!level_unlocked(mapW, mapL)) mapL = 0;
    music_play(TR_MAP);
}
static void shrine_touch(Ent *e) {
    e->flag = 1;
    int w = e->a;
    SD.powers[w] = 1; P.sel = w; SD.sel = w;
    sfx(SFX_POWERUP); flashT = 25; flashC = POWER_COL[w]; shake(20, 2);
    burst(e->x + 20, e->y - 10, 40, POWER_COL[w], 3.5f, PT_SPARK, 1);
    state = ST_POWER; powerT = 0;
    save_write();
}
static void npc_talk(Ent *e) { if (e->b >= 0 && e->b < 18) dialog_start(NPC_DLG[e->b], AF_NONE); }
static void boss_outro(void) { dialog_start(DLG_BOSS_OUT[B.id], B.id == 7 ? AF_FINALE : AF_BOSS_DONE); }
static void dialog_after(int after) {
    switch (after) {
    case AF_BOSS_DONE: {
        L.bossDone = 1; L.bossStarted = 0;
        Ent *e = ent_new(E_EXIT, (L.arenaX + 11) * TS, 15 * TS - 40, 24, 40);
        (void)e;
        toast("De kracht van deze wereld is bevrijd! Ga naar de uitgang.");
        music_play(1 + L.world);
        break; }
    case AF_POWER_DONE:
        for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type == E_EXIT) ents[i].flag = 0;
        toast("Een lichtpoort is verschenen!");
        save_write();
        break;
    case AF_INTRO_DONE:
        SD.seenIntro = 1; save_write();
        load_level(0, 0, -1);
        break;
    case AF_FINALE:
        SD.done[7][4] = 1; SD.worldsCleared = 8; SD.finished = 1; SD.coins += levelCoins; SD.totalCoins += levelCoins; SD.cpW = -1;
        if (!SD.flags[11] && !testMode && !simMute && times_insert(TM.full, SD.playFrames) >= 0) { times_write(); toast("Nieuwe speedrun-tijd voor het hele spel!"); }
        if (!SD.flags[11] && !testMode && !simMute) board_submit(BOARD_FULL, SD.playFrames);
        save_write();
        state = ST_ENDING; slideIdx = 0; slideChars = 0; slideT = 0;
        music_play(TR_END);
        break;
    }
}
static void start_new_game(void) {
    new_game(); save_write();
    state = ST_INTRO; slideIdx = 0; slideChars = 0; slideT = 0; slideMode = 0;
    music_play(TR_STORY);
}
static void continue_game(void) {
    SaveData d;
    if (!save_read(&d)) return;
    SD = d;
    if (SD.cpW >= 0 && SD.cpW < 8 && SD.cpL >= 0 && SD.cpL < 5) { load_level(SD.cpW, SD.cpL, SD.cpI); bannerT = 180; }
    else if (!SD.seenIntro) start_new_game();
    else { state = ST_MAP; mapW = imin(SD.worldsCleared, 7); mapFocus = 0; music_play(TR_MAP); }
}

/* ---------- per-state update ---------- */
static void update_play(void) {
    nlights = 0;
    if (fadeT > 0) fadeT--;
    if (dialogActive) { dialog_update(); update_parts(); camera_update(0); return; }
    if (hitstop > 0) { hitstop--; return; }
    levelFrames++; SD.playFrames++;
    if (timeStopT > 0) timeStopT--;
    if (lightRevealT > 0) lightRevealT--;
    if (npcTalkCD > 0) npcTalkCD--;
    if (flashT > 0) flashT--;
    player_update();
    if (L.isBoss && L.bossStarted && !P.dead) {
        float ax = (float)(L.arenaX * TS);
        if (P.x < ax + 2) { P.x = ax + 2; P.vx = 0; }
        if (P.x > ax + SW - 12) { P.x = ax + SW - 12; P.vx = 0; }
    }
    if (L.isBoss && !L.bossStarted && !L.bossDone && !P.dead && P.x > (L.arenaX + 3) * TS) {
        L.bossStarted = 1; boss_init(L.world);
        if (!bossIntroSeen[L.world]) { bossIntroSeen[L.world] = 1; dialog_start(DLG_BOSS_IN[L.world], AF_NONE); }
    }
    coop_frame_begin();
    update_objects();
    coop_frame_end();
    player_attacks();
    boss_update();
    update_projs();
    update_tiles();
    update_parts();
    weather_spawn();
    camera_update(0);
    if (PRESSED(K_PAUSE) && state == ST_PLAY) { state = ST_PAUSE; pauseSel = 0; invOpen = 0; sfx(SFX_SELECT); }
}
#include "bot.c"

static void menu_nav(int *sel, int n) {
    if (PRESSED(K_UP)) { *sel = (*sel + n - 1) % n; sfx(SFX_MOVE); }
    if (PRESSED(K_DOWN)) { *sel = (*sel + 1) % n; sfx(SFX_MOVE); }
}
static void coop_hud(void);
#include "net.c"
#include "coop.c"
#include "board.c"
static void apply_video(void);
static void update(void) {
    gframe++;
    coop_pump();
    board_pump();
    switch (state) {
    case ST_COOP: coop_lobby_update(); break;
    case ST_TITLE: {
        int has = SD.magic != 0;
        menu_nav(&menuSel, 7);
        if (!has && menuSel == 0 && (PRESSED(K_UP) || PRESSED(K_DOWN))) menuSel = PRESSED(K_UP) ? 6 : 1;
        if (PRESSED(K_CONFIRM)) {
            sfx(SFX_SELECT);
            switch (menuSel) {
            case 0: if (has) continue_game(); break;
            case 1: if (has) { state = ST_CONFIRM; confirmKind = 0; confirmSel = 1; } else start_new_game(); break;
            case 2: coop_open_lobby(); break;
            case 3: state = ST_SETTINGS; settingsReturn = ST_TITLE; setSel = 0; break;
            case 4: state = ST_TIMES; timesPage = 0; break;
            case 5: state = ST_CREDITS; creditsY = SH; creditsEnding = 0; music_play(TR_CREDITS); break;
#ifndef __EMSCRIPTEN__
            case 6: running = 0; break;
#else
            case 6: toast("Sluit het tabblad om te stoppen. Je voortgang is opgeslagen."); break;
#endif
            }
        }
        break; }
    case ST_TIMES:
        if (boardEditing) { board_edit_update(); break; }
        if (PRESSED(K_DASH)) { board_edit_start(); sfx(SFX_SELECT); break; }
        if (PRESSED(K_LEFT)) { timesPage = (timesPage + 8) % 9; sfx(SFX_MOVE); }
        if (PRESSED(K_RIGHT)) { timesPage = (timesPage + 1) % 9; sfx(SFX_MOVE); }
        if ((PRESSED(K_BACK) || PRESSED(K_CONFIRM) || PRESSED(K_PAUSE))) { state = ST_TITLE; sfx(SFX_SELECT); }
        break;
    case ST_CONFIRM:
        if (PRESSED(K_LEFT) || PRESSED(K_RIGHT)) { confirmSel ^= 1; sfx(SFX_MOVE); }
        if (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)) { state = confirmKind == 0 ? ST_TITLE : ST_SETTINGS; }
        else if (PRESSED(K_CONFIRM)) {
            sfx(SFX_SELECT);
            if (confirmSel == 0) {
                if (confirmKind == 0) start_new_game();
                else { blob_remove(savePath); memset(&SD, 0, sizeof SD); state = ST_SETTINGS; toast("Savebestand gewist."); toastT = 0; }
            } else state = confirmKind == 0 ? ST_TITLE : ST_SETTINGS;
        }
        break;
    case ST_INTRO: case ST_ENDING: {
        const Slide *sl = state == ST_INTRO ? INTRO : ENDING;
        int n = state == ST_INTRO ? N_INTRO : N_ENDING;
        slideT++;
        if (dialogActive) { dialog_update(); break; }
        if (slideIdx >= n) break;
        int len = utf8_len(sl[slideIdx].text);
        if (slideChars < len) { slideChars++; if (slideChars % 4 == 0) sfx(SFX_BLIP2); }
        if (PRESSED(K_PAUSE)) { slideIdx = n; }
        else if (PRESSED(K_CONFIRM) || PRESSED(K_JUMP)) {
            if (slideChars < len) slideChars = len;
            else { slideIdx++; slideChars = 0; sfx(SFX_MOVE); if (slideIdx < n && sl[slideIdx].scene != sl[slideIdx - 1].scene) slideT = 0; }
        }
        if (slideIdx >= n) {
            if (state == ST_INTRO) { slideIdx = n; dialog_start(&d_village, AF_INTRO_DONE); }
            else { state = ST_CREDITS; creditsY = SH; creditsEnding = 1; music_play(TR_CREDITS); }
        }
        break; }
    case ST_MAP:
        if (shopOpen) {
            menu_nav(&shopSel, 3);
            if (PRESSED(K_CONFIRM)) {
                if (shopSel == 0) {
                    if (SD.hpUpgrades < 4 && SD.coins >= heart_price()) { SD.coins -= heart_price(); SD.hpUpgrades++; SD.maxhp++; sfx(SFX_HEAL); save_write(); }
                    else sfx(SFX_CLANK);
                } else if (shopSel == 1) {
                    static const char *jokes[] = {"Fenn: \"Een hartcontainer is gewoon een hart in een doosje. Het doosje is gratis!\"", "Fenn: \"Ik heb ooit een draak een paraplu verkocht. Hij woont in een vulkaan.\"", "Fenn: \"Munten zijn rond zodat ze makkelijker naar mij toe rollen.\"", "Fenn: \"Lumi kijkt altijd zo streng naar mijn prijzen. Wat heb ik haar ooit misdaan?\""};
                    toast(jokes[irnd(0, 3)]); sfx(SFX_BLIP);
                } else { shopOpen = 0; sfx(SFX_MOVE); }
            }
            if (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)) shopOpen = 0;
        } else if (!mapFocus) {
            if (PRESSED(K_LEFT) && mapW > 0) { mapW--; sfx(SFX_MOVE); }
            if (PRESSED(K_RIGHT) && mapW < 7 && world_unlocked(mapW + 1)) { mapW++; sfx(SFX_MOVE); }
            if (PRESSED(K_CONFIRM)) { mapFocus = 1; mapL = 0; for (int l = 0; l < 5; l++) if (level_unlocked(mapW, l) && !SD.done[mapW][l]) { mapL = l; break; } sfx(SFX_SELECT); }
            if (PRESSED(K_POWER)) { shopOpen = 1; shopSel = 0; sfx(SFX_SELECT); }
            if (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)) { state = ST_TITLE; menuSel = 0; music_play(TR_TITLE); }
        } else {
            if (PRESSED(K_LEFT) && mapL > 0) { mapL--; sfx(SFX_MOVE); }
            if (PRESSED(K_RIGHT) && mapL < 4 && level_unlocked(mapW, mapL + 1)) { mapL++; sfx(SFX_MOVE); }
            if (PRESSED(K_CONFIRM) && level_unlocked(mapW, mapL)) { sfx(SFX_SELECT); load_level(mapW, mapL, -1); }
            if (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)) { mapFocus = 0; sfx(SFX_MOVE); }
        }
        break;
    case ST_PLAY:
        if (botMode) {
            if (PRESSED(K_PAUSE)) { bot_stop(); toast("Je speelt weer zelf. Succes!"); kdown[K_PAUSE] = 1; kprev[K_PAUSE] = 1; }
            else if (!bot_drive()) break;
        }
        update_play();
        break;
    case ST_BOTASK:
        if (PRESSED(K_LEFT) || PRESSED(K_RIGHT) || PRESSED(K_UP) || PRESSED(K_DOWN)) { botAskSel ^= 1; sfx(SFX_MOVE); }
        if (PRESSED(K_CONFIRM)) { sfx(SFX_SELECT); state = ST_PLAY; if (botAskSel == 0) bot_start(); else toast("Lumi: \"Jij kunt dit! Ik geloof in je.\""); }
        else if (PRESSED(K_BACK) || PRESSED(K_PAUSE)) { state = ST_PLAY; }
        break;
    case ST_POWER:
        powerT++;
        update_parts();
        if (powerT > 150 || (powerT > 40 && PRESSED(K_CONFIRM))) { state = ST_PLAY; dialog_start(DLG_POWER[L.world], AF_POWER_DONE); }
        break;
    case ST_CLEAR:
        clearT++;
        update_parts();
        if (clearT > 50 && (PRESSED(K_CONFIRM) || PRESSED(K_JUMP))) { if (coopMode) coop_after_clear(); else finalize_clear(); }
        break;
    case ST_PAUSE:
        if (coopMode) { coop_pause_update(); break; }
        if (invOpen) { if (PRESSED(K_BACK) || PRESSED(K_CONFIRM) || PRESSED(K_PAUSE)) { invOpen = 0; sfx(SFX_MOVE); } break; }
        menu_nav(&pauseSel, 6);
        if (PRESSED(K_PAUSE) || (PRESSED(K_BACK) && !PRESSED(K_CONFIRM))) { state = ST_PLAY; break; }
        if (PRESSED(K_CONFIRM)) {
            sfx(SFX_SELECT);
            switch (pauseSel) {
            case 0: state = ST_PLAY; break;
            case 1: invOpen = 1; break;
            case 2: state = ST_SETTINGS; settingsReturn = ST_PAUSE; setSel = 0; break;
            case 3: load_level(L.world, L.idx, -1); bannerT = 120; break;
            case 4: save_write(); state = ST_MAP; mapW = L.world; mapFocus = 1; mapL = L.idx; music_play(TR_MAP); break;
            case 5: save_write(); state = ST_TITLE; menuSel = 0; music_play(TR_TITLE); break;
            }
        }
        break;
    case ST_SETTINGS: {
        menu_nav(&setSel, 8);
        int d = PRESSED(K_RIGHT) - PRESSED(K_LEFT), ok = PRESSED(K_CONFIRM);
        if (d || ok) {
            switch (setSel) {
            case 0: ST.music = clampi(ST.music + (d ? d : 1), 0, 10); if (ok && ST.music == 10 && !d) ST.music = 0; break;
            case 1: ST.sfx = clampi(ST.sfx + (d ? d : 1), 0, 10); if (ok && ST.sfx == 10 && !d) ST.sfx = 0; sfx(SFX_COIN); break;
            case 2: ST.shake ^= 1; break;
            case 3: ST.fullscreen ^= 1; apply_video(); break;
            case 4: ST.scale = clampi(ST.scale + (d ? d : 1), 1, 6); if (ok && !d && ST.scale == 6) ST.scale = 1; apply_video(); break;
            case 5: ST.timer ^= 1; break;
            case 6: if (ok) { state = ST_CONFIRM; confirmKind = 1; confirmSel = 1; } break;
            case 7: if (ok) { settings_write(); state = settingsReturn; } break;
            }
            audio_set_volume(ST.music, ST.sfx);
            if (setSel != 0 && setSel != 1) sfx(SFX_MOVE);
        }
        if (PRESSED(K_BACK) && !PRESSED(K_CONFIRM)) { settings_write(); state = settingsReturn; }
        break; }
    case ST_CREDITS:
        if (gframe % 2 == 0) creditsY--;
        if (PRESSED(K_CONFIRM) || PRESSED(K_BACK) || creditsY < -560) { state = ST_TITLE; menuSel = 0; music_play(TR_TITLE); if (creditsEnding) SD.finished = 1; }
        break;
    }
}

/* ---------- drawing ---------- */
static void draw_play_overlay(void) {
    if (P.dead && P.deadT > 20) {
        int a = imin(200, (P.deadT - 20) * 5);
        rectf(0, 0, SW, SH, WITHA(C(0x0a0412), a));
        if (P.deadT > 35) draw_text_big_c(SW / 2, SH / 2 - 12, "Kael is gevallen...", C(0xe8d8ff), C(0x1a0a2a), 2);
        if (P.deadT > 50) draw_text_c(SW / 2, SH / 2 + 12, "Lumi: \"Sta op! We geven niet op!\"", C(0x9af0ff));
    }
}
static void draw(void) {
    switch (state) {
    case ST_TITLE: draw_title(); break;
    case ST_COOP: coop_lobby_draw(); break;
    case ST_TIMES: {
        draw_title(); dim_screen(190);
        panel(16, 10, SW - 32, SH - 20, C(0x161028), C(0xffd060), C(0xffffff));
        draw_text_big_c(SW / 2, 18, "SPEEDRUN TIJDEN", C(0xfff0a0), C(0x1a0a2a), 2);
        char s[160], tb[5][24];
        if (timesPage == 0) {
            draw_text_c(SW / 2, 40, "<  Hele spel (speeltijd in levels)  >", C(0xa8f0ff));
            draw_text_sh(40, 54, "Jouw top 5", C(0xa8f0ff));
            for (int r = 0; r < 5; r++) {
                if (TM.full[r]) fmt_time(tb[0], 24, TM.full[r]); else snprintf(tb[0], 24, "--");
                snprintf(s, sizeof s, "%d.  %s", r + 1, tb[0]);
                draw_text_sh(40, 66 + r * 12, s, r == 0 && TM.full[0] ? C(0xffe27a) : C(0xe0d8f8));
            }
            draw_text_sh(190, 54, "Wereld top 10", C(0xffd060));
            const Board *b = &boards[40];
            if (!b->n) draw_text_sh(190, 66, boardKnown[40] ? "nog niemand" : "laden...", C(0x8a80a8));
            for (int r = 0; r < b->n; r++) {
                fmt_time(tb[0], 24, b->e[r].frames);
                snprintf(s, sizeof s, "%2d. %-10s %s", r + 1, b->e[r].name, tb[0]);
                draw_text_sh(190, 66 + r * 11, s, !strcmp(b->e[r].name, BSV.name) ? C(0x8af07a) : r == 0 ? C(0xffe27a) : C(0xe0d8f8));
            }
        } else {
            int w = timesPage - 1;
            snprintf(s, sizeof s, "<  Wereld %d  >", w + 1); draw_text_c(SW / 2, 42, s, POWER_COL[w]);
            for (int l = 0; l < 5; l++) {
                int y = 58 + l * 26;
                snprintf(s, sizeof s, "%d-%d %s", w + 1, l + 1, LEVEL_NAMES[w][l]); draw_text_sh(30, y, s, C(0xfff6e0));
                const Board *b = &boards[w * 5 + l];
                if (b->n) { fmt_time(tb[3], 24, b->e[0].frames); snprintf(s, sizeof s, "WR %s %s", tb[3], b->e[0].name); }
                else snprintf(s, sizeof s, "WR %s", boardKnown[w * 5 + l] ? "--" : "...");
                draw_text_sh(SW - 30 - text_w(s), y, s, b->n && !strcmp(b->e[0].name, BSV.name) ? C(0x8af07a) : C(0xffd060));
                for (int r = 0; r < 3; r++) { if (TM.lv[w][l][r]) fmt_time(tb[r], 24, TM.lv[w][l][r]); else snprintf(tb[r], 24, "--"); }
                snprintf(s, sizeof s, "1. %-10s 2. %-10s 3. %s", tb[0], tb[1], tb[2]);
                draw_text_sh(42, y + 11, s, TM.lv[w][l][0] ? C(0xffe27a) : C(0x8a80a8));
            }
        }
        {
            int st = board_status();
            if (!BSV.name[0]) snprintf(s, sizeof s, "Kies een naam om online mee te doen: [N] / [Y] / DASH");
            else snprintf(s, sizeof s, "%s als %s   [N] / [Y] naam wijzigen", st == 2 ? "Online" : st == 1 ? "Verbinden..." : "Offline", BSV.name);
            draw_text_c(SW / 2, SH - 32, s, st == 2 ? C(0x8af07a) : C(0xc8a0a0));
        }
        draw_text_c(SW / 2, SH - 21, "[Links/Rechts] wisselen   [Esc] terug   - met Lumi's hulp telt niet", C(0x9a90b8));
        if (boardEditing) board_edit_draw();
        break; }
    case ST_CONFIRM: {
        if (confirmKind == 0) draw_title(); else draw_settings();
        dim_screen(150);
        panel(SW / 2 - 130, 70, 260, 70, C(0x161028), C(0xe8404a), C(0xffa0a0));
        draw_text_c(SW / 2, 82, confirmKind == 0 ? "Bestaande voortgang overschrijven?" : "Savebestand echt wissen?", C(0xffffff));
        draw_text_c(SW / 2, 94, "Dit kan niet ongedaan worden.", C(0xb8a8c8));
        draw_text_c(SW / 2 - 40, 116, confirmSel == 0 ? "> JA <" : "JA", confirmSel == 0 ? C(0xfff0a0) : C(0xa898c8));
        draw_text_c(SW / 2 + 40, 116, confirmSel == 1 ? "> NEE <" : "NEE", confirmSel == 1 ? C(0xfff0a0) : C(0xa898c8));
        break; }
    case ST_INTRO: case ST_ENDING: {
        const Slide *sl = state == ST_INTRO ? INTRO : ENDING;
        int n = state == ST_INTRO ? N_INTRO : N_ENDING;
        int idx = imin(slideIdx, n - 1);
        draw_scene(state == ST_INTRO && slideIdx >= n ? 5 : sl[idx].scene, slideT);
        if (slideIdx < n) draw_slide_text(sl[idx].text, slideChars);
        if (slideT < 20) dim_screen(255 - slideT * 12);
        draw_dialog();
        if (!dialogActive) draw_text_sh(SW - 92, 4, "[Esc] overslaan", C(0x8a80a8));
        break; }
    case ST_MAP: draw_map(); if (toastT > 0) { toastT--; int w = imin(SW - 20, text_w(toastMsg) + 16); panel(SW / 2 - w / 2, 150, w, 18, C(0x221a3a), C(0xe8782a), C(0xffffff)); draw_text_c(SW / 2, 155, toastMsg, C(0xfff0c0)); } break;
    case ST_PLAY: case ST_PAUSE: case ST_POWER: case ST_CLEAR: case ST_SETTINGS: case ST_BOTASK:
        if (state == ST_SETTINGS && settingsReturn == ST_TITLE) { draw_title(); draw_settings(); break; }
        draw_world();
        draw_hud();
        if (coopMode) coop_hud();
        draw_play_overlay();
        draw_dialog();
        if (flashT > 0) rect_add(0, 0, SW, SH, WITHA(flashC, imin(255, flashT * 10)));
        if (fadeT > 0) dim_screen(fadeT * 12);
        if (state == ST_POWER) {
            int w = L.world, a = imin(220, powerT * 6);
            rectf(0, 0, SW, SH, WITHA(C(0x05020c), a * 2 / 3));
            for (int k = 0; k < 16; k++) { float an = k * 0.3927f + powerT * 0.01f; line_add(SW / 2, 90, SW / 2 + (int)(cosf(an) * 300), 90 + (int)(sinf(an) * 300), WITHA(POWER_COL[w], 40)); }
            glow(SW / 2, 90, 50, POWER_COL[w], 0.8f);
            blit_scaled(&sPowerIcon[w], SW / 2 - 18, 72, 3, 0);
            if (powerT > 20) draw_text_c(SW / 2, 120, "NIEUWE KRACHT ONTGRENDELD", C(0xffffff));
            if (powerT > 30) draw_text_big_c(SW / 2, 134, POWER_NAMES[w], POWER_COL[w], C(0x1a0a2a), 2);
            if (powerT > 50) draw_text_c(SW / 2, 160, "Deze kracht blijft voor altijd van jou.", C(0xc8c0e0));
        }
        if (state == ST_CLEAR) {
            int a = imin(200, clearT * 8);
            rectf(0, 0, SW, SH, WITHA(C(0x05020c), a / 2));
            if (clearT > 10) {
                panel(SW / 2 - 110, 40, 220, 120, C(0x161028), POWER_COL[L.world], C(0xffffff));
                draw_text_big_c(SW / 2, 50, L.idx == 4 ? "BAAS VERSLAGEN!" : "LEVEL VOLTOOID!", C(0xfff0a0), C(0x1a0a2a), 2);
                char s[96];
                snprintf(s, sizeof s, "Munten: %d / %d", levelCoins, L.coinsTotal); draw_text_c(SW / 2, 76, s, C(0xffe27a));
                snprintf(s, sizeof s, "Lumenscherf: %s", !L.hasShard ? "-" : (levelShard || SD.shard[L.world][L.idx]) ? "gevonden!" : "nog verborgen..."); draw_text_c(SW / 2, 88, s, C(0xa8f0ff));
                snprintf(s, sizeof s, "Geheimen ontdekt: %d", levelSecrets); draw_text_c(SW / 2, 100, s, C(0xd8c8ff));
                if (botUsed) draw_text_c(SW / 2, 124, "Gespeeld met hulp van Lumi", C(0x9af0ff));
                { char tb[24]; fmt_time(tb, sizeof tb, levelFrames);
                  if (lastRank == 0) snprintf(s, sizeof s, "Tijd: %s  - NIEUW RECORD!", tb);
                  else if (lastRank > 0) snprintf(s, sizeof s, "Tijd: %s  (#%d op het bord)", tb, lastRank + 1);
                  else if (botUsed) snprintf(s, sizeof s, "Tijd: %s", tb);
                  else { char pb[24]; fmt_time(pb, sizeof pb, lastPB); snprintf(s, sizeof s, "Tijd: %s  (record %s)", tb, pb); }
                  draw_text_c(SW / 2, 112, s, lastRank == 0 && (gframe / 15) % 2 ? C(0xfff0a0) : C(0xd8d0f0)); }
                if (clearT > 50 && (gframe / 20) % 2) draw_text_c(SW / 2, 140, "[Enter] Verder", C(0xffffff));
            }
        }
        if (state == ST_PAUSE && coopMode) coop_pause_draw();
        else if (state == ST_PAUSE) {
            dim_screen(140);
            if (invOpen) draw_inventory();
            else {
                panel(SW / 2 - 80, 40, 160, 118, C(0x161028), C(0x6a5a9a), C(0x9a8ac8));
                draw_text_c(SW / 2, 48, "PAUZE", C(0xfff0c0));
                for (int i = 0; i < 6; i++) draw_text_c(SW / 2, 66 + i * 14, PAUSE_ITEMS[i], i == pauseSel ? C(0xfff0a0) : C(0xd8d0f0));
                rectf(SW / 2 - 70, 64 + pauseSel * 14, 4, 9, C(0xfff0a0));
                char s[64]; int sec = SD.playFrames / 60; snprintf(s, sizeof s, "Speeltijd %d:%02d:%02d", sec / 3600, (sec / 60) % 60, sec % 60);
                draw_text_c(SW / 2, 166, s, C(0x9a90b8));
            }
        }
        if (state == ST_SETTINGS) draw_settings();
        if (botMode && state == ST_PLAY) {
            const char *m = botPhase == BOT_THINK ? "Lumi denkt na...  -  [Esc] zelf verder spelen" : "LUMI SPEELT  -  [Esc] zelf verder spelen";
            int w = text_w(m) + 16;
            if ((gframe / 30) % 4) { panel(SW / 2 - w / 2, 24, w, 15, WITHA(C(0x0e2a3a), 220), C(0x9af0ff), C(0xffffff)); draw_text_c(SW / 2, 28, m, C(0xc8f8ff)); }
        }
        if (state == ST_BOTASK) {
            dim_screen(150);
            panel(SW / 2 - 140, 52, 280, 104, C(0x161028), C(0x9af0ff), C(0xffffff));
            blit(&sLumi[(gframe / 8) % 2], SW / 2 - 7, 60, 0); glow(SW / 2, 66, 18, C(0x9af0ff), 0.5f);
            char s[96]; snprintf(s, sizeof s, "Je bent al %d keer gevallen in dit level.", levelDeaths);
            draw_text_c(SW / 2, 80, s, C(0xffffff));
            draw_text_c(SW / 2, 92, "Lumi: \"Zal ik dit stuk voor je spelen?\"", C(0x9af0ff));
            draw_text_c(SW / 2, 104, "Je kunt altijd met [Esc] het weer overnemen.", C(0xa898c8));
            draw_text_c(SW / 2 - 66, 130, botAskSel == 0 ? "> Ja, speel jij maar <" : "Ja, speel jij maar", botAskSel == 0 ? C(0xfff0a0) : C(0xa898c8));
            draw_text_c(SW / 2 + 70, 130, botAskSel == 1 ? "> Nee, zelf proberen <" : "Nee, zelf proberen", botAskSel == 1 ? C(0xfff0a0) : C(0xa898c8));
        }
        break;
    case ST_CREDITS: draw_credits(); break;
    }
}

/* ---------- input ---------- */
static SDL_GameController *pads[4];
static Uint8 keyLatch[SDL_NUM_SCANCODES]; /* taps shorter than one frame still count */
static void poll_input(void) {
    memcpy(kprev, kdown, sizeof kdown);
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    #define KK(sc) (k[SDL_SCANCODE_##sc] || keyLatch[SDL_SCANCODE_##sc])
    kdown[K_LEFT] = KK(LEFT) || KK(A); kdown[K_RIGHT] = KK(RIGHT) || KK(D); kdown[K_UP] = KK(UP) || KK(W); kdown[K_DOWN] = KK(DOWN) || KK(S);
    kdown[K_JUMP] = KK(SPACE) || KK(Z) || KK(K); kdown[K_ATTACK] = KK(X) || KK(J); kdown[K_POWER] = KK(C) || KK(L); kdown[K_DASH] = KK(LSHIFT) || KK(RSHIFT) || KK(I);
    kdown[K_PREV] = KK(Q); kdown[K_NEXT] = KK(E); kdown[K_NOVA] = KK(V) || KK(O); kdown[K_PAUSE] = KK(ESCAPE) || KK(P);
    kdown[K_CONFIRM] = KK(RETURN) || KK(SPACE) || KK(Z) || KK(KP_ENTER); kdown[K_BACK] = KK(ESCAPE) || KK(BACKSPACE) || KK(X);
    for (int i = 0; i < 8; i++) kdown[K_P1 + i] = k[SDL_SCANCODE_1 + i] || keyLatch[SDL_SCANCODE_1 + i];
    kdown[K_TELE] = KK(T);
    memcpy(gpadPrev, gpad, sizeof gpad); memset(gpad, 0, sizeof gpad);
    memset(keyLatch, 0, sizeof keyLatch);
    for (int p = 0; p < 4; p++) {
        SDL_GameController *g = pads[p];
        if (!g) continue;
        #define GB(b) SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_##b)
        int ax = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTX), ay = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_LEFTY);
        int lt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000, rt = SDL_GameControllerGetAxis(g, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
        kdown[K_LEFT] |= ax < -14000 || GB(DPAD_LEFT); kdown[K_RIGHT] |= ax > 14000 || GB(DPAD_RIGHT);
        kdown[K_UP] |= ay < -16000 || GB(DPAD_UP); kdown[K_DOWN] |= ay > 16000 || GB(DPAD_DOWN);
        kdown[K_JUMP] |= GB(A); kdown[K_CONFIRM] |= GB(A); kdown[K_ATTACK] |= GB(X); kdown[K_POWER] |= GB(B) && state == ST_PLAY; kdown[K_BACK] |= GB(B) && state != ST_PLAY;
        kdown[K_DASH] |= GB(RIGHTSHOULDER) || GB(Y); kdown[K_PREV] |= GB(LEFTSHOULDER); kdown[K_NEXT] |= rt && !lt; kdown[K_NOVA] |= lt && rt; kdown[K_PAUSE] |= GB(START); kdown[K_TELE] |= GB(BACK); gpad[K_PAUSE] |= GB(START);
#ifdef PQ_NATIVE_TOUCH
        if (GB(A) || GB(B) || GB(X) || GB(Y) || GB(START) || ax < -14000 || ax > 14000) padLastT = SDL_GetTicks();
#endif
        #undef GB
        gpad[K_LEFT] |= ax < -14000 || SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        gpad[K_RIGHT] |= ax > 14000 || SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        gpad[K_UP] |= ay < -16000 || SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_UP);
        gpad[K_DOWN] |= ay > 16000 || SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        gpad[K_CONFIRM] |= SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_A);
        gpad[K_BACK] |= SDL_GameControllerGetButton(g, SDL_CONTROLLER_BUTTON_B);
    }
#ifdef __ANDROID__
    kdown[K_PAUSE] |= KK(AC_BACK);   /* the Android back button */
#endif
#ifdef PQ_NATIVE_TOUCH
    touchMask = touch_mask();
#endif
    /* touch screen buttons (browser on a phone or tablet) */
    if (touchMask) {
        touchUsed = 1;
        for (int k = 0; k < K_N; k++) if (touchMask & (1 << k)) { kdown[k] = 1; gpad[k] = 1; }
    }
    #undef KK
}
static void apply_video(void) {
    if (!win) return;
#ifdef __EMSCRIPTEN__
    /* the page scales the canvas itself; fullscreen goes through the browser */
    if (ST.fullscreen) { ST.fullscreen = 0; EM_ASM({ var c = document.getElementById('canvas'); if (c && c.requestFullscreen) c.requestFullscreen(); }); }
    return;
#endif
    SDL_SetWindowFullscreen(win, ST.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    if (!ST.fullscreen) { SDL_SetWindowSize(win, SW * ST.scale, SH * ST.scale); SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); }
}

/* ---------- automated tests and screenshots ---------- */
static int find_ground_row(int tx) {
    for (int y = 2; y < LH; y++) { int t = tile_at(tx, y); if ((t == T_SOLID || t == T_BRICK || t == T_ONEWAY) && tile_at(tx, y - 1) == T_EMPTY && tile_at(tx, y - 2) == T_EMPTY) return y; }
    return -1;
}
static void test_bot_hits(int f) {
    P.inv = 100; P.hp = SD.maxhp;
    if (f % 20) return;
    switch ((f / 20) % 8) {
    case 0: boss_hit(1, PR_SLASH, 1); break;
    case 1: boss_hit(2, -2, 1); break;
    case 2: boss_hit(1, PR_ICE, 0); break;
    case 3: boss_hit(2, PR_FIRE, 0); break;
    case 4: boss_hit(3, PR_LIGHT, 0); break;
    case 5: P.shiftT = 30; boss_hit(1, PR_SLASH, 1); break;
    case 6: timeStopT = 30; boss_hit(1, PR_SLASH, 1); break;
    case 7: P.shieldT = 30; if (B.id == 7 && B.phase == 1 && B.aura == 4) boss_hit(0, 0, 0); boss_hit(1, PR_SLASH, 1); break;
    }
    if (B.id == 7 && B.phase == 2 && P.nova >= 100) { P.nova = 0; boss_damage(14, PR_NOVA); }
}
static void flush_dialog(void) { int guard = 0; fadeT = 0; while (dialogActive && guard++ < 10) { dialogActive = 0; dialog_after(dlgAfter); } }
static int run_autotest(void) {
    FILE *f = fopen("autotest.txt", "w");
    if (!f) f = stdout;
    int fails = 0;
    new_game();
    for (int i = 0; i < 8; i++) SD.powers[i] = 1;
    SD.maxhp = 8;
    fprintf(f, "Pixel Quest autotest\n====================\n");
    for (int w = 0; w < 8; w++)
        for (int l = 0; l < 5; l++) {
            load_level(w, l, -1); flush_dialog();
            char msg[256];
            int ok = validate_level(msg, sizeof msg);
            int counts[32] = {0};
            for (int i = 0; i < nents; i++) if (ents[i].alive) counts[ents[i].type]++;
            int crash = 0;
            for (int fr = 0; fr < 400; fr++) { kdown[K_RIGHT] = (fr / 60) % 2; update_play(); flush_dialog(); if (P.x != P.x) crash = 1; }
            memset(kdown, 0, sizeof kdown);
            if (!ok || crash) fails++;
            if (!ok) {
                int mx = 0; for (int x = 0; x < L.w; x++) for (int y = 0; y < LH; y++) if (vseen[y * LW_MAX + x] == 1) mx = imax(mx, x);
                fprintf(f, "   furthest reached x=%d (spawn %d,%d)\n", mx, L.spawnX / TS, L.spawnY / TS);
                if (fails <= 4) for (int y = 0; y < LH; y++) { fputs("   ", f); for (int x = imax(0, mx - 12); x < imin(L.w, mx + 30); x++) { int tt = tile_at(x, y); fputc(vseen[y * LW_MAX + x] == 1 ? '*' : tt == T_EMPTY ? '.' : tt == T_SOLID ? '#' : 'a' + tt, f); } fputc('\n', f); }
            }
            fprintf(f, "%d-%d %-22s %s | enemies %d, checkpoints %d, secrets-shard %d, npc %d, signs %d %s\n", w + 1, l + 1, LEVEL_NAMES[w][l], ok ? "OK  " : "FAIL", counts[E_ENEMY], counts[E_CHECKPOINT], L.hasShard, counts[E_NPC], counts[E_SIGN], msg);
        }
    fprintf(f, "\nPlaytest (bot plays every level with only the powers you own at that point):\n");
    {
        int dumps = 0;
        for (int w = 0; w < 8; w++)
            for (int l = 0; l < 5; l++) {
                new_game();
                for (int k = 0; k < 8; k++) SD.powers[k] = k < w || (k == w && l >= 1);
                SD.maxhp = 4;
                load_level(w, l, -1); flush_dialog();
                int fr = 0, ex = 0; float sx = 0, sy = 0;
                Uint32 t0 = SDL_GetTicks();
                int ok = bot_playtest(&fr, &ex, &sx, &sy);
                if (!ok) fails++;
                fprintf(f, "%d-%d %-22s %s %4d moves, %4d positions searched, %u ms cpu", w + 1, l + 1, LEVEL_NAMES[w][l], ok ? "BEATEN" : "STUCK ", fr, ex, SDL_GetTicks() - t0);
                if (!ok) {
                    int px = (int)((sx + 5) / TS), py = (int)((sy + 19) / TS);
                    fprintf(f, "  furthest point tile %d,%d of %d\n", px, py, L.w);
                    P.x = sx; P.y = sy; P.vx = P.vy = 0;
                    if (dumps < 12) bot_diag(f);
                    if (dumps++ < 12) {
                        fputs("     legend: # solid, . air, K Kael, E exit/shrine, c brick d oneway e spike f break g burn h water i ice j lava k updraft l shadow-wall m shadow-plat n light-plat o void p false q crumble r spring s coldwater t door\n", f);
                        for (int y = 0; y < LH; y++) {
                            fputs("     ", f);
                            for (int x = imax(0, px - 20); x < imin(L.w, px + 40); x++) {
                                int tt = tile_at(x, y), ch = tt == T_EMPTY ? '.' : tt == T_SOLID ? '#' : 'a' + tt;
                                if (x == px && (y == py || y == py - 1)) ch = 'K';
                                for (int e = 0; e < nents; e++) if (ents[e].alive && (ents[e].type == E_EXIT || ents[e].type == E_SHRINE) && (int)((ents[e].x + 8) / TS) == x && (int)((ents[e].y + ents[e].h - 1) / TS) == y) ch = 'E';
                                fputc(ch, f);
                            }
                            fputc('\n', f);
                        }
                    }
                } else fputc('\n', f);
                fflush(f);
            }
    }
    fprintf(f, "\nLive Lumi helper (the in-game bot: think a little each frame, then play):\n");
    for (int w = 0; w < 8; w++)
        for (int l = 0; l < 5; l++) {
            new_game();
            for (int k = 0; k < 8; k++) SD.powers[k] = k < w || (k == w && l >= 1);
            SD.maxhp = 4;
            load_level(w, l, -1); flush_dialog();
            simMute++;
            bot_start();
            int fr = 0, think = 0, res = 0, worst = 0;
            for (; fr < 60 * 60 * 15; fr++) {
                memset(kdown, 0, sizeof kdown);
                if (state != ST_PLAY) { res = state == ST_CLEAR || state == ST_POWER || state == ST_ENDING; break; }
                if (!botMode) break;
                Uint32 t1 = SDL_GetTicks();
                int run = bot_drive();
                worst = imax(worst, (int)(SDL_GetTicks() - t1));
                if (!run) { think++; continue; }
                update_play(); flush_dialog();
            }
            simMute--;
            if (!res) fails++;
            fprintf(f, "%d-%d %-22s %s %6d frames (%d thinking), slowest frame %d ms, tile %d,%d of %d, state %d, replans %d (last off by %.0f px)%s\n", w + 1, l + 1, LEVEL_NAMES[w][l], res ? "BEATEN" : "STUCK ", fr, think, worst, (int)(P.x / TS), (int)(P.y / TS), L.w, state, botReplans, botLastDev, botGaveUp ? ", gave up" : "");
            if (!res) {
                fprintf(f, "     boss started %d active %d dead %d hp %d phase %d\n", L.bossStarted, B.active, B.dead, B.hp, B.phase);
                bot_diag(f);
                int px = (int)((P.x + 5) / TS), py = (int)((P.y + 19) / TS);
                for (int y = 0; y < LH; y++) {
                    fputs("     ", f);
                    for (int x = imax(0, px - 20); x < imin(L.w, px + 40); x++) {
                        int tt = tile_at(x, y), ch = tt == T_EMPTY ? '.' : tt == T_SOLID ? '#' : 'a' + tt;
                        if (x == px && (y == py || y == py - 1)) ch = 'K';
                        fputc(ch, f);
                    }
                    fputc('\n', f);
                }
            }
            fflush(f);
            bot_stop();
        }
    fprintf(f, "\nBoss fights (scripted bot using every power):\n");
    for (int w = 0; w < 8; w++) {
        load_level(w, 4, -1); flush_dialog();
        P.x = (float)((L.arenaX + 6) * TS); P.y = 15 * TS - 20 - 2; P.vx = P.vy = 0;
        int fr = 0, started = 0;
        for (; fr < 60 * 60 * 12; fr++) {
            test_bot_hits(fr);
            update_play(); flush_dialog();
            if (L.bossStarted) started = 1;
            if (state != ST_PLAY) break;
            if (L.bossDone) break;
            if (P.dead) { P.dead = 0; P.hp = SD.maxhp; }
        }
        int ok = started && (L.bossDone || state == ST_ENDING);
        if (!ok) fails++;
        fprintf(f, "Boss %d %-32s %s after %d frames (%.1f s), phase %d, hp %d\n", w + 1, BOSS_NAMES[w], ok ? "DEFEATED" : "NOT DEFEATED", fr, fr / 60.f, B.phase, B.hp);
        state = ST_PLAY;
    }
    fprintf(f, "\nCo-op levels (bot plays alone; the partner is assumed to hold every plate):\n");
    for (int w = 0; w < 8; w++)
        for (int l = 0; l < 4; l++) {
            new_game();
            coopMode = 1; coopAssume = 1; coopInLevel = 1; coopHost = 0; coopPeerAlive = 0;
            for (int k = 0; k < 8; k++) SD.powers[k] = k <= w;
            SD.maxhp = 5;
            load_level(w, l, -1); flush_dialog();
            int plates = 0, gates = 0, bridges = 0;
            for (int i = 0; i < nents; i++) if (ents[i].alive && ents[i].type == E_PLATE) plates++;
            for (int i = 0; i < LW_MAX * LH; i++) if (L.t[i] == T_DOOR && L.aux[i] >= 100) { if (L.aux[i] >= 200) bridges++; else gates++; }
            int fr = 0, ex = 0; float sx = 0, sy = 0;
            Uint32 t0 = SDL_GetTicks();
            int ok = bot_playtest(&fr, &ex, &sx, &sy) && plates >= 4;
            if (!ok) fails++;
            fprintf(f, "C%d-%d %-26s %s %4d moves, %4d searched, %2d plates, %3d gate tiles, %3d bridge tiles, %u ms\n", w + 1, l + 1, COOP_NAMES[w][l], ok ? "BEATEN" : "STUCK ", fr, ex, plates, gates, bridges, SDL_GetTicks() - t0);
            if (!ok) {
                P.x = sx; P.y = sy; bot_diag(f);
                int px = (int)((sx + 5) / TS), py = (int)((sy + 19) / TS);
                for (int y = 0; y < LH; y++) {
                    fputs("     ", f);
                    for (int x = imax(0, px - 20); x < imin(L.w, px + 40); x++) {
                        int tt = tile_at(x, y), ch = tt == T_EMPTY ? '.' : tt == T_SOLID ? '#' : 'a' + tt;
                        if (tt == T_DOOR && L.aux[y * LW_MAX + x] >= 200) ch = '=';
                        else if (tt == T_DOOR && L.aux[y * LW_MAX + x] >= 100) ch = '|';
                        if (x == px && (y == py || y == py - 1)) ch = 'K';
                        for (int e = 0; e < nents; e++) if (ents[e].alive && ents[e].type == E_PLATE && (int)(ents[e].x / TS) == x && (int)(ents[e].y / TS) == y) ch = '_';
                        fputc(ch, f);
                    }
                    fputc('\n', f);
                }
            }
            fflush(f);
            coopMode = 0; coopAssume = 0; coopInLevel = 0;
        }
    fprintf(f, "\nOnline (two connections through the public MQTT server): ");
    fflush(f);
    {
        static NetConn a, b;
        char ta[64], tb[64];
        snprintf(ta, sizeof ta, "pixelquest-coop/T%08x/a", (unsigned)rnd());
        snprintf(tb, sizeof tb, "pixelquest-coop/T%08x/b", (unsigned)rnd());
        netTestA = netTestB = 0;
        net_open(&a, ta, tb, net_test_a); net_open(&b, tb, ta, net_test_b);
        Uint32 t0 = SDL_GetTicks();
        while (SDL_GetTicks() - t0 < 20000 && !(netTestA && netTestB)) {
            net_pump(&a); net_pump(&b);
            if (a.st == NC_READY && b.st == NC_READY && (SDL_GetTicks() / 250) % 2 == 0) {
                MsgHello h = {'H', PQ_BUILD, 1, 0, 0};
                net_publish(&a, &h, sizeof h); net_publish(&b, &h, sizeof h);
            }
            if (a.st == NC_ERROR || b.st == NC_ERROR) break;
            SDL_Delay(20);
        }
        int ok = netTestA && netTestB;
        fprintf(f, "%s after %u ms (a: %s, b: %s)\n", ok ? "OK" : "FAIL", SDL_GetTicks() - t0, a.st == NC_READY ? "ready" : a.err, b.st == NC_READY ? "ready" : b.err);
        net_close(&a); net_close(&b);
        if (!ok) fails++;
    }
    fprintf(f, "\nWorld-record boards: ");
    {
        Board b; memset(&b, 0, sizeof b);
        const char *txt = "PQWR1\n900 BEA\n700 ANN\n800 BEA\nxx bad\n650 bad!name\n";
        board_parse(&b, (const u8 *)txt, (int)strlen(txt));
        int ok = b.n == 2 && b.e[0].frames == 700 && !strcmp(b.e[1].name, "BEA");
        ok &= board_merge(&b, "CAS", 750) && b.n == 3 && !strcmp(b.e[1].name, "CAS");
        ok &= !board_merge(&b, "CAS", 760) && board_merge(&b, "BEA", 600) && !strcmp(b.e[0].name, "BEA") && b.n == 3;
        for (int i = 0; i < 12; i++) { char nm[12]; snprintf(nm, sizeof nm, "P%d", i); board_merge(&b, nm, 1000 + i); }
        ok &= b.n == 10 && b.e[9].frames == 1006;
        fprintf(f, "parse/merge %s", ok ? "OK" : "FAIL"); if (!ok) fails++;
        static NetConn a, c;
        char topic[64]; snprintf(topic, sizeof topic, "pixelquest-wr/test/T%08x", (unsigned)rnd());
        net_open(&a, "pixelquest-wr/test/none", "x", NULL);
        Uint32 t0 = SDL_GetTicks(); int sent = 0; boardTestGot = 0;
        while (SDL_GetTicks() - t0 < 20000 && !boardTestGot) {
            net_pump(&a); if (c.st) net_pump(&c);
            if (a.st == NC_READY && !sent) { net_publish_to(&a, topic, "PQWR1\n1234 TEST\n", 16, 1); sent = SDL_GetTicks(); }
            if (sent && !c.st && SDL_GetTicks() - sent > 1000) { net_open(&c, topic, "x", NULL); c.ontopic = board_test_rx; }
            if (a.st == NC_ERROR || c.st == NC_ERROR) break;
            SDL_Delay(20);
        }
        fprintf(f, ", retained round trip %s after %u ms\n", boardTestGot ? "OK" : "FAIL", SDL_GetTicks() - t0);
        if (!boardTestGot) fails++;
        if (a.st == NC_READY) { net_publish_to(&a, topic, "", 0, 1); for (int i = 0; i < 10; i++) { net_pump(&a); SDL_Delay(20); } }
        net_close(&a); net_close(&c);
    }
    fprintf(f, "\nSave/load roundtrip: ");
    {
        SaveData a = SD; a.coins = 1234; a.powers[3] = 1;
        snprintf(savePath, sizeof savePath, "autotest_save.dat");
        testMode = 0; SD = a; save_write(); testMode = 1;
        SaveData b; int ok = save_read(&b) && b.coins == 1234 && b.powers[3] == 1 && b.maxhp == a.maxhp;
        remove(savePath);
        fprintf(f, "%s\n", ok ? "OK" : "FAIL"); if (!ok) fails++;
    }
    fprintf(f, "\nTOTAL FAILURES: %d\n", fails);
    if (f != stdout) fclose(f);
    printf("autotest finished with %d failures\n", fails);
    return fails ? 1 : 0;
}
static char shotDir[400];
static void shot(const char *name) {
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(fb, SW, SH, 32, SW * 4, SDL_PIXELFORMAT_ARGB8888);
    char p[512]; snprintf(p, sizeof p, "%s/%s.bmp", shotDir, name);
    if (s) { SDL_SaveBMP(s, p); SDL_FreeSurface(s); }
}
static void run_shots(void) {
    new_game(); for (int i = 0; i < 8; i++) SD.powers[i] = 1; SD.maxhp = 6; SD.worldsCleared = 5; SD.coins = 420;
    for (int w = 0; w < 5; w++) for (int l = 0; l < 5; l++) SD.done[w][l] = 1;
    SD.shard[0][1] = 1; SD.shards = 7;
    state = ST_TITLE; for (int i = 0; i < 90; i++) gframe++; draw(); shot("00_title");
    state = ST_MAP; mapW = 3; mapFocus = 1; mapL = 2; draw(); shot("01_map");
    shopOpen = 1; draw(); shot("02_shop"); shopOpen = 0;
    for (int i = 0; i < N_INTRO; i++) { state = ST_INTRO; slideIdx = i; slideChars = 999; slideT = 100; draw(); char n[32]; snprintf(n, sizeof n, "03_intro_%d", i); shot(n); }
    for (int i = 0; i < N_ENDING; i++) { state = ST_ENDING; slideIdx = i; slideChars = 999; slideT = 100; draw(); char n[32]; snprintf(n, sizeof n, "04_end_%d", i); shot(n); }
    for (int w = 0; w < 8; w++)
        for (int l = 0; l < 4; l++) {
            load_level(w, l, -1); flush_dialog(); bannerT = 0;
            for (int k = 0; k < 3; k++) {
                int tx = k == 0 ? 6 : (int)(L.w * (k == 1 ? 0.45f : 0.75f));
                int gy = find_ground_row(tx);
                for (int d = 1; gy < 0 && d < 30; d++) { gy = find_ground_row(tx + d); if (gy >= 0) tx += d; }
                if (gy < 0) gy = 12;
                P.x = (float)(tx * TS); P.y = (float)(gy * TS - 20); P.vx = P.vy = 0; P.safeX = P.x; P.safeY = P.y;
                camera_update(1);
                for (int fr = 0; fr < 50; fr++) { P.inv = 0; update_play(); flush_dialog(); }
                if (k == 1 && w >= 2) { P.attackT = 9; }
                draw(); char n[32]; snprintf(n, sizeof n, "L%d_%d_%c", w + 1, l + 1, 'a' + k); shot(n);
            }
        }
    for (int w = 0; w < 8; w++) {
        load_level(w, 4, -1); flush_dialog();
        P.x = (float)((L.arenaX + 6) * TS); P.y = 15 * TS - 22;
        for (int fr = 0; fr < 260; fr++) { P.inv = 100; update_play(); flush_dialog(); }
        draw(); char n[32]; snprintf(n, sizeof n, "B%d", w + 1); shot(n);
    }
    load_level(0, 0, -1); dialog_start(&d_meet, AF_NONE); dlgLine = 4; dlgChars = 999; draw(); shot("05_dialog");
    dialogActive = 0; state = ST_PAUSE; invOpen = 1; draw(); shot("06_inventory");
    invOpen = 0; draw(); shot("07_pause");
    state = ST_SETTINGS; settingsReturn = ST_PAUSE; draw(); shot("08_settings");
    state = ST_CREDITS; creditsY = 20; draw(); shot("09_credits");
    load_level(2, 0, -1); flush_dialog(); state = ST_POWER; powerT = 80; draw(); shot("10_powerget");
    state = ST_CLEAR; clearT = 80; levelCoins = 37; draw(); shot("11_clear");
    load_level(7, 4, -1); flush_dialog(); P.x = (float)((L.arenaX + 6) * TS); P.y = 15 * TS - 22;
    for (int fr = 0; fr < 30000 && !(B.active && B.id == 7 && B.phase == 2); fr++) { test_bot_hits(fr); update_play(); flush_dialog(); }
    for (int fr = 0; fr < 120; fr++) { P.inv = 100; update_play(); flush_dialog(); }
    draw(); shot("12_final_phase3");
}

static Uint64 loopFreq, loopLast;
static double loopAcc;
static void frame(void) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) running = 0;
        if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.scancode < SDL_NUM_SCANCODES) keyLatch[e.key.keysym.scancode] = 1;
        if (e.type == SDL_KEYDOWN && state == ST_COOP) coop_key(e.key.keysym.scancode);
        if (e.type == SDL_KEYDOWN && state == ST_TIMES) {
            if (boardEditing) board_key(e.key.keysym.scancode);
            else if (e.key.keysym.scancode == SDL_SCANCODE_N) board_edit_start();
        }
        if (e.type == SDL_KEYDOWN && (e.key.keysym.scancode == SDL_SCANCODE_F11 || (e.key.keysym.scancode == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT)))) { ST.fullscreen ^= 1; apply_video(); settings_write(); }
        if (e.type == SDL_CONTROLLERDEVICEADDED) { int i = e.cdevice.which; if (i >= 0 && i < 4 && !pads[i] && SDL_IsGameController(i)) { pads[i] = SDL_GameControllerOpen(i); if (pads[i]) toast("Controller verbonden!"); } }
        if (e.type == SDL_CONTROLLERDEVICEREMOVED) { for (int p = 0; p < 4; p++) if (pads[p] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[p])) == e.cdevice.which) { SDL_GameControllerClose(pads[p]); pads[p] = NULL; } }
#ifdef PQ_NATIVE_TOUCH
        if (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION || e.type == SDL_FINGERUP) {
            float gx, gy;
#ifdef PQ_IOS
            gx = e.tfinger.x * SW; gy = e.tfinger.y * SH;   /* already relative to the picture */
#else
            int ow = SW, oh = SH; SDL_GetRendererOutputSize(ren, &ow, &oh);
            float sc = fminf((float)ow / SW, (float)oh / SH), offx = (ow - SW * sc) / 2, offy = (oh - SH * sc) / 2;
            gx = (e.tfinger.x * ow - offx) / sc; gy = (e.tfinger.y * oh - offy) / sc;
#endif
            touch_finger((long long)e.tfinger.fingerId, gx, gy, e.type != SDL_FINGERUP);
        }
#endif
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && state == ST_PLAY) { state = ST_PAUSE; pauseSel = 0; invOpen = 0; }
    }
    const double step = 1.0 / 60.0;
    Uint64 now = SDL_GetPerformanceCounter();
    loopAcc += (double)(now - loopLast) / loopFreq; loopLast = now;
    if (loopAcc > 0.25) loopAcc = 0.25;
    int steps = 0;
    while (loopAcc >= step && steps < 5) { poll_input(); update(); loopAcc -= step; steps++; }
#ifndef __EMSCRIPTEN__
    if (!steps) { SDL_Delay(1); return; }
#endif
    draw();
    touch_draw();
    SDL_UpdateTexture(tex, NULL, fb, SW * 4);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, NULL, NULL);
    SDL_RenderPresent(ren);
}

#ifdef PQ_IOS
int pq_main(int argc, char **argv);
#define main pq_main
#endif
int main(int argc, char **argv) {
    int autotest = 0, shots = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--autotest")) autotest = 1;
        if (!strcmp(argv[i], "--coopbot") && i + 1 < argc) {
            const char *code = argv[++i];
            testMode = 1; SDL_Init(0); font_init(); art_init(); freopen("coopbot.txt", "w", stdout); rng_s ^= (u32)time(NULL) | 1u;
            snprintf(coopCode, sizeof coopCode, "%.4s", code);
            for (char *c = coopCode; *c; c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
            coopHost = 0; coop_enter_mode(); coop_connect();
            state = ST_COOP; coopStep = CO_JOINWAIT;
            printf("coopbot build %d joining room %s\n", PQ_BUILD, coopCode); fflush(stdout);
            Uint32 t0 = SDL_GetTicks(), lastLog = 0, startPlay = 0;
            int lastState = -1, lastNet = -1;
            while (SDL_GetTicks() - t0 < 90000) {
                memcpy(kprev, kdown, sizeof kdown); memset(kdown, 0, sizeof kdown);
                if (state == ST_PLAY) {
                    if (!startPlay) startPlay = SDL_GetTicks();
                    Uint32 el = SDL_GetTicks() - startPlay;
                    if (el > 1500 && el < 4500) kdown[K_RIGHT] = 1;
                    if (el > 2500 && el < 2800) kdown[K_JUMP] = 1;
                }
                if (dialogActive) { dialogActive = 0; dialog_after(dlgAfter); }
                update();
                if (coopNet.st != lastNet) { lastNet = coopNet.st; printf("net state %d %s\n", lastNet, coopNet.err); fflush(stdout); }
                if (state != lastState) { lastState = state; printf("game state %d (step %d)%s\n", state, coopStep, coopPeerAlive ? " partner online" : ""); fflush(stdout); }
                if (SDL_GetTicks() - lastLog > 1000) {
                    lastLog = SDL_GetTicks();
                    printf("t=%2us peer=%d peerBuild=%d level=%d me=(%.0f,%.0f) partner=(%.0f,%.0f) partnerLevel=%d\n", (SDL_GetTicks() - t0) / 1000, coopPeerAlive, coopPeerBuild, coop_lvl_id(), P.x, P.y, PR.x, PR.y, PR.lvl);
                    fflush(stdout);
                }
                if (coopNet.st == NC_ERROR) break;
                SDL_Delay(16);
            }
            coop_leave();
            SDL_Quit();
            return 0;
        }
        if (!strcmp(argv[i], "--shots") && i + 1 < argc) { shots = 1; snprintf(shotDir, sizeof shotDir, "%s", argv[++i]); }
    }
    rng_s ^= (u32)time(NULL) | 1u;
    font_init();
    art_init();
    art_bosses();
    if (autotest || shots) {
        testMode = 1;
        SDL_Init(0);
        int r = 0;
        if (autotest) r = run_autotest();
        if (shots) run_shots();
        SDL_Quit();
        return r;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef __EMSCRIPTEN__
    snprintf(savePath, sizeof savePath, "pixelquest_save");
    snprintf(setPath, sizeof setPath, "pixelquest_settings");
    snprintf(timesPath, sizeof timesPath, "pixelquest_times");
    snprintf(coopPath, sizeof coopPath, "pixelquest_coop");
    snprintf(boardPath, sizeof boardPath, "pixelquest_board");
#else
    char *pref = SDL_GetPrefPath("PixelQuest", "EightPowers");
    snprintf(savePath, sizeof savePath, "%ssave.dat", pref ? pref : "");
    snprintf(setPath, sizeof setPath, "%ssettings.dat", pref ? pref : "");
    snprintf(timesPath, sizeof timesPath, "%stimes.dat", pref ? pref : "");
    snprintf(coopPath, sizeof coopPath, "%scoop.dat", pref ? pref : "");
    snprintf(boardPath, sizeof boardPath, "%sboard.dat", pref ? pref : "");
    if (pref) SDL_free(pref);
#endif
    settings_read();
    times_read();
    board_init();
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    win = SDL_CreateWindow("Pixel Quest: The Eight Powers", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, SW * ST.scale, SH * ST.scale, SDL_WINDOW_RESIZABLE | (ST.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_RenderSetLogicalSize(ren, SW, SH);
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__) || defined(__SWITCH__)
    SDL_RenderSetIntegerScale(ren, SDL_FALSE); /* fill the screen, no black borders */
#else
    SDL_RenderSetIntegerScale(ren, SDL_TRUE);
#endif
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SW, SH);
    {   /* window icon: the light crystal */
        Sprite ic = sp_new(32, 32);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) ic.px[y * 32 + x] = sShard.px[(y / 2) * 12 + (x / 2 - 2 >= 0 && x / 2 - 2 < 12 ? x / 2 - 2 : 0)] * (x / 2 - 2 >= 0 && x / 2 - 2 < 12);
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(ic.px, 32, 32, 32, 128, SDL_PIXELFORMAT_ARGB8888);
        if (s) { SDL_SetWindowIcon(win, s); SDL_FreeSurface(s); }
    }
    audio_init();
    audio_set_volume(ST.music, ST.sfx);
    for (int i = 0; i < SDL_NumJoysticks() && i < 4; i++) if (SDL_IsGameController(i)) pads[i] = SDL_GameControllerOpen(i);
    if (!save_read(&SD)) memset(&SD, 0, sizeof SD);
    menuSel = SD.magic ? 0 : 1;
#ifdef __EMSCRIPTEN__
    js_touch_init(&touchMask);
#endif
    state = ST_TITLE;
    music_play(TR_TITLE);
    loopFreq = SDL_GetPerformanceFrequency(); loopLast = SDL_GetPerformanceCounter();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame, 0, 1);
#else
    while (running) frame();
#endif
    if (coopMode) coop_leave();
    if (state == ST_PLAY || state == ST_PAUSE) save_write();
    settings_write();
    SDL_Quit();
    return 0;
}
