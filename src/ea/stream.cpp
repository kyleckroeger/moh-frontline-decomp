// EA's streaming layer: a ring buffer filled from queued file or memory requests, whose chunks are handed out
// to taps by type.
//
// The ring. parsechunks walks the chunks written for the current request: a chunk whose size word has a high
// byte is a raw read and gets a header naming the request; the request's own chunks are padded to 32 bytes;
// the id is matched against the chunk type table (id & mask == value), unknown types are marked free (-2) and
// known ones get their type in the size word's high byte and are added to their tap's list and the buffered
// count, leaving greedy mode when the count crosses the threshold. It returns 1 when it reaches the request's
// end chunk, and stops (leaving the chunk unclaimed) once the request is cancelled (state 4). readcallback adds
// the bytes read, parses the new chunks, then starts the next request when this one is finished or restarts the
// stream. startnextrequest moves to the next queued request (or marks the stream idle) and switches files when
// the request names another one. restartstream skips consumed chunks (an id of -1 wraps to the chunk start, -2
// skips its length), frees finished requests whose data left the unread part of the ring, finds the free space
// (moving the partial request to the buffer start behind a wrap marker when the tail is too short), and then
// copies the next part of a memory request or reads the next block, stalling (state 2) while there is too
// little room.
//
// The public functions. STREAM_create checks the limits (a buffer of at least 6 KB, 2..256 requests, 1..16
// chunk types, 1..types taps), lays the tables and the 32-byte aligned buffer out in the given memory and
// returns the first tap as the handle. STREAM_setfilter sets a chunk type's match and its tap (or -1/-2) while
// the stream is idle. STREAM_queuefile and STREAM_queuemem take a request from the free list (a new id in the
// upper bits of its index), append it to the queue and start an idle stream. STREAM_cancelrequest frees a
// queued request, or marks a running one cancelled and releases its chunks tap by tap. STREAM_kill cancels
// every request and frees the whole ring. STREAM_get takes a tap's next chunk and STREAM_release frees it,
// entering greedy mode below the threshold and restarting a stalled stream.
//
// STREAMHEADERtag, REQUESTSTRUCTtag, requestidcounter and the functions are named by the symbols; the members,
// the other views and the inline helpers are inferred.
/* a stream request */
struct REQUESTSTRUCTtag {
    int index;
    int state;
    REQUESTSTRUCTtag* prev;
    REQUESTSTRUCTtag* next;
    int type;
    char filename[256];
    unsigned char* source;
    int size;
    int id;
    unsigned char* start;
};

struct STREAMHEADERtag;

/* inferred: a chunk type match (id & mask == value) */
struct CHUNKTYPEVIEW {
    int mask;
    int value;
    int type;
};

/* inferred: the chunks buffered for one type */
struct CHUNKLISTVIEW {
    STREAMHEADERtag* header;
    int number;
    int size;
    unsigned char* first;
};

struct STREAMHEADERtag {
    int magic;
    unsigned char mutex[28];
    REQUESTSTRUCTtag* requests;
    int requestCount;
    CHUNKTYPEVIEW* types;
    int typeCount;
    CHUNKLISTVIEW* lists;
    int listCount;
    unsigned char* bufferStart;
    unsigned char* chunkStart;
    unsigned char* bufferEnd;
    int state;
    int priority;
    int greedyPriority;
    int threshold;
    int greedy;
    int buffered;
    unsigned char* read;
    unsigned char* requestStart;
    unsigned char* write;
    REQUESTSTRUCTtag* first;
    REQUESTSTRUCTtag* current;
    REQUESTSTRUCTtag* last;
    REQUESTSTRUCTtag* free;
    char filename[256];
    int handle;
    int position;
    int fileOp;
    int requested;
    int minimum;
};

extern "C" {
int FILESYS_completeop(int);
int FILESYS_open(const char*, int, int, void*);
void FILESYS_callbackop(int, void (*)(int, int, void*));
int FILESYS_close(int, int, void*);
int FILESYS_read(int, int, void*, int, int, void*);
int strcmp(const char*, const char*);
char* strcpy(char*, const char*);
void MUTEX_lock(void*);
void MUTEX_unlock(void*);
void MEM_copy(void*, const void*, int);
void MEM_clear(void*, int);
void MUTEX_create(void*);
void MUTEX_destroy(void*);
bool THREAD_iscurrent(struct OSThread*);
void SYNCTASK_run(int);
void THREAD_yield(int);
bool FILESYS_closesync(int, int);
void STREAM_kill(int);
int FILESYS_priorityop(int, int);
char* strncpy(char*, const char*, int);
unsigned char* STREAM_get(int);
void STREAM_release(int, unsigned char*);
void STREAM_setgreedystate(int, int);
}

static int requestidcounter;

static void restartstream(STREAMHEADERtag*, int);
static void startnextrequest(STREAMHEADERtag*, int);

#define STREAM_GET32(p) (((p)[3] << 24) | ((p)[2] << 16) | ((p)[1] << 8) | (p)[0])

/* inferred: stores a little-endian word */
static inline void put32(unsigned char* p, unsigned int value) {
    p[0] = value;
    p[1] = value >> 8;
    p[2] = value >> 16;
    p[3] = value >> 24;
}

static void freerequest(STREAMHEADERtag* header, REQUESTSTRUCTtag* request) {
    if (request == header->first)
        header->first = request->next;
    else
        request->prev->next = request->next;
    if (request == header->last)
        header->last = request->prev;
    else
        request->next->prev = request->prev;
    if (request == header->current) {
        if (!request->next)
            header->current = request->prev;
        else
            header->current = request->next;
    }
    request->state = 0;
    request->next = header->free;
    header->free = request;
}

static inline int chunktype(STREAMHEADERtag* header, int id) {
    int i;

    for (i = 0; i < header->typeCount; i++) {
        CHUNKTYPEVIEW* entry = &header->types[i];

        if (entry->value == (id & entry->mask))
            return entry->type;
    }
    return -2;
}

static int parsechunks(STREAMHEADERtag* header) {
    unsigned char* chunk;
    REQUESTSTRUCTtag* request;
    int size;
    int type;
    int done;

    request = header->current;
    while (header->write - (chunk = header->requestStart) >= 8) {
        size = STREAM_GET32(chunk + 4);
        if (size & 0xFF000000) {
            put32(chunk, request->id);
            chunk[4] = 8;
            chunk[5] = 0;
            chunk[6] = 0;
            chunk[7] = 0;
            size = 8;
        }
        if (header->requestStart + size > header->write)
            break;
        if (request->id == STREAM_GET32(chunk)) {
            int rest = (unsigned int)header->requestStart & 31;

            size = ((size + rest + 31) & ~31) - rest;
        }
        type = chunktype(header, STREAM_GET32(chunk));
        if (type < 0) {
            MUTEX_lock(header->mutex);
            done = request->state == 4;
            if (!done) {
                chunk[0] = 0xFE;
                chunk[1] = 0xFF;
                chunk[2] = 0xFF;
                chunk[3] = 0xFF;
                header->requestStart += size;
            }
            MUTEX_unlock(header->mutex);
        } else {
            int word = size | (type << 24);

            put32(chunk + 4, word);
            MUTEX_lock(header->mutex);
            done = request->state == 4;
            if (!done) {
                CHUNKLISTVIEW* list = &header->lists[type - 1];
                int before;
                int after;
                int threshold;

                list->size += size;
                if (list->size == size)
                    list->first = chunk;
                header->requestStart += size;
                before = header->buffered;
                after = before + size;
                header->buffered = after;
                threshold = header->threshold;
                if (before < threshold && after >= threshold)
                    header->greedy = 0;
            }
            MUTEX_unlock(header->mutex);
        }
        if (done) {
            if (request->id != STREAM_GET32(chunk)) {
                int rest = (unsigned int)header->requestStart & 31;

                size = ((size + rest + 31) & ~31) - rest;
                put32(chunk + 4, size | (type << 24));
            }
            break;
        }
        if (request->id == STREAM_GET32(chunk))
            return 1;
    }
    return 0;
}

static void opencallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;

    header->handle = FILESYS_completeop(header->fileOp);
    if (header->handle)
        restartstream(header, header->greedyPriority);
}

static void closecallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;

    FILESYS_completeop(header->fileOp);
    header->fileOp = FILESYS_open(header->filename, 1, header->greedyPriority, header);
    if (header->fileOp)
        FILESYS_callbackop(header->fileOp, opencallback);
}

static void readcallback(int, int, void* data) {
    STREAMHEADERtag* header = (STREAMHEADERtag*)data;
    REQUESTSTRUCTtag* request = header->current;
    int done;
    int count;
    int parsed;

    if (request->type == 1) {
        count = header->requested;
        done = header->position + count >= request->size;
    } else {
        count = FILESYS_completeop(header->fileOp);
        done = count < header->requested;
    }
    header->position += count;
    header->write += count;
    parsed = parsechunks(header);
    if (request->state == 4) {
        startnextrequest(header, header->greedyPriority);
    } else if (done || parsed) {
        MUTEX_lock(header->mutex);
        if (request->state != 4)
            request->state = 3;
        MUTEX_unlock(header->mutex);
        startnextrequest(header, header->greedyPriority);
    } else {
        restartstream(header, header->greedyPriority);
    }
}

static void startnextrequest(STREAMHEADERtag* header, int priority) {
    REQUESTSTRUCTtag* request = 0;
    int idle;

    MUTEX_lock(header->mutex);
    if (!header->current)
        idle = 1;
    else if (header->current->state == 1)
        idle = 0;
    else if (!header->current->next)
        idle = 1;
    else {
        header->current = header->current->next;
        idle = 0;
    }
    if (idle) {
        header->state = 0;
    } else {
        request = header->current;
        request->start = header->requestStart;
        request->state = 2;
    }
    MUTEX_unlock(header->mutex);
    if (idle)
        return;
    header->write = header->requestStart;
    if (request->type == 1) {
        header->position = 0;
    } else {
        header->position = request->size;
        if (strcmp(request->filename, header->filename)) {
            strcpy(header->filename, request->filename);
            if (!header->handle) {
                header->fileOp = FILESYS_open(header->filename, 1, priority, header);
                if (header->fileOp)
                    FILESYS_callbackop(header->fileOp, opencallback);
            } else {
                header->fileOp = FILESYS_close(header->handle, priority, header);
                if (header->fileOp)
                    FILESYS_callbackop(header->fileOp, closecallback);
            }
            return;
        }
    }
    restartstream(header, priority);
}

static void restartstream(STREAMHEADERtag* header, int priority) {
    int space;
    int length;
    REQUESTSTRUCTtag* request;

    while (header->read != header->requestStart) {
        int id = STREAM_GET32(header->read);

        if (id == -1)
            header->read = header->chunkStart;
        else if (id == -2)
            header->read += STREAM_GET32(header->read + 4);
        else
            break;
    }
    MUTEX_lock(header->mutex);
    for (;;) {
        REQUESTSTRUCTtag* next = header->first->next;
        int inside;
        unsigned char* read;
        unsigned char* write;
        unsigned char* start;

        if (!next || next->state == 1)
            break;
        write = header->write;
        read = header->read;
        start = next->start;
        if (read <= write)
            inside = start - 1 >= read && start - 1 < write;
        else
            inside = start - 1 >= read || start - 1 < write;
        if (inside)
            break;
        freerequest(header, header->first);
    }
    MUTEX_unlock(header->mutex);
    if (header->read > header->write) {
        space = header->read - header->write - 33;
    } else {
        space = header->bufferEnd - header->write - 32;
        if (space < header->minimum) {
            int rest;
            unsigned char* marker;

            request = header->current;
            length = header->write - header->requestStart;
            if (request->type == 1) {
                if (header->read - header->chunkStart < length + 1) {
                    header->state = 2;
                    return;
                }
            } else if (header->read - header->chunkStart - 32 < length + 1) {
                header->state = 2;
                return;
            }
            rest = length % 32;
            if (rest == 0 || request->type == 1)
                header->chunkStart = header->bufferStart;
            else
                header->chunkStart = header->bufferStart + 32 - rest;
            MEM_copy(header->chunkStart, header->requestStart, length);
            marker = header->requestStart;
            marker[0] = 0xFF;
            marker[1] = 0xFF;
            marker[2] = 0xFF;
            marker[3] = 0xFF;
            marker[4] = 8;
            marker[5] = 0;
            marker[6] = 0;
            marker[7] = 0;
            header->requestStart = header->chunkStart;
            header->write = header->requestStart + length;
            if (STREAM_GET32(header->read) == -1) {
                header->read = header->chunkStart;
                space = header->bufferEnd - header->write - 32;
            } else {
                space = header->read - header->write - 1;
            }
        }
    }
    if (space < header->minimum) {
        header->state = 2;
        return;
    }
    request = header->current;
    if (request->type == 1) {
        if (header->position + space > request->size)
            header->requested = request->size - header->position;
        else
            header->requested = space;
        MEM_copy(header->write, request->source, header->requested);
        request->source += header->requested;
        readcallback(0, 0, header);
    } else {
        header->requested = header->minimum;
        header->fileOp = FILESYS_read(header->handle, header->position, header->write, header->requested, priority, header);
        if (header->fileOp)
            FILESYS_callbackop(header->fileOp, readcallback);
    }
}

/* inferred: the bytes a stream needs besides its buffer (header, request,
   chunk type and tap tables, and 32 for aligning the buffer) */
#define STREAM_OVERHEAD(requests, types, taps) \
    (int)(sizeof(STREAMHEADERtag) + 32 + (requests) * sizeof(REQUESTSTRUCTtag) + (types) * sizeof(CHUNKTYPEVIEW) + (taps) * sizeof(CHUNKLISTVIEW))

extern "C" int STREAM_overhead(int requests, int types, int taps) {
    return STREAM_OVERHEAD(requests, types, taps);
}

extern "C" int STREAM_create(int requests, int types, int taps, void* memory, int size) {
    STREAMHEADERtag* header;
    int buffer;
    int i;

    if (size - STREAM_OVERHEAD(requests, types, taps) < 6144)
        return 0;
    if (requests < 2)
        return 0;
    if (requests > 256)
        return 0;
    if (types < 1 || types > 16)
        return 0;
    if (taps < 1 || taps > types)
        return 0;
    header = (STREAMHEADERtag*)memory;
    header->magic = 0x4D525453;
    MUTEX_create(header->mutex);
    header->requests = (REQUESTSTRUCTtag*)(header + 1);
    header->requestCount = requests;
    header->types = (CHUNKTYPEVIEW*)(header->requests + requests);
    header->typeCount = types;
    header->lists = (CHUNKLISTVIEW*)(header->types + types);
    header->listCount = taps;
    header->bufferStart = (unsigned char*)(((unsigned int)(header->lists + taps) & ~31) + 32);
    header->chunkStart = header->bufferStart;
    header->bufferEnd = (unsigned char*)memory + size;
    header->state = 0;
    header->priority = 150;
    header->greedyPriority = 50;
    header->threshold = 0;
    header->greedy = 0;
    header->buffered = 0;
    header->read = header->chunkStart;
    header->requestStart = header->chunkStart;
    header->write = header->chunkStart;
    header->first = 0;
    header->current = 0;
    header->last = 0;
    header->free = header->requests;
    MEM_clear(header->filename, 255);
    header->handle = 0;
    buffer = size - STREAM_OVERHEAD(requests, types, taps);
    if (buffer < 16384)
        header->minimum = 2048;
    else if (buffer < 32768)
        header->minimum = 4096;
    else if (buffer < 65536)
        header->minimum = 8192;
    else if (buffer < 131072)
        header->minimum = 16384;
    else
        header->minimum = 32768;
    for (i = 0; i < requests; i++) {
        REQUESTSTRUCTtag* request = &header->requests[i];

        request->index = i;
        request->state = 0;
        request->next = &header->requests[i + 1];
    }
    header->requests[requests - 1].next = 0;
    for (i = 0; i < types; i++) {
        CHUNKTYPEVIEW* type = &header->types[i];

        type->mask = 0;
        type->value = 0;
        type->type = 1;
    }
    for (i = 0; i < taps; i++) {
        CHUNKLISTVIEW* tap = &header->lists[i];

        tap->header = header;
        tap->number = i + 1;
        tap->size = 0;
    }
    return (int)header->lists;
}

/* inferred: a valid handle is a non-null tap whose header carries the
   stream magic */
static inline int validhandle(int handle, CHUNKLISTVIEW** out, STREAMHEADERtag** header) {
    int error;
    if (handle == 0) {
        error = 1;
    } else if (((CHUNKLISTVIEW*)handle)->header->magic != 0x4D525453) {
        error = 1;
    } else {
        *out = (CHUNKLISTVIEW*)handle;
        *header = ((CHUNKLISTVIEW*)handle)->header;
        error = 0;
    }
    return error;
}

extern "C" void STREAM_setfilter(int handle, int type, int mask, int value, int tap) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    CHUNKTYPEVIEW* entry;

    if (validhandle(handle, &stream, &header) != 0)
        return;
    if (type < 1 || type > header->typeCount)
        return;
    if (type == header->typeCount && (mask | value) != 0)
        return;
    if ((tap < 1 && tap != -1 && tap != -2) || tap > header->listCount)
        return;
    if (header->state != 0)
        return;
    entry = &header->types[type - 1];
    entry->mask = mask;
    entry->value = value;
    entry->type = tap;
}

extern "C" void STREAM_destroy(int handle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;

    if (validhandle(handle, &stream, &header) != 0)
        return;
    STREAM_kill(handle);
    while (header->state == 1) {
        if (THREAD_iscurrent(0))
            SYNCTASK_run(0);
        THREAD_yield(0);
    }
    header->magic = 0;
    MUTEX_destroy(header->mutex);
    if (header->handle)
        FILESYS_closesync(header->handle, 100);
}

extern "C" void STREAM_setpriority(int handle, int priority, int greedyPriority) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) == 0) {
        header->priority = priority;
        header->greedyPriority = greedyPriority;
    }
}

extern "C" void STREAM_setgreedylevel(int handle, int level) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) == 0) {
        int old = header->threshold;
        int now;
        int was;
        header->threshold = level;
        now = header->buffered < level;
        was = header->buffered < old;
        if (was != now)
            STREAM_setgreedystate(handle, now);
    }
}

extern "C" void STREAM_setgreedystate(int handle, int state) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) == 0) {
        header->greedy = state;
        if (state && header->state == 1)
            FILESYS_priorityop(header->fileOp, header->greedyPriority);
    }
}

extern "C" void* STREAM_taphandle(int handle, int tap) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    if (tap < 1 || tap > header->listCount)
        return 0;
    return &header->lists[tap - 1];
}

/* inferred: takes a request from the free list and gives it a new id in the
   upper bits of its index */
static inline REQUESTSTRUCTtag* allocrequest(STREAMHEADERtag* header) {
    REQUESTSTRUCTtag* request;

    MUTEX_lock(header->mutex);
    if (header->free == 0) {
        request = 0;
    } else {
        request = header->free;
        header->free = request->next;
        if ((requestidcounter += 256) == 0)
            requestidcounter = 256;
        request->index = (request->index & 0xFF) | requestidcounter;
    }
    MUTEX_unlock(header->mutex);
    return request;
}

/* inferred: appends a request to the queue */
static inline void addrequest(STREAMHEADERtag* header, REQUESTSTRUCTtag* request) {
    MUTEX_lock(header->mutex);
    if (header->last == 0) {
        request->prev = 0;
        header->first = request;
        header->current = request;
        header->last = request;
    } else {
        request->prev = header->last;
        header->last->next = request;
        header->last = request;
    }
    MUTEX_unlock(header->mutex);
}

/* inferred: marks an idle stream as reading; true when it was idle */
static inline int startstream(STREAMHEADERtag* header) {
    int state;

    MUTEX_lock(header->mutex);
    state = header->state;
    if (state == 0)
        header->state = 1;
    MUTEX_unlock(header->mutex);
    return state == 0;
}

extern "C" int STREAM_queuefile(int handle, const char* name, int size, int id) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    REQUESTSTRUCTtag* request;

    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    request = allocrequest(header);
    if (request == 0)
        return 0;
    request->type = 0;
    strncpy(request->filename, name, 254);
    request->size = size;
    request->id = id;
    request->state = 1;
    request->next = 0;
    addrequest(header, request);
    if (startstream(header)) {
        if (header->greedy)
            startnextrequest(header, header->greedyPriority);
        else
            startnextrequest(header, header->priority);
    }
    return request->index;
}

extern "C" int STREAM_queuemem(int handle, unsigned char* data, int size, int id) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    REQUESTSTRUCTtag* request;

    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    request = allocrequest(header);
    if (request == 0)
        return 0;
    if (size == 0) {
        unsigned char* chunk = data;

        while (STREAM_GET32(chunk) != id) {
            size += STREAM_GET32(chunk + 4);
            chunk += STREAM_GET32(chunk + 4);
        }
        size += STREAM_GET32(chunk + 4);
    }
    request->type = 1;
    request->source = data;
    request->size = size;
    request->id = id;
    request->state = 1;
    request->next = 0;
    addrequest(header, request);
    if (startstream(header))
        startnextrequest(header, 0);
    return request->index;
}

/* inferred: the request a handle names, if it is in use */
static inline REQUESTSTRUCTtag* findrequest(STREAMHEADERtag* header, int handle) {
    int index = handle & 0xFF;
    REQUESTSTRUCTtag* request;

    if (index >= header->requestCount)
        return 0;
    request = &header->requests[index];
    if (handle != request->index)
        return 0;
    if (request->state == 0)
        return 0;
    return request;
}

/* inferred: returns bytes to the buffer, entering greedy mode (and raising
   a running read's priority) when the count drops below the level */
static inline void subbuffered(STREAMHEADERtag* header, int size) {
    int before;
    int after;

    MUTEX_lock(header->mutex);
    before = header->buffered;
    after = before - size;
    header->buffered = after;
    MUTEX_unlock(header->mutex);
    if (before >= header->threshold && after < header->threshold) {
        header->greedy = 1;
        if (header->state == 1)
            FILESYS_priorityop(header->fileOp, header->greedyPriority);
    }
}

/* inferred: whether a buffer address lies in [start, end) of the ring */
static inline int inrange(unsigned char* p, unsigned char* start, unsigned char* end) {
    if (start <= end)
        return p >= start && p < end;
    return p >= start || p < end;
}

extern "C" void STREAM_cancelrequest(int handle, int requestHandle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    CHUNKLISTVIEW* tap;
    unsigned char* chunk;
    unsigned char* read = 0;
    unsigned char* start = 0;
    unsigned char* end = 0;
    int size;
    int type;
    int i;
    int done;
    REQUESTSTRUCTtag* request;
    int word;

    if (validhandle(handle, &stream, &header) != 0)
        return;
    MUTEX_lock(header->mutex);
    request = findrequest(header, requestHandle);
    if (!request || request->state == 4) {
        done = 1;
    } else if (request->state == 1) {
        freerequest(header, request);
        done = 1;
    } else {
        request->state = 4;
        read = header->read;
        if (request == header->first)
            start = read;
        else
            start = request->start;
        if (!request->next || request->next->state == 1)
            end = header->requestStart;
        else
            end = request->next->start;
        done = 0;
    }
    MUTEX_unlock(header->mutex);
    if (done)
        return;
    for (i = 0; i < header->listCount; i++) {
        tap = &header->lists[i];
        if (tap->size <= 0)
            continue;
        if (inrange(tap->first, read, start)) {
            type = tap->number << 24;
            chunk = start;
            while (chunk != end) {
                if (STREAM_GET32(chunk) == -1) {
                    chunk = header->chunkStart;
                    continue;
                }
                word = STREAM_GET32(chunk + 4);
                size = word & 0xFFFFFF;
                if (type == (word & ~0xFFFFFF)) {
                    MUTEX_lock(header->mutex);
                    tap->size -= size;
                    MUTEX_unlock(header->mutex);
                    subbuffered(header, size);
                    chunk[0] = 0xFE;
                    chunk[1] = 0xFF;
                    chunk[2] = 0xFF;
                    chunk[3] = 0xFF;
                    put32(chunk + 4, size);
                }
                chunk += size;
            }
        } else if (inrange(tap->first, start, end)) {
            do {
                STREAM_release((int)tap, STREAM_get((int)tap));
            } while (tap->size > 0 && inrange(tap->first, start, end));
        }
    }
}

// The header is read through a pointer to volatile here: the original reloads the queue links and the parse
// position at each use, and keeps the pointer itself in memory, as a cast of its address makes it.
extern "C" void STREAM_kill(int handle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag volatile* header;
    REQUESTSTRUCTtag* request;
    unsigned char* chunk;
    int size = 0;
    int i;

    if (validhandle(handle, &stream, (STREAMHEADERtag**)&header) != 0)
        return;
    request = header->last;
    if (!request)
        return;
    while (request->state == 1 || request->state == 2) {
        STREAM_cancelrequest(handle, request->index);
        request = header->last;
    }
    while (header->first != header->current)
        freerequest((STREAMHEADERtag*)header, header->first);
    header->current->state = 4;
    for (i = 0; i < header->listCount; i++)
        header->lists[i].size = 0;
    subbuffered((STREAMHEADERtag*)header, header->buffered);
    chunk = header->read;
    while (chunk != header->requestStart) {
        if (STREAM_GET32(chunk) == -1) {
            chunk = header->chunkStart;
            continue;
        }
        size = STREAM_GET32(chunk + 4) & 0xFFFFFF;
        chunk[0] = 0xFE;
        chunk[1] = 0xFF;
        chunk[2] = 0xFF;
        chunk[3] = 0xFF;
        put32(chunk + 4, size);
        chunk += size;
    }
    if (header->state == 2) {
        if (chunk == header->chunkStart) {
            header->chunkStart = header->requestStart = header->bufferStart;
        } else {
            int pad = 32 - ((unsigned int)header->requestStart & 31);

            if (pad == 32)
                pad = 0;
            chunk = header->requestStart - size;
            size += pad;
            put32(chunk + 4, size);
            header->requestStart += pad;
        }
        header->state = 0;
    }
}

extern "C" unsigned char* STREAM_get(int handle) {
    STREAMHEADERtag* header;
    CHUNKLISTVIEW* stream;
    unsigned char* chunk;
    unsigned int size;
    int remaining;
    int info;
    unsigned char* next;
    int tag;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    if (stream->size == 0)
        return 0;
    chunk = stream->first;
    size = STREAM_GET32(chunk + 4) & 0xFFFFFF;
    chunk[4] = size;
    chunk[5] = size >> 8;
    chunk[6] = size >> 16;
    chunk[7] = size >> 24;
    MUTEX_lock(header->mutex);
    remaining = stream->size - size;
    stream->size = remaining;
    MUTEX_unlock(header->mutex);
    if (remaining > 0) {
        tag = stream->number << 24;
        next = chunk + size;
        while (((info = STREAM_GET32(next + 4)) & ~0xFFFFFF) != tag) {
            if (STREAM_GET32(next) == -1)
                next = header->chunkStart;
            else
                next += info & 0xFFFFFF;
        }
        stream->first = next;
    }
    return chunk;
}

extern "C" void STREAM_release(int handle, unsigned char* chunk) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    int size;
    int before;
    int after;
    int state;
    if (validhandle(handle, &stream, &header) != 0)
        return;
    if (chunk < header->chunkStart || chunk > header->bufferEnd - 8)
        return;
    if (STREAM_GET32(chunk) == -2)
        return;
    chunk[0] = 0xFE;
    chunk[1] = 0xFF;
    chunk[2] = 0xFF;
    chunk[3] = 0xFF;
    size = STREAM_GET32(chunk + 4);
    MUTEX_lock(header->mutex);
    before = header->buffered;
    after = before - size;
    header->buffered = after;
    MUTEX_unlock(header->mutex);
    if (before >= header->threshold && after < header->threshold) {
        header->greedy = 1;
        if (header->state == 1)
            FILESYS_priorityop(header->fileOp, header->greedyPriority);
    }
    MUTEX_lock(header->mutex);
    state = header->state;
    if (state == 2)
        header->state = 1;
    MUTEX_unlock(header->mutex);
    if (state == 2) {
        if (header->greedy)
            restartstream(header, header->greedyPriority);
        else
            restartstream(header, header->priority);
    }
}

extern "C" void* STREAM_gettable(int handle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    return (void*)stream->size;
}

extern "C" int STREAM_state(int handle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    return header->state;
}

extern "C" int STREAM_isendofstream(int handle) {
    STREAMHEADERtag* header;
    CHUNKLISTVIEW* stream;
    int result;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    result = 0;
    if (header->state == 0 && stream->size == 0)
        result = 1;
    return result;
}

extern "C" int STREAM_buffersize(int handle) {
    CHUNKLISTVIEW* stream;
    STREAMHEADERtag* header;
    if (validhandle(handle, &stream, &header) != 0)
        return 0;
    return header->bufferEnd - header->bufferStart;
}
