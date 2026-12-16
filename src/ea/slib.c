// iSNDcalcvol: a voice's output volume from its sound, program and envelope volumes and the master
// volume (each out of 127), then through its optional volume oscillator and volume curve.
#include "game/SNDSystem.h"

void iSNDcalcvol(int voice) {
    SNDVOICEVIEW* entry = &sndgs.voices[voice];

    entry->outVolume = sndgs.masterVolume * ((entry->envLevel >> 16) * (entry->soundVolume * (entry->volume >> 16))) / 2048383;
    if (entry->volLfo)
        entry->outVolume = entry->outVolume * entry->volLfo[entry->volLfoPhase] / 127;
    if (entry->volumeCurve)
        entry->outVolume = entry->volumeCurve[entry->outVolume];
}
