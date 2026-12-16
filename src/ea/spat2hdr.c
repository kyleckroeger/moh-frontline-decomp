// SNDI_patchtohdr (the whole of spat2hdr.c): converts a tagged patch into a sample format,
// attributes and description. The three records are cleared and given their defaults (24000 Hz, one
// channel, type 7, render mode 0x200), then the patch's tags are read: format (rate, channels,
// type), attribute bytes, each channel's time-stretch data (allocated and copied), up to
// four user-data blocks, the description's sample addresses, a loop table and per-channel pan
// offsets. Finally, for each channel from the last, the azimuth comes from the sound globals'
// speaker table plus its offset (no offset in two-channel output on a two-speaker platform), the
// address is rebased on the bank for absolute or unflagged samples, and looped samples take their
// addresses from the loop table. The tag numbers' meanings are inferred. The offsets' zero
// initialiser is the file's .rodata.
#include "game/SNDSystem.h"
#include "game/SNDTypes.h"

extern "C" {
void* memset(void*, int, unsigned long);
void SND_attrsetdef(SNDSAMPLEATTR*);
void SNDI_memcpy(void*, const void*, unsigned int);
}

int SNDI_gettag(SNDTAGINFO*);
void* SNDMEMI_allocz(int);

void SNDI_patchtohdr(void* bank, TAGGEDPATCH* patch, SNDSAMPLEFORMAT* format, SNDSAMPLEATTR* attr,
                     SNDSAMPLEDESC* desc) {
    int offsets[4] = { 0, 0, 0, 0 };
    SNDTAGINFO info;
    unsigned int flags = 512;
    int* loop = 0;
    int extra = 0;
    int i;
    memset(format, 0, sizeof(SNDSAMPLEFORMAT));
    memset(attr, 0, sizeof(SNDSAMPLEATTR));
    memset(desc, 0, sizeof(SNDSAMPLEDESC));
    SND_attrsetdef(attr);
    info.p = (unsigned char*)patch + 4;
    format->rate = 24000;
    format->channels = 1;
    format->type = 7;
    desc->frames = 0;
    while (SNDI_gettag(&info)) {
        if (info.tag == 160)
            format->type = info.value;
        else if (info.tag == 156)
            offsets[0] = info.value;
        else if (info.tag == 157)
            offsets[1] = info.value;
        else if (info.tag == 158)
            offsets[2] = info.value;
        else if (info.tag == 159)
            offsets[3] = info.value;
        else if (info.tag == 152) {
            attr->stretch[0] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[0], info.data, info.length);
            attr->stretchSize[0] = info.length;
        } else if (info.tag == 153) {
            attr->stretch[1] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[1], info.data, info.length);
            attr->stretchSize[1] = info.length;
        } else if (info.tag == 154) {
            attr->stretch[2] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[2], info.data, info.length);
            attr->stretchSize[2] = info.length;
        } else if (info.tag == 155) {
            attr->stretch[3] = SNDMEMI_allocz(info.length);
            SNDI_memcpy(attr->stretch[3], info.data, info.length);
            attr->stretchSize[3] = info.length;
        } else if (info.tag == 128)
            attr->codecVersion = info.value;
        else if (info.tag == 130)
            format->channels = info.value;
        else if (info.tag == 132)
            format->rate = info.value;
        else if (info.tag == 133)
            desc->frames = info.value;
        else if (info.tag == 138)
            loop = (int*)info.data;
        else if (info.tag == 19)
            attr->fxSend = info.value;
        else if (info.tag == 10)
            attr->wheelRange = info.value;
        else if (info.tag == 6)
            attr->priority = info.value;
        else if (info.tag == 140)
            flags = info.value;
        else if (info.tag == 136)
            desc->address[0] = info.value;
        else if (info.tag == 137)
            desc->address[1] = info.value;
        else if (info.tag == 148)
            desc->address[2] = info.value;
        else if (info.tag == 149)
            desc->address[3] = info.value;
        else if (info.tag == 20) {
            attr->userdata[extra] = info.data;
            attr->userdatasize[extra] = info.length;
            extra++;
        }
    }
    attr->rendermode = flags;
    for (i = format->channels - 1; i >= 0; i--) {
        if (sndgs.opts.speakers == 2 && format->channels == 2)
            offsets[i] = 0;
        attr->azimuths[i] = sndgs.pan[format->channels - 1][i] + offsets[i];
        if ((attr->rendermode & 20) || !attr->rendermode)
            desc->address[i] = (int)bank + desc->address[i];
        if ((attr->rendermode & 776) && loop) {
            if (i == 0)
                desc->address[i] = loop[0];
            else
                desc->address[i] = loop[0] + (desc->address[i] - desc->address[0]);
        }
    }
}
