// path.c: EA's music path player, which plays a song's tracks along the nodes of a map file.
//
// PATH_addmapfile takes a map ("PFDx", version 3.4) into one of four states; PATH_createtrack and
// PATH_createtrackfrombuf build a track in a state's slot, and the first one starts the service. A handle names tracks:
// the top nibble the project, the next the song, the low 24 bits a mask of tracks. PATH_fade, PATH_volume, PATH_stop,
// PATH_pause, PATH_control and PATH_latency set the tracks of a handle; PATH_destroy removes one; PATH_jump and
// PATH_event queue an event that moves tracks to another node. Each of them returns at once while the player is busy
// (pfactive) or not set up.
//
// PATHI_servicetimer and PATHI_servicetask run PATHI_serviceproject twice for each state, for the leading track (the one
// with the highest latency) and for the others. It starts pending events (PATHI_eventstart) when their time comes,
// releases holds, moves tracks on (PATHI_seeknextnode, PATHI_enternode) and queues their files (PATHI_queuenode).
// PATHI_choosebeat picks when a track may branch, PATHI_eventrestore ends an event, PATHI_setfadevolume and
// PATHI_crossfadetracks fade, and PATHI_sortprojects sorts the states by id.
//
// The functions, the globals, PATHTRACK, PATHFINDNODE and PATHFINDEVENT are named by the symbols. The other types, all
// members, the parameters and the inline helpers are inferred from the code; so is the map's layout.

enum { PATH_STATES = 4, PATH_TRACKS = 24, PATH_EVENTS = 16 };

/* inferred: a branch to a node for values in [low, high] */
struct PATHBRANCH {
    signed char low;
    signed char high;
    unsigned short node;
};

/* a node in the map's node data (named by PATHI_choosebeat's symbol) */
struct PATHFINDNODE {
    short type;                             // above 0: the file's number; 0 event, -1 loop, -2 random
    unsigned short track : 5;
    unsigned short beat : 6;
    unsigned short sync : 1;
    signed short count : 4;
    unsigned short map : 8;                 // +0x04
    unsigned short branches : 5;
    unsigned short mode : 3;
    unsigned short beats : 4;               // +0x06
    unsigned short repeats : 4;
    unsigned short step : 4;
    unsigned short start : 4;
    unsigned short unit : 4;                // +0x08
    unsigned short branchsync : 2;
    unsigned short fadeout : 5;
    unsigned short fadein : 5;
    unsigned char overlap : 1;              // +0x0a
    unsigned char unknown0a : 7;
    unsigned char unknown0b;
    PATHBRANCH branch[1];                   // +0x0c
};

/* inferred: a transition word (also the track's play and restore words) */
struct PATHTRANS {
    signed int fade : 8;
    unsigned int flags : 8;
    signed int node : 16;
};

/* inferred: an entry of a track's queue */
struct PATHQUEUE {
    int node;
    int length;
    int direction;
    int beat;
};

/* a track (232 bytes; named by PATHI_setfadevolume's symbol) */
struct PATHTRACK {
    unsigned int slot : 8;
    signed int control : 8;
    signed int paused : 8;
    signed int volume : 8;
    unsigned int fadetime;                  // +0x04
    signed int fadestart : 8;
    signed int fade : 8;
    signed int target : 8;
    unsigned int unknown0b : 8;
    signed int counter : 4;                 // +0x0c
    signed int direction : 5;
    unsigned int unknown0c_9 : 5;
    unsigned int queuesize : 5;
    unsigned int queueindex : 5;
    unsigned int unknown0c_24 : 8;
    int latency;                            // +0x10
    unsigned int timer;                     // +0x14 1: served by the timer, not by the task
    short loopnode;                         // +0x18
    short event;
    PATHFINDNODE* current;                  // +0x1c
    PATHTRANS play;                         // +0x20
    PATHTRANS restore;
    PATHTRANS unknown28;
    int length;                             // +0x2c
    int beatlength;
    unsigned int start;                     // +0x34
    unsigned int hold;
    int handle;                             // +0x3c
    int beat;
    char name[128];                         // +0x44
    char label[32];
    PATHQUEUE* queue;                       // +0xe4
};

/* a queued event (named by PATHI_crossfadetracks' symbol) */
struct PATHFINDEVENT {
    signed int node : 16;
    unsigned int type : 7;
    unsigned int priority : 2;
    unsigned int hold : 1;
    unsigned int unknown3_5 : 1;
    unsigned int track : 5;
    unsigned int time;
    unsigned int last;
    unsigned int mask;
};

/* inferred: a map file's header */
struct PATHMAP {
    unsigned int magic;
    unsigned char version;
    unsigned char subversion;
    unsigned char unknown06[6];
    unsigned char project;
    unsigned char tracks;                   // +0x0d
    unsigned char beats;
    unsigned char events;
    unsigned char transitions;              // +0x10
    unsigned char maps;
    unsigned short nodes;                   // +0x12
};

/* inferred: a file's place in the track's stream file */
struct PATHFILE {
    int offset;
    int length;
};

/* inferred: a fade of the map's fade table */
struct PATHFADE {
    unsigned int shape : 7;
    unsigned int reverse : 1;
    unsigned int unknown1 : 8;
    unsigned int duration : 16;
};

/* inferred: the state of one playing map (424 bytes) */
struct PATHSTATE {
    int leader;
    unsigned int latency;
    int beat;
    unsigned int taskperiod;                // +0x0c
    unsigned int timerperiod;
    int fadetime;
    int fadeshape;                          // +0x18
    unsigned char control;
    char unknown1d[3];
    unsigned int id;                        // +0x20 1 << (28 + project), 1 << (24 + song)
    PATHMAP* map;
    short* nodeindex;
    short* nodeindexEnd;
    unsigned char* transitionIndex;         // +0x30
    PATHTRANS* transitions;
    int* maps;
    int* tracktable;                        // +0x3c
    PATHFILE* files;
    PATHFADE* fades;
    PATHFINDEVENT events[PATH_EVENTS];      // +0x48
    PATHTRACK* tracks[PATH_TRACKS];         // +0x148
};

extern "C" {
char* strcpy(char*, const char*);
unsigned long strlen(const char*);
int sprintf(char*, const char*, ...);
void PATHX_initservice(void (*)(), void (*)());
void PATHX_endservice(void);
int PATHX_createtrack(char*, char*, void*, int, int, char*, int, void*);
void PATHX_destroytrack(int);
int PATHX_overheadtrack(int, int);
int PATHX_milliseconds(void);
void PATHX_statusall(int);
int PATHX_status(int, int*, int*);
int PATHX_timeremaining(int, int);
int PATHX_readyfornewrequest(int);
int PATHX_queuefile(int, int, char*, int, int, signed char, int, unsigned int);
int PATHX_modifyhold(int, int);
int PATHX_getvolume(int);
void PATHX_volume(int, int);
void PATHX_stop(int);
void PATHX_pause(int, int);
}
int PATHX_ifade(int, int, int, char);

void PATHI_servicetimer();
void PATHI_servicetask();
void PATHI_serviceproject(int, int);
void PATHI_crossfadetracks(int, unsigned int, PATHFINDEVENT*);
int PATHI_choosebeat(PATHFINDNODE*, PATHFINDNODE*, int*, int*);
int PATHI_queuenode(PATHTRACK*, unsigned int);
void PATHI_seeknextnode(int);
void PATHI_eventrestore(short);
int PATHI_eventstart(int);
int PATHI_enternode(int, int, int);
void PATHI_setfadevolume(PATHTRACK*);
void PATHI_sortprojects();

PATHSTATE pfstates[PATH_STATES];
signed char volscale = 100;
char bankservice = 0x20;                    // 0x42: the timer service runs, 0x20: the task service
PATHSTATE* pfstate;
void (*songprogress)(unsigned int, int);
signed char inited;
signed char paused;
unsigned int pfactive;
unsigned int milliseconds;

#define getnode(node) ((PATHFINDNODE*)&((int*)pfstate->map)[pfstate->nodeindex[(node)]])

static inline int selectstate(int index) {
    if (!pfactive)
        pfactive = -1;
    if (index >= 0 && index < 4 && pfstates[index].map) {
        pfstate = &pfstates[index];
        return pfactive = pfstates[index].id;
    } else if (index != -1) {
        pfactive = 0;
    }
    return pfactive;
}

static inline int counttracks(unsigned int songs) {
    int i;
    int j;
    int count = 0;
    for (i = 0; i < 4; i++) {
        if ((songs & (0x01000000 << i)) && pfstates[i].map) {
            for (j = 0; j < 24; j++) {
                if (pfstates[i].tracks[j])
                    count++;
            }
        }
    }
    return count;
}

static inline void fadetrack(PATHTRACK* track, int volume, int target, int time) {
    int fade = pfstate->fadeshape;
    char immediate = 0;
    track->target = volume;
    track->play.fade = target;
    int scaled = track->play.fade * track->volume / 100;
    if (fade >= 0) {
        track->fade = fade;
        immediate = 1;
    } else if ((unsigned int)pfstate->fadeshape > 1) {
        track->fade = 0;
        immediate = 1;
    }
    PATHX_ifade(track->handle, scaled, time, immediate);
}

extern "C" void PATH_fade(unsigned int handle, int volume, int time) {
    unsigned int project;
    unsigned int song;
    int target;
    int i;
    int j;
    if (!inited || pfactive || !selectstate(-1))
        return;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    target = (int)(1.27f * volume);
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
            if (selectstate(i)) {
                for (j = 0; j < 24; j++) {
                    PATHTRACK* track = pfstate->tracks[j];
                    if (track && (handle & (1 << j)))
                        fadetrack(track, volume, target, time);
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
}

extern "C" void PATH_volume(unsigned int handle, signed char volume) {
    unsigned int project;
    unsigned int song;
    int scale;
    int i;
    int j;
    if (!inited || pfactive || !selectstate(-1))
        return;
    if (volume > 100)
        volume = 100;
    if (volume < 0)
        volume = 0;
    if (handle == 0xFFFFFFFF)
        volscale = volume;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    scale = volume;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
            if (selectstate(i)) {
                for (j = 0; j < 24; j++) {
                    PATHTRACK* track = pfstate->tracks[j];
                    if (track && (handle & (1 << j))) {
                        track->volume = volume;
                        if (track->target < 0)
                            PATHX_volume(track->handle, track->play.fade * scale / 100);
                    }
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
}

extern "C" void PATH_stop(unsigned int handle) {
    unsigned int project;
    unsigned int song;
    int i;
    int j;
    if (!inited || pfactive || !selectstate(-1))
        return;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
            if (selectstate(i)) {
                for (j = 0; j < 24; j++) {
                    PATHTRACK* track = pfstate->tracks[j];
                    if (track) {
                        PATHX_stop(track->handle);
                        track->play.node = -1;
                    }
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
}

/* The original calls PATH_pause from PATH_event but inlines PATH_stop there; auto_inline off around it gives that. */
#pragma auto_inline off
extern "C" void PATH_pause(unsigned int handle, int pause) {
    unsigned int project;
    unsigned int song;
    int i;
    int j;
    if (!inited || pfactive || !selectstate(-1))
        return;
    if (handle == 0xFFFFFFFF)
        paused = pause;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
            if (selectstate((unsigned char)i)) {
                for (j = 0; j < 24; j++) {
                    PATHTRACK* track = pfstate->tracks[j];
                    if (track && (handle & (1 << j))) {
                        PATHX_pause(track->handle, pause);
                        track->paused = pause;
                    }
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
}

#pragma auto_inline reset

extern "C" PATHTRACK* PATH_destroy(unsigned int handle) {
    unsigned int project;
    unsigned int song;
    int i;
    int j;
    int count;
    PATHTRACK* track = 0;
    if (!inited || pfactive || !selectstate(-1))
        return 0;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
            if (selectstate((unsigned char)i)) {
                for (j = 0; j < 24; j++) {
                    track = pfstate->tracks[j];
                    if (track && (handle & (1 << j))) {
                        int h = track->handle;
                        pfstate->tracks[j] = 0;
                        PATHX_destroytrack(h);
                        if (!counttracks(0x01000000 << i)) {
                            pfstate->map = 0;
                            PATHI_sortprojects();
                        }
                        goto done;
                    }
                }
            }
        }
    }
done:
    count = counttracks(0x0F000000);
    if (inited && !count)
        PATHX_endservice();
    pfactive = 0;
    pfstate = 0;
    return track;
}

extern "C" int PATH_jump(unsigned int handle, int node, signed char type) {
    PATHFINDEVENT event;
    PATHFINDNODE* entry;
    unsigned int i;
    int j;
    unsigned int bit;
    if (!inited || pfactive || !selectstate(-1))
        return -18;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && ((handle & 0xF0000000) & pfstates[i].id) && ((handle & 0x0F000000) & pfstates[i].id)) {
            if (selectstate((unsigned char)i)) {
                if (pfstate->leader < 0)
                    type = 64;
                if (node < 0 || node > pfstate->map->nodes)
                    goto done;
                for (j = 0; j < 24; j++) {
                    bit = 1 << j;
                    if (handle & bit) {
                        entry = getnode(node);
                        if (!entry)
                            goto done;
                        if ((1 << entry->track) != bit)
                            goto done;
                        event.priority = 1;
                        event.node = -node - 1;
                        event.hold = 0;
                        event.mask = ~bit;
                        event.track = j;
                        event.time = 0;
                        event.last = 0;
                        switch (type) {
                        case 0:
                            event.type = 0;
                            break;
                        case 16:
                            event.type = 16;
                            break;
                        case 32:
                            event.type = 32;
                            break;
                        default:
                            event.type = 64;
                            break;
                        }
                        pfstate->events[0] = event;
                        pfstate->events[1].mask = 0;
                    }
                }
            }
        }
    }
done:
    pfactive = 0;
    pfstate = 0;
    return 0;
}

static inline unsigned char isplaying(PATHTRACK* track) {
    return track->play.node >= 0 && track->current;
}

static inline void PATHI_getmastertrack(void) {
    int i;
    PATHTRACK* track;

    pfstate->latency = 0;
    pfstate->leader = -1;
    pfstate->beat = 0;
    for (i = 0; i < 24; i++) {
        track = pfstate->tracks[i];
        if (track && !track->paused && isplaying(track)) {
            if (pfstate->latency < track->latency) {
                pfstate->latency = track->latency;
                pfstate->leader = i;
                pfstate->beat = track->current->beat;
            }
        }
    }
}

extern "C" int PATH_event(unsigned int handle, unsigned int id, int flags) {
    PATHFINDEVENT event;
    PATHMAP* map;
    int a;
    int beats;
    int index;
    unsigned int song;
    unsigned int project;
    int eventnum;
    unsigned int i;
    int j;
    unsigned int songbit;
    int k;
    int pos = 16;
    signed char hold = flags & 8;
    signed char type = flags & 0x70;
    int prio = flags & ~0x78;
    if (!inited || pfactive || !selectstate(-1))
        return -18;
    songbit = 0x01000000 << ((id >> 8) & 15);
    song = handle & 0x0F000000;
    project = handle & 0xF0000000;
    eventnum = id & 0xFF;
    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && (songbit & pfstates[i].id) && (song & pfstates[i].id) && (project & pfstates[i].id)) {
            if (selectstate((unsigned char)i)) {
                if (eventnum >= pfstate->map->events)
                    goto done;
                event.priority = prio;
                event.node = eventnum;
                event.type = type;
                event.hold = 0;
                event.track = 0;
                event.time = 0;
                event.last = 0;
                event.mask = -1;
                PATHI_getmastertrack();
                for (j = 0; j < 24; j++) {
                    if (pfstate->tracks[j] && (handle & (1 << j))) {
                        map = pfstate->map;
                        beats = map->beats;
                        a = eventnum;
                        a *= beats;
                        index = beats * (j * map->events);
                        index = a + index;
                        index += pfstate->beat;
                        PATHTRANS record = pfstate->transitions[pfstate->transitionIndex[index]];
                        if ((record.flags & 3) || record.fade >= 0)
                            event.mask -= 1 << j;
                        if (hold || (record.flags & 8))
                            event.hold = 1;
                        if (!type)
                            event.type = record.flags & 0x70;
                    }
                }
                if (flags == -1) {
                    PATHI_eventrestore((unsigned char)eventnum);
                    goto done;
                }
                for (k = 0; k < 16; k++) {
                    if (!pfstate->events[k].mask || pfstate->events[k].priority < event.priority) {
                        pos = k;
                        break;
                    }
                }
                if (pos >= 16)
                    continue;
                for (k = 15; k > pos; k--)
                    pfstate->events[k] = pfstate->events[k - 1];
                pfstate->events[pos] = event;
                if (event.priority == 2) {
                    pfstate->events[pos].priority = 1;
                    if (pos == 0) {
                        pfactive = 0;
                        pfstate = 0;
                        PATH_stop(0xFFFFFFFF);
                        PATH_pause(0xFFFFFFFF, 0);
                    }
                }
            }
        }
    }
done:
    pfactive = 0;
    pfstate = 0;
    return 0;
}

extern "C" int PATH_control(unsigned int handle, int value) {
    int j;
    unsigned int project;
    unsigned int song;
    int i;
    if (!inited || pfactive || !selectstate(-1))
        return -18;
    if (value >= 0 && value <= 127) {
        project = handle & 0xF0000000;
        song = handle & 0x0F000000;
        for (i = 0; i < 4; i++) {
            if (pfstates[i].map && (project & pfstates[i].id) && (song & pfstates[i].id)) {
                if (selectstate((unsigned char)i)) {
                    for (j = 0; j < 24; j++) {
                        if (pfstate->tracks[j])
                            pfstate->tracks[j]->control = value;
                    }
                }
            }
        }
    }
    pfactive = 0;
    pfstate = 0;
    return 0;
}

static inline PATHTRACK* findtrack(unsigned int handle) {
    unsigned int i;
    int j;
    unsigned int id;
    unsigned int project;
    unsigned int song;
    unsigned int mask;
    project = handle & 0xF0000000;
    song = handle & 0x0F000000;
    mask = handle & 0x00FFFFFF;
    for (i = 0; i < 4; i++) {
        id = pfstates[i].id;
        if (pfstates[i].map && (id & project) && (id & song)) {
            for (j = 0; j < 24; j++) {
                if ((1 << j) & mask)
                    return pfstates[i].tracks[j];
            }
        }
    }
    return 0;
}

extern "C" int PATH_latency(unsigned int handle, int latency) {
    PATHTRACK* track = findtrack(handle);
    if (!track)
        return -8;
    track->latency = (unsigned short)latency;
    return 0;
}

extern "C" int PATH_overheadtrack(int nodes, int streams) {
    int size = PATHX_overheadtrack(nodes, streams) + 232;
    size += nodes * 16;
    size += 16 - size % 16;
    return size;
}

/* as selectstate, with the two stores in the other order */
static inline int selectstatebyid(int index) {
    if (!pfactive)
        pfactive = -1;
    if (index >= 0 && index < 4 && pfstates[index].map) {
        pfactive = pfstates[index].id;
        pfstate = &pfstates[index];
        return pfactive;
    } else if (index != -1) {
        pfactive = 0;
    }
    return pfactive;
}

static inline void selectid(unsigned int id) {
    int i;

    for (i = 0; i < 4; i++) {
        if (pfstates[i].map && id == pfstates[i].id) {
            selectstatebyid(i);
            break;
        }
    }
}

static inline char* basename(char* name) {
    char* p;
    for (p = name + strlen(name); p >= name && *p != '\\' && *p != '/' && *p != ':'; p--)
        ;
    return p;
}

static inline int projectindex(unsigned int id) {
    int i;
    for (i = 0; i < 4; i++) {
        if ((1 << (i + 28)) & id)
            break;
    }
    return i;
}

extern "C" int PATH_createtrackfrombuf(unsigned int handle, int slot, char* name, unsigned int latency, void* p5, int nodes, int p7, char* buffer, int size, void* p10) {
    char* start = buffer;
    int result;

    if (!inited || pfactive || !selectstate(-1))
        return -18;
    selectid(handle);
    if (pfstate->tracks[slot]) {
        result = -13;
    } else {
        PATHTRACK* track = (PATHTRACK*)buffer;
        PATHTRANS fade;
        char* p;
        char* q;
        int n;
        int i;
        char c;

        buffer += sizeof(PATHTRACK);
        track->queue = (PATHQUEUE*)buffer;
        buffer += nodes * sizeof(PATHQUEUE);
        buffer += 16 - (buffer - start) % 16;
        size -= buffer - start;
        for (i = 0; i < nodes; i++) {
            track->queue[i].beat = -1;
            track->queue[i].node = 0;
            track->queue[i].length = 0;
            track->queue[i].direction = 0;
        }
        fade.fade = -1;
        fade.flags = 0;
        fade.node = -1;
        track->slot = slot;
        track->control = pfstate->control;
        track->paused = 0;
        track->volume = volscale;
        track->fadetime = 0;
        track->target = -1;
        track->fadestart = -1;
        track->fade = -1;
        track->current = 0;
        track->latency = latency & 0xFFFF;
        track->queuesize = (unsigned char)nodes;
        track->play = fade;
        track->play.fade = 127;
        track->restore = fade;
        track->unknown28 = fade;
        track->event = -1;
        track->timer = (int)latency < 50;
        track->direction = track->timer ? 0 : -1;
        track->unknown0c_9 = 0;
        track->loopnode = -1;
        track->counter = 0;
        track->start = 0;
        track->length = 0;
        track->beatlength = 0;
        track->hold = 0;
        track->beat = 0;
        track->queueindex = 0;
        strcpy(track->name, name);
        p = basename(name);
        n = projectindex(handle);
        sprintf(track->label, "%x%s", n + 1, p + 1);
        c = 'a';
        for (q = track->label + 1; q < track->label + 32; q++) {
            bool more = false;
            if (c && *q)
                more = true;
            char ch;
            if (more)
                ch = *q | 0x20;
            else
                ch = 0;
            c = ch;
            if (!(ch >= 'a' && ch <= 'z') && !(ch >= '0' && ch <= '9')) {
                c = 0;
                if (q >= track->label + 8) {
                    *q = 0;
                    break;
                }
                *q = ' ';
            }
        }
        pfstate->tracks[slot] = track;
        if (counttracks(0x0F000000) == 1)
            PATHX_initservice(PATHI_servicetask, PATHI_servicetimer);
        track->label[8] = 0;
        track->handle = PATHX_createtrack(name, track->label, p5, nodes, p7, buffer, size, p10);
        if (track->handle < 0) {
            pfstate->tracks[slot] = 0;
            result = track->handle;
        } else {
            track->beat = -1;
            result = handle | (1 << slot);
        }
    }
    pfactive = 0;
    pfstate = 0;
    return result;
}

static inline void pfinit() {
    int i;
    int j;
    for (i = 0; i < 4; i++) {
        pfstates[i].map = 0;
        for (j = 0; j < 24; j++)
            pfstates[i].tracks[j] = 0;
    }
    pfstate = 0;
    inited = 1;
    paused = 0;
}
extern "C" int PATH_createtrack(int a, int b, char* c, int d, void* e, int f, int g, void* h, int i) {
    return PATH_createtrackfrombuf(a, b, c, d, e, f, g, (char*)h, i, 0);
}

extern "C" int PATH_addmapfile(PATHMAP* map) {
    int count;
    int j;
    int slot;
    PATHFINDNODE* node;
    int project;
    int result;
    int cells;
    int i;
    slot = 4;
    result = -1;

    if (!inited && !pfactive)
        pfinit();
    if (pfactive)
        return -18;
    project = map->project;
    count = 0;
    for (i = 0; i < 4; i++) {
        if (!pfstates[i].map) {
            if (slot == 4)
                slot = i;
        } else if (project == pfstates[i].map->project) {
            count++;
        }
    }
    if (slot < 4 && map->magic == 0x50464478 && map->version == 3 && map->subversion == 4) {
        // The compiler drops this self-assignment, but it gives the original's order of the map and id stores.
            pfstates[slot].map = map;
        pfstates[slot].id = (0x1000000 << project) | (0x10000000 << count);
        selectid(pfstates[slot].id);
        result = project;
        pfstate->nodeindex = (short*)((char*)pfstate->map + 36);
        pfstate->nodeindexEnd = pfstate->nodeindex + pfstate->map->nodes;
        node = (PATHFINDNODE*)((int*)pfstate->map + pfstate->nodeindex[pfstate->map->nodes - 1]);
        cells = pfstate->map->events * pfstate->map->beats * pfstate->map->tracks;
        node = (PATHFINDNODE*)((int*)node + node->branches);
        pfstate->transitionIndex = (unsigned char*)node + 12;
        cells = (cells + 3) & ~3;
        pfstate->transitions = (PATHTRANS*)(pfstate->transitionIndex + cells);
        pfstate->maps = (int*)(pfstate->transitions + pfstate->map->transitions);
        pfstate->tracktable = (int*)pfstate->map + pfstate->maps[pfstate->map->maps];
        pfstate->files = (PATHFILE*)(pfstate->tracktable + 1 + pfstate->map->tracks);
        pfstate->fades = (PATHFADE*)((int*)pfstate->map + pfstate->tracktable[pfstate->map->tracks]);
        pfstate->events[0].mask = 0;
        pfstate->events[1].mask = 0;
        pfstate->taskperiod = 50;
        pfstate->timerperiod = 10;
        pfstate->fadetime = 1000;
        pfstate->fadeshape = 1;
        pfstate->control = 0;
        for (i = 0; i < pfstate->map->nodes; i++) {
            node = (PATHFINDNODE*)((int*)pfstate->map + pfstate->nodeindex[i]);
            if (!node->beats)
                node->beats = 1;
        }
    }
    pfactive = 0;
    pfstate = 0;
    return result;
}

static inline bool istrackplaying(PATHTRACK* track) {
    bool playing = false;

    if (track->play.node >= 0 && track->current)
        playing = true;
    return playing;
}

static inline void findleader(void) {
    PATHTRACK* track;
    int j;
    pfstate->latency = 0;
    pfstate->leader = -1;
    pfstate->beat = 0;
    for (j = 0; j < 24; j++) {
        track = pfstate->tracks[j];
        if (track && !track->paused && istrackplaying(track) && pfstate->latency < track->latency) {
            pfstate->latency = track->latency;
            pfstate->leader = j;
            pfstate->beat = track->current->beat;
        }
    }
}

void PATHI_servicetimer() {
    unsigned char i;
    int j;
    PATHTRACK* track;

    if (!paused && inited && !pfactive && selectstate(-1)) {
    bankservice = 0x42;
    milliseconds = PATHX_milliseconds();
    PATHX_statusall(0);
    for (i = 0; i < 4; i++) {
        int project = i;

        if (pfstates[i].map && selectstate(project)) {
            findleader();
            PATHI_serviceproject(project, 1);
            PATHI_serviceproject(project, 0);
        }
    }
    PATHX_statusall(1);
    pfactive = 0;
    pfstate = 0;
    }
}

void PATHI_servicetask() {
    unsigned char i;
    int j;
    int project;
    PATHTRACK* track;

    if (!paused && inited && !pfactive && selectstate(-1)) {
    bankservice = 0x20;
    milliseconds = PATHX_milliseconds();
    PATHX_statusall(0);
    for (i = 0; i < 4; i++) {
        project = i;
        if (pfstates[i].map && selectstate(project)) {
            findleader();
            PATHI_serviceproject(project, 1);
            PATHI_serviceproject(project, 0);
        }
    }
    PATHX_statusall(1);
    pfactive = 0;
    pfstate = 0;
    }
}

static inline int queuedtime(PATHTRACK* track) {
    int remaining = 0;
    unsigned int i;

    for (i = 0; i < track->queuesize; i++) {
        int left = PATHX_timeremaining(track->handle, i);
        if (left >= 0)
            remaining += left;
    }
    return remaining;
}

static inline char isplayingnow(PATHTRACK* track) {
    char playing = 0;

    if (track->play.node >= 0 && track->current)
        playing = 1;
    return playing;
}

static inline int eventtime(PATHTRACK* track, PATHFINDEVENT* event, int time) {
    PATHFINDNODE* node = getnode(track->play.node);
    unsigned int type = event->type;

    if ((type == 16 || type == 32) && node->type >= 0) {
        int remaining;
        int played;

        PATHX_status(track->handle, &played, &remaining);
        time = remaining % track->length;
        if (event->type == 32)
            time = remaining % track->beatlength;
    } else {
        short direction = track->direction;
        if (direction > 0)
            time += (node->repeats * node->beats - (direction - 1)) * track->length;
    }
    return time;
}

static inline char iswaiting(PATHFINDEVENT* event, unsigned int i) {
    char waiting = 0;

    if (event->mask && !(event->mask & (1 << i)))
        waiting = 1;
    return waiting;
}

static inline void synceventtime(unsigned int handle, short node, unsigned int time) {
    int k;

    for (k = 0; k < 4; k++) {
        if (handle & (0x01000000 << k)) {
            int e;

            for (e = 0; e < 16; e++) {
                PATHFINDEVENT* other = &pfstates[k].events[e];

                if (other->mask && other->node == node)
                    other->time = time;
            }
        }
    }
}

static inline void settlevolumes(void) {
    int j;
    PATHTRACK* track;

    for (j = 0; j < 24; j++) {
        track = pfstate->tracks[j];
        if (track && ((1 << j) & 0xFFFFFF) && track->play.node >= 0) {
            int volume = track->play.fade * track->volume / 100;

            if (track->target < 0 || track->target * track->volume / 100 == PATHX_getvolume(track->handle)) {
                if (!track->target) {
                    PATHX_stop(track->handle);
                    track->play.node = -1;
                } else if (volume >= 0) {
                    PATHX_volume(track->handle, volume);
                }
                track->target = -1;
            }
        }
    }
}

static inline int latesttime(PATHFINDEVENT* event) {
    int k;
    int latest = 0;

    for (k = 0; k < 24; k++) {
        PATHTRACK* track = pfstate->tracks[k];
        if (track && !track->paused && track->play.node >= 0) {
            int queued = queuedtime(track);
            PATHFINDNODE* node = getnode(track->play.node);
            unsigned int type = event->type;
            int time;

            if ((type == 16 || type == 32) && node->type >= 0) {
                int played;
                int remaining;

                PATHX_status(track->handle, &played, &remaining);
                queued = remaining % track->length;
                if (event->type == 32)
                    queued = remaining % track->beatlength;
            } else if (track->direction > 0) {
                queued += (node->repeats * node->beats - (track->direction - 1)) * track->length;
            }
            time = milliseconds + queued;

            if (latest < time)
                latest = time;
        }
    }
    return latest;
}

void PATHI_serviceproject(int project, int pass) {
    int k;
    PATHTRACK* track;
    unsigned int period;
    unsigned int half;
    unsigned int i;
    PATHFINDEVENT* event;
    unsigned int start;
    signed char playing;
    signed char waiting;
    signed char timer;
    int queued;
    unsigned int time;
    int diff;

    timer = bankservice == 0x42;
    period = timer ? pfstate->timerperiod : pfstate->taskperiod;
    event = &pfstate->events[0];
    if (event->mask && pfstate->leader == -1 && !event->hold)
        event->type = 64;
    half = period / 2;
    for (i = 0; i < 24; i++) {
        if (pass != (bool)(pfstate->leader == i))
            continue;
        track = pfstate->tracks[i];
        if (!track || track->paused)
            continue;
        start = milliseconds + track->latency;
        playing = isplayingnow(track);
        if (playing && track->fade >= 0)
            PATHI_setfadevolume(track);
        if (track->timer != timer)
            continue;
        waiting = iswaiting(event, i);
        if (waiting && (event->type == 64 || event->time)) {
            int wait = 0;

            if (event->time) {
                wait = event->time - start;
                if (event->type == 16 || event->type == 32)
                    wait = event->time - milliseconds;
            }
            if (wait <= (int)period) {
                if (event->type == 16 || event->type == 32)
                    event->type = 64;
                if (event->hold && !playing)
                    track->hold = event->time;
                if (PATHI_eventstart(i) < 0)
                    continue;
                waiting = 0;
                playing = 1;
            }
        }
        if (!playing)
            continue;
        if (track->hold) {
            if (track->hold <= milliseconds + half) {
                if (track->play.flags & 8)
                    PATHI_crossfadetracks(project, i, event);
                PATHX_modifyhold(track->handle, 0);
                track->hold = 0;
            }
        } else if ((waiting && event->type != 64) || PATHX_readyfornewrequest(track->handle)) {
            queued = queuedtime(track);

            if (waiting && event->type != 64) {
                waiting = 0;
                time = milliseconds + eventtime(track, event, queued);
                diff = event->time - time; if (diff < 0) diff = -diff;
                if (time > event->time || (event->track == i && diff > 10)) {
                    event->time = time;
                    event->track = i;
                    if (event->hold)
                        synceventtime(-1, event->node, time);
                }
            }
            if (track->start) {
                start += period;
                if (track->start > start)
                    continue;
            } else if (queued > track->latency) {
                continue;
            }
            if (!waiting || track->direction > 0 || PATHI_eventstart(i) < 0) {
                if (!track->target && !PATHX_getvolume(track->handle)) {
                    PATHX_stop(track->handle);
                    track->play.node = -1;
                    track->target = -1;
                } else {
                    PATHI_seeknextnode(i);
                }
            }
        }
    }
    if (event->mask && event->mask != -1 && !event->track && !event->hold && event->type != 64 && !event->time) {
        event->time = latesttime(event);
    }
    if (event->mask == -1 && !pass && event->last < milliseconds) {
        settlevolumes();
        for (k = 0; k < 15; k++)
            pfstate->events[k] = pfstate->events[k + 1];
        pfstate->events[15].mask = 0;
    }
}

static inline void startfade(PATHTRACK* track, int fade, int target, int time) {
    if (fade) {
        track->fadetime = milliseconds;
        track->fade = fade;
        track->fadestart = (int)((float)PATHX_getvolume(track->handle) / 1.27f);
        track->target = target;
        track->play.fade = (int)(1.27f * (float)target);
    } else {
        char immediate = 0;
        track->target = target;
        track->play.fade = (int)(1.27f * (float)target);
        int volume = track->play.fade * track->volume / 100;
        if ((unsigned int)pfstate->fadeshape > 1) {
            track->fade = 0;
            immediate = 1;
        }
        PATHX_ifade(track->handle, volume, time, immediate);
    }
}

static inline void fadein(PATHTRACK* to, int time) {
    int target2 = 0;
    char immediate = 0;
    to->target = target2;
    to->play.fade = (int)(1.27f * (float)target2);
    int volume = to->play.fade * to->volume / 100;
    if ((unsigned int)pfstate->fadeshape > 1) {
        to->fade = 0;
        immediate = 1;
    }
    PATHX_ifade(to->handle, volume, time, immediate);
}

void PATHI_crossfadetracks(int, unsigned int index, PATHFINDEVENT*) {
    PATHTRACK* from = pfstate->tracks[index];
    PATHTRACK* to;
    int time;
    int target;

    from->hold = 0;
    time = pfstate->fadetime;
    to = findtrack((pfstate->id + (1 << index)) ^ 0xF0000000);
    if (!to)
        return;
    PATHX_getvolume(from->handle);
    target = (float)PATHX_getvolume(to->handle) / 1.27;
    from->volume = to->volume;
    startfade(from, from->current->fadeout, target, time);
    if (to->current->fadein) {
        int fade = from->current->fadein;
        to->fadetime = milliseconds;
        to->fade = fade;
        to->fadestart = (int)((float)PATHX_getvolume(to->handle) / 1.27f);
        int target2 = 0;
        to->target = target2;
        to->play.fade = (int)(1.27f * (float)target2);
    } else {
        fadein(to, time);
    }
}

static inline PATHFILE* getfile(int file) {
    return &pfstate->files[file - 1];
}

int PATHI_choosebeat(PATHFINDNODE* from, PATHFINDNODE* to, int* offset, int* extra) {
    int length;
    int played;
    int remaining;
    int fromlength;
    PATHTRACK* leader;
    PATHFINDNODE* node;
    PATHTRACK* track;
    int beat;
    int frombeat;
    int time;
    int result;

    *offset = 0;
    if (pfstate->leader < 0)
        return 0;
    leader = pfstate->tracks[pfstate->leader];
    if (!leader->current)
        return 0;
    if (!to->branchsync)
        return 0;
    node = getnode(leader->play.node);
    length = getfile(node->type)->length;
    fromlength = ((int*)pfstate->files)[(from->type - 1) * 2 + 1];
    beat = length;
    if (node->repeats)
        beat = length / (node->repeats * node->beats);
    frombeat = fromlength;
    if (from->repeats)
        frombeat = fromlength / (from->repeats * from->beats);
    PATHX_status(leader->handle, &played, &remaining);
    if (played < 0 || remaining < 0)
        return 0;
    if (leader->direction > 0) {
        remaining += (node->repeats * node->beats - (leader->direction - 1)) * leader->length;
        played = length - remaining;
    }
    result = -1;
    track = pfstate->tracks[from->track];
    time = played + track->latency;
    if (track->timer)
        result = 1;
    if (to->branchsync == 2) {
        for (*offset = remaining - fromlength; *offset < track->latency; *offset += length)
            ;
    } else if (to->branchsync == 1) {
        time %= fromlength;
        result = time / frombeat + 2;
        *offset = (result - 1) * frombeat - time;
        if (extra)
            *extra = *offset + beat;
    } else if (node->repeats && to->start && to->step) {
        int step = (int)((float)beat * ((float)node->unit / (float)to->unit));
        for (*offset = (to->start - 1) * step; *offset < time; *offset += to->step * step)
            ;
        *offset -= played;
    }
    return result;
}

static inline int nodeoffset(int node) {
    int offset = 0;

    if (node < 0 || node >= pfstate->map->nodes) {
        offset = 0;
    } else {
        short sample = getnode(node)->type;
        if (sample > 0)
            offset = pfstate->files[sample - 1].offset;
    }
    return offset;
}

static inline int timetobeat(PATHTRACK* track, int* period) {
    int remaining;
    int played;
    int length;
    PATHFINDNODE* node;
    int index;

    if (!track)
        return 0;
    node = getnode(track->play.node);
    index = node->type - 1;
    length = ((int*)pfstate->files)[index * 2 + 1];
    if (node->repeats)
        length /= node->repeats * node->beats;
    PATHX_status(track->handle, &played, &remaining);
    index = remaining % length;
    if (period)
        *period = length;
    return index;
}

int PATHI_queuenode(PATHTRACK* track, unsigned int flags) {
    int direction;
    int priority = 100;

    if (track->play.node >= 0) {
        int remaining;
        int volume;
        int offset;
        PATHFINDNODE* node;

        remaining = queuedtime(track);
        if (!track->timer) {
            if (remaining <= 0) {
                if (!track->hold)
                    track->hold = milliseconds;
                if (track->start)
                    track->hold = track->start;
                priority = -1;
            }
            track->direction = -1;
        } else if (track->direction <= 0) {
            track->direction = 1;
        }
        direction = track->direction;
        if (pfstate->events[0].mask && remaining)
            volume = -1;
        else
            volume = track->play.fade * track->volume / 100;
        offset = 0;
        node = getnode(track->play.node);
        track->length = track->beatlength = pfstate->files[node->type - 1].length;
        offset = nodeoffset(track->play.node);
        track->beat = PATHX_queuefile(track->handle, priority, track->name, offset, track->length, volume,
                                      track->direction, flags);
        if (node->beats)
            track->beatlength /= node->beats;
        if (node->repeats)
            track->length /= node->repeats * node->beats;
        if (track->timer) {
            PATHTRACK* other = pfstate->tracks[pfstate->leader];

            if (other && track != other && track->current->overlap) {
                int period;
                int position = timetobeat(other, &period);

                if (position < track->length / 2)
                    position += period;
                track->start = milliseconds + position;
            } else {
                track->start = 0;
            }
            track->hold = 0;
            if (track->direction++ >= node->repeats * node->beats)
                track->direction = 0;
        }
        if (track->beat >= 0) {
            PATHQUEUE* entry = &track->queue[track->queueindex];
            PATHFINDNODE* current = getnode(track->play.node);
            entry->beat = track->beat;
            entry->node = track->play.node;
            entry->length = pfstate->files[current->type - 1].length;
            entry->direction = direction;
            track->queueindex++;
            if (track->queueindex >= track->queuesize)
                track->queueindex = 0;
        }
    } else {
        track->beat = -1;
        if (track->current)
            PATHI_eventrestore(track->event);
        return 0;
    }
    return track->beat;
}

static inline int choosebranch(int node, int value) {
    PATHFINDNODE* rec;
    PATHBRANCH* branches;
    PATHTRACK* track;
    int next;
    unsigned int i;

    rec = getnode(node);
    next = -1;
    branches = rec->branch;
    track = pfstate->tracks[rec->track];

    if (track->loopnode == node) {
        short count = track->counter;

        value = count & 0x7F;
        if (rec->count > 0 && !track->counter--)
            track->loopnode = -1;
    }
    for (i = 0; i < rec->branches; i++) {
        if (value >= branches[i].low && value <= branches[i].high) {
            next = (short)branches[i].node;
            break;
        }
    }
    return next;
}

/* inferred: enters a node from the track's current one */
static inline int entertracknode(PATHTRACK* track, int node) {
    return PATHI_enternode(track->play.node, node, track->control);
}

void PATHI_seeknextnode(int index) {
    int next = -1;
    PATHTRACK* track;
    PATHTRACK saved;
    PATHFINDNODE* info;
    int direction;

    track = pfstate->tracks[index];
    saved = *track;
    info = getnode(track->play.node);
    direction = track->timer ? 1 : -1;

    if (track->direction > 0 && track->direction <= info->repeats * info->beats) {
        next = track->play.node;
        direction = track->direction;
    } else if (track->play.node >= 0) {
        next = choosebranch(track->play.node, track->control);
    }
    if (next >= 0)
        next = entertracknode(track, next);
    track->play.node = next;
    track->direction = (signed char)direction;
    track->hold = track->start;
    track->start = 0;
    if (PATHI_queuenode(track, 0) < 0)
        *track = saved;
}

void PATHI_eventrestore(short event) {
    PATHTRACK* track;
    int i;

    for (i = 0; i < 24; i++) {
        track = pfstate->tracks[i];
        if (track && track->current && event >= 0 && track->event == event) {
            int level = track->restore.fade & 0x7F;

            PATHX_volume(track->handle, level * track->volume / 100);
            track->play.fade = level;
            track->event = -1;
            if (track->restore.flags & 2) {
                track->beat = -1;
                track->play.node = -1;
                track->start = 0;
                track->current = 0;
            } else if (track->restore.flags & 1) {
                track->play.node = PATHI_enternode(0, track->restore.node, track->control);
                track->play.flags = track->restore.flags;
                track->direction = track->timer ? 1 : -1;
                track->start = 0;
                PATHI_queuenode(track, 0);
            }
        }
    }
}

int PATHI_eventstart(int index) {
    char moving;
    char queued;
    int result;
    PATHTRACK* track;
    short event;
    char restore;
    int direction;
    PATHTRACK saved;
    PATHTRANS back;
    PATHTRANS trans;
    int node;

    queued = 1;
    restore = 0;
    moving = 0;
    result = 0;
    event = pfstate->events[0].node;
    track = pfstate->tracks[index];
    direction = track->timer ? 1 : -1;

    if (!pfstate->events[0].type && !PATHX_readyfornewrequest(track->handle))
        return -1;
    saved = *track;
    trans = track->play;
    back = trans;
    trans.flags = 0;
    if (track->play.node >= 0)
        back.node = choosebranch(track->play.node, track->control);

    if (event < 0) {
        short first = -(event + 1);
        PATHFINDNODE* rec = getnode(first);

        track->play.node = entertracknode(track, first);
        result = PATHI_queuenode(track, pfstate->events[0].type);
        queued = result >= 0;
        if (rec->type == 0)
            track->current = rec;
    } else {
        PATHTRANS entry;
        unsigned int slot = track->slot;
        int cell = event * pfstate->map->beats + pfstate->map->beats * (slot * pfstate->map->events);
        short next;

        if (pfstate->leader < 0)
            findleader();
        cell += pfstate->beat;
        entry = pfstate->transitions[pfstate->transitionIndex[cell]];
        if (entry.node >= 0 && getnode(entry.node)->sync)
            entry.flags |= 4;
        if ((short)cell < 0) {
            next = -1;
        } else {
            if ((entry.flags & 3) || entry.fade >= 0)
                trans = entry;
            next = entry.node;
        }
        node = next;
        if (pfstate->events[0].hold)
            trans.flags |= 8;
        if (trans.flags & 4)
            restore = 1;
        if (trans.flags & 3)
            moving = 1;
        if (trans.fade >= 0) {
            if (!moving)
                restore = 1;
            track->play.fade = trans.fade;
        }
        if (trans.flags & 8) {
            track->play.flags |= 8;
            if (track->play.node >= 0) {
                result = -1;
                goto done;
            }
            track->play.fade = 0;
        }
        if (!moving) {
            result = -1;
        } else {
            track->start = 0;
            track->unknown0c_9 = 0;
            if (node >= 0)
                node = entertracknode(track, node);
            if (node >= 0) {
                PATHFINDNODE* rec = getnode(node);

                if (track->current->sync && !restore) {
                    restore = 1;
                    back.node = trans.node;
                }
                if (index != pfstate->leader)
                    direction = PATHI_choosebeat(rec, track->current, (int*)&track->start, 0);
                track->play.node = node;
                track->direction = (signed char)direction;
                if (track->start) {
                    track->start += milliseconds;
                    if (pfstate->events[0].last < track->start)
                        pfstate->events[0].last = track->start;
                } else {
                    result = PATHI_queuenode(track, pfstate->events[0].type);
                    queued = result >= 0;
                }
            } else {
                if (back.node >= 0) {
                    if (pfstate->events[0].type == 64) {
                        PATHX_stop(track->handle);
                    } else if (pfstate->events[0].time < pfstate->events[0].last) {
                        pfstate->events[0].time = pfstate->events[0].last;
                        *track = saved;
                        return -1;
                    }
                }
                track->beat = -1;
                track->current = 0;
                track->play.node = -1;
            }
        }
    }
done:
    if (restore) {
        track->restore = back;
        if (trans.flags & 3)
            track->restore.flags = trans.flags & 3;
        track->event = event;
    } else {
        track->restore.flags = 0;
        track->restore.node = -1;
        track->event = -1;
    }
    if (queued)
        pfstate->events[0].mask |= 1 << track->slot;
    if (result < 0) {
        if (trans.fade < 0)
            *track = saved;
        return -1;
    }
    return track->play.node;
}

static inline int remapnode(int from, int node) {
    int start;
    int count;
    int* entry;
    int i;
    int result = node;

    if (from < 0)
        return result;
    if (!getnode(from)->map)
        return result;
    start = pfstate->maps[getnode(from)->map - 1];
    entry = &((int*)pfstate->map)[start];
    count = pfstate->maps[getnode(from)->map] - start;
    for (i = 0; i < count; i++, entry++) {
        if (result == *entry >> 16)
            result = *entry & 0xFFFF;
    }
    return result;
}
static inline unsigned char pathrandom(void) {
    return ((int)milliseconds / 23) & 0x7F;
}

int PATHI_enternode(int from, int node, int value) {
    PATHFINDNODE* rec;
    PATHTRACK* track;
    int saved = value;

    node = (short)remapnode(from, node);
    track = pfstate->tracks[(rec = getnode(node))->track];
    while (rec->type <= 0) {
        if (rec->type == 0) {
            track->current = rec;
            if (rec->mode == 1)
                value = pathrandom();
            if (songprogress)
                songprogress(pfactive, node);
        } else if (rec->type == -1) {
            if (rec->count && node != track->loopnode) {
                track->counter = rec->count;
                track->loopnode = node;
            }
        } else if (rec->type == -2) {
            value = pathrandom();
        }
        node = (short)remapnode(from, choosebranch(node, value));
        value = saved;
        rec = getnode(node);
    }
    return (short)remapnode(from, node);
}

void PATHI_setfadevolume(PATHTRACK* track) {
    signed char start;
    signed char target;
    target = track->target;
    start = track->fadestart;
    float delta = (float)target - (float)start;
    PATHFADE fade;
    float t;
    float k = -1.0f;
    float low;

    if (track->fade > 0) {
        fade = pfstate->fades[track->fade - 1];
    } else {
        fade.duration = pfstate->fadetime;
        fade.shape = pfstate->fadeshape;
        fade.reverse = delta < 0.0f ? 0 : 1;
    }
    t = (float)(milliseconds - track->fadetime) / (float)fade.duration;
    if (t >= 1.0f) {
        PATHX_volume(track->handle, track->play.fade);
        if (!track->target) {
            PATHX_stop(track->handle);
            track->play.node = -1;
        }
        track->fadestart = -1;
        track->target = -1;
        track->fade = -1;
        track->fadetime = 0;
        track->play.fade = track->target;
        return;
    }
    if (fade.reverse)
        t = 1.0f - t;
    switch (fade.shape) {
    case 1:
        k = 1.0f - t;
        break;
    case 2:
        k = 1.0f - t * t;
        break;
    case 3:
        k = 1.0f / t / 25.0f;
        break;
    }
    low = start;
    if (target < start)
        low = target;
    if (delta < 0.0f)
        delta = -delta;
    if (k >= 0.0f && k <= 1.0f) {
        float volume = delta * k + low;
        volume = 1.27f * volume;
        PATHX_volume(track->handle, (int)volume);
    }
}

void PATHI_sortprojects() {
    int i;
    int j;
    PATHSTATE temp;

    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (pfstates[i].id > pfstates[j].id) {
                temp = pfstates[i];
                pfstates[i] = pfstates[j];
                pfstates[j] = temp;
            }
        }
    }
}
