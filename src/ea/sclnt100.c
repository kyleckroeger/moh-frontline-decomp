// 100 Hz clients of the sound system: a callback list in sndgs.
#include "game/SNDSystem.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);

void SNDSYS_add100hzclient(void (*client)(void)) {
    if (sndgs.running) {
        sndgs.hzclient[sndgs.hzclients] = client;
        sndgs.hzclients++;
    }
}

void SNDSYS_remove100hzclient(void (*client)(void)) {
    int i;

    if (sndgs.running) {
        SNDSYS_entercritical();
        for (i = 0; i < sndgs.hzclients; i++) {
            if (sndgs.hzclient[i] == client) {
                sndgs.hzclients--;
                for (; i < sndgs.hzclients; i++)
                    sndgs.hzclient[i] = sndgs.hzclient[i + 1];
                break;
            }
        }
        SNDSYS_leavecritical();
    }
}
}
