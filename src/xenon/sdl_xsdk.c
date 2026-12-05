/* The SDL stand-in for the Xbox 360 (see SDL.h). Built only by xenon/Makefile.xsdk. */
#include "../shim/SDL.h"
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <sys/stat.h>
#include "xsdk/kernel.h"
#include "xsdk/gpu.h"
#include "xsdk/present.h"
#include "xsdk/texture.h"
#include "xsdk/audio.h"
#include "xsdk/log.h"

/* ---------- time ---------- */
static Uint64 now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (Uint64)t.tv_sec * 1000000000ull + (Uint64)t.tv_nsec; }
static Uint64 t_start;
Uint32 SDL_GetTicks(void) { if (!t_start) t_start = now_ns(); return (Uint32)((now_ns() - t_start) / 1000000ull); }
Uint64 SDL_GetPerformanceCounter(void) { return now_ns(); }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000000ull; }
void SDL_Delay(Uint32 ms) { struct timespec r = {(time_t)(ms / 1000), (long)(ms % 1000) * 1000000L}, rem; nanosleep(&r, &rem); }
const char *SDL_GetError(void) { return "xsdk"; }

/* saves go in a folder "save" next to default.xex */
char *SDL_GetPrefPath(const char *org, const char *app) {
    (void)org; (void)app;
    mkdir("game:/save", 0777);
    char *p = (char *)malloc(16);
    if (p) snprintf(p, 16, "game:/save/");
    return p;
}

/* ---------- controllers ---------- */
struct SDL_GameController { int idx; };
static struct SDL_GameController padObj[4];
static INPUT_STATE padSt[4];
static int padConn[4], padWas[4];
static void pads_poll(void) {
    for (int i = 0; i < 4; i++) {
        INPUT_STATE s; memset(&s, 0, sizeof s);
        padConn[i] = XamInputGetState((uint32_t)i, 0, &s) == 0;
        padSt[i] = padConn[i] ? s : (INPUT_STATE){0};
    }
}
int SDL_NumJoysticks(void) { return 4; }
SDL_bool SDL_IsGameController(int i) { return i >= 0 && i < 4 && padConn[i] ? SDL_TRUE : SDL_FALSE; }
SDL_GameController *SDL_GameControllerOpen(int i) { if (i < 0 || i > 3) return NULL; padObj[i].idx = i; return &padObj[i]; }
void SDL_GameControllerClose(SDL_GameController *g) { (void)g; }
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *g) { return (SDL_Joystick *)g; }
Sint32 SDL_JoystickInstanceID(SDL_Joystick *j) { return j ? ((SDL_GameController *)j)->idx : -1; }
Uint8 SDL_GameControllerGetButton(SDL_GameController *g, SDL_GameControllerButton b) {
    static const Uint16 map[] = {INPUT_GAMEPAD_A, INPUT_GAMEPAD_B, INPUT_GAMEPAD_X, INPUT_GAMEPAD_Y, INPUT_GAMEPAD_BACK, INPUT_GAMEPAD_GUIDE,
        INPUT_GAMEPAD_START, INPUT_GAMEPAD_LEFT_THUMB, INPUT_GAMEPAD_RIGHT_THUMB, INPUT_GAMEPAD_LEFT_SHOULDER, INPUT_GAMEPAD_RIGHT_SHOULDER,
        INPUT_GAMEPAD_DPAD_UP, INPUT_GAMEPAD_DPAD_DOWN, INPUT_GAMEPAD_DPAD_LEFT, INPUT_GAMEPAD_DPAD_RIGHT};
    if (!g || (unsigned)b >= sizeof map / sizeof map[0] || !padConn[g->idx]) return 0;
    return (padSt[g->idx].gamepad.buttons & map[b]) ? 1 : 0;
}
Sint16 SDL_GameControllerGetAxis(SDL_GameController *g, SDL_GameControllerAxis a) {
    if (!g || !padConn[g->idx]) return 0;
    const INPUT_GAMEPAD *p = &padSt[g->idx].gamepad;
    switch (a) {
    case SDL_CONTROLLER_AXIS_LEFTX: return p->thumb_lx;
    case SDL_CONTROLLER_AXIS_LEFTY: return (Sint16)(p->thumb_ly == -32768 ? 32767 : -p->thumb_ly);   /* SDL: down = + */
    case SDL_CONTROLLER_AXIS_RIGHTX: return p->thumb_rx;
    case SDL_CONTROLLER_AXIS_RIGHTY: return (Sint16)(p->thumb_ry == -32768 ? 32767 : -p->thumb_ry);
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return (Sint16)(p->left_trigger * 128);
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return (Sint16)(p->right_trigger * 128);
    }
    return 0;
}

/* ---------- keyboard: none ---------- */
static Uint8 noKeys[SDL_NUM_SCANCODES];
const Uint8 *SDL_GetKeyboardState(int *n) { if (n) *n = SDL_NUM_SCANCODES; return noKeys; }

/* ---------- events: only controllers coming and going ---------- */
int SDL_PollEvent(SDL_Event *e) {
    static int polledThisRound;
    if (!polledThisRound) { pads_poll(); polledThisRound = 1; }
    for (int i = 0; i < 4; i++) if (padConn[i] != padWas[i]) {
        padWas[i] = padConn[i];
        memset(e, 0, sizeof *e);
        e->type = padConn[i] ? SDL_CONTROLLERDEVICEADDED : SDL_CONTROLLERDEVICEREMOVED;
        e->cdevice.which = i;
        return 1;
    }
    polledThisRound = 0;
    return 0;
}

/* ---------- video ---------- */
struct SDL_Window { int dummy; };
struct SDL_Renderer { int dummy; };
struct SDL_Texture { int w, h; const Uint32 *px; };
static struct SDL_Window theWin;
static struct SDL_Renderer theRen;
static struct SDL_Texture theTex;
static int fbW, fbH, videoOk;
static Uint32 *rows;
static XsdkTexture frameTex;

SDL_Window *SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 fl) {
    (void)t; (void)x; (void)y; (void)w; (void)h; (void)fl;
    uint32_t W = 0, H = 0;
    NTSTATUS st = xsdk_gpu_open();
    if (!NT_SUCCESS(st)) { xsdk_log_write("xsdk_gpu_open failed"); return &theWin; }
    st = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &W, &H);
    if (!NT_SUCCESS(st)) { xsdk_log_write("xsdk_present_open failed"); return &theWin; }
    fbW = (int)W; fbH = (int)H;
    st = xsdk_texture_init(&frameTex, XSDK_FORMAT_A8R8G8B8, W, H, 1, true);
    if (!NT_SUCCESS(st)) { xsdk_log_write("xsdk_texture_init failed"); return &theWin; }
    rows = (Uint32 *)malloc((size_t)W * H * 4);
    videoOk = rows != NULL;
    return &theWin;
}
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, int i, Uint32 fl) { (void)w; (void)i; (void)fl; return &theRen; }
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 fmt, int acc, int w, int h) { (void)r; (void)fmt; (void)acc; theTex.w = w; theTex.h = h; return &theTex; }
int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *r, const void *px, int pitch) { (void)r; (void)pitch; t->px = (const Uint32 *)px; return 0; }

/* the game's 0xAARRGGBB picture, scaled (nearest) to the whole 720p frame */
int SDL_RenderPresent(SDL_Renderer *r) {
    (void)r;
    static int *xmap;
    if (!videoOk || !theTex.px) return -1;
    if (!xmap) { xmap = (int *)malloc(sizeof(int) * (size_t)fbW); for (int x = 0; x < fbW; x++) xmap[x] = x * theTex.w / fbW; }
    for (int y = 0; y < fbH; y++) {
        const Uint32 *src = theTex.px + (size_t)(y * theTex.h / fbH) * theTex.w;
        Uint32 *o = rows + (size_t)y * fbW;
        for (int x = 0; x < fbW; x++) {
            Uint32 c = src[xmap[x]];
            /* stored little endian as A8R8G8B8: bytes B,G,R,A */
            o[x] = ((c & 0xFFu) << 24) | (((c >> 8) & 0xFFu) << 16) | (((c >> 16) & 0xFFu) << 8) | 0xFFu;
        }
    }
    uint32_t address;
    if (!NT_SUCCESS(xsdk_present_begin(&address, 5000))) return -1;
    xsdk_texture_attach(&frameTex, xsdk_present_pixels(address));
    xsdk_texture_upload_rows(&frameTex, 0, 0, (uint32_t)fbH, rows, (uint32_t)fbW * 4);
    xsdk_present_end();
    return 0;
}

/* ---------- sound ---------- */
static SDL_AudioCallback aCb;
static void *aUd;
static int aPaused = 1, aOpen;
static pthread_mutex_t aLock = PTHREAD_MUTEX_INITIALIZER;
static void *audio_feeder(void *arg) {
    static Sint16 pcm[XSDK_AUDIO_FRAME_SAMPLES * 2];
    (void)arg;
    for (;;) {
        float *fr = NULL;
        NTSTATUS st = xsdk_audio_next_frame(1000, &fr);
        if (st == (NTSTATUS)0xC0000008) break;   /* closed */
        if (!NT_SUCCESS(st) || !fr) continue;
        pthread_mutex_lock(&aLock);
        if (aPaused || !aCb) memset(pcm, 0, sizeof pcm);
        else aCb(aUd, (Uint8 *)pcm, (int)sizeof pcm);
        pthread_mutex_unlock(&aLock);
        for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) {
            fr[XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES + i] = pcm[i * 2] * (1.0f / 32768.0f);
            fr[XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES + i] = pcm[i * 2 + 1] * (1.0f / 32768.0f);
        }
        for (int c = 2; c < XSDK_AUDIO_CHANNELS; c++)
            for (int i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; i++) fr[c * XSDK_AUDIO_FRAME_SAMPLES + i] = 0.0f;
        xsdk_audio_queue_frame();
    }
    return NULL;
}
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *dev, int cap, const SDL_AudioSpec *want, SDL_AudioSpec *have, int allow) {
    (void)dev; (void)cap; (void)allow;
    if (aOpen || !want) return 0;
    if (have) { *have = *want; have->freq = XSDK_AUDIO_RATE_HZ; }
    aCb = want->callback; aUd = want->userdata;
    if (!NT_SUCCESS(xsdk_audio_open(0))) { xsdk_log_write("xsdk_audio_open failed"); return 0; }
    pthread_t th;
    if (pthread_create(&th, NULL, audio_feeder, NULL) != 0) return 0;
    pthread_detach(th);
    aOpen = 1;
    return 1;
}
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int pause) { (void)d; pthread_mutex_lock(&aLock); aPaused = pause; pthread_mutex_unlock(&aLock); }
void SDL_LockAudioDevice(SDL_AudioDeviceID d) { (void)d; pthread_mutex_lock(&aLock); }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d) { (void)d; pthread_mutex_unlock(&aLock); }

int SDL_Init(Uint32 flags) { (void)flags; SDL_GetTicks(); xsdk_log_write("Pixel Quest - Xbox 360 (xsdk)"); return 0; }
void SDL_Quit(void) {}
