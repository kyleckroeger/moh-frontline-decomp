// SNDbankheadercopy: copy a bank's header to new memory and use that copy.
// sndgs's layout is not known; the slot table is read through inferred
// offsets.
#include "game/SNDBank.h"

extern "C" {
extern char sndgs[];
int SNDbankheadersize(int);
void* memmove(void*, const void*, unsigned long);
}

extern "C" int SNDbankheadercopy(void* buffer, int bank) {
    int result = 0;
    int size = SNDbankheadersize(bank);

    if (size < 0) {
        result = size;
    } else {
        memmove(buffer, (*(SNDBANKSLOT**)(sndgs + 472))[bank].header, size);
        (*(SNDBANKSLOT**)(sndgs + 472))[bank].header = (BANKVER5*)buffer;
    }
    return result;
}
