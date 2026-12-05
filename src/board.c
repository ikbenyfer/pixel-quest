/* Online speedrun boards ("wereldrecords").
   Every board (40 levels + the whole game) is one retained message on the public MQTT
   server, topic pixelquest-wr/v1/<slot>. The server keeps the last retained message per
   topic and hands it to everyone who subscribes, so the board lives on the server and
   every game (website, Windows, Linux, Xbox 360) sees the same records.
   The payload is plain text, so byte order does not matter:
       PQWR1
       <frames> <name>
       ...            (best first, at most BOARD_N lines, one line per name)
   Submitting: a game merges its own best time into the board it got from the server and
   publishes the merged board again (retained). If two games publish at the same moment
   one of them can lose its line; it notices the next time it reads the board and simply
   adds itself again. */

#define BOARD_N 10
#define BOARD_SLOTS 41          /* 0..39 = world*5+level, 40 = whole game */
#define BOARD_FULL 40
#define BOARD_TOPIC "pixelquest-wr/v1/"

typedef struct { int magic; char name[12]; int mine[BOARD_SLOTS]; } BoardSave;

static BoardSave BSV;
static NetConn boardNet;
static char boardPath[512];
static Uint32 boardReadyAt, boardRetryAt;
static int boardOn, boardEditing, boardKeyEnter, boardKeyEsc;
static char boardTyped[12], boardPick = 'A';

static const char BOARD_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_";

static int board_min_frames(int slot) { return slot == BOARD_FULL ? 60 * 60 * 10 : 60 * 4; }
static void board_slot_topic(char *o, int n, int slot) { snprintf(o, n, BOARD_TOPIC "%s%d", slot == BOARD_FULL ? "full" : "L", slot == BOARD_FULL ? 0 : slot); }
static int board_topic_slot(const char *t) {
    int k = (int)strlen(BOARD_TOPIC);
    if (strncmp(t, BOARD_TOPIC, k)) return -1;
    t += k;
    if (!strcmp(t, "full0")) return BOARD_FULL;
    if (t[0] != 'L') return -1;
    int v = atoi(t + 1);
    return v >= 0 && v < 40 ? v : -1;
}

static void board_save(void) { if (!testMode) { BSV.magic = 0x50515752; blob_write(boardPath, &BSV, sizeof BSV); } }
static void board_load(void) { BoardSave b; if (blob_read(boardPath, &b, sizeof b) && b.magic == 0x50515752) BSV = b; BSV.name[11] = 0; }

static int board_name_ok(const char *s) {
    if (!s[0] || strlen(s) > 10) return 0;
    for (; *s; s++) if (!strchr(BOARD_CHARS, *s)) return 0;
    return 1;
}
static void board_parse(Board *b, const u8 *d, int n) {
    char txt[1100]; if (n > (int)sizeof txt - 1) n = (int)sizeof txt - 1;
    memcpy(txt, d, n); txt[n] = 0;
    memset(b, 0, sizeof *b);
    if (strncmp(txt, "PQWR1\n", 6)) return;
    char *p = txt + 6;
    while (*p && b->n < BOARD_N) {
        char *nl = strchr(p, '\n'); if (nl) *nl = 0;
        int fr = 0; char nm[32] = {0};
        if (sscanf(p, "%d %31s", &fr, nm) == 2 && fr > 0 && board_name_ok(nm)) {
            int dup = 0;
            for (int i = 0; i < b->n; i++) if (!strcmp(b->e[i].name, nm)) dup = 1;
            if (!dup) { b->e[b->n].frames = fr; snprintf(b->e[b->n].name, 12, "%s", nm); b->n++; }
        }
        if (!nl) break;
        p = nl + 1;
    }
    /* keep it sorted, whatever was sent */
    for (int i = 1; i < b->n; i++) for (int j = i; j > 0 && b->e[j].frames < b->e[j - 1].frames; j--) { BoardLine t = b->e[j]; b->e[j] = b->e[j - 1]; b->e[j - 1] = t; }
}
/* puts name/frames on the board if it is better than what that name has; returns 1 if the board changed */
static int board_merge(Board *b, const char *name, int frames) {
    for (int i = 0; i < b->n; i++) if (!strcmp(b->e[i].name, name)) {
        if (b->e[i].frames <= frames) return 0;
        for (int j = i; j < b->n - 1; j++) b->e[j] = b->e[j + 1];
        b->n--;
        break;
    }
    int pos = b->n;
    while (pos > 0 && b->e[pos - 1].frames > frames) pos--;
    if (pos >= BOARD_N) return 0;
    if (b->n < BOARD_N) b->n++;
    for (int j = b->n - 1; j > pos; j--) b->e[j] = b->e[j - 1];
    b->e[pos].frames = frames; snprintf(b->e[pos].name, 12, "%s", name);
    return 1;
}
static void board_publish(int slot) {
    if (boardNet.st != NC_READY) return;
    char topic[64]; board_slot_topic(topic, sizeof topic, slot);
    char txt[1024]; int k = snprintf(txt, sizeof txt, "PQWR1\n");
    for (int i = 0; i < boards[slot].n; i++) k += snprintf(txt + k, sizeof txt - k, "%d %s\n", boards[slot].e[i].frames, boards[slot].e[i].name);
    net_publish_to(&boardNet, topic, txt, k, 1);
}
/* adds my own best to a board when it is missing (or worse) there */
static void board_sync_slot(int slot) {
    int mine = BSV.mine[slot];
    if (!mine || !BSV.name[0] || mine < board_min_frames(slot)) return;
    if (board_merge(&boards[slot], BSV.name, mine)) board_publish(slot);
}
static void board_rx(const char *topic, const u8 *d, int n) {
    int slot = board_topic_slot(topic);
    if (slot < 0) return;
    board_parse(&boards[slot], d, n);
    boardKnown[slot] = 1;
    board_sync_slot(slot);
}
static void board_connect(void) {
    if (!boardOn || testMode) return;
    net_open(&boardNet, BOARD_TOPIC "#", BOARD_TOPIC "x", NULL);
    boardNet.ontopic = board_rx;
    boardReadyAt = 0;
}
static void board_init(void) {
    board_load();
    boardOn = 1;
    board_connect();
}
/* called every frame */
static void board_pump(void) {
    if (!boardOn || testMode) return;
    Uint32 now = SDL_GetTicks();
    if (boardNet.st == NC_ERROR || boardNet.st == NC_OFF) {
        if (!boardRetryAt) boardRetryAt = now + 30000;
        if (now >= boardRetryAt) { boardRetryAt = 0; net_close(&boardNet); board_connect(); }
        return;
    }
    net_pump(&boardNet);
    if (boardNet.st == NC_READY && !boardReadyAt) boardReadyAt = now;
    /* boards nobody has made yet never arrive: after a few seconds start them ourselves */
    if (boardReadyAt && now - boardReadyAt > 4000 && boardReadyAt != 1) {
        for (int s = 0; s < BOARD_SLOTS; s++) if (!boardKnown[s] && BSV.mine[s]) { boardKnown[s] = 1; board_sync_slot(s); }
        boardReadyAt = 1;
    }
}
/* a finished run; slot 0..39 or BOARD_FULL */
static void board_submit(int slot, int frames) {
    if (testMode || frames < board_min_frames(slot)) return;
    if (BSV.mine[slot] && BSV.mine[slot] <= frames) return;
    BSV.mine[slot] = frames;
    board_save();
    if (boardKnown[slot]) board_sync_slot(slot);
}
static int board_status(void) { return boardNet.st == NC_READY ? 2 : boardNet.st == NC_CONNECTING || boardNet.st == NC_WAITACK ? 1 : 0; }

static int boardTestGot;
static void board_test_rx(const char *topic, const u8 *d, int n) {
    (void)topic; Board b; board_parse(&b, d, n);
    if (b.n == 1 && b.e[0].frames == 1234 && !strcmp(b.e[0].name, "TEST")) boardTestGot = 1;
}

/* ---------- choosing a name (keyboard, controller or touch) ---------- */
static void board_edit_start(void) {
    snprintf(boardTyped, sizeof boardTyped, "%s", BSV.name);
    boardEditing = 1; boardKeyEnter = boardKeyEsc = 0; boardPick = 'A';
}
static void board_key(int sc) {
    if (!boardEditing) return;
    int n = (int)strlen(boardTyped);
    char c = 0;
    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) c = (char)('A' + sc - SDL_SCANCODE_A);
    else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) c = (char)('1' + sc - SDL_SCANCODE_1);
    else if (sc == SDL_SCANCODE_0) c = '0';
    else if (sc == SDL_SCANCODE_MINUS) c = '-';
    if (c && n < 10) { boardTyped[n] = c; boardTyped[n + 1] = 0; sfx(SFX_MOVE); }
    if (sc == SDL_SCANCODE_BACKSPACE && n > 0) boardTyped[n - 1] = 0;
    if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER) boardKeyEnter = 1;
    if (sc == SDL_SCANCODE_ESCAPE) boardKeyEsc = 1;
}
static void board_edit_finish(void) {
    boardEditing = 0;
    if (!board_name_ok(boardTyped) || !strcmp(boardTyped, BSV.name)) return;
    snprintf(BSV.name, sizeof BSV.name, "%s", boardTyped);
    board_save();
    for (int s = 0; s < BOARD_SLOTS; s++) if (boardKnown[s]) board_sync_slot(s);
    toast("Naam opgeslagen!");
}
static void board_edit_update(void) {
    int n = (int)strlen(boardTyped);
    if (boardKeyEsc) { boardEditing = 0; return; }
    if (boardKeyEnter) { boardKeyEnter = 0; if (n) { sfx(SFX_SELECT); board_edit_finish(); } return; }
    if (GPRESSED(K_UP) || GPRESSED(K_DOWN)) {
        int cnt = (int)strlen(BOARD_CHARS), cur = (int)(strchr(BOARD_CHARS, boardPick) - BOARD_CHARS);
        cur = (cur + (GPRESSED(K_UP) ? cnt - 1 : 1)) % cnt; boardPick = BOARD_CHARS[cur]; sfx(SFX_MOVE);
    }
    if (GPRESSED(K_PAUSE)) { if (n) { sfx(SFX_SELECT); board_edit_finish(); } else boardEditing = 0; return; }
    if ((GPRESSED(K_RIGHT) || GPRESSED(K_CONFIRM)) && n < 10) { boardTyped[n] = boardPick; boardTyped[n + 1] = 0; sfx(SFX_SELECT); }
    else if (GPRESSED(K_LEFT) || GPRESSED(K_BACK)) { if (n > 0) { boardTyped[n - 1] = 0; sfx(SFX_MOVE); } else boardEditing = 0; }
}
static void board_edit_draw(void) {
    dim_screen(150);
    panel(SW / 2 - 140, 54, 280, 104, C(0x161028), C(0xffd060), C(0xffffff));
    draw_text_c(SW / 2, 62, "Jouw naam op de wereldranglijst", C(0xfff0a0));
    char s[40];
    snprintf(s, sizeof s, "%s%c", boardTyped, (gframe / 15) % 2 && strlen(boardTyped) < 10 ? '_' : ' ');
    draw_text_big_c(SW / 2, 80, s, C(0xffffff), C(0x1a0a2a), 2);
    if (gpad[K_UP] || gpad[K_DOWN] || touchUsed || SDL_NumJoysticks() > 0) {
        snprintf(s, sizeof s, "Letter: %c", boardPick);
        draw_text_c(SW / 2, 104, s, C(0xa8f0ff));
    }
    draw_text_c(SW / 2, 120, "Typen of: Omhoog/Omlaag letter, Rechts/A toevoegen,", C(0x9a90b8));
    draw_text_c(SW / 2, 131, "Links/B wissen, Enter/Start klaar  (A-Z, 0-9, max 10)", C(0x9a90b8));
    draw_text_c(SW / 2, 144, "Iedereen ziet deze naam: gebruik niet je echte achternaam.", C(0xffa0a0));
}
