// iSNDpatchkey: step *key through the platform voices that play the same patch as a voice (or yield
// the voice itself once when it has no patch).
#include "game/SNDSystem.h"

int iSNDpatchkey(int voice, int* key) {
    int patch = sndgs.voices[voice].patchKey;

    if (patch != 0) {
        for (;;) {
            SNDVOICEVIEW* entry;

            (*key)++;
            if (*key >= sndgs.voiceCount)
                break;
            entry = &sndgs.voices[*key];
            if (entry->patchKey == patch && (int)entry->state == 1 && entry->handle >= 0)
                return 1;
        }
    } else if (*key < 0) {
        *key = voice;
        return 1;
    }
    return 0;
}
