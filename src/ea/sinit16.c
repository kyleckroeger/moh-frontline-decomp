// MIXI_initunpack16: register the 16-bit PCM unpackers (init function and state size) with the
// mixer.
#include "game/SNDMixer.h"
#include "game/SNDUnpack.h"

void SFILTER_unpackfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpacklfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackpfinit(void*, UNPACKINITPARAMS*);

extern "C" void MIXI_initunpack16(void) {
    sndmix.unpackInit[3] = SFILTER_unpackfinit;
    sndmix.unpackSize[3] = sizeof(UNPACKSTATE);
    sndmix.unpackInit[4] = SFILTER_unpacklfinit;
    sndmix.unpackSize[4] = sizeof(UNPACKLOOPSTATE);
    sndmix.unpackInit[5] = SFILTER_unpackpfinit;
    sndmix.unpackSize[5] = sizeof(UNPACKPSTATE);
}
