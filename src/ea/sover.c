// SNDover: whether a sound handle has finished (no voice plays it).
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);

extern "C" int SNDover(int handle) {
    return SNDVOICEI_get(handle) < 0;
}

// SNDtimeremaining: the longest time remaining (hundredths of a second)
// among the platform voices playing a sound, 0x7fffffff for a voice whose
// resulting pitch is 16 or less, -7 when no voice plays it. The scaled time is
// two statements: one expression leaves the hoisted sndgs base in r31
// (it must be pushed in the first simplify sweep, below voice and result).
int iSNDpatchkey(int, int*);
int SNDPLATFORM_getcurframe(int);

extern "C" int SNDtimeremaining(int handle) {
    int voice;
    int result;
    int key;
    result = -7;
    voice = SNDVOICEI_get(handle);
    if (voice >= 0) {
        key = -1;
        while (iSNDpatchkey(voice, &key)) {
            SNDVOICEVIEW* record = &sndgs.voices[key];
            int frame;

            if (record->loopEnd > 0)
                frame = -7;
            else
                frame = SNDPLATFORM_getcurframe(key);
            if (frame >= 0) {
                int time = (record->length - frame) * 100 / record->rate;

                if (record->outPitch > 16) {
                    time = (time << 12) / record->outPitch;
                    time = (time << 12) / record->timeMult;
                } else
                    time = 0x7fffffff;
                if (time > result)
                    result = time;
            }
        }
    }
    return result;
}
