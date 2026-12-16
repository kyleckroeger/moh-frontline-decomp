// SNDBANK_patchinfo: describe a bank patch's sample format, attributes and data, dropping the
// per-channel buffers that the header conversion allocates.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"
#include "game/SNDTypes.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
}
int SNDBANKI_valid(int);
TAGGEDPATCH* SNDBANKI_getppatch(BANKVER5*, int);
void SNDI_patchtohdr(void*, TAGGEDPATCH*, SNDSAMPLEFORMAT*, SNDSAMPLEATTR*, SNDSAMPLEDESC*);
void SNDMEMI_free(void*);

extern "C" int SNDBANK_patchinfo(int bank, int patch, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr,
                                 SNDSAMPLEDESC* desc) {
    TAGGEDPATCH* tagged;
    int i;

    if (SNDBANKI_valid(bank) < 0)
        return -8;
    tagged = SNDBANKI_getppatch(sndgs.banks[bank].header, patch);
    if (!tagged)
        return -8;
    SNDSYS_entercritical();
    SNDI_patchtohdr(sndgs.banks[bank].header, tagged, format, attr, desc);
    for (i = 0; i < format->channels; i++) {
        if (attr->stretch[i]) {
            SNDMEMI_free(attr->stretch[i]);
            attr->stretch[i] = 0;
            attr->stretchSize[i] = 0;
        }
    }
    SNDSYS_leavecritical();
    return 0;
}
