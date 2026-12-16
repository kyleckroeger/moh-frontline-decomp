// SND_attrsetdef: default sound attributes.
#include "game/SNDTypes.h"

extern "C" int SND_attrsetdef(SNDSAMPLEATTR* attr) {
    int i;

    attr->priority = 0;
    attr->detune = 0;
    attr->volume = 127;
    attr->unknown04 = 64;
    attr->fxSend = 0;
    attr->wheelRange = 0;
    attr->codecVersion = 2;
    attr->rendermode = 512;
    for (i = 0; i < 4; i++) {
        attr->userdata[i] = 0;
        attr->userdatasize[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        attr->azimuths[i] = 0;
        attr->stretch[i] = 0;
    }
    return 0;
}
