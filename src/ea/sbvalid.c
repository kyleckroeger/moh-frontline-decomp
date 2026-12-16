// SNDBANKI_valid: 0 when a bank slot holds a usable bank, -8 for a bad or empty slot, -18 while the
// bank is still loading.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

int SNDBANKI_valid(int bank) {
    SNDBANKSLOT* slots;

    if (bank < 0 || bank >= sndgs.opts.bankCount)
        return -8;
    slots = sndgs.banks;
    if (!slots[bank].header)
        return -8;
    return slots[bank].loading ? -18 : 0;
}
