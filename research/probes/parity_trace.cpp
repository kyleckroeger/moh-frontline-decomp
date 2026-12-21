// settings: config/GMFE69/player.json
// replaces: PAD_update
// replaces: rand
// replaces: srand
// replaces: cbForReadAsync
// replaces-if PT_TIMING: DVDReadAsyncPrio
// replaces-if PT_TIMING: SNDI_mutexlock__Fv
// replaces-if PT_TIMING: ttDoTimerMsg__Fv
// replaces-if PT_TIMING: SNDSTRM_requeststatus
// replaces-if PT_TIMING: SYNCTASK_run
//
// Test harness, not game code. The parity trace: one file that the game's own compiler
// links into the original (add_probes.py, for Dolphin) and that clang builds into the
// PC port (moh-frontline-pc, --trace), so both sides print the same game state from the
// same source. It reads named members through the decomp's headers, so each compiler
// finds them at its own offsets: no hand-written offsets as in input_probe.cpp.
//
// Link it with the input and clock probes (input_script.py SCRIPT OUT.cpp, then
// add_probes.py OUT.cpp clock_probe.cpp arena_probe.cpp parity_trace.cpp [levels/...]).
// On the GameCube it replaces:
// - PAD_update (src/ea/pad.cpp): the original body, iPAD_update(), then the trace. The
//   input probe's iPAD_update has applied this update's script step, so update N here
//   is the input probe's s_update N.
// - rand and srand: MSL's own (src/prime/runtime/rand.c), with the state kept where the
//   trace can read it (the original's `next` is file-local) and a count of draws.
// - cbForReadAsync (src/dolsdk2001/dvd/dvdfs.c): the end of every DVDReadAsyncPrio, which
//   it logs (a D line) before calling the reader's callback as the original does.
// - With PT_TIMING, DVDReadAsyncPrio (dvdfs.c's body, without its assertions), which logs each
//   read as it is issued (an R line) before issuing it, SNDI_mutexlock (snddrv.c's body),
//   which logs when the game's main thread enters the sound system (K lines), and ttDoTimerMsg
//   (inittmr.cpp's body), which notes when the 100 Hz timer last ticked (X lines).
// The port calls ParityTraceUpdate after its own iPAD_update, with its own count, and
// keeps rand's state itself (pc/parity.h).
//
// Every line starts "PT update". A line "PT u B" marks a start of the program: update 0
// after boot, and again after a level ends (the GameCube loads the program again; the
// port starts its process again), where the count starts from 0 too.
//   PT u S ...  the game every EVERY updates: shell, level, random generators, objectives
//   PT u P ...  the player then: position, view, velocity, health, flags, weapon, ammunition
//   PT u A ...  each AI object then, in the global list's order
//   PT u D ...  a disc read has ended (DVDReadAsyncPrio's callback is about to run): n counts
//               them from boot, vi is the retraces since this update's pad read. Disc reads
//               take emulated time in Dolphin and none in the port's lockstep, and the game
//               keeps updating while it waits for some (a level's world, streams, movies), so
//               the port replays these times (--dvd-schedule) to update in step with Dolphin.
//               With timing also t=, the ticks of OSGetTime since that pad read.
//   PT u R ...  with timing: a disc read issued, "n=READS vi=V t=T at=DISC len=BYTES" as for D (the
//               port's at is the offset in its file)
//   PT u N ...  sound (PT_SOUND on the GameCube, --trace-sound in the port): each voice of the sound
//               system whose state changed since the last update: its state, sound, pitch, volume and
//               pan as the game set them, and for a DSP voice its AX voice as the DSP is told
//   PT u X ...  timing (PT_TIMING on the GameCube, --trace-timing in the port), at
//               each pad read: the retraces (vi) and AX frames (ax) since the first pad read, how many
//               ticks of OSGetTime ago the last of each came (vt, at), the sound system's 100 Hz
//               ticks (hz), and the REAL timer's 100 Hz ticks (tm, libticks) and how long ago the last
//               came (tt), and the sound driver's frame count (eo, snddrv.c's everyother: the 100 Hz
//               server runs on its odd frames). On the GameCube they are taken as PAD_update starts,
//               before the trace prints (which takes the CPU's time there, and none in the port), and
//               the trace prints with interrupts off, so the sound system doesn't run meanwhile.
//   PT u K ...  with timing: when the main thread entered the sound system (SNDI_mutexlock: every sound
//               call) since the last pad read, in ticks of OSGetTime after it: "i=FIRST t=T,T,...",
//               the first 512 (then "K lost=N")
//   PT u Y ...  with timing: when the main thread's SYNCTASK_run calls that ran a task came, and which
//               (a bit per slot of systask.cpp's table): "i=FIRST t=T:MASK,..." (the first 256)
//   PT u T ...  with timing: when the REAL timer ticked (ttDoTimerMsg ran), as for K (the first 64)
//   PT u Q ...  with timing: a stream request's state as the main thread read it (SNDSTRM_requeststatus):
//               "t=T done=FRAMES total=FRAMES left=FRAMES" (the first 16)
//   PT u E ...  an event, the update it happens: the shell on or off, the game state's
//               bits (2: menus, 4: playing, 1: ending the level, 8: quit), the level,
//               the player appearing, dying and respawning, health, weapon, objectives,
//               the buddies' checkpoint, the level complete flag, the AI count
// Values are key=value. Integers are decimal or 0x hex; a float is ~ and its IEEE bits in
// hex, so both sides print it the same way (tools/trace_compare.py in the port reads it).
// There are no in-level saves to trace: the memory card is written only in the shell.

#include "game/DwiContainers.h"
#include "game/ISceneNode.h"
#include "game/CScene.h"
#include "game/CPlayerObject.h"
#include "game/CPlayerWeaponObject.h"
#include "game/CWeapon.h"
#include "game/CAIObject.h"
#include "game/CAISoldierObject.h"
#include "game/CAITankObject.h"
#include "game/CShellMenu.h"
#include "game/ObjectiveList.h"
#include "game/CScreen.h"
#if defined(TARGET_PC) || defined(PT_SOUND) || defined(PT_TIMING)
#include "game/SNDSystem.h"
#include "game/SNDDriver.h"
#include <dolphin/ax.h>
#endif
#ifdef PT_TIMING
#include <dolphin/os.h>
#include <dolphin/dvd.h>
#endif

extern "C" {
int sprintf(char*, const char*, ...);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int);
#ifdef TARGET_PC
void pcParityTrace(const char*, ...);
int pcParityRandState(unsigned int* next, unsigned int* draws);
#else
#ifndef PT_SOUND  // there dolphin/os.h has declared it (as the 2001 SDK does, with char*)
void OSReport(const char*, ...);
#endif
void PAD_update(void);
int rand(void);
void srand(unsigned int);
#endif
void ParityTraceSetEvery(unsigned int every);
void ParityTraceSetSound(int on);
void ParityTraceSetTiming(int on);
void ParityTimingNow(unsigned int* vi, unsigned int* viAgo, unsigned int* ax, unsigned int* axAgo,
                     unsigned int* timerAgo, unsigned int* soundFrames);
void ParityTraceUpdate(unsigned int update);
void ParityTraceDvd(unsigned int update);
void ParityTraceRead(unsigned int update, unsigned int offset, unsigned int length);
void ParityTraceSoundCall(void);
void ParityTraceStream(unsigned int done, unsigned int total, unsigned int left);
void ParityTraceSyncTasks(unsigned int ticks, unsigned int tasks);
void ParityTraceTimerTick(void);
unsigned int ParityTraceTicksSincePad(void);
unsigned int ParityTraceVsyncsSincePad(void);
}

void iPAD_update(void);
extern CScene g_scene;
extern CScreenFieldMode g_screen;
extern unsigned int g_uiGameState;
extern unsigned int seed[6];  // src/ea/random.cpp: the game's own generator (unsigned long there; 32 bits on both)
extern int g_player_checkpoint;

// Controller 1's status as the game read it this update (gPadStatus, src/ea/ipad.cpp): only its
// first fields, which both sides lay out alike (the port's PADStatus is longer).
struct PtPadView {
    unsigned short button;
    signed char stickX, stickY, substickX, substickY;
    unsigned char triggerLeft, triggerRight;
};
extern PtPadView gPadStatus[];

// The state lines' interval: 30 updates, or the input script's `trace N` (input_script.py asks add_probes.py for
// PT_EVERY=N); the port sets it with ParityTraceSetEvery.
#ifndef PT_EVERY
#define PT_EVERY 30
#endif

// Every name here is new to the game: add_probes.py resolves a name the original also has
// to the original's.
static unsigned int s_ptEvery = PT_EVERY;
static unsigned int s_ptPadVsyncs;  // the retrace count at the last pad read
static unsigned int s_ptDvdReads;   // disc reads ended since boot

static void PtOut(const char* line) {
#ifdef TARGET_PC
    pcParityTrace("%s", line);
#else
    OSReport("%s", line);
#endif
}

#ifndef TARGET_PC
static unsigned int s_ptUpdate;
static unsigned int s_ptRandNext = 1;
static unsigned int s_ptRandDraws;

#ifdef PT_PICTURES
// Pictures (built with add_probes.py --define PT_PICTURES=U,U,...): at the pad read after each
// listed update U, the frame the game last copied out, which the player sees then. Flip copies
// the frame to m_copyBuffer and Wait then switches m_copyBuffer to the other buffer, so the
// picture is in the other one, as YUYV words (Dolphin writes it to memory with "Store XFB Copies
// to Texture Only" off). Printed as "PIC U begin WxH", 64-word chunks "PIX U offset hex" (or
// "=word" for a chunk of one word repeated) and "PIC U end hash=H". The port's --picture-updates
// dumps the same frames.
static const unsigned int s_ptPictures[] = {PT_PICTURES};

static void PtPicture(unsigned int update) {
    unsigned int i;
    for (i = 0; i < sizeof(s_ptPictures) / sizeof(s_ptPictures[0]); i++) {
        if (s_ptPictures[i] == update)
            break;
    }
    if (i == sizeof(s_ptPictures) / sizeof(s_ptPictures[0]) || !g_screen.m_copyBuffer)
        return;
    const unsigned int* xfb = (const unsigned int*)(g_screen.m_copyBuffer == g_screen.m_frameBuffer0
                                                        ? g_screen.m_frameBuffer1
                                                        : g_screen.m_frameBuffer0);
    int width = g_screen.m_mode->fbWidth;
    int height = g_screen.m_mode->xfbHeight;
    int words = ((width + 15) & ~15) * height / 2;
    static const char hex[] = "0123456789abcdef";
    char line[600];
    sprintf(line, "PIC %u begin %dx%d\n", update, width, height);
    OSReport("%s", line);
    unsigned int h = 2166136261u;
    for (int at = 0; at < words; at += 64) {
        int n = words - at < 64 ? words - at : 64;
        int same = 1;
        for (int k = 0; k < n; k++) {
            h = (h ^ xfb[at + k]) * 16777619u;
            if (xfb[at + k] != xfb[at])
                same = 0;
        }
        int c = sprintf(line, "PIX %u %d ", update, at);
        if (same) {
            sprintf(line + c, "=%08x\n", xfb[at]);
        } else {
            for (int k = 0; k < n; k++) {
                unsigned int w = xfb[at + k];
                for (int b = 28; b >= 0; b -= 4)
                    line[c++] = hex[(w >> b) & 15];
            }
            line[c++] = '\n';
            line[c] = 0;
        }
        OSReport("%s", line);
    }
    sprintf(line, "PIC %u end hash=%08x\n", update, h);
    OSReport("%s", line);
}
#endif

#ifdef PT_TIMING
// Timing (built with add_probes.py --define PT_TIMING): when the retraces and AX's frames came
// relative to each pad read, in the CPU's time base (OSGetTime, 40.5 MHz), so the PC port's lockstep
// clocks can be checked against Dolphin's. At the first pad read this sets the VI's post-retrace
// callback (vi.c's PostCB, which the game leaves unset) and, once AX has started, AX's user
// frame callback (AXOut.c's __AXUserFrameCallback, likewise unset; AXRegisterCallback itself was
// stripped). ParityTimingNow gives the retraces and AX frames since then, and how many ticks ago
// the last of each came. The port gives the same from its own clocks.
extern "C" {
long long OSGetTime(void);
extern void (*PostCB)(unsigned long);
extern void (*__AXUserFrameCallback)(void);
extern volatile int ticks;
extern volatile int libticks;
extern void (*tmrsub[8])(void);
extern int everyother;
}

static long long s_tpTimerAt;

void ttDoTimerMsg() {
    s_tpTimerAt = OSGetTime();
    ParityTraceTimerTick();
    ticks++;
    libticks++;
    for (int i = 0; i < 8; i++) {
        if (tmrsub[i])
            tmrsub[i]();
    }
}

static unsigned int s_tpRetraces;
static long long s_tpRetraceAt;
static unsigned int s_tpFrames;
static long long s_tpFrameAt;
static int s_tpOn;

static void TpRetrace(unsigned long) {
    s_tpRetraces++;
    s_tpRetraceAt = OSGetTime();
}

static void TpFrame(void) {
    s_tpFrames++;
    s_tpFrameAt = OSGetTime();
}

extern "C" void ParityTimingNow(unsigned int* vi, unsigned int* viAgo, unsigned int* ax, unsigned int* axAgo,
                                unsigned int* timerAgo, unsigned int* soundFrames) {
    int enabled = OSDisableInterrupts();
    long long now = OSGetTime();
    if (!s_tpOn) {
        s_tpOn = 1;
        s_tpRetraceAt = now;
        s_tpFrameAt = now;
        PostCB = TpRetrace;
    }
    if (!__AXUserFrameCallback) {  // AXInit clears it: the sound system starts after the first pad read
        __AXUserFrameCallback = TpFrame;
        s_tpFrameAt = now;
    }
    *vi = s_tpRetraces;
    *viAgo = (unsigned int)(now - s_tpRetraceAt);
    *ax = s_tpFrames;
    *axAgo = (unsigned int)(now - s_tpFrameAt);
    *timerAgo = (unsigned int)(now - s_tpTimerAt);
    *soundFrames = (unsigned int)everyother;
    OSRestoreInterrupts(enabled);
}
#endif

#ifdef PT_TIMING
extern "C" void cbForReadAsync(long result, void* block);

// The main thread (the one that reads the pad), and its entries into the sound system since the
// last pad read (ParityTraceSoundCall).
static OSThread* s_ptMainThread;

#include "game/SNDStream.h"
SINT64 iSNDmulu64(unsigned int, unsigned int);
unsigned int iSNDdivu64(SINT64, int);

extern "C" int SNDSTRM_requeststatus(int request, SSndStrmRequestStatus* status) {
    SNDSTREAMCHANNEL* record;
    SNDSTREAMREQUEST* entry;
    unsigned int rate;

    status->m_state = 0;
    status->m_played = 0;
    status->m_remaining = 0;
    status->m_buffered = 0;
    if (request < 0)
        return -8;
    record = SNDSTRMI_getstreamptr(request & 0xff);
    if (!record)
        return -8;
    entry = SNDSTRMI_getrequestptr(request);
    if (entry) {
        if (entry->started == 0) {
            status->m_state = 0;
        } else {
            if (record->active.head == entry) {
                status->m_state = 2;
                rate = record->format.rate;
            } else {
                status->m_state = 1;
                rate = record->newFormat.rate;
            }
            status->m_played = iSNDdivu64(iSNDmulu64(entry->done, 1000), rate);
            status->m_remaining = iSNDdivu64(iSNDmulu64(entry->total - entry->done, 1000), rate);
            status->m_buffered = entry->left * 1000 / rate;
        }
        if (OSGetCurrentThread() == s_ptMainThread)
            ParityTraceStream(entry->done, entry->total, entry->left);
    } else {
        status->m_state = 3;
    }
    return 0;
}

// systask.cpp's SyncTaskEntry and table.
struct PtSyncTaskEntry {
    int (*func)(int, int);
    int interval;
    int next;
    int running;
};
extern PtSyncTaskEntry systemtasksubs[16];
extern "C" volatile int libticks;

extern "C" int SYNCTASK_run(int arg) {
    int i;
    int result = 0;
    unsigned int at = ParityTraceTicksSincePad();
    unsigned int ran = 0;

    for (i = 0; i < 16; i++) {
        int (*func)(int, int) = systemtasksubs[i].func;
        if (func && libticks >= systemtasksubs[i].next && !systemtasksubs[i].running)
            ran |= 1 << i;
    }
    if (ran && OSGetCurrentThread() == s_ptMainThread)
        ParityTraceSyncTasks(at, ran);
    for (i = 0; i < 16; i++) {
        int (*func)(int, int) = systemtasksubs[i].func;
        if (func && libticks >= systemtasksubs[i].next && !systemtasksubs[i].running) {
            systemtasksubs[i].running = 1;
            result |= func(arg, libticks - systemtasksubs[i].next);
            systemtasksubs[i].next = libticks + systemtasksubs[i].interval;
            systemtasksubs[i].running = 0;
        }
    }
    return result;
}

void SNDI_mutexlock() {
    if (OSGetCurrentThread() == s_ptMainThread)
        ParityTraceSoundCall();
    OSLockMutex(&snddrv.mutex);
}

extern "C" BOOL DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback,
                                 s32 prio) {
    if (!((0 <= offset) && (offset < fileInfo->length)))
        OSPanic("dvdfs.c", 739, "DVDReadAsync(): specified area is out of the file  ");
    if (!((0 <= offset + length) && (offset + length < fileInfo->length + 32)))
        OSPanic("dvdfs.c", 745, "DVDReadAsync(): specified area is out of the file  ");
    ParityTraceRead(s_ptUpdate, fileInfo->startAddr + offset, length);
    fileInfo->callback = callback;
    DVDReadAbsAsyncPrio(&fileInfo->cb, addr, length, (s32)(fileInfo->startAddr + offset),
                        (DVDCBCallback)cbForReadAsync, prio);
    return TRUE;
}
#endif



#ifdef PT_TIMING
static void PtTimingTake(void);
static void PtPadTime(void);
#endif

extern "C" void PAD_update(void) {
#ifdef PT_TIMING
    // The pad read's time: the X line's values and the time the next update's are counted from, taken first.
    s_ptMainThread = OSGetCurrentThread();
    PtTimingTake();
    PtPadTime();
#endif
#ifdef PT_PICTURES
    if (s_ptUpdate > 0)
        PtPicture(s_ptUpdate - 1);
#endif
    iPAD_update();
#ifdef PT_TIMING
    // And the trace doesn't let the sound system run while it prints (it takes the CPU's time in Dolphin, none in
    // the port).
    int enabled = OSDisableInterrupts();
    ParityTraceUpdate(s_ptUpdate);
    OSRestoreInterrupts(enabled);
#else
    ParityTraceUpdate(s_ptUpdate);
#endif
    s_ptUpdate++;
}

extern "C" int rand(void) {
    s_ptRandNext = s_ptRandNext * 1103515245 + 12345;
    s_ptRandDraws++;
    return (s_ptRandNext >> 16) & 0x7FFF;
}

extern "C" void srand(unsigned int value) {
    s_ptRandNext = value;
}

// Only the callback of DVDFileInfo (dolphin/dvd.h), which starts with its command block.
struct PtDvdFileInfo {
    unsigned char cb[0x38];
    void (*callback)(long result, PtDvdFileInfo* fileInfo);
};

extern "C" void cbForReadAsync(long result, void* block) {
    PtDvdFileInfo* fileInfo = (PtDvdFileInfo*)block;
    ParityTraceDvd(s_ptUpdate);
    if (fileInfo->callback)
        fileInfo->callback(result, fileInfo);
}
#endif

static void PtRandState(unsigned int* next, unsigned int* draws) {
#ifdef TARGET_PC
    pcParityRandState(next, draws);
#else
    *next = s_ptRandNext;
    *draws = s_ptRandDraws;
#endif
}

static unsigned int PtBits(float value) {
    union {
        float f;
        unsigned int u;
    } bits;
    bits.f = value;
    return bits.u;
}

static unsigned int PtSeedHash() {
    unsigned int h = 2166136261u;
    for (int i = 0; i < 6; i++)
        h = (h ^ seed[i]) * 16777619u;
    return h;
}

// What the events compare with: the state the last update saw.
struct PtSeen {
    int valid;
    int shellOn;
    unsigned int gameState;
    unsigned int mission;
    unsigned int stage;
    int complete;
    int player;
    int dead;
    int health;
    int weapon;
    unsigned int objectives;
    unsigned int objectivesDone;
    int checkpoint;
    int aiCount;
};

static PtSeen s_ptSeen;

static unsigned int PtObjectivesDone() {
    unsigned int done = 0;
    unsigned int count = theObjectiveList.count;
    for (unsigned int i = 0; i < count && i < 32; i++) {
        if (theObjectiveList.objectives[i].completed)
            done |= 1u << i;
    }
    return done;
}

static int PtAICount() {
    int count = 0;
    for (CAIObject* o = CAIObject::GetGlobalListStart(); o; o = o->m_next)
        count++;
    return count;
}

static void PtEvent(char* buffer, unsigned int update, const char* what, int before, int after) {
    sprintf(buffer, "PT %u E %s from=%d to=%d\n", update, what, before, after);
    PtOut(buffer);
}

static void PtEventHex(char* buffer, unsigned int update, const char* what, unsigned int before, unsigned int after) {
    sprintf(buffer, "PT %u E %s from=0x%x to=0x%x\n", update, what, before, after);
    PtOut(buffer);
}

static void PtEvents(char* buffer, unsigned int update) {
    PtSeen now;
    now.valid = 1;
    now.shellOn = g_Shell.m_shellOn ? 1 : 0;
    now.gameState = g_uiGameState;
    now.mission = g_Shell.m_currentMission;
    now.stage = g_Shell.m_currentStage;
    now.complete = g_Shell.m_complete;
    CPlayerObject* player = g_scene.m_players[0];
    now.player = player ? 1 : 0;
    now.dead = player ? player->m_dead : 0;
    now.health = player ? player->m_scriptObject.m_health : 0;
    now.weapon = player ? player->m_currentWeapon : -1;
    now.objectives = theObjectiveList.count;
    now.objectivesDone = PtObjectivesDone();
    now.checkpoint = g_player_checkpoint;
    now.aiCount = PtAICount();
    PtSeen& was = s_ptSeen;
    if (!was.valid) {
        sprintf(buffer, "PT %u B\n", update);
        PtOut(buffer);
        was = now;
        was.valid = 0;
        // Everything is news at the start: report the values against an empty state.
        was.shellOn = -1;
        was.gameState = 0xffffffffu;
        was.mission = 0xffffffffu;
        was.stage = 0xffffffffu;
        was.complete = -1;
        was.player = -1;
    }
    if (now.shellOn != was.shellOn)
        PtEvent(buffer, update, "shell", was.shellOn, now.shellOn);
    if (now.gameState != was.gameState)
        PtEventHex(buffer, update, "gamestate", was.gameState, now.gameState);
    if (now.mission != was.mission || now.stage != was.stage) {
        sprintf(buffer, "PT %u E level mission=%u stage=%u\n", update, now.mission, now.stage);
        PtOut(buffer);
    }
    if (now.complete != was.complete)
        PtEvent(buffer, update, "complete", was.complete, now.complete);
    if (now.player != was.player)
        PtEvent(buffer, update, "player", was.player, now.player);
    if (now.player && was.player == 1) {
        if (now.dead != was.dead)
            PtEvent(buffer, update, now.dead ? "death" : "respawn", was.dead, now.dead);
        if (now.health != was.health)
            PtEvent(buffer, update, "health", was.health, now.health);
        if (now.weapon != was.weapon)
            PtEvent(buffer, update, "weapon", was.weapon, now.weapon);
    }
    if (now.objectives != was.objectives)
        PtEvent(buffer, update, "objectives", was.objectives, now.objectives);
    if (now.objectivesDone != was.objectivesDone)
        PtEventHex(buffer, update, "objectives_done", was.objectivesDone, now.objectivesDone);
    if (now.checkpoint != was.checkpoint)
        PtEvent(buffer, update, "checkpoint", was.checkpoint, now.checkpoint);
    if (now.aiCount != was.aiCount)
        PtEvent(buffer, update, "ai_count", was.aiCount, now.aiCount);
    s_ptSeen = now;
}

static void PtState(char* buffer, unsigned int update) {
    unsigned int next, draws;
    PtRandState(&next, &draws);
    const PtPadView& pad = gPadStatus[0];
    sprintf(buffer, "PT %u S pad=0x%04x stick=%d,%d cstick=%d,%d trig=%u,%u gs=0x%x shell=%d level=%u_%u seed=0x%08x "
            "rand=0x%08x draws=%u obj=%u done=0x%x cp=%d ai=%d\n",
            update, pad.button, pad.stickX, pad.stickY, pad.substickX, pad.substickY, pad.triggerLeft, pad.triggerRight,
            g_uiGameState, g_Shell.m_shellOn ? 1 : 0, g_Shell.m_currentMission, g_Shell.m_currentStage,
            PtSeedHash(), next, draws, theObjectiveList.count, PtObjectivesDone(), g_player_checkpoint, PtAICount());
    PtOut(buffer);

    CPlayerObject* p = g_scene.m_players[0];
    if (p) {
        unsigned int flags = (p->m_dead ? 1 : 0) | (p->m_crouched ? 2 : 0) | (p->m_onGround ? 4 : 0) |
                             (p->m_aiming ? 8 : 0) | (p->m_climbing ? 0x10 : 0) | (p->m_usingMountedWeapon ? 0x20 : 0) |
                             (p->m_peeking ? 0x40 : 0) | (p->m_weaponHidden ? 0x80 : 0) | (p->m_jumping ? 0x100 : 0);
        int clip = -1, reserve = -1;
        if (p->m_currentWeapon >= 0 && p->m_currentWeapon < 45 && p->m_weapons[p->m_currentWeapon] &&
            p->m_weapons[p->m_currentWeapon]->m_weapon) {
            CWeapon* w = p->m_weapons[p->m_currentWeapon]->m_weapon;
            clip = w->m_loaded;
            reserve = w->m_reserve;
        }
        sprintf(buffer,
                "PT %u P x=~%08x y=~%08x z=~%08x yaw=~%08x pitch=~%08x vx=~%08x vy=~%08x vz=~%08x hp=%d flags=0x%x "
                "weapon=%d clip=%d reserve=%d\n",
                update, PtBits(p->m_tm.pos.d.v[0]), PtBits(p->m_tm.pos.d.v[1]), PtBits(p->m_tm.pos.d.v[2]),
                PtBits(p->m_yaw), PtBits(p->m_pitch), PtBits(p->m_velocity.d.v[0]), PtBits(p->m_velocity.d.v[1]),
                PtBits(p->m_velocity.d.v[2]), p->m_scriptObject.m_health, flags, p->m_currentWeapon, clip, reserve);
        PtOut(buffer);
        // Every weapon the player carries: slot, clip and reserve.
        for (int i = 0; i < 45; i++) {
            if (!p->m_weapons[i] || !p->m_weapons[i]->m_weapon)
                continue;
            CWeapon* w = p->m_weapons[i]->m_weapon;
            sprintf(buffer, "PT %u W slot=%d clip=%d reserve=%d\n", update, i, w->m_loaded, w->m_reserve);
            PtOut(buffer);
        }
    }

    int index = 0;
    for (CAIObject* o = CAIObject::GetGlobalListStart(); o; o = o->m_next, index++) {
        unsigned int health = 0;
        if (o->m_kind == 4)
            health = PtBits(((CAISoldierObject*)o)->m_health);
        else if (o->m_kind == 7)
            health = PtBits(((CAITankObject*)o)->m_health);
        int target = o->m_target ? o->m_target->m_propId : -1;
        sprintf(buffer,
                "PT %u A i=%d kind=%d id=%d team=%d x=~%08x y=~%08x z=~%08x hp=~%08x flags=0x%x status=0x%x target=%d\n",
                update, index, o->m_kind, o->m_propId, o->m_team, PtBits(o->m_position.x), PtBits(o->m_position.y),
                PtBits(o->m_position.z), health, o->m_flags, (unsigned int)o->m_statusFlags, target);
        PtOut(buffer);
    }
}

#if defined(TARGET_PC) || defined(PT_SOUND)
// Sound: a line per voice of the sound system (sndgs.voices, EA's layer over AX) whenever what it plays
// changed since the last update. The game's side: the state (0 free, 1 playing, 2 finished in a patch still
// playing), the sound's handle, patch and bank, how it is rendered (0x200: a DSP voice, 4: EA's software
// mixer), the sample's rate and format, the resulting pitch (4096 is 1.0), volume, dry level, azimuth (pan)
// and effect send. For a DSP voice, what its AX voice tells the DSP: the state (which the DSP clears when a
// sample ends), the source ratio, the mix (left, right, surround, effect bus A left, right, surround) and
// the volume envelope's current level (which the DSP moves).
#ifdef TARGET_PC
static int s_ptSound;
#else
static int s_ptSound = 1;
#endif
static unsigned int s_ptSoundSeen[128];

static unsigned int PtHashText(const char* text) {
    unsigned int h = 2166136261u;
    for (; *text; text++)
        h = (h ^ (unsigned char)*text) * 16777619u;
    return h | 1;  // never 0, which is "not seen"
}

static void PtSound(char* buffer, unsigned int update) {
    SNDVOICEVIEW* voices = sndgs.voices;
    if (!voices)
        return;
    int count = sndgs.voiceCount;
    if (count > 128)
        count = 128;
    for (int i = 0; i < count; i++) {
        SNDVOICEVIEW* v = &voices[i];
        int c;
        if (v->state == 0) {
            c = sprintf(buffer, "PT %u N v=%d st=0\n", update, i);
        } else {
            c = sprintf(buffer,
                        "PT %u N v=%d st=%d h=0x%x patch=%d bank=%d rm=0x%x type=%u rate=%u pitch=%u vol=%d dry=%d "
                        "az=%u fx=%d",
                        update, i, v->state, v->handle, v->patch, v->bank, v->rendermode, v->type, v->rate,
                        v->outPitch, v->outVolume, v->dryLevel, v->azimuth, v->fxVolume[0]);
            _AXVPB* ax = i < 77 ? snddrv.voices[i].axvoice : 0;
            if ((v->rendermode & 0x200) && ax) {
                AXVPB* vpb = (AXVPB*)ax;
                c += sprintf(buffer + c, " ax=%u ratio=0x%04x%04x mix=%x,%x,%x,%x,%x,%x ve=%x", vpb->pb.state,
                             vpb->pb.src.ratioHi, vpb->pb.src.ratioLo, vpb->pb.mix.vL, vpb->pb.mix.vR,
                             vpb->pb.mix.vS, vpb->pb.mix.vAuxAL, vpb->pb.mix.vAuxAR, vpb->pb.mix.vAuxAS,
                             vpb->pb.ve.currentVolume);
            }
            buffer[c++] = '\n';
            buffer[c] = 0;
        }
        // The update number is not part of what is compared.
        const char* body = buffer;
        while (*body && *body != 'N')
            body++;
        unsigned int h = PtHashText(body);
        if (h != s_ptSoundSeen[i]) {
            s_ptSoundSeen[i] = h;
            PtOut(buffer);
        }
    }
}
#endif

#if defined(TARGET_PC) || defined(PT_TIMING)
#ifdef TARGET_PC
static int s_ptTiming;
#else
static int s_ptTiming = 1;
#endif

extern "C" volatile int libticks;

// The X line's values, taken as the pad is read (PtTimingTake), before the trace's own printing takes the CPU's
// time in Dolphin.
static unsigned int s_ptX[8];
static int s_ptXTaken;

static void PtTimingTake(void) {
    ParityTimingNow(&s_ptX[0], &s_ptX[1], &s_ptX[2], &s_ptX[3], &s_ptX[4], &s_ptX[5]);
    s_ptX[6] = (unsigned int)sndgs.ticks;
    s_ptX[7] = (unsigned int)libticks;
    s_ptXTaken = 1;
}

static void PtTiming(char* buffer, unsigned int update) {
    if (!s_ptXTaken)
        PtTimingTake();
    s_ptXTaken = 0;
    sprintf(buffer, "PT %u X vi=%u vt=%u ax=%u at=%u hz=%u tm=%u tt=%u eo=%u\n", update, s_ptX[0], s_ptX[1],
            s_ptX[2], s_ptX[3], s_ptX[6], s_ptX[7], s_ptX[4], s_ptX[5]);
    PtOut(buffer);
}
#endif

#ifdef TARGET_PC
extern "C" void ParityTraceSetTiming(int on) {
    s_ptTiming = on;
}

extern "C" void ParityTraceSetSound(int on) {
    s_ptSound = on;
}
#endif

extern "C" void ParityTraceSetEvery(unsigned int every) {
    s_ptEvery = every ? every : 30;
}

// The disc reads' ends, kept until the next pad read prints them: they come in an
// interrupt, where printing could cut into another line. With timing (X lines) also when
// each read was issued (R lines: its offset on the disc and length), and for both how many
// ticks of OSGetTime after the last pad read (t).
struct PtDvdEnd {
    unsigned int update;
    unsigned int vi;
    unsigned int issued;  // 0: an end (D), 1: a read issued (R)
    unsigned int offset;
    unsigned int length;
    unsigned int ticks;
};
static PtDvdEnd s_ptDvdEnds[2048];
static unsigned int s_ptDvdKept;
static unsigned int s_ptDvdLost;
static unsigned int s_ptDvdIssued;  // reads issued since boot (R lines)
static int s_ptTimingOn;
static long long s_ptPadTime;

static unsigned int PtTicksSincePad() {
#if defined(TARGET_PC) || defined(PT_TIMING)
    if (s_ptTimingOn)
        return (unsigned int)(OSGetTime() - s_ptPadTime);
#endif
    return 0;
}

extern "C" void ParityTraceDvd(unsigned int update) {
    if (s_ptDvdKept < sizeof(s_ptDvdEnds) / sizeof(s_ptDvdEnds[0])) {
        PtDvdEnd& e = s_ptDvdEnds[s_ptDvdKept];
        e.update = update;
        e.vi = ParityTraceVsyncsSincePad();
        e.issued = 0;
        e.ticks = PtTicksSincePad();
        s_ptDvdKept++;
    } else {
        s_ptDvdLost++;
    }
}

extern "C" void ParityTraceRead(unsigned int update, unsigned int offset, unsigned int length) {
    if (!s_ptTimingOn)
        return;
    int enabled = OSDisableInterrupts();
    if (s_ptDvdKept < sizeof(s_ptDvdEnds) / sizeof(s_ptDvdEnds[0])) {
        PtDvdEnd& e = s_ptDvdEnds[s_ptDvdKept];
        e.update = update;
        e.vi = ParityTraceVsyncsSincePad();
        e.issued = 1;
        e.offset = offset;
        e.length = length;
        e.ticks = PtTicksSincePad();
        s_ptDvdKept++;
    }
    OSRestoreInterrupts(enabled);
}

// The main thread's entries into the sound system since the last pad read (K lines).
static unsigned int s_ptCalls[512];
static unsigned int s_ptCallCount;

extern "C" void ParityTraceSoundCall(void) {
    if (!s_ptTimingOn)
        return;
    if (s_ptCallCount < sizeof(s_ptCalls) / sizeof(s_ptCalls[0]))
        s_ptCalls[s_ptCallCount] = PtTicksSincePad();
    s_ptCallCount++;
}

// The stream requests' state the main thread read (SNDSTRM_requeststatus; Q lines).
static unsigned int s_ptStreams[16][4];
static unsigned int s_ptStreamCount;

extern "C" void ParityTraceStream(unsigned int done, unsigned int total, unsigned int left) {
    if (!s_ptTimingOn)
        return;
    if (s_ptStreamCount < 16) {
        unsigned int* q = s_ptStreams[s_ptStreamCount];
        q[0] = PtTicksSincePad();
        q[1] = done;
        q[2] = total;
        q[3] = left;
    }
    s_ptStreamCount++;
}

// The main thread's SYNCTASK_run calls that ran a task since the last pad read (Y lines).
static unsigned int s_ptSyncs[256][2];
static unsigned int s_ptSyncCount;

// The REAL timer's ticks since the last pad read (T lines).
static unsigned int s_ptTicks[64];
static unsigned int s_ptTickCount;

extern "C" void ParityTraceTimerTick(void) {
    if (!s_ptTimingOn)
        return;
    if (s_ptTickCount < 64)
        s_ptTicks[s_ptTickCount] = PtTicksSincePad();
    s_ptTickCount++;
}

extern "C" unsigned int ParityTraceTicksSincePad(void) {
    return PtTicksSincePad();
}

extern "C" void ParityTraceSyncTasks(unsigned int ticks, unsigned int tasks) {
    if (!s_ptTimingOn)
        return;
    if (s_ptSyncCount < 256) {
        s_ptSyncs[s_ptSyncCount][0] = ticks;
        s_ptSyncs[s_ptSyncCount][1] = tasks;
    }
    s_ptSyncCount++;
}

static void PtCallsFlush(char* buffer, unsigned int update) {
    unsigned int syncs = s_ptSyncCount < 256 ? s_ptSyncCount : 256;
    for (unsigned int first = 0; first < syncs; first += 16) {
        int c = sprintf(buffer, "PT %u Y i=%u t=", update, first);
        for (unsigned int i = first; i < syncs && i < first + 16; i++)
            c += sprintf(buffer + c, i == first ? "%u:%x" : ",%u:%x", s_ptSyncs[i][0], s_ptSyncs[i][1]);
        buffer[c++] = '\n';
        buffer[c] = 0;
        PtOut(buffer);
    }
    if (s_ptSyncCount > syncs) {
        sprintf(buffer, "PT %u Y lost=%u\n", update, s_ptSyncCount - syncs);
        PtOut(buffer);
    }
    s_ptSyncCount = 0;
    unsigned int ticks = s_ptTickCount < 64 ? s_ptTickCount : 64;
    for (unsigned int first = 0; first < ticks; first += 24) {
        int c = sprintf(buffer, "PT %u T i=%u t=", update, first);
        for (unsigned int i = first; i < ticks && i < first + 24; i++)
            c += sprintf(buffer + c, i == first ? "%u" : ",%u", s_ptTicks[i]);
        buffer[c++] = '\n';
        buffer[c] = 0;
        PtOut(buffer);
    }
    s_ptTickCount = 0;
    for (unsigned int i = 0; i < s_ptStreamCount && i < 16; i++) {
        sprintf(buffer, "PT %u Q t=%u done=%u total=%u left=%u\n", update, s_ptStreams[i][0], s_ptStreams[i][1],
                s_ptStreams[i][2], s_ptStreams[i][3]);
        PtOut(buffer);
    }
    s_ptStreamCount = 0;
    unsigned int n = s_ptCallCount;
    if (n > sizeof(s_ptCalls) / sizeof(s_ptCalls[0]))
        n = sizeof(s_ptCalls) / sizeof(s_ptCalls[0]);
    for (unsigned int first = 0; first < n; first += 24) {
        int c = sprintf(buffer, "PT %u K i=%u t=", update, first);
        for (unsigned int i = first; i < n && i < first + 24; i++)
            c += sprintf(buffer + c, i == first ? "%u" : ",%u", s_ptCalls[i]);
        buffer[c++] = '\n';
        buffer[c] = 0;
        PtOut(buffer);
    }
    if (s_ptCallCount > n) {
        sprintf(buffer, "PT %u K lost=%u\n", update, s_ptCallCount - n);
        PtOut(buffer);
    }
    s_ptCallCount = 0;
}

#ifdef PT_TIMING
static void PtPadTime(void) {
    s_ptPadTime = OSGetTime();
}
#endif

static void PtDvdFlush(char* buffer) {
    int enabled = OSDisableInterrupts();
    unsigned int last = 0;
    for (unsigned int i = 0; i < s_ptDvdKept; i++) {
        const PtDvdEnd& e = s_ptDvdEnds[i];
        last = e.update;
        if (e.issued) {
            sprintf(buffer, "PT %u R n=%u vi=%u t=%u at=0x%x len=0x%x\n", e.update, s_ptDvdIssued, e.vi, e.ticks,
                    e.offset, e.length);
            s_ptDvdIssued++;
        } else if (s_ptTimingOn) {
            sprintf(buffer, "PT %u D n=%u vi=%u t=%u\n", e.update, s_ptDvdReads, e.vi, e.ticks);
            s_ptDvdReads++;
        } else {
            sprintf(buffer, "PT %u D n=%u vi=%u\n", e.update, s_ptDvdReads, e.vi);
            s_ptDvdReads++;
        }
        PtOut(buffer);
    }
    if (s_ptDvdLost) {
        sprintf(buffer, "PT %u D lost=%u\n", last, s_ptDvdLost);
        PtOut(buffer);
        s_ptDvdReads += s_ptDvdLost;
    }
    s_ptDvdKept = 0;
    s_ptDvdLost = 0;
    OSRestoreInterrupts(enabled);
}

extern "C" unsigned int ParityTraceVsyncsSincePad(void) {
    return (unsigned int)g_screen.GetVSyncs() - s_ptPadVsyncs;
}

extern "C" void ParityTraceUpdate(unsigned int update) {
    char buffer[320];
    PtDvdFlush(buffer);
    if (s_ptTimingOn)
        PtCallsFlush(buffer, update);
    s_ptPadVsyncs = (unsigned int)g_screen.GetVSyncs();
#if defined(TARGET_PC) || defined(PT_TIMING)
    s_ptTimingOn = s_ptTiming;
#ifdef TARGET_PC
    s_ptPadTime = OSGetTime();
#endif
#endif
    PtEvents(buffer, update);
#if defined(TARGET_PC) || defined(PT_SOUND)
    if (s_ptSound)
        PtSound(buffer, update);
#endif
#if defined(TARGET_PC) || defined(PT_TIMING)
    if (s_ptTiming)
        PtTiming(buffer, update);
#endif
    if (update % s_ptEvery == 0)
        PtState(buffer, update);
}
