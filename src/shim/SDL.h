/* A tiny stand-in for SDL2, used on the Xbox 360 (xsdk, github.com/xenosworks/xsdk, MIT, src/xenon/sdl_xsdk.c)
   and on the iPad (UIKit, src/ios/sdl_ios.m).
   Only what Pixel Quest uses: one 384x216 picture scaled to the TV, the Xbox 360 controllers,
   a 48 kHz stereo sound callback, a clock and a save folder next to default.xex.
   The game code stays the same; src/xenon/sdl_xsdk.c does the work. */
#ifndef PQ_XENON_SDL_H
#define PQ_XENON_SDL_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

typedef uint8_t Uint8; typedef int8_t Sint8; typedef uint16_t Uint16; typedef int16_t Sint16;
typedef uint32_t Uint32; typedef int32_t Sint32; typedef uint64_t Uint64; typedef int64_t Sint64;
typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;

#define SDL_INIT_VIDEO 0x20u
#define SDL_INIT_AUDIO 0x10u
#define SDL_INIT_GAMECONTROLLER 0x2000u
int SDL_Init(Uint32 flags);
void SDL_Quit(void);
const char *SDL_GetError(void);
#define SDL_free free
#define SDL_zero(x) memset(&(x), 0, sizeof(x))
#define SDL_HINT_RENDER_SCALE_QUALITY "SDL_RENDER_SCALE_QUALITY"
static inline SDL_bool SDL_SetHint(const char *a, const char *b) { (void)a; (void)b; return SDL_TRUE; }

Uint32 SDL_GetTicks(void);
Uint64 SDL_GetPerformanceCounter(void);
Uint64 SDL_GetPerformanceFrequency(void);
void SDL_Delay(Uint32 ms);
char *SDL_GetPrefPath(const char *org, const char *app);

/* ---- keyboard (none on the 360: always up) ---- */
typedef enum {
    SDL_SCANCODE_A = 4, SDL_SCANCODE_B, SDL_SCANCODE_C, SDL_SCANCODE_D, SDL_SCANCODE_E, SDL_SCANCODE_F, SDL_SCANCODE_G,
    SDL_SCANCODE_H, SDL_SCANCODE_I, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_M, SDL_SCANCODE_N,
    SDL_SCANCODE_O, SDL_SCANCODE_P, SDL_SCANCODE_Q, SDL_SCANCODE_R, SDL_SCANCODE_S, SDL_SCANCODE_T, SDL_SCANCODE_U,
    SDL_SCANCODE_V, SDL_SCANCODE_W, SDL_SCANCODE_X, SDL_SCANCODE_Y, SDL_SCANCODE_Z,
    SDL_SCANCODE_1 = 30, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6,
    SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0,
    SDL_SCANCODE_RETURN = 40, SDL_SCANCODE_ESCAPE = 41, SDL_SCANCODE_BACKSPACE = 42, SDL_SCANCODE_TAB = 43,
    SDL_SCANCODE_SPACE = 44, SDL_SCANCODE_MINUS = 45, SDL_SCANCODE_F11 = 68,
    SDL_SCANCODE_RIGHT = 79, SDL_SCANCODE_LEFT = 80, SDL_SCANCODE_DOWN = 81, SDL_SCANCODE_UP = 82,
    SDL_SCANCODE_KP_ENTER = 88, SDL_SCANCODE_LSHIFT = 225, SDL_SCANCODE_RSHIFT = 229,
    SDL_NUM_SCANCODES = 512
} SDL_Scancode;
#define KMOD_ALT 0x0300
const Uint8 *SDL_GetKeyboardState(int *numkeys);

/* ---- events ---- */
enum { SDL_QUIT = 0x100, SDL_WINDOWEVENT = 0x200, SDL_KEYDOWN = 0x300, SDL_CONTROLLERDEVICEADDED = 0x653, SDL_CONTROLLERDEVICEREMOVED = 0x654,
       SDL_FINGERDOWN = 0x700, SDL_FINGERUP = 0x701, SDL_FINGERMOTION = 0x702 };
enum { SDL_WINDOWEVENT_FOCUS_LOST = 13 };
typedef struct { SDL_Scancode scancode; int sym; Uint16 mod; } SDL_Keysym;
typedef struct { Uint32 type; Uint8 repeat; SDL_Keysym keysym; } SDL_KeyboardEvent;
typedef struct { Uint32 type; Sint32 which; } SDL_ControllerDeviceEvent;
typedef struct { Uint32 type; Uint8 event; } SDL_WindowEvent;
/* finger x, y: 0..1 over the game picture itself (not the whole screen) */
typedef struct { Uint32 type; Sint64 touchId, fingerId; float x, y, dx, dy, pressure; } SDL_TouchFingerEvent;
typedef union { Uint32 type; SDL_KeyboardEvent key; SDL_ControllerDeviceEvent cdevice; SDL_WindowEvent window; SDL_TouchFingerEvent tfinger; } SDL_Event;
int SDL_PollEvent(SDL_Event *e);

/* ---- controllers ---- */
typedef struct SDL_GameController SDL_GameController;
typedef struct SDL_Joystick SDL_Joystick;
typedef enum {
    SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y,
    SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_GUIDE, SDL_CONTROLLER_BUTTON_START,
    SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
    SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
    SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT
} SDL_GameControllerButton;
typedef enum {
    SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY, SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
    SDL_CONTROLLER_AXIS_TRIGGERLEFT, SDL_CONTROLLER_AXIS_TRIGGERRIGHT
} SDL_GameControllerAxis;
int SDL_NumJoysticks(void);
SDL_bool SDL_IsGameController(int i);
SDL_GameController *SDL_GameControllerOpen(int i);
void SDL_GameControllerClose(SDL_GameController *g);
Uint8 SDL_GameControllerGetButton(SDL_GameController *g, SDL_GameControllerButton b);
Sint16 SDL_GameControllerGetAxis(SDL_GameController *g, SDL_GameControllerAxis a);
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *g);
Sint32 SDL_JoystickInstanceID(SDL_Joystick *j);

/* ---- video: one window, one texture, shown on the TV ---- */
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
typedef struct { int w, h, pitch; void *pixels; } SDL_Surface;
typedef struct { int x, y, w, h; } SDL_Rect;
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000
#define SDL_WINDOW_FULLSCREEN_DESKTOP 0x1001u
#define SDL_WINDOW_RESIZABLE 0x20u
#define SDL_RENDERER_SOFTWARE 1u
#define SDL_RENDERER_ACCELERATED 2u
#define SDL_RENDERER_PRESENTVSYNC 4u
#define SDL_PIXELFORMAT_ARGB8888 0x16362004u
#define SDL_TEXTUREACCESS_STREAMING 1
SDL_Window *SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 fl);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, int i, Uint32 fl);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 fmt, int acc, int w, int h);
int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *r, const void *px, int pitch);
int SDL_RenderPresent(SDL_Renderer *r);
static inline int SDL_RenderSetLogicalSize(SDL_Renderer *r, int w, int h) { (void)r; (void)w; (void)h; return 0; }
static inline int SDL_RenderSetIntegerScale(SDL_Renderer *r, SDL_bool b) { (void)r; (void)b; return 0; }
static inline int SDL_SetRenderDrawColor(SDL_Renderer *r, Uint8 a, Uint8 b, Uint8 c, Uint8 d) { (void)r; (void)a; (void)b; (void)c; (void)d; return 0; }
static inline int SDL_RenderClear(SDL_Renderer *r) { (void)r; return 0; }
static inline int SDL_RenderCopy(SDL_Renderer *r, SDL_Texture *t, const SDL_Rect *a, const SDL_Rect *b) { (void)r; (void)t; (void)a; (void)b; return 0; }
static inline int SDL_SetWindowFullscreen(SDL_Window *w, Uint32 f) { (void)w; (void)f; return 0; }
static inline void SDL_SetWindowSize(SDL_Window *w, int a, int b) { (void)w; (void)a; (void)b; }
static inline void SDL_SetWindowPosition(SDL_Window *w, int a, int b) { (void)w; (void)a; (void)b; }
static inline void SDL_SetWindowIcon(SDL_Window *w, SDL_Surface *s) { (void)w; (void)s; }
static inline SDL_Surface *SDL_CreateRGBSurfaceWithFormatFrom(void *p, int w, int h, int d, int pitch, Uint32 f) { (void)p; (void)w; (void)h; (void)d; (void)pitch; (void)f; return NULL; }
static inline void SDL_FreeSurface(SDL_Surface *s) { (void)s; }
static inline int SDL_SaveBMP(SDL_Surface *s, const char *p) { (void)s; (void)p; return -1; }

/* ---- sound: the callback is asked for 16-bit stereo at the rate it asked for (48000 on the 360) ---- */
typedef Uint32 SDL_AudioDeviceID;
typedef Uint16 SDL_AudioFormat;
typedef void (*SDL_AudioCallback)(void *ud, Uint8 *stream, int len);
#define AUDIO_S16SYS 0x9010
typedef struct { int freq; SDL_AudioFormat format; Uint8 channels, silence; Uint16 samples, padding; Uint32 size; SDL_AudioCallback callback; void *userdata; } SDL_AudioSpec;
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *dev, int cap, const SDL_AudioSpec *want, SDL_AudioSpec *have, int allow);
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int pause);
void SDL_LockAudioDevice(SDL_AudioDeviceID d);
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d);

#endif
