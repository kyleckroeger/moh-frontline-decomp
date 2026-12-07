// EA sound banks (EA's sound library: a bank file, loaded whole by SNDbankadd, sbadd.c, or read in
// chunks by the asynchronous loader, sbasync.c): the bank header as the files read it, and the
// run-time bank slot that holds a loaded bank (research/notes/disc-formats.md).
//
// Byte order: big-endian on the disc; nothing swaps it.
//
// Stored offsets: the patch table holds self-relative offsets (patch = &patches[i] + patches[i]),
// added on use and never stored back, so no field is a pointer in the file. The sample data
// (samplesize bytes at headersize) is downloaded to sound memory; only the header stays loaded.
//
// Names: BANKVER5 from the mangled symbols (SNDBANKI_getppatch__FP8BANKVER5i); SNDBANKSLOT is
// inferred. The fields are inferred.
#ifndef GAME_SNDBANK_H
#define GAME_SNDBANK_H

/* a bank file's header (version 5) */
struct BANKVER5 {
    unsigned char unknown00[6];
    unsigned short patchcount;
    int headersize;          /* the header's size, which is also where the sample data starts
                                (SNDbankheadersize returns it; the loaders copy this much) */
    int samplesize;          /* the sample data's size (0: no samples to download) */
    unsigned char unknown10[4];
    unsigned int patches[1]; /* patchcount self-relative offsets (0: no patch) */
};

/* inferred: a bank slot (sndgs's slot table, bank count at +0x28 and table at +0x1d8; allocated by
   SNDSYS_init, ssysinit.c): the loaded header, the sample data in sound memory and a flag while
   the bank is still loading (the asynchronous loader claims a slot by storing 1 as its header) */
struct SNDBANKSLOT {
    BANKVER5* header;
    char* samples;
    signed char loading;
};

#endif
