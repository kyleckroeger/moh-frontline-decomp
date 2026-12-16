// Hooks the sound system into the REAL runtime: a system task that services the sound system, an
// abort-message hook and an exit handler; then SNDSYSI_100hzserver, the sound system's 100 Hz tick:
// it counts the tick, serves the driver, calls the registered clients and steps every playing
// voice's pitch and volume LFO phases, volume fade (stopping the voice when it fades below zero)
// and envelope (stopping it after the last stage), then recomputes and applies the volume when it
// changed.
#include "game/SNDSystem.h"

void iSNDserve();
void iSNDcalcpitch(int);
void iSNDcalcvol(int);
void SNDPLATFORM_setpitch(int);
void SNDPLATFORM_setvol(int);

extern "C" {
void SNDstop(int);
void SNDSYS_service(void);
void SYNCTASK_add(int (*)(int, int), int, int);
void REAL_addexit(void (*)(void));
}
void SNDREAL_exithandler();

int SNDREAL_systemtask(int, int) {
    SNDSYS_service();
    return 0;
}

void SNDREAL_abortmsg(char*) {
}

extern "C" int SNDSYS_vectortoreal(void) {
    static int systaskadded = 0;

    sndgs.hooks.abortmsg = SNDREAL_abortmsg;
    if (!systaskadded) {
        SYNCTASK_add(SNDREAL_systemtask, 0, 1);
        systaskadded = 1;
    }
    REAL_addexit(SNDREAL_exithandler);
    return 0;
}

void SNDSYSI_100hzserver() {
    int i;
    int changed;

    sndgs.ticks++;
    iSNDserve();
    for (i = 0; i < sndgs.hzclients; i++)
        sndgs.hzclient[i]();
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* voice = &sndgs.voices[i];
        if (voice->state != 1)
            continue;
        if (voice->handle < 0)
            continue;
        if (voice->pitchLfo) {
            voice->pitchLfoPhase++;
            if (voice->pitchLfoPhase >= voice->pitchLfoLength)
                voice->pitchLfoPhase = 0;
            voice->pitch = 0;
            iSNDcalcpitch(i);
            SNDPLATFORM_setpitch(i);
        }
        changed = 0;
        if (voice->volLfo) {
            changed = 1;
            voice->volLfoPhase++;
            if (voice->volLfoPhase >= voice->volLfoLength)
                voice->volLfoPhase = 0;
        }
        if (voice->fadeRate) {
            changed = 1;
            voice->volume += voice->fadeRate;
            if (voice->fadeRate < 0) {
                if (voice->volume <= voice->fadeTarget) {
                    voice->volume = voice->fadeTarget;
                    voice->fadeRate = 0;
                }
            } else {
                if (voice->volume >= voice->fadeTarget) {
                    voice->volume = voice->fadeTarget;
                    voice->fadeRate = 0;
                }
            }
            if (voice->volume < 0) {
                SNDstop(voice->handle);
                continue;
            }
        }
        voice->envTime--;
        if (voice->envRate) {
            changed = 1;
            voice->envLevel += voice->envRate;
        }
        if (voice->envTime == 0) {
            int* stage;
            voice->envStage++;
            if (voice->envStage >= voice->envStages) {
                SNDstop(voice->handle);
                continue;
            }
            stage = &voice->envelope[voice->envStage * 2];
            voice->envTime = stage[0];
            if (voice->envTime < 0)
                voice->envTime = 0x7FFFFFFF;
            voice->envRate = ((stage[1] << 16) - voice->envLevel) / voice->envTime;
        }
        if (changed) {
            iSNDcalcvol(i);
            if (voice->handle >= 0)
                SNDPLATFORM_setvol(i);
        }
    }
}
