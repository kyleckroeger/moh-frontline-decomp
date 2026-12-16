// SNDI_parsetimbre (stpparse.c): parses a timbre's tag stream into its patch header. Tags 0..37 and
// 128..167 keep their last value and data pointer (with the defaults below); tag 20 also appends a
// (data, length) pair, tags 152..155 set four (data, length) pairs, tag 254 ends the timbre (the
// result is 1). The header is then filled from the tags; sndgs.pan gives each channel's azimuth,
// plus tags 156..159. SNDIPATCHHEADER and SNDTAGINFO are named by the mangled symbols; the header
// (game/SNDBank.h) and the tag meanings are inferred.
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

struct SNDTAGINFO {
    unsigned char* p;
    int tag;
    int value;
    unsigned char* data;
    unsigned int length;
};

int snddefaultenvelope[2] = {0x7fffffff, 0x7f}; /* the default envelope */
int SNDI_gettag(SNDTAGINFO*);

int SNDI_parsetimbre(void** stream, SNDIPATCHHEADER* header) {
    int tagvalue[38];
    int tagdata[38];
    int extvalue[40];
    int extdata[40];
    SNDTAGINFO info;
    int chan[4] = {0, 0, 0, 0};
    int i;
    int result;

    info.p = (unsigned char*)*stream;
    header->start = info.p;
    for (i = 0; i < 38; i++)
        tagdata[i] = 0;
    for (i = 0; i < 40; i++)
        extdata[i] = 0;
    for (i = 0; i < 4; i++) {
        header->extra[i] = 0;
        header->extraLength[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        header->coefs[i] = 0;
        header->loopContext[i] = 0;
    }
    tagvalue[1] = 0;
    tagvalue[2] = 127;
    tagvalue[3] = 0;
    tagvalue[4] = 127;
    tagvalue[6] = 0;
    tagvalue[7] = 60;
    tagvalue[8] = -1;
    tagvalue[9] = 1;
    tagvalue[10] = 0;
    tagvalue[12] = 64;
    tagvalue[13] = 0;
    tagvalue[14] = 127;
    tagvalue[15] = 0;
    tagvalue[16] = 0;
    tagvalue[17] = 0;
    tagvalue[18] = 0;
    tagvalue[19] = 0;
    header->userdatacount = 0;
    tagvalue[23] = 0;
    tagvalue[25] = (int)snddefaultenvelope;
    tagvalue[26] = -1;
    tagvalue[28] = 127;
    tagvalue[29] = 0;
    tagvalue[30] = 0;
    tagvalue[31] = 0;
    tagvalue[32] = 0;
    tagvalue[33] = 0;
    tagvalue[34] = 0;
    tagvalue[35] = 0;
    tagvalue[36] = 0;
    tagvalue[37] = 1;
    extvalue[0] = 2;
    extvalue[2] = 1;
    extvalue[4] = 24000;
    extvalue[5] = 0;
    extvalue[6] = -1;
    extvalue[7] = -1;
    extvalue[8] = 0;
    extvalue[28] = 0;
    extvalue[9] = 0;
    extvalue[29] = 0;
    extvalue[20] = 0;
    extvalue[30] = 0;
    extvalue[21] = 0;
    extvalue[31] = 0;
    extvalue[32] = 7;
    extvalue[12] = 512;
    result = 0;
    while (SNDI_gettag(&info)) {
        if (info.tag < 38) {
            tagvalue[info.tag] = info.value;
            tagdata[info.tag] = (int)info.data;
            if (info.tag == 20) {
                header->userdata[header->userdatacount] = info.data;
                header->userdatasize[header->userdatacount] = info.length;
                header->userdatacount++;
            }
        } else if (info.tag >= 128 && info.tag < 168) {
            extvalue[info.tag - 128] = info.value;
            extdata[info.tag - 128] = (int)info.data;
            if (info.tag == 152) {
                header->extra[0] = (int)info.data;
                header->extraLength[0] = info.length;
            } else if (info.tag == 153) {
                header->extra[1] = (int)info.data;
                header->extraLength[1] = info.length;
            } else if (info.tag == 154) {
                header->extra[2] = (int)info.data;
                header->extraLength[2] = info.length;
            } else if (info.tag == 155) {
                header->extra[3] = (int)info.data;
                header->extraLength[3] = info.length;
            }
        } else if (info.tag == 254) {
            result = 1;
            break;
        }
    }
    header->lowVelocity = tagvalue[1];
    header->highVelocity = tagvalue[2];
    header->lowKey = tagvalue[3];
    header->highKey = tagvalue[4];
    header->priority = tagvalue[6];
    header->rootKey = tagvalue[7];
    header->unknown0e = tagvalue[8];
    header->envStages = tagvalue[9];
    header->wheelRange = tagvalue[10];
    header->pan = tagvalue[12];
    header->panRandom = tagvalue[13];
    header->volume = tagvalue[14];
    header->volumeRandom = tagvalue[15];
    header->detune = tagvalue[16];
    header->detuneRandom = tagvalue[17];
    header->volumeCurve = (signed char*)(tagdata[18] + tagvalue[18]);
    header->fxSend = tagvalue[19];
    header->wheelCurve = (signed char*)(tagdata[23] + tagvalue[23]);
    header->envelope = (int*)(tagdata[25] + tagvalue[25]);
    header->unknown78 = tagvalue[26];
    header->envelopeLevel = tagvalue[28];
    header->volLfo = (signed char*)(tagdata[29] + tagvalue[29]);
    header->volLfoLength = tagvalue[30];
    header->volLfoRandom = tagvalue[31];
    header->pitchLfo = (signed char*)(tagdata[32] + tagvalue[32]);
    header->pitchLfoLength = tagvalue[33];
    header->pitchLfoDepth = tagvalue[34];
    header->pitchLfoRandom = tagvalue[35];
    header->detuneRange = tagvalue[36];
    header->unknown1f = tagvalue[37];
    header->unknown02 = extvalue[0];
    header->channels = extvalue[2];
    header->type = extvalue[32];
    header->rate = extvalue[4];
    header->length = extvalue[5];
    header->loopStart = extvalue[6];
    header->loopEnd = extvalue[7];
    header->rendermode = extvalue[12];
    header->data = (GAME_PTR32(unsigned char)*)extdata[10];
    header->offsets[0] = extvalue[8];
    header->offsets[1] = extvalue[9];
    header->offsets[2] = extvalue[20];
    header->offsets[3] = extvalue[21];
    header->coefs[0] = (unsigned char*)extdata[15];
    header->coefs[1] = (unsigned char*)extdata[16];
    chan[0] = extvalue[28];
    chan[1] = extvalue[29];
    chan[2] = extvalue[30];
    chan[3] = extvalue[31];
    if (header->channels == 3)
        header->coefs[2] = (unsigned char*)extdata[17];
    header->loopContext[0] = (unsigned short*)extdata[13];
    header->loopContext[1] = (unsigned short*)extdata[14];
    if (header->channels == 3)
        header->loopContext[2] = (unsigned short*)extdata[11];
    for (i = 0; i < header->channels; i++) {
        if (sndgs.opts.speakers == 2 && header->channels == 2)
            chan[i] = 0;
        header->azimuths[i] = sndgs.pan[header->channels - 1][i] + chan[i];
    }
    *stream = info.p;
    return result;
}
