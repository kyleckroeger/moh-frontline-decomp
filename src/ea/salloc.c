// The voice allocator (salloc.c, whole file). SNDVOICEI_alloc reserves count
// voices in [first, last): free voices first (oldest start time), then by
// stealing voices of a lower priority (oldest first among equals; equal
// priority only when the sndgs flag at +0x3c allows it). The reserved list is
// sorted, busy voices stopped, and the voices linked into a group whose first
// voice holds the new handle and the member list. SNDVOICEI_free releases a
// voice, taking the rest of its sample group into account (freeing the playing
// lead voice only marks it finished; a finished lead goes with its last other
// member), and SNDVOICEI_get maps a sound handle to its voice index (the
// handle's low byte) and checks that the voice is active and still owns the
// handle. Field names of sndgs and the 128-byte voice records are inferred.
/* inferred: voice record view */
typedef struct SNDVOICE {
    int handle;              // 0x00
    short members[15];       // 0x04: group members, held by the group's first voice
    unsigned char group;     // 0x22
    unsigned char lead;      // 0x23
    short master;            // 0x24: the group's first voice
    unsigned char priority;  // 0x26
    unsigned char pad27;
    unsigned int starttime;  // 0x28
    unsigned char unknown2c[0x5d - 0x2c];
    signed char active;      // 0x5d
    unsigned char unknown5e[0x80 - 0x5e];
} SNDVOICE;

/* inferred: view of the sound globals (smemman.c, ssysserv.c); padding unknown */
typedef struct SNDGSVIEW {
    unsigned char unknown000[0x3c];
    unsigned char stealequal;  // 0x3c: equal priorities may be stolen
    unsigned char unknown03d[0x170 - 0x3d];
    short voicecount;          // 0x170
    unsigned char unknown172[2];
    unsigned int time;         // 0x174
    unsigned char unknown178[0x1d4 - 0x178];
    SNDVOICE* voices;          // 0x1d4
    unsigned char unknown1d8[0x238 - 0x1d8];
} SNDGSVIEW;

extern "C" {
SNDGSVIEW sndgs;
int SNDstop(int handle);
}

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
    SNDVOICE* voices;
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
            if (!voices[voice].active && !isreserved(list, reserved, voice)) {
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
        if (!sndgs.stealequal)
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
            SNDVOICE* v = &sndgs.voices[*list];
            int h = v->handle;
            if (v->active) {
                if (h < 0)
                    h = sndgs.voices[v->master].handle;
                SNDstop(h);
            }
            v->active = 1;
            v->starttime = sndgs.time;
            v->priority = priority;
            list++;
        }

        sndgs.voices[sndvoicereserved[0]].handle = *handle;
        sndgs.voices[sndvoicereserved[0]].members[0] = sndvoicereserved[0];
        sndgs.voices[sndvoicereserved[0]].master = -1;
        for (j = 1; j < reserved; j++) {
            sndgs.voices[sndvoicereserved[0]].members[j] = sndvoicereserved[j];
            sndgs.voices[sndvoicereserved[j]].handle = -1;
            sndgs.voices[sndvoicereserved[j]].master = sndvoicereserved[0];
        }
    }
    return result;
}

static inline void releasevoice(SNDVOICE* v) {
    v->active = 0;
    v->group = 0;
    v->lead = 0;
    v->starttime = sndgs.time;
}

void SNDVOICEI_free(int voice) {
    SNDVOICE* v = &sndgs.voices[voice];
    int group = v->group;
    int n = 0;
    int lead = -1;
    int i;
    SNDVOICE* p;

    if (v->group) {
        p = sndgs.voices;
        for (i = 0; i < sndgs.voicecount; i++) {
            SNDVOICE* q = &p[i];
            if (q->group == group && q->handle >= 0 && q->active) {
                n++;
                if (q->lead)
                    lead = i;
            }
        }
        if (n == 1) {
            releasevoice(&sndgs.voices[voice]);
            return;
        }
        p = &sndgs.voices[lead];
        if (p->active == 2 && voice != lead && n == 2) {
            releasevoice(&sndgs.voices[voice]);
            sndgs.voices[lead].active = 0;
            sndgs.voices[lead].group = 0;
            sndgs.voices[lead].lead = 0;
            sndgs.voices[lead].starttime = sndgs.time;
            return;
        }
        if (p->active == 1 && voice == lead) {
            p->active = 2;
            return;
        }
        releasevoice(&sndgs.voices[voice]);
        return;
    }
    releasevoice(&sndgs.voices[voice]);
}

int SNDVOICEI_get(int handle) {
    int voice;
    char* entry;

    if (handle < 0)
        return -8;
    voice = handle & 0xff;
    if (voice >= sndgs.voicecount)
        return -8;
    entry = (char*)sndgs.voices + voice * 128;
    if (!*(signed char*)(entry + 93) || *(int*)entry != handle)
        voice = -8;
    return voice;
}
