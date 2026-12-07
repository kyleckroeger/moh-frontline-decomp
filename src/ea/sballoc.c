// Bank slots: find a free slot, and look up a patch through a bank's table of
// self-relative offsets (game/SNDBank.h).
#include "game/SNDBank.h"

extern "C" char sndgs[];

int SNDBANKI_alloc(void) {
    int i;
    SNDBANKSLOT* slots = *(SNDBANKSLOT**)(sndgs + 472);

    for (i = 0; i < *(unsigned short*)(sndgs + 40); i++) {
        if (!slots[i].header)
            return i;
    }
    return -9;
}

char* SNDBANKI_getppatch(BANKVER5* bank, int index) {
    if (index >= bank->patchcount)
        return 0;
    if (bank->patches[index])
        return (char*)&bank->patches[index] + bank->patches[index];
    return 0;
}
