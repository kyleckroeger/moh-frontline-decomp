/* EA's reverb set-up file (sfxrevc.c) from 0x80167c18 to its end. SNDMIXI_initfx sets up a
   version-2 effect's filters for the chosen output channel count: it allocates each filter (sized
   by type through filtersizetable), creates it and passes its parameters (16-bit values from the
   module, some scaled by 256, and the rate scaled by 256), records filters with an output channel
   in the head table through mapchannel, and connects the filters as the connection list says.
   SNDMIXI_initfx2 copies a version-2 effect file's header, finds the highest output channel count
   it has filters for (from the mixer's output count down), walks past the filter modules (each
   sized by its type through filtermodsizetable) and entries of the lower channel counts to find the
   module and connection lists of that count, and then runs the effect set-up. findprime returns the
   first prime at or above a delay length (rate * milliseconds / 1000, at least 3), testing divisors
   up to the root found by a search. MIX_initreverb restores the reverb, installs the effect
   callbacks and either hands a version-10 effect file to SNDMIXI_initfx2 or sets up the three
   groups of filter-bank entries (gains from signed bytes / 127 scaled by (level + 100) / 350, delay
   lines of a prime length allocated and cleared). MIX_restorereverb clears the mixer's reverb
   state, restores the second-generation effects when they were initialised, frees the eleven
   filter-bank buffers and clears the reverb flag. The file is compiled with -inline on (no
   automatic inlining), as MIX_initreverb calls findprime out of line. The header views are
   inferred; the effect globals and callbacks belong to sdfx.c. */
#include "game/SNDMixer.h"

/* inferred view of a reverb header and its 4-byte filter-bank entries */
struct REVERBENTRYVIEW {
    unsigned char delay[2];
    signed char gain;
    signed char mix;
};

struct REVERBHEADERVIEW {
    unsigned char unknown00[2];
    unsigned char version;
    unsigned char unknown03;
    unsigned char counts[3];
    unsigned char level;
    REVERBENTRYVIEW entries[1];
};

extern "C" {
void SNDI_memcpy(void*, const void*, int);
void* memset(void*, int, unsigned long);
void SNDMIXI_fxinit(MIXFXFILTHEADER*);
void SNDMIXI_fxadd(int);
void SNDMIXI_modlapifxadd(int);
}
int SNDI_getb(void*, int);
void SNDMIXI_initfx(int);
void SNDMIXI_restorefx2();
void* SNDMEMI_allocz(int);
void SNDMEMI_free(void*);
extern "C" void MIX_restorereverb();

extern int filtermodsizetable[];

/* The file's zero-initialised data, in the original's order (its .bss and .sbss
   section symbols open at sndfb and modlist). */
REVERBSTATE sndfb[11];
int sndfxnummodules[3];
MIXFXFILTHEADER filehead;
unsigned char* modlist;
unsigned char* conlist;
int SNDMIXfxv2inited;

void SFILTER_createSOURCE(SRCSTATE*);
void SFILTER_createLPFRC(LPFRCSTATE*);
void SFILTER_modifyLPFRC(LPFRCSTATE*, int*);
void SFILTER_createLPFFIR8(LPFSTATE*);
void SFILTER_modifyLPFFIR8(LPFSTATE*, int*);
void SFILTER_createHPFFIR8(HPFSTATE*);
void SFILTER_modifyHPFFIR8(HPFSTATE*, int*);
void SFILTER_createBPFFIR8(BPFSTATE*);
void SFILTER_modifyBPFFIR8(BPFSTATE*, int*);
void SFILTER_createRESON(RESONSTATE*);
void SFILTER_modifyRESON(RESONSTATE*, int*);
void SFILTER_createAMPLF(AMPLFSTATE*);
void SFILTER_modifyAMPLF(AMPLFSTATE*, int*);
void SFILTER_createECHO(ECHOSTATE*);
void SFILTER_modifyECHO(ECHOSTATE*, int*);
void SFILTER_createMIX(MIXERSTATE*);
void SFILTER_createSPLIT(SPLITSTATE*);

/* The file's initialised data (.data, ahead of its functions' switch table): each
   filter module's state size, and the output channel of each filter per structure
   outputs, mixer outputs and module channel. */
int filtersizetable[10] = {sizeof(SRCSTATE), sizeof(LPFRCSTATE), sizeof(LPFSTATE), sizeof(HPFSTATE), sizeof(BPFSTATE),
                           sizeof(RESONSTATE), sizeof(AMPLFSTATE), sizeof(ECHOSTATE), sizeof(MIXERSTATE), sizeof(SPLITSTATE)};

unsigned char mapchannel[6][6][6] = {
    {{1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {1, 2, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 0, 3, 0, 0, 0}, {2, 1, 4, 0, 0, 0}, {2, 1, 4, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 3, 4, 5, 0, 0}, {1, 3, 4, 5, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 0}, {1, 2, 3, 4, 5, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 6}},
};

void SNDMIXI_initfx(int rate) {
    unsigned char* module;
    unsigned char* connection;
    int params[4];
    int last;
    int count;
    int i;

    pheaderinfo = &filehead;
    phead = (SFILTER**)SNDMEMI_allocz(7 * sizeof(SFILTER*));
    memset(phead, 0, 7 * sizeof(SFILTER*));
    last = validstructoutputs - 1;
    plisthead = modlist;
    pconhead = conlist;
    count = SNDI_getb(&pheaderinfo->filtercount[last], 4);
    pfilterlist = (SFILTER**)SNDMEMI_allocz(count * sizeof(SFILTER*));
    module = plisthead;
    for (i = 0; i < count; i++) {
        pfilterlist[i] = (SFILTER*)SNDMEMI_allocz(filtersizetable[*module]);
        memset(params, 0, 16);
        switch (*module) {
        case 0:
            SFILTER_createSOURCE((SRCSTATE*)pfilterlist[i]);
            break;
        case 1: {
            LPFRCSTATE* filter = (LPFRCSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 4, 2) << 8;
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 6, 2);
            SFILTER_createLPFRC(filter);
            SFILTER_modifyLPFRC(filter, params);
            break;
        }
        case 2: {
            LPFSTATE* filter = (LPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            SFILTER_createLPFFIR8(filter);
            SFILTER_modifyLPFFIR8(filter, params);
            break;
        }
        case 3: {
            HPFSTATE* filter = (HPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            SFILTER_createHPFFIR8(filter);
            SFILTER_modifyHPFFIR8(filter, params);
            break;
        }
        case 4: {
            BPFSTATE* filter = (BPFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 4, 2) << 8;
            params[1] = SNDI_getb(module + 6, 2) << 8;
            params[2] = rate << 8;
            SFILTER_createBPFFIR8(filter);
            SFILTER_modifyBPFFIR8(filter, params);
            break;
        }
        case 5: {
            RESONSTATE* filter = (RESONSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2) << 8;
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 4, 2) << 8;
            params[3] = SNDI_getb(module + 6, 2);
            SFILTER_createRESON(filter);
            SFILTER_modifyRESON(filter, params);
            break;
        }
        case 6: {
            AMPLFSTATE* filter = (AMPLFSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2);
            SFILTER_createAMPLF(filter);
            SFILTER_modifyAMPLF(filter, params);
            break;
        }
        case 7: {
            ECHOSTATE* filter = (ECHOSTATE*)pfilterlist[i];
            params[0] = SNDI_getb(module + 2, 2);
            params[1] = rate << 8;
            params[2] = SNDI_getb(module + 4, 2) << 8;
            SFILTER_createECHO(filter);
            SFILTER_modifyECHO(filter, params);
            break;
        }
        case 8:
            SFILTER_createMIX((MIXERSTATE*)pfilterlist[i]);
            break;
        case 9:
            SFILTER_createSPLIT((SPLITSTATE*)pfilterlist[i]);
            break;
        }
        if (module[1])
            phead[mapchannel[validstructoutputs - 1][sndmix.outputs - 1][module[1] - 1]] = pfilterlist[i];
        module += filtermodsizetable[*module];
    }
    connection = pconhead;
    for (i = 0; i < SNDI_getb(&pheaderinfo->entrycount[last], 4); i++) {
        SFILTER_connect(pfilterlist[SNDI_getb(connection, 4)], pfilterlist[SNDI_getb(connection + 4, 4)], connection[8],
                        connection[9]);
        connection += 12;
    }
}

void SNDMIXI_initfx2(int which, MIXFXFILTHEADER* header) {
    int count;
    int j;
    unsigned char* p;
    int i;
    int last;

    SNDMIXfxv2inited = 1;
    SNDI_memcpy(&filehead, header, sizeof(MIXFXFILTHEADER));
    p = (unsigned char*)header + sizeof(MIXFXFILTHEADER);
    last = sndmix.outputs - 1;
    if (SNDI_getb(&filehead.filtercount[last], 4)) {
        validstructoutputs = sndmix.outputs;
    } else {
        while (!SNDI_getb(&filehead.filtercount[last], 4))
            last--;
        validstructoutputs = last + 1;
    }
    lastoutputchannels = validstructoutputs;
    for (i = 0; i < last; i++) {
        count = SNDI_getb(&filehead.filtercount[i], 4);
        for (j = 0; j < count; j++)
            p += filtermodsizetable[*p];
        p += SNDI_getb(&filehead.entrycount[i], 4) * 12;
    }
    modlist = p;
    count = SNDI_getb(&filehead.filtercount[last], 4);
    for (j = 0; j < count; j++)
        p += filtermodsizetable[*p];
    conlist = p;
    SNDMIXI_initfx(which);
}

int findprime(int rate, int ms) {
    int n = ms * rate / 1000;
    int root;
    int i;
    int limit;
    int product;

    if (n < 3)
        n = 3;
restart:
    i = 0;
    do {
        root = i;
        i++;
        product = i * root;
        if (product == n) {
            i--;
            goto found;
        }
    } while (product <= n);
    i -= 2;
found:
    limit = i + 1;
    for (i = 2; i <= limit; i++) {
        if (n % i == 0) {
            n++;
            goto restart;
        }
        if (i == limit)
            return n;
    }
    goto restart;
}

extern "C" void MIX_initreverb(int rate, MIXFXFILTHEADER* data) {
    REVERBHEADERVIEW* header = (REVERBHEADERVIEW*)data;
    REVERBENTRYVIEW* entries;
    REVERBENTRYVIEW* entry;
    REVERBSTATE* fb;
    int i;
    int group;
    int n;
    int length;
    int delay;

    MIX_restorereverb();
    sndmix.effectInit = SNDMIXI_fxinit;
    if (header->version == 0) {
        sndmix.effect = SNDMIXI_fxadd;
    } else if (header->version == 10) {
        SNDMIXI_initfx2(rate, data);
        sndmix.effect = SNDMIXI_modlapifxadd;
        sndmix.effects[0] = 1;
        return;
    }
    entries = header->entries;
    n = 0;
    for (group = 0; group < 3; group++) {
        sndfxnummodules[group] = header->counts[group];
        for (i = 0; i < sndfxnummodules[group]; i++) {
            entry = &entries[n];
            fb = &sndfb[n];
            fb->lowpasscoef = (float)entry->mix / 127.0f;
            fb->inputcoef = 1.0f - fb->lowpasscoef;
            fb->lowpasscoef *= (float)(header->level + 100) / 350.0f;
            fb->inputcoef *= (float)(header->level + 100) / 350.0f;
            fb->feedback = (float)entry->gain / 127.0f;
            fb->feedforward = -fb->feedback;
            delay = SNDI_getb(entry->delay, 2);
            length = findprime(rate, delay);
            fb->buffer = (float*)SNDMEMI_allocz(length * 4);
            memset(fb->buffer, 0, length * 4);
            fb->length = length;
            fb->readpos = length;
            fb->writepos = 0;
            fb->lowpass = 0.0f;
            n++;
        }
    }
    SNDMIXI_fxinit(data);
    sndmix.effects[0] = 2;
}

extern "C" void MIX_restorereverb() {
    int i;
    sndmix.effectInit = 0;
    sndmix.effect = 0;
    if (SNDMIXfxv2inited)
        SNDMIXI_restorefx2();
    for (i = 0; i < 11; i++) {
        if (sndfb[i].buffer) {
            SNDMEMI_free(sndfb[i].buffer);
            sndfb[i].buffer = 0;
        }
    }
    sndmix.effects[0] = 0;
}
