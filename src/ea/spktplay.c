/* The packet player: the memory a player needs (a 100-byte record, 24 bytes
   per packet and the platform's share), creating a player in caller-supplied
   memory, starting it (validating the render mode, allocating a voice and
   setting it up from the format, attributes and options, picking the primary
   channel), submitting a packet (copied into the next free slot with a
   sequence number, its channels' data counted as queued), the free packet
   slots and outstanding frames, stopping a player (stopping its voice,
   flushing the deferred callbacks and freeing the channel buffers) and
   destroying it, fetching a channel's next packet (frame count and first flag
   out, the primary channel also releasing the oldest delivered packet and
   moving its frames from queued to pending), returning played frames, and
   running the deferred frames-done and release callbacks.
   Built with GC 1.3: only that compiler keeps the strength-reduced voice
   pointer's zero start offset (addi rX,rY,0) in SNDPKTPLAY_start. Player
   records and sndpps are inferred views; the sequence number, queued counts,
   packet count and released-packet index are volatile (the original rereads
   them, or loads them in source order). The patch header is game/SNDBank.h's. */
#include "game/SNDBank.h"
#include "game/SNDSystem.h"
/* inferred: a packet as queued in a player */
struct SNDPKTPLAYPACKET {
    int sequence;
    int frames : 31;
    int first : 1;
    void* data[4];
};

/* inferred: a packet as submitted (the stream layer's packet) */
struct SNDPKTSUBMIT {
    int unknown00;
    unsigned int frames : 31;
    unsigned int first : 1;
    int unknown08;
    void* data[4];
};

struct SNDPKTPLAYER {
    int handle;
    volatile int sequence;
    short read[4];
    volatile short queued[4];
    volatile short maxpackets;
    signed char primary;
    signed char active;
    volatile short released;
    volatile short write;
    unsigned int frames;
    unsigned int pending;
    void* memory;
    void (*release)(void*, void*);
    void (*framesdone)(int, int, void*);
    void* data;
    unsigned short rate;
    unsigned char channels;
    unsigned char type;
    void* buffers[4];
    SNDPKTPLAYPACKET packets[1];
};

/* inferred: a deferred callback (type 0: frames done, 1: packet released) */
struct SNDPKTCALLBACK {
    unsigned short type;
    unsigned short player;
    int data;
};

struct SNDPPSVIEW {
    int count;
    SNDPKTCALLBACK callbacks[96];
    SNDPKTPLAYER* players[32];
};

extern "C" {
SNDPPSVIEW sndpps;
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
void SNDstop(int);
}
int SNDPLATFORM_packetoverhead(void);
int SNDPLATFORM_packetplaycreate(int, void*);
void SNDPKTPLAYI_flushcallbackdata(void);
void SNDMEMI_free(void*);
void SNDPLATFORM_packetplaydestroy(int);

/* inferred members */
struct SNDSAMPLEFORMAT {
    unsigned short rate;
    unsigned char channels;
    unsigned char type;
};

/* inferred members */
struct SNDSAMPLEATTR {
    short unknown00;
    unsigned char unknown02;
    unsigned char unknown03;
    unsigned char unknown04;
    unsigned char unknown05;
    signed char unknown06;
    unsigned char unknown07;
    unsigned short unknown08;
    unsigned short unknown0a;
    unsigned short unknown0c[4];
    void* buffer[4];
};

/* inferred members */
struct SNDPLAYOPTS {
    signed char unknown00;
    unsigned char unknown01;
    unsigned char unknown02[2];
    unsigned char unknown04;
    unsigned char unknown05;
    unsigned char unknown06[2];
    unsigned short unknown08;
    unsigned char unknown0a[2];
    unsigned short unknown0c;
    unsigned short unknown0e;
    unsigned char unknown10[2];
    unsigned short unknown12;
    unsigned short unknown14;
    unsigned short unknown16;
};

int SNDI_validrendermode(int*, SNDIPATCHHEADER*);
void SNDPLATFORM_getvoicerange(int, int*, int*);
int SNDVOICEI_alloc(int, int, int*, int, int);
void SNDVOICEI_free(int);
void iSNDcalcpitch(int);
void iSNDcalcvol(int);
void SNDI_calcfxlevel(int, int);
int SNDPLATFORM_packetplay(int, int, int, int, int, int, SNDSAMPLEFORMAT*, void**);

/* inferred: the channel of a voice whose voice number is highest */
static inline int loudestvoice(SNDVOICEVIEW* voices, int slot, int count) {
    int best = -1;
    int loudest = best;
    int i;

    for (i = 0; i < count; i++) {
        if (voices[slot].channels[i] > best) {
            best = voices[slot].channels[i];
            loudest = i;
        }
    }
    return loudest;
}

extern "C" int SNDPKTPLAY_overhead(int packets) {
    int size = 100 + packets * 24 + SNDPLATFORM_packetoverhead();

    return size;
}

extern "C" int SNDPKTPLAY_create(void (*release)(void*, void*), void (*framesdone)(int, int, void*), void* data, char* memory, unsigned int size) {
    int i;
    char* base;
    SNDPKTPLAYER* player;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.opts.packetPlayers; i++) {
        if (!sndpps.players[i])
            goto found;
    }
    SNDSYS_leavecritical();
    return -9;
found:
    if (SNDPLATFORM_packetplaycreate(i, memory) < 0) {
        SNDSYS_leavecritical();
        return -6;
    }
    base = memory;
    memory += SNDPLATFORM_packetoverhead();
    size -= SNDPLATFORM_packetoverhead();
    player = (SNDPKTPLAYER*)memory;
    player->maxpackets = (size - 100) / 24;
    player->memory = base;
    player->release = release;
    player->framesdone = framesdone;
    player->data = data;
    player->handle = -1;
    sndpps.players[i] = player;
    SNDSYS_leavecritical();
    return i;
}

extern "C" int SNDPKTPLAY_start(int index, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr, SNDPLAYOPTS* opts) {
    SNDIPATCHHEADER header;
    int low;
    int high;
    int mode = 0;
    int handle;
    SNDPKTPLAYER* player;
    SNDVOICEVIEW* voice;
    int render;
    int slot;
    int channels = format->channels;
    int result;
    int i;

    mode = 0;
    player = sndpps.players[index];
    header.channels = format->channels;
    header.rendermode = attr->unknown08;
    player->rate = format->rate;
    player->channels = format->channels;
    player->type = format->type;
    player->sequence = 0;
    player->frames = 0;
    player->pending = 0;
    player->write = 0;
    player->released = 0;
    player->active = 1;
    for (i = 0; i < player->channels; i++) {
        player->queued[i] = 0;
        player->read[i] = 0;
        player->buffers[i] = attr->buffer[i];
    }
    for (;;) {
        render = SNDI_validrendermode(&mode, &header);
        if (!render)
            break;
        SNDPLATFORM_getvoicerange(render, &low, &high);
        slot = SNDVOICEI_alloc(channels, 101, &handle, low, high);
        if (slot < 0) {
            player->handle = -9;
            continue;
        }
        player->handle = handle;
        player->primary = loudestvoice(sndgs.voices, slot, format->channels);
        voice = &sndgs.voices[slot];
        voice->baseAzimuth = 0;
        voice->azimuth = opts->unknown08;
        voice->bank = -1;
        voice->detune = attr->unknown00;
        voice->pitchMult = opts->unknown0c;
        voice->fadeRate = 0;
        voice->volume = opts->unknown00 << 16;
        voice->envRate = 0;
        voice->envTime = 0x7FFFFFFF;
        voice->envLevel = 0x7F0000;
        voice->soundVolume = attr->unknown03;
        voice->pitchWheel = opts->unknown01;
        voice->envStages = 1;
        voice->envStage = 0;
        voice->unknown52 = 0;
        voice->fxSend = attr->unknown05;
        voice->dryLevel = opts->unknown04;
        voice->fxLevel[0] = opts->unknown05;
        voice->wheelRange = attr->unknown06 * 100;
        voice->patchKey = 0;
        voice->lastOfPatch = 0;
        voice->envelope = 0;
        voice->volumeCurve = 0;
        voice->wheelCurve = 0;
        voice->volLfo = 0;
        voice->pitchLfo = 0;
        for (i = 0; i < format->channels; i++)
            voice->azimuths[i] = attr->unknown0c[i];
        voice->loopEnd = -1;
        voice->length = 0;
        voice->rate = format->rate;
        voice->type = format->type;
        voice->channelCount = format->channels;
        voice->rendermode = render;
        voice->pitch = 0;
        iSNDcalcpitch(slot);
        iSNDcalcvol(slot);
        SNDI_calcfxlevel(0, slot);
        result = SNDPLATFORM_packetplay(index, slot, opts->unknown0e, opts->unknown12, opts->unknown14, opts->unknown16, format, attr->buffer);
        if (result >= 0)
            break;
        for (i = 0; i < channels; i++)
            SNDVOICEI_free(sndgs.voices[slot].channels[i]);
        player->handle = result;
    }
    return player->handle;
}

extern "C" int SNDPKTPLAY_submit(int index, SNDPKTSUBMIT* submit) {
    SNDPKTPLAYER* player = sndpps.players[index];
    SNDPKTPLAYPACKET* packet;
    int i;
    int sequence;

    if (player->queued[0] >= player->maxpackets - 1)
        return -13;
    packet = &player->packets[player->write];
    packet->frames = submit->frames;
    packet->first = submit->first;
    packet->sequence = player->sequence;
    for (i = 0; i < player->channels; i++) {
        packet->data[i] = submit->data[i];
        player->queued[i]++;
    }
    player->frames += submit->frames;
    sequence = player->sequence;
    player->sequence++;
    player->write++;
    player->active = 1;
    if (player->write >= player->maxpackets)
        player->write = 0;
    return sequence;
}

extern "C" int SNDPKTPLAY_submitspace(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];

    return player->maxpackets - player->queued[0] - 1;
}

extern "C" int SNDPKTPLAY_framesoutstanding(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];

    return player->frames + player->pending;
}

extern "C" int SNDPKTPLAY_stop(int index) {
    SNDPKTPLAYER* player = sndpps.players[index];
    int i;

    SNDstop(player->handle);
    SNDPKTPLAYI_flushcallbackdata();
    player->handle = -1;
    for (i = 0; i < player->channels; i++) {
        if (player->buffers[i])
            SNDMEMI_free(player->buffers[i]);
    }
    return 0;
}

extern "C" int SNDPKTPLAY_destroy(int index) {
    SNDPLATFORM_packetplaydestroy(index);
    sndpps.players[index] = 0;
    return 0;
}

/* inferred: defers a callback until the next flush */
static inline void addcallback(int type, int index, int data) {
    SNDPKTCALLBACK* callback = &sndpps.callbacks[sndpps.count];

    callback->type = type;
    callback->player = index;
    callback->data = data;
    sndpps.count++;
}

/* inferred: releases the oldest packet not yet released */
static inline void releasepacket(SNDPKTPLAYER* player, int index) {
    SNDPKTPLAYPACKET* packet = &player->packets[player->released];

    if (player->release) {
        SNDPKTCALLBACK* callback = &sndpps.callbacks[sndpps.count];

        callback->type = 1;
        callback->player = index;
        callback->data = (int)packet->data[0];
        sndpps.count++;
    }
    player->released++;
    if (player->released >= player->maxpackets)
        player->released = 0;
}

void* SNDPKTPLAYI_get(int index, int channel, int* frames, int* first) {
    SNDPKTPLAYER* player = sndpps.players[index];
    SNDPKTPLAYPACKET* packet;

    if (player->queued[channel] == 0) {
        if (channel == player->primary && !player->active && player->read[channel] != player->released)
            releasepacket(player, index);
        return 0;
    }
    packet = &player->packets[player->read[channel]];
    *frames = packet->frames;
    *first = packet->first;
    if (channel == player->primary) {
        if (player->read[channel] != player->released)
            releasepacket(player, index);
        player->frames -= packet->frames;
        player->pending += packet->frames;
    }
    player->read[channel]++;
    if (player->read[channel] >= player->maxpackets)
        player->read[channel] = 0;
    player->queued[channel]--;
    if (player->queued[channel] == 0 && channel == player->primary)
        player->active = 0;
    if (packet->data[channel])
        return packet->data[channel];
    return (void*)-1;
}

void SNDPKTPLAYI_freeframes(int index, int channel, int frames) {
    SNDPKTPLAYER* player = sndpps.players[index];

    if (channel != player->primary)
        return;
    player->pending -= frames;
    if (player->framesdone)
        addcallback(0, index, frames);
}

void SNDPKTPLAYI_flushcallbackdata(void) {
    int i;

    for (i = 0; i < sndpps.count; i++) {
        SNDPKTPLAYER* player;
        SNDPKTCALLBACK* callback = &sndpps.callbacks[i];

        player = sndpps.players[callback->player];

        if (callback->type == 0)
            player->framesdone(callback->player, callback->data, player->data);
        else
            player->release((void*)callback->data, player->data);
    }
    sndpps.count = 0;
}
