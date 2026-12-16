// SNDautovol: fade a sound's volume over `time` updates on every platform voice.
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);

extern "C" int SNDautovol(int handle, int time, int volume) {
    int voice = SNDVOICEI_get(handle);

    if (voice >= 0) {
        int key;

        if (time <= 0)
            time = 1;
        key = -1;
        volume <<= 16;
        while (iSNDpatchkey(voice, &key)) {
            SNDVOICEVIEW* entry = &sndgs.voices[key];

            entry->fadeTarget = volume;
            entry->fadeRate = (entry->fadeTarget - entry->volume) / time;
        }
    }
    return voice;
}
