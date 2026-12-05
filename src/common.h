/* Pixel Quest: The Eight Powers — shared definitions (single translation unit build) */
#ifndef PQ_COMMON_H
#define PQ_COMMON_H
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define SW 384
#define SH 216
#define TS 16
#define LW_MAX 420
#define LH 18
#define MAX_ENT 800
#define MAX_PROJ 320
#define MAX_PART 2400
#define MAX_LIGHT 128

typedef uint32_t u32;
typedef uint8_t u8;

#define RGBA(r, g, b, a) (((u32)(a) << 24) | ((u32)(r) << 16) | ((u32)(g) << 8) | (u32)(b))
#define C(h) (0xFF000000u | (u32)(h))
#define CR(c) (((c) >> 16) & 255)
#define CG(c) (((c) >> 8) & 255)
#define CB(c) ((c)&255)
#define CA(c) ((c) >> 24)
#define WITHA(c, a) (((c)&0xFFFFFFu) | ((u32)(a) << 24))

static inline float PQ_dist(float ax, float ay, float bx, float by) { return sqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)); }
static inline u32 RGB_(int r, int g, int b) { r = r < 0 ? 0 : r > 255 ? 255 : r; g = g < 0 ? 0 : g > 255 ? 255 : g; b = b < 0 ? 0 : b > 255 ? 255 : b; return RGBA(r, g, b, 255); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline float signf(float v) { return v < 0 ? -1.f : v > 0 ? 1.f : 0.f; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }

/* gameplay rng (global) and seeded rng for generation */
static u32 rng_s = 0x9E3779B9u;
static inline u32 rnd(void) { rng_s ^= rng_s << 13; rng_s ^= rng_s >> 17; rng_s ^= rng_s << 5; return rng_s; }
static inline float frnd(void) { return (rnd() & 0xFFFFFF) / 16777216.f; }
static inline float frnd2(void) { return frnd() * 2.f - 1.f; }
static inline int irnd(int a, int b) { return b <= a ? a : a + (int)(rnd() % (u32)(b - a + 1)); }
typedef struct { u32 s; } Rng;
static inline u32 rn(Rng *r) { r->s ^= r->s << 13; r->s ^= r->s >> 17; r->s ^= r->s << 5; return r->s; }
static inline float rnf(Rng *r) { return (rn(r) & 0xFFFFFF) / 16777216.f; }
static inline int rni(Rng *r, int a, int b) { return b <= a ? a : a + (int)(rn(r) % (u32)(b - a + 1)); }
static inline int rnc(Rng *r, float p) { return rnf(r) < p; }
static inline float hash2(int x, int y, int s) {
    u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)s * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777216.f;
}

typedef struct { int w, h; u32 *px; } Sprite;

/* ---------- tiles ---------- */
enum {
    T_EMPTY, T_SOLID, T_BRICK, T_ONEWAY, T_SPIKE, T_BREAK, T_BURN, T_WATER, T_ICE, T_LAVA,
    T_UPDRAFT, T_SHWALL, T_SHPLAT, T_LIGHTPLAT, T_VOID, T_FALSE, T_CRUMBLE, T_SPRING, T_COLDWATER, T_DOOR,
    T_COUNT
};
/* deco */
enum { D_NONE, D_TUFT, D_FLOWER, D_ROCK, D_BUSH, D_HANG, D_FEATURE, D_LAMP, D_COUNT };

/* ---------- powers ---------- */
enum { PW_DASH, PW_ICE, PW_FIRE, PW_WIND, PW_WATER, PW_SHADOW, PW_TIME, PW_LIGHT, PW_N };

/* ---------- entities ---------- */
enum {
    E_NONE, E_COIN, E_SHARD, E_HEART, E_CHECKPOINT, E_EXIT, E_SHRINE, E_NPC, E_SIGN, E_MPLAT,
    E_CRUSHER, E_SAW, E_TORCH, E_GEYSER, E_ICICLE, E_BUBBLE, E_ENEMY, E_GUST, E_BIGCOIN, E_PLATE
};
enum { B_WALKER, B_FLYER, B_CHASER, B_TURRET, B_JUMPER, B_SWIMMER, B_SWOOPER };

typedef struct {
    u8 type, alive, sp, flag;
    float x, y, w, h, vx, vy, ox, oy;
    int dir, st, t, hp, a, b, c, frozen, hurt;
    float p1, p2, p3;
} Ent;

/* ---------- projectiles ---------- */
enum {
    PR_NONE, PR_ICE, PR_FIRE, PR_LIGHT, PR_EORB, PR_ICICLE, PR_EFIRE, PR_ROCK, PR_ACORN, PR_ROOT,
    PR_WAVE, PR_BREATH, PR_FEATHER, PR_TORNADO, PR_INK, PR_SHADOWWAVE, PR_SPIKE, PR_GEAR, PR_LASER,
    PR_VOIDORB, PR_PILLAR, PR_BRANCH, PR_MAGMA, PR_RIFT, PR_NOVA, PR_SLASH
};
typedef struct {
    u8 kind, alive, enemy, pierce;
    float x, y, vx, vy, w, h, a, g;
    int life, dmg, t, max;
} Proj;

/* ---------- particles ---------- */
enum { PT_DOT, PT_SQ, PT_SPARK, PT_LEAF, PT_SNOW, PT_EMBER, PT_BUBBLE, PT_SMOKE, PT_RING, PT_STAR, PT_RAIN, PT_SHARDP };
typedef struct {
    float x, y, vx, vy, g;
    int life, max;
    u32 c;
    u8 kind, size, add, screen;
} Part;

typedef struct { float x, y, r, i; } Light;

/* ---------- player ---------- */
typedef struct {
    float x, y, vx, vy, w, h;
    int dir, onground, wasground, coyote, jumpbuf, airjumps, jumpheld;
    int hp, inv, dead, deadT;
    int attackT, attackCD;
    int dashT, dashCD, dashUsed, dashMode; float dashDX, dashDY;
    int glide, inWater, breath, windUsed, iceplatUsed;
    int shiftT, shiftCD, timeCD, lightCD, shieldT, shieldCD, iceCD, fireCD, windCD, surgeT;
    int anim, animT, landT, hurtT, stepT;
    int sel, nova;
    float safeX, safeY;
    int onPlat, onIce, platIdx;
    int coldT, dmgFlash;
    int frozenCtl; /* input lock frames */
    int combosSeen;
} Player;

/* ---------- level ---------- */
typedef struct {
    int world, idx, w, h;
    u8 t[LW_MAX * LH];
    u8 deco[LW_MAX * LH];
    u8 aux[LW_MAX * LH];
    short tmr[LW_MAX * LH];
    int spawnX, spawnY;
    int dark, weather, flood, cold, slippery, blizzard;
    int arenaX, isBoss, bossStarted, bossDone;
    int coinsTotal, hasShard;
    int npcCount;
} Level;

/* ---------- save ---------- */
typedef struct {
    int magic, version;
    u8 powers[8];
    int sel;
    u8 done[8][5], shard[8][5];
    int best[8][5];
    int coins, totalCoins, maxhp, hpUpgrades, worldsCleared;
    int seenIntro, finished;
    int cpW, cpL, cpI;
    int playFrames, deaths, shards;
    u8 flags[64];
} SaveData;

typedef struct { int music, sfx, shake, fullscreen, scale, timer; } Settings;
/* speedrun leaderboard (local, per computer / browser). Runs where Lumi helped don't count. */
typedef struct { int magic; int lv[8][5][5]; int full[5]; } Times;
static Times TM;
typedef struct { int frames; char name[12]; } BoardLine;
typedef struct { int n; BoardLine e[10]; } Board;
static Board boards[41];
static unsigned char boardKnown[41];
#define BOARD_FULL 40
static void board_submit(int slot, int frames);
/* ---------- online co-op (net.c, coop.c) ---------- */
static int coopMode, coopAssume, netApplying, coopAtExitNow;
static u8 coopOpen[64];
static void coop_evt_break(int tx, int ty);
static void coop_evt_doors(int x0, int x1);
static void coop_evt_kill(int idx);
static int coop_partner_over(float x, float y, float w, float h);
static void coop_draw_partner(void);
static void coop_frame_begin(void);
static void coop_frame_end(void);
#define PQ_VERSION "1.1"
#ifndef PQ_BUILD
#define PQ_BUILD 0
#endif

/* ---------- speakers ---------- */
enum {
    SPK_NONE, SPK_KAEL, SPK_LUMI, SPK_MALGRATH, SPK_FENN, SPK_HALVARD, SPK_IGNIS, SPK_NEREA,
    SPK_TREANT, SPK_FROSTFANG, SPK_GOLEM, SPK_STORMWING, SPK_LEVIATHAN, SPK_SKNIGHT, SPK_CHRONOS, SPK_MARA, SPK_N
};
typedef struct { int who; const char *text; } Line;
typedef struct { const Line *lines; int n; } Dialog;

/* ---------- game states ---------- */
enum { ST_TITLE, ST_INTRO, ST_MAP, ST_PLAY, ST_PAUSE, ST_SETTINGS, ST_CREDITS, ST_ENDING, ST_CLEAR, ST_POWER, ST_CONFIRM, ST_BOTASK, ST_TIMES, ST_COOP };

/* ---------- input ---------- */
enum { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_JUMP, K_ATTACK, K_POWER, K_DASH, K_PREV, K_NEXT, K_NOVA, K_PAUSE, K_CONFIRM, K_BACK,
       K_P1, K_P2, K_P3, K_P4, K_P5, K_P6, K_P7, K_P8, K_TELE, K_N };
static int kdown[K_N], kprev[K_N];
#if defined(__ANDROID__) || defined(__SWITCH__) || defined(PQ_IOS)
#define PQ_NATIVE_TOUCH 1   /* the game draws its own on-screen controls */
#endif
static int touchMask, touchUsed;        /* on-screen buttons on phones/tablets (bit k = key k) */
static int gpad[K_N], gpadPrev[K_N];    /* only controller + touch, without the keyboard */
#define GPRESSED(k) (gpad[k] && !gpadPrev[k])
#define DOWN(k) (kdown[k])
#define PRESSED(k) (kdown[k] && !kprev[k])

/* ---------- forward declarations ---------- */
static void sfx(int id);
static void music_play(int track);
static void dialog_start(const Dialog *d, int after);
static void spawn_part(float x, float y, float vx, float vy, float g, int life, u32 c, int kind, int size, int add);
static void burst(float x, float y, int n, u32 c, float spd, int kind, int add);
static void shake(int t, float m);
static void hurt_player(int dmg, float fromx);
static void save_write(void);
static int solid_for(int tx, int ty, int who);
static int tile_at(int tx, int ty);
static void set_tile(int tx, int ty, int v);
static Proj *proj_add(int kind, float x, float y, float vx, float vy, int enemy);
static void boss_damage(int dmg, int kind);
static void toast(const char *s);

/* global time counter */
static int gframe;
/* simMute: the planning bot is simulating ahead, so no sound/toasts/saves.
   botMode: Lumi is playing the level for the player (Kael cannot be hurt). */
static int simMute, botMode, botUsed, levelDeaths;
#endif
