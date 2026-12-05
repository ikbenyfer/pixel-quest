/* The SDL stand-in for the iPad (iOS 9+, armv7), see src/shim/SDL.h.
   - The game runs its own loop (pq_main) on a second thread; UIKit keeps the main thread.
   - Every frame the 384x216 picture becomes a CGImage on a CALayer (scaled up, no smoothing).
   - Fingers go to the game as SDL_FINGER* events (x, y 0..1 over the picture); the game draws its own buttons.
   - Sound: RemoteIO audio unit asking the game's callback for 16-bit stereo at 44.1 kHz.
   - Controllers: MFi game controllers (GameController framework). */
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <AudioToolbox/AudioToolbox.h>
#import <AVFoundation/AVFoundation.h>
#import <GameController/GameController.h>
#include <mach/mach_time.h>
#include <pthread.h>
#include <unistd.h>
#include "../shim/SDL.h"

int pq_main(int argc, char **argv);

/* ---------- time ---------- */
static mach_timebase_info_data_t tb;
static uint64_t tStart;
static uint64_t now_ns(void) { if (!tb.denom) mach_timebase_info(&tb); return mach_absolute_time() * tb.numer / tb.denom; }
Uint32 SDL_GetTicks(void) { if (!tStart) tStart = now_ns(); return (Uint32)((now_ns() - tStart) / 1000000ull); }
Uint64 SDL_GetPerformanceCounter(void) { return now_ns(); }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000000ull; }
void SDL_Delay(Uint32 ms) { usleep(ms * 1000); }
const char *SDL_GetError(void) { return "ios"; }
int SDL_Init(Uint32 flags) { (void)flags; SDL_GetTicks(); return 0; }
void SDL_Quit(void) {}
char *SDL_GetPrefPath(const char *org, const char *app) {
    (void)org; (void)app;
    NSString *d = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) firstObject];
    const char *s = [d fileSystemRepresentation];
    size_t n = strlen(s) + 2;
    char *p = (char *)malloc(n);
    snprintf(p, n, "%s/", s);
    return p;
}

/* ---------- keyboard: none ---------- */
static Uint8 noKeys[SDL_NUM_SCANCODES];
const Uint8 *SDL_GetKeyboardState(int *n) { if (n) *n = SDL_NUM_SCANCODES; return noKeys; }

/* ---------- events: a small queue filled by the main thread ---------- */
#define EQ 128
static SDL_Event evq[EQ];
static int evHead, evTail;
static pthread_mutex_t evLock = PTHREAD_MUTEX_INITIALIZER;
static void ev_push(const SDL_Event *e) {
    pthread_mutex_lock(&evLock);
    int nx = (evTail + 1) % EQ;
    if (nx != evHead) { evq[evTail] = *e; evTail = nx; }
    pthread_mutex_unlock(&evLock);
}

/* ---------- controllers (MFi) ---------- */
struct SDL_GameController { int idx; };
static struct SDL_GameController padObj[4];
static int padWas[4];
static GCController *pad_at(int i) {
    NSArray *a = [GCController controllers];
    return i >= 0 && i < (int)a.count && i < 4 ? a[i] : nil;
}
int SDL_PollEvent(SDL_Event *e) {
    for (int i = 0; i < 4; i++) {
        int c;
        @autoreleasepool { c = pad_at(i) != nil; }
        if (c != padWas[i]) { padWas[i] = c; memset(e, 0, sizeof *e); e->type = c ? SDL_CONTROLLERDEVICEADDED : SDL_CONTROLLERDEVICEREMOVED; e->cdevice.which = i; return 1; }
    }
    pthread_mutex_lock(&evLock);
    int got = evHead != evTail;
    if (got) { *e = evq[evHead]; evHead = (evHead + 1) % EQ; }
    pthread_mutex_unlock(&evLock);
    return got;
}
int SDL_NumJoysticks(void) { return 4; }
SDL_bool SDL_IsGameController(int i) { SDL_bool r; @autoreleasepool { r = pad_at(i) ? SDL_TRUE : SDL_FALSE; } return r; }
SDL_GameController *SDL_GameControllerOpen(int i) { if (i < 0 || i > 3) return NULL; padObj[i].idx = i; return &padObj[i]; }
void SDL_GameControllerClose(SDL_GameController *g) { (void)g; }
SDL_Joystick *SDL_GameControllerGetJoystick(SDL_GameController *g) { return (SDL_Joystick *)g; }
Sint32 SDL_JoystickInstanceID(SDL_Joystick *j) { return j ? ((SDL_GameController *)j)->idx : -1; }
static Uint8 pad_button(SDL_GameController *g, SDL_GameControllerButton b);
Uint8 SDL_GameControllerGetButton(SDL_GameController *g, SDL_GameControllerButton b) { Uint8 r; @autoreleasepool { r = pad_button(g, b); } return r; }
static Uint8 pad_button(SDL_GameController *g, SDL_GameControllerButton b) {
    GCController *c = g ? pad_at(g->idx) : nil;
    if (!c) return 0;
    GCExtendedGamepad *x = c.extendedGamepad;
    GCGamepad *s = c.gamepad;
    GCControllerDirectionPad *dp = x ? x.dpad : s.dpad;
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A: return (x ? x.buttonA : s.buttonA).pressed;
    case SDL_CONTROLLER_BUTTON_B: return (x ? x.buttonB : s.buttonB).pressed;
    case SDL_CONTROLLER_BUTTON_X: return (x ? x.buttonX : s.buttonX).pressed;
    case SDL_CONTROLLER_BUTTON_Y: return (x ? x.buttonY : s.buttonY).pressed;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return (x ? x.leftShoulder : s.leftShoulder).pressed;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return (x ? x.rightShoulder : s.rightShoulder).pressed;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return dp.up.pressed;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return dp.down.pressed;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return dp.left.pressed;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return dp.right.pressed;
    default: return 0;   /* iOS 9 controllers have no Start/Back: the pause button is handled below */
    }
}
static Sint16 pad_axis(SDL_GameController *g, SDL_GameControllerAxis a);
Sint16 SDL_GameControllerGetAxis(SDL_GameController *g, SDL_GameControllerAxis a) { Sint16 r; @autoreleasepool { r = pad_axis(g, a); } return r; }
static Sint16 pad_axis(SDL_GameController *g, SDL_GameControllerAxis a) {
    GCController *c = g ? pad_at(g->idx) : nil;
    GCExtendedGamepad *x = c.extendedGamepad;
    if (!x) return 0;
    switch (a) {
    case SDL_CONTROLLER_AXIS_LEFTX: return (Sint16)(x.leftThumbstick.xAxis.value * 32767);
    case SDL_CONTROLLER_AXIS_LEFTY: return (Sint16)(-x.leftThumbstick.yAxis.value * 32767);
    case SDL_CONTROLLER_AXIS_RIGHTX: return (Sint16)(x.rightThumbstick.xAxis.value * 32767);
    case SDL_CONTROLLER_AXIS_RIGHTY: return (Sint16)(-x.rightThumbstick.yAxis.value * 32767);
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return (Sint16)(x.leftTrigger.value * 32767);
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return (Sint16)(x.rightTrigger.value * 32767);
    }
    return 0;
}

/* ---------- video ---------- */
struct SDL_Window { int d; };
struct SDL_Renderer { int d; };
struct SDL_Texture { int w, h; const Uint32 *px; };
static struct SDL_Window theWin;
static struct SDL_Renderer theRen;
static struct SDL_Texture theTex;
static CALayer *gameLayer;
static UIView *gameView;
static volatile int framePending;
static CGColorSpaceRef rgb;

SDL_Window *SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 fl) { (void)t; (void)x; (void)y; (void)w; (void)h; (void)fl; return &theWin; }
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w, int i, Uint32 fl) { (void)w; (void)i; (void)fl; return &theRen; }
SDL_Texture *SDL_CreateTexture(SDL_Renderer *r, Uint32 fmt, int acc, int w, int h) { (void)r; (void)fmt; (void)acc; theTex.w = w; theTex.h = h; return &theTex; }
int SDL_UpdateTexture(SDL_Texture *t, const SDL_Rect *r, const void *px, int pitch) { (void)r; (void)pitch; t->px = (const Uint32 *)px; return 0; }
int SDL_RenderPresent(SDL_Renderer *r) {
    (void)r;
    if (!theTex.px || framePending) return 0;   /* the screen is still busy with the last one: skip */
    size_t n = (size_t)theTex.w * theTex.h * 4;
    CFDataRef data = CFDataCreate(NULL, (const UInt8 *)theTex.px, (CFIndex)n);
    CGDataProviderRef prov = CGDataProviderCreateWithCFData(data);
    if (!rgb) rgb = CGColorSpaceCreateDeviceRGB();
    CGImageRef img = CGImageCreate(theTex.w, theTex.h, 8, 32, theTex.w * 4, rgb,
        kCGBitmapByteOrder32Little | kCGImageAlphaNoneSkipFirst, prov, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(prov); CFRelease(data);
    framePending = 1;
    dispatch_async(dispatch_get_main_queue(), ^{
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        gameLayer.contents = (__bridge id)img;
        [CATransaction commit];
        CGImageRelease(img);
        framePending = 0;
    });
    return 0;
}

/* ---------- sound ---------- */
static SDL_AudioCallback aCb;
static void *aUd;
static int aPaused = 1;
static pthread_mutex_t aLock = PTHREAD_MUTEX_INITIALIZER;
static AudioComponentInstance aUnit;
static OSStatus render_cb(void *ref, AudioUnitRenderActionFlags *fl, const AudioTimeStamp *ts, UInt32 bus, UInt32 frames, AudioBufferList *io) {
    (void)ref; (void)fl; (void)ts; (void)bus; (void)frames;
    for (UInt32 i = 0; i < io->mNumberBuffers; i++) {
        AudioBuffer *b = &io->mBuffers[i];
        pthread_mutex_lock(&aLock);
        if (aPaused || !aCb) memset(b->mData, 0, b->mDataByteSize);
        else aCb(aUd, (Uint8 *)b->mData, (int)b->mDataByteSize);
        pthread_mutex_unlock(&aLock);
    }
    return noErr;
}
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *dev, int cap, const SDL_AudioSpec *want, SDL_AudioSpec *have, int allow) {
    (void)dev; (void)cap; (void)allow;
    if (!want || aUnit) return 0;
    if (have) *have = *want;
    aCb = want->callback; aUd = want->userdata;
    [[AVAudioSession sharedInstance] setCategory:AVAudioSessionCategoryAmbient error:nil];
    [[AVAudioSession sharedInstance] setActive:YES error:nil];
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_RemoteIO, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent comp = AudioComponentFindNext(NULL, &d);
    if (!comp || AudioComponentInstanceNew(comp, &aUnit) != noErr) return 0;
    AudioStreamBasicDescription f = {0};
    f.mSampleRate = want->freq; f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    f.mChannelsPerFrame = 2; f.mBitsPerChannel = 16; f.mFramesPerPacket = 1;
    f.mBytesPerFrame = 4; f.mBytesPerPacket = 4;
    AudioUnitSetProperty(aUnit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
    AURenderCallbackStruct cb = {render_cb, NULL};
    AudioUnitSetProperty(aUnit, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
    if (AudioUnitInitialize(aUnit) != noErr) return 0;
    AudioOutputUnitStart(aUnit);
    return 1;
}
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int pause) { (void)d; pthread_mutex_lock(&aLock); aPaused = pause; pthread_mutex_unlock(&aLock); }
void SDL_LockAudioDevice(SDL_AudioDeviceID d) { (void)d; pthread_mutex_lock(&aLock); }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d) { (void)d; pthread_mutex_unlock(&aLock); }

/* ---------- the view: picture + fingers ---------- */
@interface PQView : UIView
@end
@implementation PQView
- (CGRect)pictureRect {
    CGSize s = self.bounds.size;
    CGFloat sc = MIN(s.width / 384.0, s.height / 216.0);
    CGFloat w = 384.0 * sc, h = 216.0 * sc;
    return CGRectMake((s.width - w) / 2, (s.height - h) / 2, w, h);
}
- (void)layoutSubviews { [super layoutSubviews]; gameLayer.frame = [self pictureRect]; }
- (void)sendTouches:(NSSet *)touches type:(Uint32)type {
    CGRect r = [self pictureRect];
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        SDL_Event e; memset(&e, 0, sizeof e);
        e.type = type;
        e.tfinger.fingerId = (Sint64)(intptr_t)(__bridge void *)t;
        e.tfinger.x = (float)((p.x - r.origin.x) / r.size.width);
        e.tfinger.y = (float)((p.y - r.origin.y) / r.size.height);
        ev_push(&e);
    }
}
- (void)touchesBegan:(NSSet *)t withEvent:(UIEvent *)e { [self sendTouches:t type:SDL_FINGERDOWN]; }
- (void)touchesMoved:(NSSet *)t withEvent:(UIEvent *)e { [self sendTouches:t type:SDL_FINGERMOTION]; }
- (void)touchesEnded:(NSSet *)t withEvent:(UIEvent *)e { [self sendTouches:t type:SDL_FINGERUP]; }
- (void)touchesCancelled:(NSSet *)t withEvent:(UIEvent *)e { [self sendTouches:t type:SDL_FINGERUP]; }
@end

@interface PQViewController : UIViewController
@end
@implementation PQViewController
- (void)loadView {
    PQView *v = [[PQView alloc] initWithFrame:[UIScreen mainScreen].bounds];
    v.backgroundColor = [UIColor blackColor];
    v.multipleTouchEnabled = YES;
    gameLayer = [CALayer layer];
    gameLayer.magnificationFilter = kCAFilterNearest;
    gameLayer.backgroundColor = [UIColor blackColor].CGColor;
    [v.layer addSublayer:gameLayer];
    gameView = v;
    self.view = v;
}
- (BOOL)prefersStatusBarHidden { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }
- (BOOL)shouldAutorotate { return YES; }
@end

@interface PQAppDelegate : UIResponder <UIApplicationDelegate>
@property (strong, nonatomic) UIWindow *window;
@end
@implementation PQAppDelegate
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)opts {
    self.window = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    self.window.rootViewController = [[PQViewController alloc] init];
    [self.window makeKeyAndVisible];
    [UIApplication sharedApplication].idleTimerDisabled = YES;
    NSThread *th = [[NSThread alloc] initWithTarget:self selector:@selector(runGame) object:nil];
    th.stackSize = 8 * 1024 * 1024;
    [th start];
    return YES;
}
- (void)runGame {
    @autoreleasepool {
        static char name[] = "PixelQuest";
        char *argv[] = {name, NULL};
        pq_main(1, argv);
    }
    exit(0);   /* "Afsluiten" in the menu */
}
- (void)applicationWillResignActive:(UIApplication *)app {
    SDL_Event e; memset(&e, 0, sizeof e);
    e.type = SDL_WINDOWEVENT; e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    ev_push(&e);
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([PQAppDelegate class]));
    }
}
