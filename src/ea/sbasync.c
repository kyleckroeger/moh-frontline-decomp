/* The asynchronous sound-bank loader, sbasync.c: completing and issuing the
   ring of four file reads, then SNDBANKI_asyncxferhdr, which copies the
   completed reads into the bank header (one chunk each, the last one possibly
   short) until the header is complete. SNDBANKI_asyncissuedownloads walks the
   ring from the next read to download and, for each completed read (state 2)
   while the download window allows, issues the download of the rest of its
   chunk to the bank's destination (state 3), or retires the read when nothing
   is left to download. SNDBANKI_asyncserver, the loader's 100 Hz client,
   completes reads, copies the header, retires finished downloads, issues more
   downloads and reads, and when everything is read and downloaded closes the
   file, removes itself, stores the bank in its slot and resolves the bank's
   patches against its destination. SNDBANKI_asyncservice, the loader's server
   client while the file opens and the header is read, finishes the open (or
   fails the load), then, once the header read is complete, sizes the load
   from the file header, allocates the header copy and the download buffer,
   retires finished downloads and hands over to SNDBANKI_asyncserver. sndbas
   holds the load in progress and the read priority; the load and read-record
   views are inferred from offsets and are not original (the two counters at
   +0x3c/+0x3e serve the header copy and the downloads, so they are unions).
   SNDPLATFORM_download and sndbas are named by the symbols. The unit is
   compiled -inline noauto (the server functions call the read helpers out of
   line). The bank header and slot are game/SNDBank.h's.
   SNDBANK_asyncload lays a load out in the caller's memory (the load record,
   then four 64-byte-aligned read buffers of a quarter of the memory less
   0x1c0 each, at most 0x6000), opens the file, claims the first free bank
   slot, adds SNDBANKI_asyncservice as a server client and runs it once; it
   returns the bank slot, or the error when the load already ended.
   SNDBANK_asyncdone returns 0 while a load is in progress, else 1 or the
   load's error. The symbol table lists these two functions without a file;
   that they belong to sbasync.c is inferred: they follow its last function
   and start the loader it implements. */
#include "game/SNDBank.h"

extern "C" {
void SNDI_memcpy(void*, void*, int);
int FILESYS_completeop(int);
int FILESYS_opstatus(int);
int FILESYS_read(int, int, void*, int, int, void*);
}

struct SndBankReadView {
    int op;
    int download;
    char* buffer;
    signed char state;
    unsigned char unknown0d[3];
};

struct SndBankLoadView {
    unsigned char active;
    unsigned char unknown01[3];
    int openOp;
    int closeOp;
    char* header;
    void* (*alloc)(int);
    int fileOffset;
    int file;
    union {
        int headerLast;
        int partial;
    };
    int size;
    int headerRemaining;
    char* dest;
    int destOffset;
    int remaining;
    unsigned short chunkSize;
    unsigned short bank;
    unsigned short issued;
    unsigned short completed;
    union {
        unsigned short headerRead;
        unsigned short downloaded;
    };
    union {
        unsigned short headerCopied;
        unsigned short downloadBase;
    };
    SndBankReadView reads[4];
};

struct SndBankAsyncView {
    SndBankLoadView* load;
    int priority;
    int error;
};

SndBankAsyncView sndbas = {0, 100, 0};

void SNDBANKI_asynccompletereads(void) {
    SndBankReadView* read;
    int i = sndbas.load->completed % 4;

    while (sndbas.load->issued > sndbas.load->completed) {
        read = &sndbas.load->reads[i];
        if (read->state != 1)
            break;
        if (FILESYS_opstatus(read->op) != 1)
            break;
        if (FILESYS_completeop(read->op) > 0)
            read->state = 2;
        else
            read->state = 0;
        i++;
        sndbas.load->completed++;
        if (i >= 4)
            i = 0;
    }
}

void SNDBANKI_asyncissuereads(void) {
    SndBankLoadView* load;
    SndBankReadView* read;
    int i;
    int size;
    int offset;

    size = 0xFFFFFF;
    i = sndbas.load->issued % 4;
    while (sndbas.load->completed > sndbas.load->issued - 4) {
        load = sndbas.load;
        offset = load->issued * load->chunkSize;
        if (load->header) {
            size = load->size - offset;
            if (size <= 0)
                break;
        }
        if (size > load->chunkSize)
            size = load->chunkSize;
        read = &load->reads[i];
        if (read->state)
            break;
        read->op = FILESYS_read(load->file, load->fileOffset + offset, read->buffer, size, sndbas.priority, 0);
        read->state = 1;
        i++;
        sndbas.load->issued++;
        if (i >= 4)
            i = 0;
    }
}

void SNDBANKI_asyncxferhdr(void) {
    SndBankLoadView* load;
    int size;
    SndBankReadView* read;
    int i;
    unsigned short copied;

    if (sndbas.load->headerRemaining <= 0)
        return;
    i = sndbas.load->headerRead % 4;
    while ((copied = sndbas.load->headerCopied) < sndbas.load->completed) {
        load = sndbas.load;
        read = &load->reads[i];
        size = load->chunkSize;
        if (load->headerRemaining < size)
            size = load->headerRemaining;
        SNDI_memcpy(load->header + load->chunkSize * copied, read->buffer, size);
        sndbas.load->headerRemaining -= size;
        if (sndbas.load->headerRemaining <= 0 && size < sndbas.load->chunkSize) {
            sndbas.load->headerLast = size;
            return;
        }
        read->state = 0;
        i++;
        sndbas.load->headerRead++;
        sndbas.load->headerCopied++;
        if (i >= 4)
            i = 0;
    }
}


int SNDPLATFORM_download(int, void*, void*, int);
int SNDPLATFORM_downloadcomplete(int);
void SNDBANKI_asynccompletereads(void);
void SNDBANKI_asyncxferhdr(void);
void SNDBANKI_asyncissuereads(void);
void SNDBANKI_asyncserver(void);
void SNDBANKI_asyncservice(void);
void SNDBANKI_asyncissuedownloads(void);
void* SNDPLATFORM_memalloc(int, int);
void iSNDserverremoveclient(void (*)(void));
struct TAGGEDPATCH;
void SNDBANKI_asyncresolvepatch(int, TAGGEDPATCH*, char*, int*);
extern "C" {
int FILESYS_close(int, int, void*);
int FILESYS_opstatus(int);
int FILESYS_completeop(int);
void SNDSYS_remove100hzclient(void (*)(void));
void SNDSYS_add100hzclient(void (*)(void));
}
/* Inferred: the sound globals' bank count at +0x28 and slots at +0x1d8. */
struct SndGlobalsView {
    unsigned char unknown000[0x28];
    unsigned short bankCount;
    unsigned char unknown02a[0x1d8 - 0x2a];
    SNDBANKSLOT* banks;
    unsigned char unknown1dc[0x238 - 0x1dc];
};

extern SndGlobalsView sndgs;

void SNDBANKI_asyncissuedownloads(void) {
    SndBankReadView* read;
    int i;
    int size;

    if (sndbas.load->remaining <= 0)
        return;
    i = sndbas.load->downloadBase % 4;
    while (sndbas.load->downloaded < sndbas.load->downloadBase + 4) {
        SndBankLoadView* load = sndbas.load;
        read = &load->reads[i];
        if (read->state != 2)
            return;
        if (load->remaining <= 0) {
            read->state = 0;
            return;
        }
        if (load->remaining > 0 && load->partial < load->chunkSize) {
            size = load->chunkSize - load->partial;
            if (size > load->remaining)
                size = load->remaining;
            read->download = SNDPLATFORM_download(0x200, read->buffer + load->partial, load->dest + load->destOffset, size);
            read->state = 3;
            sndbas.load->destOffset += size;
            sndbas.load->remaining -= size;
        }
        if (read->state == 3) {
            sndbas.load->partial = 0;
            sndbas.load->downloaded++;
        }
        i++;
        if (i >= 4)
            i = 0;
    }
}

static inline void retiredownloads(void) {
    SndBankReadView* read;
    int i = sndbas.load->downloadBase % 4;

    while (sndbas.load->downloaded > sndbas.load->downloadBase) {
        read = &sndbas.load->reads[i];
        if (!SNDPLATFORM_downloadcomplete(read->download))
            break;
        if (read->download <= 0)
            break;
        read->state = 0;
        i++;
        sndbas.load->downloadBase++;
        if (i >= 4)
            i = 0;
    }
}

/* Inferred: the end of the load (stores the bank in its slot and resolves
   its patches). Its own locals keep 'resolved = i' a register copy. */
static inline void finishload(void) {
    int resolved;
    SNDBANKSLOT* slot;
    int i;
    BANKVER5* header;
    unsigned int* p;

    resolved = i = 0;
    slot = &sndgs.banks[sndbas.load->bank];
    slot->header = (BANKVER5*)sndbas.load->header;
    header = slot->header;
    slot->samples = sndbas.load->dest;
    if (header->samplesize) {
        resolved = i; /* stored again */
        /* the patch offsets (words 5..) are walked with a word pointer from the header */
        for (p = (unsigned int*)header; i < header->patchcount; p++, i++) {
            if (p[5])
                SNDBANKI_asyncresolvepatch(0x200, (TAGGEDPATCH*)((char*)&p[5] + p[5]), slot->samples, &resolved);
        }
    }
    slot->loading = 0;
}

void SNDBANKI_asyncserver(void) {
    BANKVER5* header;
    int i;
    SndBankReadView* read;
    int resolved;
    SNDBANKSLOT* slot;

    SNDBANKI_asynccompletereads();
    SNDBANKI_asyncxferhdr();
    retiredownloads();
    SNDBANKI_asyncissuedownloads();
    SNDBANKI_asyncissuereads();
    if (sndbas.load->headerRemaining <= 0 && sndbas.load->remaining <= 0) {
        if (!sndbas.load->closeOp)
            sndbas.load->closeOp = FILESYS_close(sndbas.load->file, sndbas.priority, 0);
        if (sndbas.load->downloaded == sndbas.load->downloadBase && FILESYS_opstatus(sndbas.load->closeOp) == 1) {
            FILESYS_completeop(sndbas.load->closeOp);
            SNDSYS_remove100hzclient(SNDBANKI_asyncserver);
            finishload();
            sndbas.load = 0;
        }
    }
}

void SNDBANKI_asyncservice(void) {
    SndBankReadView* read;
    int status;

    if (sndbas.load->openOp) {
        status = FILESYS_opstatus(sndbas.load->openOp);
        if (status == 1) {
            sndbas.load->file = FILESYS_completeop(sndbas.load->openOp);
            sndbas.load->openOp = 0;
            SNDBANKI_asyncissuereads();
        } else {
            if (status == 0)
                return;
            FILESYS_completeop(sndbas.load->openOp);
            sndbas.error = -19;
            if (sndbas.load->active)
                iSNDserverremoveclient(SNDBANKI_asyncservice);
            sndgs.banks[sndbas.load->bank].header = 0;
            sndgs.banks[sndbas.load->bank].loading = 0;
            sndbas.load = 0;
            return;
        }
    }
    read = &sndbas.load->reads[0];
    if (FILESYS_opstatus(read->op) == 1) {
        FILESYS_completeop(read->op);
        read->state = 2;
        sndbas.load->completed++;
        iSNDserverremoveclient(SNDBANKI_asyncservice);
        sndbas.load->active = 0;
        sndbas.load->header = read->buffer;
        sndbas.load->headerRemaining = ((BANKVER5*)sndbas.load->header)->headersize;
        sndbas.load->size = ((BANKVER5*)sndbas.load->header)->headersize;
        sndbas.load->remaining = ((BANKVER5*)sndbas.load->header)->samplesize;
        sndbas.load->size += ((BANKVER5*)sndbas.load->header)->samplesize;
        sndbas.load->header = (char*)sndbas.load->alloc(((BANKVER5*)sndbas.load->header)->headersize);
        if (sndbas.load->remaining)
            sndbas.load->dest = (char*)SNDPLATFORM_memalloc(0x200, sndbas.load->remaining + 0x40);
        else
            sndbas.load->dest = 0;
        SNDBANKI_asynccompletereads();
        SNDBANKI_asyncxferhdr();
        retiredownloads();
        SNDBANKI_asyncissuedownloads();
        SNDBANKI_asyncissuereads();
        SNDSYS_add100hzclient(SNDBANKI_asyncserver);
    }
}

extern "C" int FILESYS_open(const char*, int, int, int);
void iSNDserveraddclient(void (*)(void));

extern "C" int SNDBANK_asyncload(const char* name, int offset, void* memory, int size, void* (*alloc)(int)) {
    SNDBANKSLOT* slot;
    SndBankLoadView* load;
    short index;
    int count;

    sndbas.error = 0;
    sndbas.load = (SndBankLoadView*)memory;
    ((SndBankLoadView*)memory)->alloc = alloc;
    sndbas.load->fileOffset = offset;
    sndbas.load->partial = 0;
    sndbas.load->size = 0;
    sndbas.load->headerRemaining = 0;
    sndbas.load->destOffset = 0;
    sndbas.load->header = 0;
    sndbas.load->issued = 0;
    sndbas.load->completed = 0;
    sndbas.load->headerRead = 0;
    sndbas.load->headerCopied = 0;
    sndbas.load->closeOp = 0;
    sndbas.load->chunkSize = (unsigned int)(size - 0x1c0) >> 2;
    if (sndbas.load->chunkSize > 0x6000)
        sndbas.load->chunkSize = 0x6000;
    sndbas.load->chunkSize &= ~0x3f;
    sndbas.load->openOp = FILESYS_open(name, 1, sndbas.priority, 0);
    index = 0;
    load = sndbas.load;
    load->reads[0].download = -1;
    load->reads[0].state = 0;
    load->reads[0].buffer = (char*)memory + 0xc0;
    load->reads[0].buffer += 0x40;
    load->reads[0].buffer = (char*)((unsigned long)load->reads[0].buffer & ~0x3f);
    load = sndbas.load;
    load->reads[1].download = -1;
    load->reads[1].state = 0;
    load->reads[1].buffer = (char*)memory + (sndbas.load->chunkSize + 0x40) * 1 + 0xc0;
    load->reads[1].buffer += 0x40;
    load->reads[1].buffer = (char*)((unsigned long)load->reads[1].buffer & ~0x3f);
    load = sndbas.load;
    load->reads[2].download = -1;
    load->reads[2].state = 0;
    load->reads[2].buffer = (char*)memory + (sndbas.load->chunkSize + 0x40) * 2 + 0xc0;
    load->reads[2].buffer += 0x40;
    load->reads[2].buffer = (char*)((unsigned long)load->reads[2].buffer & ~0x3f);
    load = sndbas.load;
    load->reads[3].download = -1;
    load->reads[3].state = 0;
    load->reads[3].buffer = (char*)memory + (sndbas.load->chunkSize + 0x40) * 3 + 0xc0;
    load->reads[3].buffer += 0x40;
    load->reads[3].buffer = (char*)((unsigned long)load->reads[3].buffer & ~0x3f);
    count = sndgs.bankCount;
    slot = sndgs.banks;
    for (; count > 0; count--, slot++, index++) {
        if (!slot->header) {
            slot->loading = 1;
            slot->header = (BANKVER5*)1;
            sndbas.load->bank = index;
            break;
        }
    }
    iSNDserveraddclient(SNDBANKI_asyncservice);
    sndbas.load->active = 1;
    SNDBANKI_asyncservice();
    if (!sndbas.load)
        return sndbas.error;
    return sndbas.load->bank;
}

extern "C" int SNDBANK_asyncdone(void) {
    int result;
    if (!sndbas.load) {
        result = 1;
        if (sndbas.error)
            result = sndbas.error;
        return result;
    }
    return 0;
}
