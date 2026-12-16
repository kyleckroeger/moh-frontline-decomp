// MIXI_initunpackmt: register the MT unpackers (init function and state size) with the mixer.
#include "game/SNDMixer.h"
#include "game/SNDUnpack.h"

void SFILTER_unpackmtfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackmtpfinit(void*, UNPACKINITPARAMS*);

extern "C" void MIXI_initunpackmt(void) {
    sndmix.unpackInit[9] = SFILTER_unpackmtfinit;
    sndmix.unpackSize[9] = sizeof(UNPACKMTSTATE);
    sndmix.unpackInit[11] = SFILTER_unpackmtpfinit;
    sndmix.unpackSize[11] = sizeof(UNPACKMTPSTATE);
}
