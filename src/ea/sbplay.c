// SNDBANK_play: play a patch of a loaded bank. BANKVER5, TAGGEDPATCH and SNDPLAYOPTS are named by
// the mangled symbols (game/SNDBank.h).
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

struct TAGGEDPATCH;
struct SNDPLAYOPTS;

int SNDBANKI_valid(int);
TAGGEDPATCH* SNDBANKI_getppatch(BANKVER5*, int);
int SNDBANKI_playpatch(void*, TAGGEDPATCH*, int, int, SNDPLAYOPTS*);

extern "C" int SNDBANK_play(int bank, int patch, SNDPLAYOPTS* opts) {
    BANKVER5* header;

    if (SNDBANKI_valid(bank) < 0)
        return -8;
    header = sndgs.banks[bank].header;
    if (patch < 0 || patch >= header->patchcount)
        return -8;
    return SNDBANKI_playpatch(header, SNDBANKI_getppatch(header, patch), bank, patch, opts);
}
