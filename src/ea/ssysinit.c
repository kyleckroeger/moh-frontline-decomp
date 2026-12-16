// Sound system options, start-up, shutdown and state query. SNDSYS_getopts asks the platform for
// its output capabilities once (function statics), then sets three options, records the options as
// applied and gives the caller the system record (limits, options and hooks), returning the
// capabilities result. SNDSYS_setopts takes the caller's options and hooks, applies the output
// settings and records the options as applied again. SNDSYSI_init marks the library author string,
// does nothing when the system is already initialised, clears and hands the memory block to the
// sound allocator, fetches and applies the default options when no voice count is set, seeds the
// random generator, allocates the voice (128 bytes each) and bank (SNDBANKSLOT, game/SNDBank.h)
// tables under the critical section, resets the state, starts the platform (undoing it on failure),
// marks the system initialised and sets the default output volume pairs; SNDSYS_inited and
// SNDSYS_restore follow. The options functions emit in reverse source order, so SNDSYS_setopts is
// defined first.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

int SNDPLATFORM_outputcaps(void);
void SNDPLATFORM_outputset(void);

extern "C" int SNDSYS_setopts(SNDSYSTEM* system) {
    sndgs.opts = system->opts;
    sndgs.hooks = system->hooks;
    SNDPLATFORM_outputset();
    sndgs.applied = sndgs.opts;
    return 0;
}

extern "C" int SNDSYS_getopts(SNDSYSTEM* system) {
    static int gotcaps = 0;
    static int ret = 0;
    if (!gotcaps) {
        ret = SNDPLATFORM_outputcaps();
        gotcaps = 1;
        sndgs.opts.bankCount = 16;
        sndgs.opts.unknown4c = 90;
        sndgs.opts.stealEqual = 1;
        sndgs.applied = sndgs.opts;
    }
    *system = sndgs;
    return ret;
}

extern "C" {
int SNDfxinitbus(int, int, int, int, int);
void SNDstopall(void);
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
}
void SNDPLATFORM_restore(void);
void SNDMEMI_free(void*);
int SNDMEMI_restore(void);
void SNDI_mutexfree(void);
int SNDPLATFORM_init(void);
void SNDMEMI_init(void*, int);
void* SNDMEMI_allocz(int);
void SNDI_randomseed(unsigned int);
void SNDI_mutexalloc(void);
void SNDI_precalcaztospkrvol(void);
extern "C" {
void* memset(void*, int, unsigned long);
}
extern "C" {
char sndlibauthor[0x3a] = "SNDAUTHOR:  Blair Bitonti, Wednesday 04:13PM Jul 31, 2002";
}

extern "C" int SNDSYSI_init(void* memory, int size) {
    int result;

    sndlibauthor[0] = 'S';
    if (sndgs.running)
        return 0;
    memset(memory, 0, size);
    SNDMEMI_init(memory, size);
    if (sndgs.voiceCount == 0) {
        result = SNDSYS_getopts(&sndgs);
        if (result < 0)
            return result;
        SNDSYS_setopts(&sndgs);
    }
    SNDI_randomseed(sndgs.opts.randomSeed);
    SNDI_mutexalloc();
    SNDSYS_entercritical();
    sndgs.voices = (SNDVOICEVIEW*)SNDMEMI_allocz(sndgs.voiceCount * sizeof(SNDVOICEVIEW));
    sndgs.banks = (SNDBANKSLOT*)SNDMEMI_allocz(sndgs.opts.bankCount * sizeof(SNDBANKSLOT));
    SNDSYS_leavecritical();
    sndgs.ticks = 0;
    sndgs.masterVolume = 127;
    sndgs.userdataclients = 0;
    sndgs.hzclients = 0;
    sndgs.serverclients = 0;
    result = SNDPLATFORM_init();
    if (result < 0) {
        SNDPLATFORM_restore();
        SNDI_mutexfree();
        return result;
    }
    sndgs.running = 1;
    if (sndgs.opts.speakers == 2) {
        sndgs.pan[1][0] = 0x10000 - 0x4000;
        sndgs.pan[1][1] = 0x4000;
    } else {
        sndgs.pan[1][0] = 0x10000 - 0x2000;
        sndgs.pan[1][1] = 0x2000;
    }
    sndgs.pan[2][0] = sndgs.opts.azimuths[2][2];
    sndgs.pan[2][1] = sndgs.opts.azimuths[2][0];
    sndgs.pan[2][2] = sndgs.opts.azimuths[2][1];
    sndgs.pan[3][0] = 0x10000 - 0x2000;
    sndgs.pan[3][1] = 0x2000;
    sndgs.pan[3][2] = 0x10000 - 0x6000;
    sndgs.pan[3][3] = 0x6000;
    SNDI_precalcaztospkrvol();
    return 0;
}

extern "C" int SNDSYS_inited(void);

extern "C" int SNDSYS_restore(void) {
    int result;

    if (!SNDSYS_inited())
        return -14;
    SNDfxinitbus(0, 0, 0, -1, -1);
    if (sndgs.aemsRestore)
        sndgs.aemsRestore();
    if (sndgs.unknown1bc)
        sndgs.unknown1bc();
    if (sndgs.unknown1c0)
        sndgs.unknown1c0();
    if (sndgs.unknown1cc)
        sndgs.unknown1cc();
    if (sndgs.destroystreams)
        sndgs.destroystreams();
    if (sndgs.unknown1c8)
        sndgs.unknown1c8();
    SNDstopall();
    if (sndgs.removebank)
        sndgs.removebank(-1);
    SNDPLATFORM_restore();
    SNDSYS_entercritical();
    SNDMEMI_free(sndgs.voices);
    SNDMEMI_free(sndgs.banks);
    SNDSYS_leavecritical();
    result = SNDMEMI_restore();
    sndgs.running = 0;
    SNDI_mutexfree();
    return result;
}

extern "C" int SNDSYS_inited(void) {
    return sndgs.running;
}
