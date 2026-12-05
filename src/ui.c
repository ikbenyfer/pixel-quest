/* UI: dialogue system, HUD, cutscenes, title, world map, shop, pause, inventory, settings, credits */
enum { AF_NONE, AF_BOSS_DONE, AF_POWER_DONE, AF_INTRO_DONE, AF_FINALE };
static const Dialog *dlg;
static int dlgLine, dlgChars, dlgAfter, dlgT;
static void dialog_after(int after);
static void dialog_start(const Dialog *d, int after) {
    if (!d || d->n == 0) { dialog_after(after); return; }
    dlg = d; dlgLine = 0; dlgChars = 0; dlgAfter = after; dialogActive = 1; dlgT = 0;
}
static void dialog_update(void) {
    if (!dialogActive) return;
    const Line *ln = &dlg->lines[dlgLine];
    int len = utf8_len(ln->text);
    dlgT++;
    if (PRESSED(K_PAUSE) && dlgT > 4) { /* skip the whole conversation */
        dialogActive = 0; npcTalkCD = 30; sfx(SFX_MOVE); dialog_after(dlgAfter); return;
    }
    if (dlgChars < len) {
        dlgChars += DOWN(K_CONFIRM) || DOWN(K_JUMP) ? 2 : 1;
        if (dlgChars % 3 == 0) sfx(ln->who == SPK_LUMI || ln->who == SPK_NEREA ? SFX_BLIP3 : (ln->who == SPK_KAEL || ln->who == SPK_FENN || ln->who == SPK_MARA) ? SFX_BLIP : SFX_BLIP2);
        if (dlgChars > len) dlgChars = len;
        if (PRESSED(K_CONFIRM) && dlgT > 6) dlgChars = len;
    } else if (PRESSED(K_CONFIRM) || PRESSED(K_JUMP) || PRESSED(K_ATTACK)) {
        dlgLine++; dlgChars = 0; dlgT = 0;
        sfx(SFX_MOVE);
        if (dlgLine >= dlg->n) { dialogActive = 0; npcTalkCD = 30; dialog_after(dlgAfter); }
    }
}
static void draw_dialog(void) {
    if (!dialogActive) return;
    const Line *ln = &dlg->lines[dlgLine];
    int x = 8, y = SH - 64, w = SW - 16, h = 58;
    panel(x, y, w, h, C(0x161028), C(0x6a5a9a), C(0x9a8ac8));
    int tx = x + 10;
    if (ln->who != SPK_NONE) {
        panel(x + 6, y + 6, 46, 46, C(0x2a2040), C(0x8a7ab8), C(0xb8a8e0));
        Sprite *pt = &portrait[ln->who];
        int bob = (dlgChars < utf8_len(ln->text) && (dlgT / 5) % 2) ? 1 : 0;
        blit(pt, x + 9, y + 9 - bob, 0);
        if (ln->who == SPK_LUMI) glow(x + 29, y + 29, 22, C(0x9af0ff), 0.3f);
        tx = x + 60;
        draw_text_sh(tx, y + 7, SPK_NAMES[ln->who], SPK_COL[ln->who]);
    }
    char lines[6][128];
    int n = wrap_text(ln->text, w - (tx - x) - 12, lines, 6);
    int left = dlgChars;
    for (int i = 0; i < n && left > 0; i++) {
        int l = utf8_len(lines[i]);
        draw_text_n(tx, y + 19 + i * 10, lines[i], C(0xf4f0ff), left);
        left -= l + 1;
    }
    { const char *hint = "[Esc] overslaan"; draw_text(x + w - 8 - text_w(hint), y + 6, hint, C(0x6a5a8a)); }
    if (dlgChars >= utf8_len(ln->text) && (gframe / 16) % 2) { int ax = x + w - 14, ay = y + h - 10; rectf(ax, ay, 5, 1, C(0xfff0a0)); rectf(ax + 1, ay + 1, 3, 1, C(0xfff0a0)); pset(ax + 2, ay + 2, C(0xfff0a0)); }
}

/* ---------- HUD ---------- */
static void draw_hud(void) {
    /* hearts */
    for (int i = 0; i < SD.maxhp; i++) blit(i < P.hp ? &sHeart : &sHeartE, 6 + i * 10, 6, 0);
    if (P.hp == 1 && (gframe / 10) % 2 && !P.dead) blit_ex(&sHeart, 6, 6, 0, 255, 1, C(0xffffff), 0);
    /* coins + shard */
    blit(&sCoin[(gframe / 8) % 4], 6, 17, 0);
    char s[64]; snprintf(s, sizeof s, "x %d", levelCoins);
    draw_text_sh(18, 18, s, C(0xffe27a));
    if (L.hasShard) { Sprite *sh = &sShard; if (levelShard || SD.shard[L.world][L.idx]) blit(sh, 58, 14, 0); else blit_ex(sh, 58, 14, 0, 110, 1, C(0x3a3a50), 0); }
    /* level name small */
    snprintf(s, sizeof s, "%d-%d", L.world + 1, L.idx + 1);
    draw_text_sh(SW - 6 - text_w(s), 6, s, C(0xd8d0f0));
    if (ST.timer) {
        int cs = (levelFrames % 60) * 100 / 60, sec = levelFrames / 60;
        snprintf(s, sizeof s, "%d:%02d.%02d", sec / 60, sec % 60, cs); draw_text_sh(SW - 6 - text_w(s), 16, s, C(0xfff6e0));
        int ts = SD.playFrames / 60;
        snprintf(s, sizeof s, "totaal %d:%02d:%02d", ts / 3600, (ts / 60) % 60, ts % 60); draw_text_sh(SW - 6 - text_w(s), 26, s, C(0x9a90b8));
        int pb = TM.lv[L.world][L.idx][0];
        if (pb) { int ps = pb / 60; snprintf(s, sizeof s, "record %d:%02d.%02d", ps / 60, ps % 60, (pb % 60) * 100 / 60); draw_text_sh(SW - 6 - text_w(s), 36, s, levelFrames < pb ? C(0x8af07a) : C(0xe8707a)); }
        const Board *wb = &boards[L.world * 5 + L.idx];
        if (!coopMode && wb->n) { int wr = wb->e[0].frames, ws = wr / 60; snprintf(s, sizeof s, "WR %d:%02d.%02d %s", ws / 60, ws % 60, (wr % 60) * 100 / 60, wb->e[0].name); draw_text_sh(SW - 6 - text_w(s), pb ? 46 : 36, s, levelFrames < wr ? C(0xffd060) : C(0x9a90b8)); }
    }
    /* power bar */
    int bx = 6, by = SH - 22;
    int any = 0; for (int i = 0; i < 8; i++) any |= SD.powers[i];
    if (any) {
        panel(bx - 3, by - 3, 8 * 15 + 5, 21, WITHA(C(0x161028), 220), C(0x4a3a6a), C(0x6a5a8a));
        for (int i = 0; i < 8; i++) {
            int x = bx + i * 15, y = by;
            rectf(x, y, 14, 14, C(0x0e0a18));
            if (SD.powers[i]) {
                blit(&sPowerIcon[i], x + 1, y + 1, 0);
                if (pcd[i] > 0) { int hh = 14 * pcd[i] / PCD_MAX[i]; rectf(x, y + 14 - hh, 14, hh, WITHA(C(0x000000), 150)); }
                if (i == P.sel) { rectl(x - 1, y - 1, 16, 16, POWER_COL[i]); if ((gframe / 20) % 2) rectl(x - 2, y - 2, 18, 18, WITHA(POWER_COL[i], 120)); }
            } else { rectf(x + 5, y + 6, 4, 4, C(0x3a3050)); rectl(x + 5, y + 3, 4, 4, C(0x3a3050)); }
        }
        const char *pn = POWER_NAMES[P.sel];
        if (SD.powers[P.sel]) { char t[64]; snprintf(t, sizeof t, "%s  %s", pn, P.sel == 0 ? "[SHIFT]" : "[C]"); draw_text_sh(bx, by - 14, t, POWER_COL[P.sel]); }
        if (all_powers()) {
            int nx = bx + 8 * 15 + 6, w = 50;
            draw_text_sh(nx, by - 1, "NOVA", P.nova >= 100 && (gframe / 8) % 2 ? C(0xffffff) : C(0xb0a0ff));
            rectf(nx, by + 9, w, 4, C(0x1a1028));
            int f = w * P.nova / 100;
            for (int i = 0; i < f; i++) rectf(nx + i, by + 9, 1, 4, POWER_COL[(i * 8 / w + gframe / 6) % 8]);
            if (P.nova >= 100) draw_text_sh(nx + w + 4, by + 5, "[V]", C(0xffffff));
        }
    }
    /* active effect timers */
    int ey = 30;
    if (P.shiftT > 0) { draw_text_sh(6, ey, "SCHADUW", C(0xc47aff)); rectf(50, ey + 3, P.shiftT / 4, 3, C(0xc47aff)); ey += 9; }
    if (timeStopT > 0) { draw_text_sh(6, ey, "TIJD", C(0xf4d47a)); rectf(50, ey + 3, timeStopT / 5, 3, C(0xf4d47a)); ey += 9; }
    if (lightRevealT > 0 && has_power(PW_LIGHT)) { draw_text_sh(6, ey, "LICHT", C(0xfff6b0)); rectf(50, ey + 3, lightRevealT / 8, 3, C(0xfff6b0)); ey += 9; }
    if (P.shieldT > 0) { draw_text_sh(6, ey, "SCHILD", C(0x8ae0ff)); rectf(50, ey + 3, P.shieldT / 5, 3, C(0x8ae0ff)); ey += 9; }
    boss_draw_bar();
    /* signs */
    for (int i = 0; i < nents; i++) {
        Ent *e = &ents[i];
        if (!e->alive || e->type != E_SIGN || !e->st || dialogActive) continue;
        static const char *how[8] = {"Dash erdoorheen met [SHIFT]", "Bevries het water met IJs [C]", "Verbrand het of steek de fakkel aan [C]", "Zweef omhoog in de windstroom (springen vasthouden)", "Zwem met Water Mastery - je adem raakt niet op", "Gebruik Shadow Shift [C] om erdoor te gaan", "Zet de tijd stil met Time Control [C]", "Schijn met Light Ascension [C]"};
        char t[160];
        if (has_power(e->a)) snprintf(t, sizeof t, "%s: %s", POWER_NAMES[e->a], how[e->a]);
        else snprintf(t, sizeof t, "Hier heb je %s nodig. Kom later terug!", POWER_NAMES[e->a]);
        int w = text_w(t) + 16;
        panel(SW / 2 - w / 2, 30, w, 18, C(0x1a1430), POWER_COL[e->a], C(0xffffff));
        draw_text_c(SW / 2, 35, t, C(0xffffff));
        break;
    }
    /* toast */
    if (toastT > 0) {
        toastT--;
        int w = text_w(toastMsg) + 16, y = toastT > 140 ? 12 - (toastT - 140) : (toastT < 10 ? 12 - (10 - toastT) * 3 : 12);
        char tl[2][128]; int n = 1;
        if (w > SW - 20) { w = SW - 20; n = wrap_text(toastMsg, w - 12, tl, 2); if (n < 1) n = 1; }
        panel(SW / 2 - w / 2, y + 40, w, 8 + n * 10, C(0x221a3a), C(0xc8a0ff), C(0xffffff));
        if (n == 1 && text_w(toastMsg) + 16 <= SW - 20) draw_text_c(SW / 2, y + 45, toastMsg, C(0xfff0c0));
        else for (int i = 0; i < n; i++) draw_text_c(SW / 2, y + 45 + i * 10, tl[i], C(0xfff0c0));
    }
    /* level banner */
    if (bannerT > 0) {
        bannerT--;
        int a = bannerT > 150 ? (180 - bannerT) * 8 : bannerT < 30 ? bannerT * 8 : 255;
        a = clampi(a, 0, 255);
        char t[96]; snprintf(t, sizeof t, coopMode ? "SAMEN %d-%d" : "WERELD %d-%d", L.world + 1, L.idx + 1);
        rectf(0, 64, SW, 44, WITHA(C(0x0a0614), a * 3 / 5));
        rectf(0, 64, SW, 1, WITHA(POWER_COL[L.world], a)); rectf(0, 107, SW, 1, WITHA(POWER_COL[L.world], a));
        draw_text_big_c(SW / 2, 70, coopMode && L.idx < 4 ? COOP_NAMES[L.world][L.idx] : LEVEL_NAMES[L.world][L.idx], WITHA(C(0xfff4e0), a), WITHA(C(0x1a1028), a), 2);
        draw_text_c(SW / 2, 92, t, WITHA(C(0xb8a8e0), a));
    }
    if (PQ_saveFlash > 0) { PQ_saveFlash--; if ((PQ_saveFlash / 6) % 2 || PQ_saveFlash > 40) { blit(&sShard, SW - 64, SH - 18, 0); draw_text_sh(SW - 50, SH - 14, "Opgeslagen", C(0xa8f0ff)); } }
}

/* ---------- cutscene scenes ---------- */
static void scene_temple(int t, int broken) {
    int cx = SW / 2, base = 150;
    rectf(cx - 60, base, 120, 12, C(0xc8c0e0)); rectf(cx - 50, base - 6, 100, 6, C(0xe0d8f4));
    if (!broken) {
        for (int k = 0; k < 6; k++) rectf(cx - 46 + k * 18, base - 60, 8, 54, C(0xd8d0f0));
        for (int y = 0; y < 22; y++) rectf(cx - 56 + y * 2, base - 82 + y, 112 - y * 4, 1, C(0xe8e0ff));
        glow(cx, base - 30, 30, C(0xa8f0ff), 0.8f);
        circf(cx, base - 30, 7, C(0xe8fcff));
    } else {
        for (int k = 0; k < 6; k++) { int h = 10 + (k * 23) % 40; rectf(cx - 46 + k * 18, base - h, 8, h, C(0x9a92b0)); }
        for (int k = 0; k < 12; k++) rectf(cx - 70 + (k * 37) % 140, base - 4 - (k % 3) * 3, 6 + k % 4, 4, C(0x7a7290));
    }
}
static void draw_scene(int id, int t) {
    switch (id) {
    case 0: case 1: {
        grad_rows(0, SH, C(0x2a3a8a), C(0xf0c8a0));
        blit(&bgFar[3], -((t / 3) % BGW), 30, 0); blit(&bgFar[3], BGW - ((t / 3) % BGW), 30, 0);
        blit(&bgMid[0], -((t / 2) % BGW), 40, 0); blit(&bgMid[0], BGW - ((t / 2) % BGW), 40, 0);
        scene_temple(t, 0);
        for (int i = 0; i < 8; i++) {
            float a = t * 0.02f + i * 0.785f;
            int ox = SW / 2 + (int)(cosf(a) * 70), oy = 110 + (int)(sinf(a) * 22);
            glow(ox, oy, 14, POWER_COL[i], 0.7f); circf(ox, oy, 3, POWER_COL[i]); pset(ox, oy, C(0xffffff));
        }
        if (id == 1) for (int i = 0; i < 8; i++) { int gx2 = 70 + i * 34; rectf(gx2, 150, 10, 18, C(0x3a2a5a)); circf(gx2 + 5, 147, 4, C(0x3a2a5a)); glow(gx2 + 5, 158, 12, POWER_COL[i], 0.5f); }
        break; }
    case 2: {
        grad_rows(0, SH, C(0x08040f), C(0x3a1440));
        scene_temple(t, 0);
        int mx = SW / 2 - 48, my = 20 + (int)(sinf(t * 0.03f) * 3);
        glow(SW / 2, 70, 90, C(0x6a2aff), 0.5f);
        blit_ex(&bMalBig, mx, my, 0, 230, 0, 0, 0);
        for (int k = 0; k < 20; k++) { float a = k * 0.314f + t * 0.01f; pset(SW / 2 + (int)(cosf(a) * (90 + (k * 7) % 30)), 70 + (int)(sinf(a) * 50), C(0xc47aff)); }
        break; }
    case 3: {
        grad_rows(0, SH, C(0x12081e), C(0x5a1a3a));
        scene_temple(t, 1);
        for (int i = 0; i < 8; i++) {
            float a = -2.6f + i * 0.75f, d = fminf(t * 1.5f, 260);
            int ox = SW / 2 + (int)(cosf(a) * d), oy = 120 + (int)(sinf(a) * d * 0.6f);
            for (int k = 1; k < 12; k++) { int tx2 = SW / 2 + (int)(cosf(a) * (d - k * 6)), ty2 = 120 + (int)(sinf(a) * (d - k * 6) * 0.6f); padd(tx2, ty2, WITHA(POWER_COL[i], 200 - k * 15)); }
            glow(ox, oy, 12, POWER_COL[i], 0.8f); circf(ox, oy, 3, POWER_COL[i]);
        }
        if (t < 20) dim_screen(255 - t * 12);
        break; }
    case 4: {
        int ws[4] = {0, 4, 2, 6};
        for (int q = 0; q < 4; q++) {
            int x0 = (q % 2) * SW / 2, y0 = (q / 2) * SH / 2;
            for (int y = 0; y < SH / 2; y++) for (int x = 0; x < SW / 2; x++) {
                u32 c = bgMid[ws[q]].px[(y * 2 % SH) * BGW + (x + t / 2) % BGW];
                u32 s2 = bgFar[ws[q]].px[(y * 2 % SH) * BGW + (x + t / 4) % BGW];
                u32 base = mixc(WP[ws[q]].sky1, WP[ws[q]].sky2, (float)y / (SH / 2));
                u32 o = CA(c) ? c : CA(s2) ? s2 : base;
                int g = (CR(o) + CG(o) + CB(o)) / 3;
                fb[(y0 + y) * SW + x0 + x] = mixc(o, RGBA(g, g, g, 255), fminf(1, t / 120.f) * 0.85f);
            }
        }
        rectf(SW / 2 - 1, 0, 2, SH, C(0x0a0612)); rectf(0, SH / 2 - 1, SW, 2, C(0x0a0612));
        break; }
    case 5: {
        grad_rows(0, SH, C(0x2a1a4a), C(0xf08a5a));
        glow(300, 150, 60, C(0xffb070), 0.6f); circf(300, 150, 16, C(0xffd8a0));
        blit(&bgFar[0], 0, 40, 0);
        rectf(0, 165, SW, 51, C(0x2a4a2a)); rectf(0, 165, SW, 2, C(0x4a7a3a));
        for (int k = 0; k < 4; k++) {
            int hx = 30 + k * 90, hy = 130 + (k & 1) * 6;
            rectf(hx, hy, 50, 36, C(0x8a6a4a)); for (int y = 0; y < 20; y++) rectf(hx - 6 + y, hy - y, 62 - y * 2, 1, C(0xa03a2a));
            rectf(hx + 10, hy + 12, 8, 8, C(0xffd870)); rectf(hx + 32, hy + 18, 10, 18, C(0x4a3020)); glow(hx + 14, hy + 16, 12, C(0xffb040), 0.5f);
        }
        blit(&npcSpr[NPC_MARA][(t / 30) % 2], 150, 140, 0);
        blit(&kael[(t / 30) % 2 ? KA_IDLE0 : KA_IDLE1], 180, 142, 1);
        glow(184, 156, 14, C(0x9af8ff), 0.6f + 0.2f * sinf(t * 0.1f));
        break; }
    case 6: {
        grad_rows(0, SH, C(0x000000), C(0x2a0c40));
        for (int k = 0; k < 80; k++) padd((int)(hash2(k, 3, 3) * SW), (int)(hash2(k, 4, 3) * SH), WITHA(C(0xffffff), 150));
        rectf(0, 170, SW, 46, C(0x15102a)); rectf(0, 170, SW, 2, C(0x8676ff));
        int cx = SW / 2, cy = 120;
        for (int i = 0; i < 8; i++) { float a = 3.14159f + i * 3.14159f / 7; int sx = cx + (int)(cosf(a) * 170), sy = cy + (int)(sinf(a) * 110) + 60; line_add(sx, sy, cx, cy, WITHA(POWER_COL[i], 200)); line_add(sx + 1, sy, cx + 1, cy, WITHA(POWER_COL[i], 120)); }
        glow(cx, cy, 40 + (int)(sinf(t * 0.1f) * 6), C(0xffffff), 0.9f);
        blit(&kael[KA_GLIDE], cx - 30, 148, 0);
        blit(&bMal[0], cx + 14, 118, 1);
        blit(&sLumi[(t / 8) % 2], cx - 6, cy - 30, 0); glow(cx, cy - 25, 14, C(0x9af0ff), 0.6f);
        break; }
    case 7: {
        grad_rows(0, SH, C(0x05020c), C(0x3a1a5a));
        int rw = imax(0, 60 - t / 3);
        for (int y = 0; y < 60; y++) { int w = rw * (60 - y) / 60; rectf(SW / 2 - w, 20 + y, w * 2, 1, C(0x000000)); }
        for (int y = 0; y < SH; y++) { int w = 8 + (int)(sinf(y * 0.1f + t * 0.3f) * 3); rect_add(SW / 2 - w, y, w * 2, 1, WITHA(C(0xfff6d0), 230)); }
        glow(SW / 2, 40, 60, C(0xffffff), 0.8f);
        if (t > 150) dim_screen(0) ;
        break; }
    case 8: {
        grad_rows(0, SH, C(0x1a1040), C(0x6a5aa0));
        for (int k = 0; k < 40; k++) { float a = k * 0.5f + t * 0.01f; int px = SW / 2 + (int)(cosf(a) * (20 + k * 3)), py = 100 + (int)(sinf(a * 1.3f) * (10 + k * 2)) - (t / 3 + k * 5) % 120; padd(px, py, WITHA(C(0xfff0c0), 200)); }
        glow(SW / 2, 110, 30, C(0x9af0ff), 0.7f);
        blit_scaled(&sLumi[(t / 10) % 2], SW / 2 - 14, 98, 2, 0);
        break; }
    case 9: {
        grad_rows(0, SH, C(0x5bb8ec), C(0xe4f6e8));
        blit(&bgFar[0], -((t / 4) % BGW), 0, 0); blit(&bgFar[0], BGW - ((t / 4) % BGW), 0, 0);
        blit(&bgMid[0], -((t / 2) % BGW), 10, 0); blit(&bgMid[0], BGW - ((t / 2) % BGW), 10, 0);
        rectf(0, 176, SW, 40, C(0x3d9a44)); rectf(0, 176, SW, 2, C(0x86d65a));
        for (int k = 0; k < 30; k++) { int fx = (k * 53) % SW, fy = 182 + (k * 7) % 28; rectf(fx, fy, 3, 3, (k & 1) ? C(0xf6d860) : C(0xe86a96)); }
        break; }
    case 10: {
        grad_rows(0, SH, C(0x7ab8f0), C(0xffe6c4));
        scene_temple(t, 0);
        rectf(0, 162, SW, 54, C(0x52c464)); rectf(0, 162, SW, 2, C(0xa6f07a));
        int npcs[4] = {NPC_HALVARD, NPC_IGNIS, NPC_NEREA, NPC_FENN};
        for (int k = 0; k < 4; k++) blit(&npcSpr[npcs[k]][(t / 25 + k) % 2], 60 + k * 26 + (k > 1 ? 160 : 0), 138, k > 1);
        break; }
    case 11: {
        grad_rows(0, SH / 2, C(0x3a2a7a), C(0xffa060)); grad_rows(SH / 2, SH, C(0xffa060), C(0xffe0a0));
        glow(SW / 2, 120, 70, C(0xffd080), 0.7f); circf(SW / 2, 120, 22, C(0xfff0c0));
        blit(&bgFar[0], 0, 60, 0);
        for (int x = 0; x < SW; x++) { int h = 170 - (int)(30 * expf(-((x - 120) * (x - 120)) / 6000.f)); rectf(x, h, 1, SH - h, C(0x1a2a1a)); }
        blit_ex(&kael[KA_IDLE0], 112, 118, 0, 255, 1, C(0x0a100a), 0);
        blit_ex(&sLumi[(t / 8) % 2], 132, 112 + (int)(sinf(t * 0.05f) * 2), 0, 255, 0, 0, 0); glow(139, 118, 12, C(0x9af0ff), 0.6f);
        break; }
    }
}
static int slideIdx, slideChars, slideT, slideMode; /* 0 intro, 1 ending */
static void draw_slide_text(const char *text, int chars) {
    char lines[5][128];
    int n = wrap_text(text, SW - 48, lines, 5);
    int h = n * 10 + 14, y = SH - h - 8;
    panel(16, y, SW - 32, h, WITHA(C(0x0e0a1a), 230), C(0x5a4a7a), C(0x8a7aaa));
    int left = chars;
    for (int i = 0; i < n && left > 0; i++) { draw_text_n(26, y + 7 + i * 10, lines[i], C(0xf4ecff), left); left -= utf8_len(lines[i]) + 1; }
}

/* ---------- title ---------- */
static int menuSel, menuT;
static int settingsReturn;
static void draw_logo(int y) {
    const char *t1 = "PIXEL QUEST";
    int w = text_w_big(t1, 4), x = SW / 2 - w / 2;
    for (int dy = -1; dy <= 2; dy++) for (int dx = -1; dx <= 1; dx++) draw_text_big(x + dx * 1, y + dy * 1 + 2, t1, C(0x1a0a2a), 4);
    for (int k = 0; k < 4; k++) {
        /* vertical gradient by drawing in bands with clip via rect overlay */
        draw_text_big(x, y, t1, k == 0 ? C(0xffe8a0) : C(0xffe8a0), 4);
    }
    /* gradient tint over glyph pixels */
    for (int yy = y; yy < y + 32; yy++) for (int xx = x; xx < x + w; xx++) { u32 c = fb[yy * SW + xx]; if (c == C(0xffe8a0)) fb[yy * SW + xx] = mixc(C(0xfff6d0), C(0xff8a3a), (float)(yy - y) / 30.f); }
    const char *t2 = "THE EIGHT POWERS";
    draw_text_big_c(SW / 2, y + 36, t2, C(0xd8e8ff), C(0x1a0a2a), 2);
    for (int i = 0; i < 8; i++) { float a = gframe * 0.02f + i * 0.785f; int ox = SW / 2 + (int)(cosf(a) * 120), oy = y + 16 + (int)(sinf(a) * 30); glow(ox, oy, 10, POWER_COL[i], 0.6f); circf(ox, oy, 2, POWER_COL[i]); }
}
static const char *TITLE_ITEMS[7] = {"Verder spelen", "Nieuw spel", "Samen spelen (online)", "Instellingen", "Speedrun tijden", "Credits", "Afsluiten"};
static void draw_title(void) {
    int t = gframe;
    grad_rows(0, SH, C(0x2a3a8a), C(0xf0b890));
    for (int k = -1; k < 2; k++) { blit(&bgFar[0], k * BGW - (t / 6) % BGW, 20, 0); }
    for (int k = -1; k < 2; k++) { blit(&bgMid[0], k * BGW - (t / 3) % BGW, 30, 0); }
    for (int k = -1; k < 2; k++) { blit(&bgNear[0], k * BGW - (t / 2) % BGW, 40, 0); }
    rectf(0, 0, SW, SH, WITHA(C(0x10082a), 70));
    for (int i = 0; i < 30; i++) { int px = (int)(hash2(i, 9, 9) * SW + t * 0.3f * (1 + i % 3)) % SW, py = (int)(hash2(i, 8, 9) * SH + sinf(t * 0.02f + i) * 10); padd(px, py, WITHA(C(0xc8ff9a), 160)); }
    draw_logo(28);
    /* Kael and Lumi on a rock */
    rectf(40, 180, 60, 36, C(0x3a2a20)); rectf(40, 180, 60, 3, C(0x5ac85a));
    blit(&kael[(t / 30) % 2 ? KA_IDLE0 : KA_IDLE1], 62, 157, 0);
    int lx = 90 + (int)(sinf(t * 0.04f) * 6), ly = 148 + (int)(sinf(t * 0.07f) * 4);
    glow(lx, ly, 16, C(0x9af0ff), 0.6f); blit(&sLumi[(t / 8) % 2], lx - 7, ly - 6, 0);
    int has = SD.magic != 0;
    for (int i = 0; i < 7; i++) {
        int y = 112 + i * 14;
        int dis = i == 0 && !has;
        u32 c = dis ? C(0x6a6080) : (i == menuSel ? C(0xfff0a0) : C(0xe0d8f8));
        if (i == menuSel) { int w = text_w(TITLE_ITEMS[i]) + 20; panel(SW / 2 - w / 2, y - 4, w, 15, WITHA(C(0x1a1030), 200), C(0xc8a0ff), C(0xffffff)); blit(&sPowerIcon[(gframe / 30) % 8], SW / 2 - w / 2 - 14, y - 3, 0); }
        draw_text_c(SW / 2, y, TITLE_ITEMS[i], c);
    }
    draw_text_sh(SW - 150, SH - 11, "F11 = volledig scherm", C(0x8a80a8));
    { char vs[48]; snprintf(vs, sizeof vs, "v%s  build %d", PQ_VERSION, PQ_BUILD); draw_text_sh(6, SH - 11, vs, C(0x8a80a8)); }
}

/* ---------- world map ---------- */
static int mapW, mapL, mapFocus, shopOpen, shopSel;
static const int MAPPOS[8][2] = {{40, 150}, {82, 92}, {128, 150}, {170, 70}, {214, 140}, {256, 84}, {300, 146}, {344, 70}};
static int world_unlocked(int w) { return w <= SD.worldsCleared; }
static int level_unlocked(int w, int l) { return world_unlocked(w) && (l == 0 || SD.done[w][l - 1]); }
static int heart_price(void) { return 100 + SD.hpUpgrades * 75; }
static void draw_map(void) {
    int t = gframe;
    /* ocean of light */
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        float n = sinf(x * 0.05f + t * 0.02f) + sinf(y * 0.07f - t * 0.015f) + sinf((x + y) * 0.03f);
        fb[y * SW + x] = n > 1.4f ? C(0x3a5ab0) : n > 0.2f ? C(0x2a4090) : C(0x22347a);
    }
    for (int i = 0; i < 40; i++) padd((int)(hash2(i, 1, 4) * SW), (int)(hash2(i, 2, 4) * SH), WITHA(C(0xffffff), (int)(80 + 80 * sinf(t * 0.05f + i))));
    /* path */
    for (int w = 0; w < 7; w++) {
        int x0 = MAPPOS[w][0], y0 = MAPPOS[w][1], x1 = MAPPOS[w + 1][0], y1 = MAPPOS[w + 1][1];
        for (int k = 0; k <= 20; k++) { int px = x0 + (x1 - x0) * k / 20, py = y0 + (y1 - y0) * k / 20 - (int)(sinf(k * 0.157f) * 10); if (k % 2 == 0) rectf(px - 1, py - 1, 2, 2, world_unlocked(w + 1) ? C(0xfff0a0) : C(0x4a5a8a)); }
    }
    /* islands */
    for (int w = 0; w < 8; w++) {
        int x = MAPPOS[w][0], y = MAPPOS[w][1] + (int)(sinf(t * 0.03f + w) * 2);
        const WPal *p = &WP[w];
        int un = world_unlocked(w);
        circf(x, y + 6, 18, C(0x1a2050));
        circf(x, y, 17, un ? p->g2 : C(0x3a3a50));
        circf(x, y - 3, 15, un ? p->t1 : C(0x5a5a70));
        circf(x - 4, y - 6, 7, un ? p->t2 : C(0x6a6a80));
        if (un) { glow(x, y - 4, 26, POWER_COL[w], w == mapW ? 0.5f : 0.2f); blit(&sPowerIcon[w], x - 6, y - 10, 0); }
        else { rectf(x - 4, y - 6, 8, 7, C(0x2a2a3a)); rectl(x - 3, y - 11, 6, 6, C(0x2a2a3a)); }
        int done = 0; for (int l = 0; l < 5; l++) done += SD.done[w][l];
        if (done == 5) { blit(&sShard, x + 10, y - 22, 0); }
        if (w == mapW) { int by = y - 40 + (int)(sinf(t * 0.1f) * 3); blit(&kael[KA_IDLE0 + (t / 20) % 2], x - 8, by, 0); }
    }
    /* info panel */
    int px = 8, py = 6, pw = SW - 16, ph = 42;
    panel(px, py, pw, ph, WITHA(C(0x120c22), 235), POWER_COL[mapW], C(0xffffff));
    char s[128];
    snprintf(s, sizeof s, "WERELD %d: %s", mapW + 1, WP[mapW].name);
    draw_text_sh(px + 8, py + 6, s, C(0xfff0d0));
    snprintf(s, sizeof s, "Kracht: %s", WP[mapW].power);
    draw_text_sh(px + 8, py + 17, s, SD.powers[mapW] ? POWER_COL[mapW] : C(0x8a80a8));
    snprintf(s, sizeof s, "Munten: %d   Scherven: %d/32", SD.coins, SD.shards);
    draw_text_sh(px + pw - 8 - text_w(s), py + 6, s, C(0xffe27a));
    for (int l = 0; l < 5; l++) {
        int lx = px + 8 + l * 72, ly = py + 28;
        int un = level_unlocked(mapW, l);
        u32 c = !un ? C(0x5a5070) : (l == mapL && mapFocus ? C(0xfff0a0) : C(0xd8d0f0));
        if (l == mapL && mapFocus) rectf(lx - 2, ly - 2, 70, 12, WITHA(POWER_COL[mapW], 80));
        snprintf(s, sizeof s, "%d %s%s", l + 1, l == 4 ? "BAAS" : "", SD.done[mapW][l] ? " *" : "");
        draw_text(lx, ly, s, c);
        if (l < 4 && SD.shard[mapW][l]) blit(&sShard, lx + 56, ly - 4, 0);
    }
    if (mapFocus) { snprintf(s, sizeof s, "%s", level_unlocked(mapW, mapL) ? LEVEL_NAMES[mapW][mapL] : "Nog op slot"); draw_text_c(SW / 2, py + ph + 4, s, C(0xfff6e0)); }
    panel(8, SH - 20, SW - 16, 16, WITHA(C(0x120c22), 220), C(0x4a3a6a), C(0x6a5a8a));
    draw_text_c(SW / 2, SH - 16, mapFocus ? "</> Level   [Enter] Spelen   [Esc] Terug" : "</> Wereld   [Enter] Kies   [C] Fenn's Winkel   [Esc] Menu", C(0xc8c0e0));
    if (shopOpen) {
        dim_screen(140);
        int w = 250, h = 110, x = SW / 2 - w / 2, y = 50;
        panel(x, y, w, h, C(0x2a1a14), C(0xe8782a), C(0xffc080));
        blit(&portrait[SPK_FENN], x + 8, y + 8, 0);
        draw_text_sh(x + 54, y + 8, "Fenn's Winkel", C(0xffa040));
        draw_text(x + 54, y + 20, "\"Alles bijna eerlijk geprijsd!\"", C(0xe8d8c8));
        snprintf(s, sizeof s, "Jouw munten: %d", SD.coins);
        draw_text_sh(x + 54, y + 34, s, C(0xffe27a));
        int maxed = SD.hpUpgrades >= 4;
        if (maxed) snprintf(s, sizeof s, "Hartcontainer - UITVERKOCHT");
        else snprintf(s, sizeof s, "Hartcontainer (+1 hart): %d munten", heart_price());
        u32 c0 = shopSel == 0 ? C(0xfff0a0) : C(0xd8d0c0);
        draw_text_sh(x + 14, y + 58, shopSel == 0 ? ">" : " ", C(0xfff0a0)); draw_text_sh(x + 24, y + 58, s, c0);
        draw_text_sh(x + 14, y + 72, shopSel == 1 ? ">" : " ", C(0xfff0a0)); draw_text_sh(x + 24, y + 72, "Kletsen met Fenn", shopSel == 1 ? C(0xfff0a0) : C(0xd8d0c0));
        draw_text_sh(x + 14, y + 86, shopSel == 2 ? ">" : " ", C(0xfff0a0)); draw_text_sh(x + 24, y + 86, "Vertrekken", shopSel == 2 ? C(0xfff0a0) : C(0xd8d0c0));
        for (int i = 0; i < SD.maxhp; i++) blit(&sHeart, x + w - 14 - (SD.maxhp - i) * 10, y + 8, 0);
    }
}

/* ---------- pause / inventory / settings ---------- */
static int pauseSel, invOpen;
static const char *PAUSE_ITEMS[6] = {"Hervatten", "Krachten", "Instellingen", "Level opnieuw", "Naar wereldkaart", "Hoofdmenu"};
static const char *POWER_DESC[8] = {
    "[SHIFT] Dash: breekt gebarsten muren, combineert.",
    "[C] Bevriest water en vijanden. Omlaag+[C]: ijsplatform.",
    "[C] Vuurbal: verbrandt barricades en steekt fakkels aan.",
    "Dubbele sprong, zweven (spring vasthouden). [C] windstoot.",
    "Snel zwemmen, eindeloze adem. [C] stroom of schild.",
    "[C] Schaduwvorm: door schaduwmuren en -platforms.",
    "[C] Stopt platforms, pletters, zagen en vijanden even.",
    "[C] Lichtstraal: breekt leegte, toont lichtplatforms. [V] Nova."};
static void draw_inventory(void) {
    int x = 16, y = 10, w = SW - 32, h = SH - 20;
    panel(x, y, w, h, WITHA(C(0x120c22), 245), C(0x8a7ab8), C(0xc8b8f0));
    draw_text_c(SW / 2, y + 6, "KRACHTEN VAN AETHERIA", C(0xfff0c0));
    for (int i = 0; i < 8; i++) {
        int iy = y + 20 + i * 21;
        int has = SD.powers[i];
        rectf(x + 8, iy, 16, 16, C(0x0e0a18));
        if (has) blit(&sPowerIcon[i], x + 10, iy + 2, 0); else draw_text(x + 13, iy + 4, "?", C(0x5a5070));
        char s[64]; snprintf(s, sizeof s, "%d. %s", i + 1, has ? POWER_NAMES[i] : "???");
        draw_text_sh(x + 30, iy, s, has ? POWER_COL[i] : C(0x5a5070));
        draw_text(x + 30, iy + 9, has ? POWER_DESC[i] : "Nog niet gevonden.", has ? C(0xd0c8e8) : C(0x4a4060));
    }
    char s[64]; snprintf(s, sizeof s, "Scherven: %d/32", SD.shards);
    draw_text_sh(x + w - 8 - text_w(s), y + 6, s, C(0xa8f0ff));
}
static int setSel;
static const char *SET_ITEMS[8] = {"Muziek", "Geluidseffecten", "Schermschudden", "Volledig scherm", "Venstergrootte", "Speedrun-timer", "Savebestand wissen", "Terug"};
static void draw_settings(void) {
    dim_screen(160);
    int x = 60, y = 20, w = SW - 120, h = SH - 40;
    panel(x, y, w, h, C(0x161028), C(0x6a5a9a), C(0x9a8ac8));
    draw_text_c(SW / 2, y + 8, "INSTELLINGEN", C(0xfff0c0));
    for (int i = 0; i < 8; i++) {
        int iy = y + 26 + i * 15;
        u32 c = i == setSel ? C(0xfff0a0) : C(0xd8d0f0);
        if (i == setSel) rectf(x + 6, iy - 3, w - 12, 13, WITHA(C(0x8a6ad8), 70));
        draw_text_sh(x + 14, iy, SET_ITEMS[i], c);
        char v[32] = "";
        switch (i) {
        case 0: case 1: { int val = i == 0 ? ST.music : ST.sfx; for (int k = 0; k < 10; k++) rectf(x + w - 80 + k * 6, iy + 1, 5, 6, k < val ? C(0x9af0ff) : C(0x3a3050)); } break;
        case 2: snprintf(v, sizeof v, ST.shake ? "Aan" : "Uit"); break;
        case 3: snprintf(v, sizeof v, ST.fullscreen ? "Aan" : "Uit"); break;
        case 4: snprintf(v, sizeof v, "%dx", ST.scale); break;
        case 5: snprintf(v, sizeof v, ST.timer ? "Aan" : "Uit"); break;
        }
        if (v[0]) draw_text_sh(x + w - 20 - text_w(v), iy, v, c);
    }
    draw_text_c(SW / 2, y + h - 30, "Besturing: pijltjes/WASD lopen - SPATIE springen - X zwaard", C(0x9a90b8));
    draw_text_c(SW / 2, y + h - 20, "C kracht - SHIFT dash - Q/E/1-8 wissel - V nova - ESC pauze", C(0x9a90b8));
}

/* ---------- credits ---------- */
static int creditsY, creditsEnding;
static const char *CREDITS[] = {
    "PIXEL QUEST", "THE EIGHT POWERS", "", "", "~ SPELONTWERP ~", "Pixel Quest Team", "", "~ PROGRAMMERING ~", "Eigen engine in C met SDL2", "",
    "~ PIXEL ART ~", "Elke pixel procedureel geschilderd", "door de engine zelf", "", "~ MUZIEK & GELUID ~", "Eigen chiptune-synthesizer", "Originele composities per wereld", "",
    "~ VERHAAL ~", "De Legende van Aetheria", "", "~ PERSONAGES ~", "Kael - de laatste lichtdrager", "Lumi - de kleine lichtgeest", "Malgrath - de gevallen bewaker",
    "Fenn - bijna eerlijke handelaar", "Halvard - kapitein van de vorst", "Ignis - hoeder van het vuur", "Koningin Nerea van Thalassa", "", "~ MET DANK AAN ~",
    "Jou, omdat je Aetheria hebt gered.", "", "", "Bedankt voor het spelen!", 0};
static void draw_credits(void) {
    grad_rows(0, SH, C(0x0a0618), C(0x2a1448));
    for (int i = 0; i < 60; i++) padd((int)(hash2(i, 5, 5) * SW), (int)(hash2(i, 6, 5) * SH + gframe * 0.2f * (1 + i % 3)) % SH, WITHA(C(0xffffff), 150));
    int y = creditsY;
    for (int i = 0; CREDITS[i]; i++) {
        const char *s = CREDITS[i];
        if (i == 0) draw_text_big_c(SW / 2, y, s, C(0xffe8a0), C(0x1a0a2a), 3);
        else if (i == 1) draw_text_big_c(SW / 2, y + 12, s, C(0xd8e8ff), C(0x1a0a2a), 2);
        else draw_text_c(SW / 2, y + 20, s, s[0] == '~' ? C(0xc8a0ff) : C(0xe8e0ff));
        y += i < 2 ? 22 : 13;
    }
    if (y < 0) creditsY = SH;
}
