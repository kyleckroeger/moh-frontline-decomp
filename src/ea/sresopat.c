// SNDBANKI_asyncresolvepatch: walk a patch's timbres and, for each one whose
// flags at offset 24 of the parsed header match the mask, resolve its sample
// asynchronously and run the user-data callback. The struct names come from
// the mangled symbols; the header is game/SNDBank.h's.
#include "game/SNDBank.h"

struct TAGGEDPATCH;

int SNDI_parsetimbre(void**, SNDIPATCHHEADER*);
void SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER*, char*, int*);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER*, int);

int SNDBANKI_asyncresolvepatch(int mask, TAGGEDPATCH* patch, char* buffer, int* status) {
    void* p = patch;
    SNDIPATCHHEADER header;
    int more;

    p = (char*)p + 4;
    do {
        more = SNDI_parsetimbre(&p, &header);
        if (header.rendermode & mask) {
            SNDPLATFORM_asyncresolvetimbre(&header, buffer, status);
            SNDBANKI_userdatacallback(&header, 0);
        }
    } while (more);
    return 0;
}
