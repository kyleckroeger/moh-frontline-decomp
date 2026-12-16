// Platform effect handling: select or restore the mixer reverb from bus 0's type, and apply a
// voice's effect send level either as a DSP aux bus level (hardware voices, flag 0x200) or as the
// software mixer's wet gain (flag 4). sndmix's and snddrv's layouts are not known; their fields are
// accessed through inferred offsets. _AXVPB is named by the mangled symbols.
#include "game/SNDSystem.h"

struct _AXVPB;

extern "C" {
extern char sndmix[];
extern struct SNDDRVVIEW snddrv;
char fxdefault[0x18] = { /* the default effect settings; layout not known */
    0x46, 0x58, 0x00, 0x00, 0x04, 0x00, 0x00, (char)0xfa, 0x00, 0x64, 0x40, 0x00,
    0x00, 0x46, 0x40, 0x5f, 0x00, 0x31, 0x4c, 0x00, 0x00, 0x22, 0x4c, 0x5f,
};
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void MIX_restorereverb(void);
void MIX_initreverb(int, void*);
void SNDMIX_setwetgain(int, int, float);
}
void SNDDRV_initmixer(void);
void SNDDRV_DSPMixerSetAuxBus(_AXVPB*, unsigned short, int);

void SNDDRV_setfx(int bus) {
    short type;

    SNDSYS_entercritical();
    type = sndgs.reverb[0].type;
    if (type == 0) {
        *(int*)(sndmix + 16) = 0;
        *(int*)(sndmix + 20) = 0;
        MIX_restorereverb();
    } else {
        void* params;

        if (type == 1)
            params = (void*)sndgs.reverb[0].param1;
        else
            params = fxdefault;
        MIX_initreverb(sndgs.opts.outputRate, params);
    }
    SNDSYS_leavecritical();
}

struct SNDDRVVIEW {
    char field0[3708];
    void (*setfx)(int);
    char fieldE80[40000];
    signed char mixerinited;
};

int SNDPLATFORM_fxinit(int group, int bus) {
    snddrv.setfx = SNDDRV_setfx;
    if (!snddrv.mixerinited)
        SNDDRV_initmixer();
    if (sndgs.running)
        SNDDRV_setfx(bus);
    return 0;
}

int SNDPLATFORM_setfxlevel(int voice, int bus) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];
    int i;

    if (entry->rendermode & 0x200) {
        float level = (1.0f / 127.0f) * ((float)entry->outVolume * (float)entry->fxVolume[bus]);

        for (i = 0; i < entry->channelCount; i++)
            SNDDRV_DSPMixerSetAuxBus(*(_AXVPB**)((char*)&snddrv + entry->channels[i] * 48 + 44), level, 1);
    } else if (entry->rendermode & 4) {
        float gain = (1.0f / (127.0f * 32767.0f)) * ((float)entry->outVolume * (float)entry->fxVolume[bus]);

        for (i = 0; i < entry->channelCount; i++)
            SNDMIX_setwetgain(entry->channels[i] - sndgs.opts.dspVoices, bus, gain);
    } else {
        return -15;
    }
    return 0;
}
