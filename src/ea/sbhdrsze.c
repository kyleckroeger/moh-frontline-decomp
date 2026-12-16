// SNDbankheadersize: a loaded bank's header size.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

extern "C" int SNDbankheadersize(int bank) {
    return sndgs.banks[bank].header->headersize;
}
