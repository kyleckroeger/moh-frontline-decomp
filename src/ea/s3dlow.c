// SND3dpos: set a sound's 3D position on every platform voice (azimuth relative to the voice's base
// azimuth, distance clamped to 15 bits).
#include "game/SNDSystem.h"

int SNDVOICEI_get(int);
int iSNDpatchkey(int, int*);
void SNDPLATFORM_set3dpos(int);

extern "C" int SND3dpos(int handle, int azimuth, int distance) {
    int voice;

    if (distance > 16383)
        distance = 16383;
    else if (distance < -16384)
        distance = -16384;
    voice = SNDVOICEI_get(handle);
    if (voice >= 0) {
        int key = -1;

        while (iSNDpatchkey(voice, &key)) {
            SNDVOICEVIEW* entry = &sndgs.voices[key];

            entry->azimuth = entry->baseAzimuth + azimuth;
            entry->elevation = distance;
            SNDPLATFORM_set3dpos(key);
        }
    }
    return voice;
}
