// MIXI_initunpackxa: register the XA ADPCM unpackers (init function and state size) with the mixer.
#include "game/SNDMixer.h"
#include "game/SNDUnpack.h"

void SFILTER_unpackxafinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackxalfinit(void*, UNPACKINITPARAMS*);
void SFILTER_unpackxapfinit(void*, UNPACKINITPARAMS*);

extern "C" void MIXI_initunpackxa(void) {
    sndmix.unpackInit[6] = SFILTER_unpackxafinit;
    sndmix.unpackSize[6] = sizeof(UNPACKXASTATE);
    sndmix.unpackSize[7] = sizeof(UNPACKXALOOPSTATE);
    sndmix.unpackInit[7] = SFILTER_unpackxalfinit;
    sndmix.unpackInit[8] = SFILTER_unpackxapfinit;
    sndmix.unpackSize[8] = sizeof(UNPACKXAPACKETSTATE);
}
