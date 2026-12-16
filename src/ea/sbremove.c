// SNDbankremove: unload a bank (or every bank for -1): stop its voices, run the user-data callbacks
// for each timbre of each patch, and free its sample memory. The struct names come from the mangled
// symbols.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

extern "C" {
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int SNDstop(int);
}
int SNDBANKI_valid(int);
void* SNDBANKI_getppatch(BANKVER5*, int);
int SNDI_parsetimbre(void**, SNDIPATCHHEADER*);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER*, int);
void SNDPLATFORM_memfree(int, unsigned int);

extern "C" int SNDbankremove(int bank) {
    BANKVER5* header;
    int i;

    if (bank == -1) {
        for (i = 0; i < sndgs.opts.bankCount; i++)
            SNDbankremove(i);
        return 0;
    }
    if (SNDBANKI_valid(bank) != 0)
        return -8;
    SNDSYS_entercritical();
    header = sndgs.banks[bank].header;
    for (i = 0; i < sndgs.voiceCount; i++) {
        SNDVOICEVIEW* entry = &sndgs.voices[i];

        if (entry->bank == bank)
            SNDstop(entry->handle);
    }
    for (i = 0; i < header->patchcount; i++) {
        void* patch = SNDBANKI_getppatch(header, i);

        if (patch) {
            SNDIPATCHHEADER patchheader;
            int more;

            patch = (char*)patch + 4;
            do {
                more = SNDI_parsetimbre(&patch, &patchheader);
                SNDBANKI_userdatacallback(&patchheader, 2);
            } while (more);
        }
    }
    if (sndgs.banks[bank].samples)
        SNDPLATFORM_memfree(8, (unsigned long)sndgs.banks[bank].samples);
    sndgs.banks[bank].header = 0;
    sndgs.banks[bank].loading = 0;
    SNDSYS_leavecritical();
    return 0;
}
