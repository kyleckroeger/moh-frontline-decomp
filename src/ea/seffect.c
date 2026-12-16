// Effect buses: bus records (20 bytes, two per group: the mixer's and the DSP's, in sndgs), their
// set-up and master send levels.
#include "game/SNDSystem.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int SNDfxlevel(int, int, int);
int SNDfxmasterlevel(int, int);
}
void SNDPLATFORM_fxinit(int, int);

SNDFXBUS* SNDCTRLI_getfxbus(int group, int bus) {
    switch (bus & 0x71c) {
    case 4:
        return &sndgs.reverb[group];
    case 512:
        return &sndgs.auxbus[group];
    }
    return 0;
}

extern "C" int SNDfxinitbus(int bus, int level, int type, int param1, int param2) {
    int group;
    int pending;
    int flag;
    int mask;

    if (!(bus & 0x1f8))
        bus |= 0x1f8;
    mask = 0;
    if (bus & 0x10)
        mask |= 4;
    if (bus & 8)
        mask |= 512;
    group = bus & ~0x1f8;
    pending = mask;
    for (flag = 4; pending != 0; flag <<= 1) {
        if (flag & pending) {
            SNDFXBUS* fx = SNDCTRLI_getfxbus(group, flag);

            fx->type = type;
            fx->param1 = param1;
            fx->param2 = param2;
            SNDPLATFORM_fxinit(group, flag);
            pending &= ~flag;
        }
    }
    if (type == 0)
        level = 0;
    SNDfxmasterlevel(bus, level);
    return 0;
}

extern "C" int SNDfxmasterlevel(int bus, int level) {
    int i;
    int group = bus & ~0x1f8;

    if (!(bus & 0x1f8))
        bus |= 0x1f8;
    if (bus & 0x10)
        sndgs.reverb[group].level = level;
    if (bus & 8)
        sndgs.auxbus[group].level = level;
    SNDSYS_entercritical();
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* entry = &sndgs.voices[i];

        SNDfxlevel(entry->handle, group, entry->fxLevel[group]);
    }
    SNDSYS_leavecritical();
    return 0;
}
