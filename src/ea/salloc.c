// The voice allocator (salloc.c, whole file). SNDVOICEI_alloc reserves count voices in [first,
// last): free voices first (oldest start time), then by stealing voices of a lower priority (oldest
// first among equals; equal priority only when the sndgs flag at +0x3c allows it). The reserved
// list is sorted, busy voices stopped, and the voices linked into a group whose first voice holds
// the new handle and the member list. SNDVOICEI_free releases a voice, taking the rest of its
// sample group into account (freeing the playing lead voice only marks it finished; a finished lead
// goes with its last other member), and SNDVOICEI_get maps a sound handle to its voice index (the
// handle's low byte) and checks that the voice is active and still owns the handle.
#include "game/SNDSystem.h"

SNDGSVIEW sndgs;
extern "C" int SNDstop(int handle);

short sndvoicereserved[4];

/* inferred: is the voice already in the reserved list */
static inline int isreserved(short* list, int count, int voice) {
    int i;

    for (i = 0; i < count; i++) {
        if (list[i] == voice)
            return 1;
    }
    return 0;
}

int SNDVOICEI_alloc(int count, int priority, int* handle, int first, int last) {
    short* out;
    short* list;
    int sorted;
    SNDVOICEVIEW* voices;
    int j;
    int n;
    int k;
    int result = -9;
    int best;
    static int lasthandle = 0;
    int i;
    int voice;
    int bestpriority;
    int reserved = 0;
    unsigned char voicepriority;
    unsigned int besttime;

    for (i = 0; i < count; i++)
        sndvoicereserved[i] = -1;
    lasthandle += 256;
    if (lasthandle < 0)
        lasthandle = 0;
    out = list = sndvoicereserved;

    // free voices, oldest first
    voices = sndgs.voices;
    for (n = 0; n < count; n++) {
        best = -1;
        besttime = -1;
        for (voice = first; voice < last; voice++) {
            if (!voices[voice].state && !isreserved(list, reserved, voice)) {
                if (voices[voice].starttime < besttime) {
                    besttime = voices[voice].starttime;
                    best = voice;
                }
            }
        }
        if (best >= 0) {
            *out++ = best;
            reserved++;
        }
    }

    // steal the lowest priority, oldest first
    for (n = reserved; n < count; n++) {
        int limit = priority;
        if (!sndgs.opts.stealEqual)
            limit = priority - 1;
        best = -1;
        bestpriority = limit;
        besttime = best;
        for (voice = first; voice < last; voice++) {
            if (!isreserved(list, reserved, voice)) {
                voicepriority = sndgs.voices[voice].priority;
                if (voicepriority < 101) {
                    if (voicepriority < bestpriority) {
                        besttime = sndgs.voices[voice].starttime;
                        bestpriority = voicepriority;
                        best = voice;
                    } else if (voicepriority == bestpriority) {
                        if (sndgs.voices[voice].starttime < besttime) {
                            besttime = sndgs.voices[voice].starttime;
                            best = voice;
                        }
                    }
                }
            }
        }
        if (best >= 0) {
            sndvoicereserved[reserved] = best;
            reserved++;
            if (reserved >= count)
                break;
        }
    }

    if (reserved == count) {
        do {
            sorted = 1;
            for (i = 0; i < count - 1; i++) {
                if (list[i] > list[i + 1]) {
                    short t = list[i];
                    list[i] = list[i + 1];
                    list[i + 1] = t;
                    sorted = 0;
                }
            }
        } while (!sorted);

        *handle = lasthandle | sndvoicereserved[0];
        result = sndvoicereserved[0];
        for (k = 0; k < reserved; k++) {
            SNDVOICEVIEW* v = &sndgs.voices[*list];
            int h = v->handle;
            if (v->state) {
                if (h < 0)
                    h = sndgs.voices[v->master].handle;
                SNDstop(h);
            }
            v->state = 1;
            v->starttime = sndgs.ticks;
            v->priority = priority;
            list++;
        }

        sndgs.voices[sndvoicereserved[0]].handle = *handle;
        sndgs.voices[sndvoicereserved[0]].channels[0] = sndvoicereserved[0];
        sndgs.voices[sndvoicereserved[0]].master = -1;
        for (j = 1; j < reserved; j++) {
            sndgs.voices[sndvoicereserved[0]].channels[j] = sndvoicereserved[j];
            sndgs.voices[sndvoicereserved[j]].handle = -1;
            sndgs.voices[sndvoicereserved[j]].master = sndvoicereserved[0];
        }
    }
    return result;
}

static inline void releasevoice(SNDVOICEVIEW* v) {
    v->state = 0;
    v->patchKey = 0;
    v->lastOfPatch = 0;
    v->starttime = sndgs.ticks;
}

void SNDVOICEI_free(int voice) {
    SNDVOICEVIEW* v = &sndgs.voices[voice];
    int group = v->patchKey;
    int n = 0;
    int lead = -1;
    int i;
    SNDVOICEVIEW* p;

    if (v->patchKey) {
        p = sndgs.voices;
        for (i = 0; i < sndgs.voiceCount; i++) {
            SNDVOICEVIEW* q = &p[i];
            if (q->patchKey == group && q->handle >= 0 && q->state) {
                n++;
                if (q->lastOfPatch)
                    lead = i;
            }
        }
        if (n == 1) {
            releasevoice(&sndgs.voices[voice]);
            return;
        }
        p = &sndgs.voices[lead];
        if (p->state == 2 && voice != lead && n == 2) {
            releasevoice(&sndgs.voices[voice]);
            sndgs.voices[lead].state = 0;
            sndgs.voices[lead].patchKey = 0;
            sndgs.voices[lead].lastOfPatch = 0;
            sndgs.voices[lead].starttime = sndgs.ticks;
            return;
        }
        if (p->state == 1 && voice == lead) {
            p->state = 2;
            return;
        }
        releasevoice(&sndgs.voices[voice]);
        return;
    }
    releasevoice(&sndgs.voices[voice]);
}

int SNDVOICEI_get(int handle) {
    int voice;
    SNDVOICEVIEW* entry;

    if (handle < 0)
        return -8;
    voice = handle & 0xff;
    if (voice >= sndgs.voiceCount)
        return -8;
    entry = &sndgs.voices[voice];
    if (!entry->state || entry->handle != handle)
        voice = -8;
    return voice;
}
