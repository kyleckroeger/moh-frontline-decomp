// smixfx.c (0x80160cc0): the mixer effects. SNDMIXI_fxinit clears the effect state and, for a
// version 10 header, counts the filters in the module list. SNDMIXI_modlapifxadd runs the effects
// for a block: it counts the call, starts the source filter when the header lists filters for the
// current output layout, then runs each output's effect head once (on the dry and wet work buffers)
// and adds the wet result to that output and to every output the copy table lists for it, marking
// them done, and finally clears the effect buffer for the block. SNDMIXI_fxadd runs the reverb
// modules of the three effect stages over a block (the first stage in place on the effect buffer,
// the later stages chaining through the second and third effect buffers), splitting the block at
// each module's two update periods, then adds the stage outputs to the mixer outputs (odd outputs
// take the second stage's buffer when it has modules, the others the third stage's buffer when it
// has modules, else the effect buffer; output 5 gets nothing) and clears the effect buffer; the
// module position is an index into sndfb. FXfilterindex is the file's static. The module view and
// the copy table's shape are inferred. The file's last function, MIX_getwetbuffer, returns the wet
// (effects) buffer, sndfx.
#include "game/SNDMixer.h"

extern "C" void* memset(void*, int, unsigned long);
extern "C" {
SNDFX sndfx;
}

struct FXMODULEVIEW {
    unsigned char type;
    unsigned char field01[19];
};

// The file's globals in the original's section order.
MIXFXFILTHEADER* pheaderinfo;
SFILTER** pfilterlist;
SFILTER** phead;
unsigned char* plisthead;
unsigned char* pconhead; /* not used in this file */
int lastoutputchannels; /* not used in this file */
int validstructoutputs;

static int FXfilterindex;

int SNDI_getb(void*, int);
void SFILTER_initSOURCE(SRCSTATE*, void*);

/* The channel copy map ([outputs-1][mix outputs-1][channel], -1 = none) and the filter
   size of each module type. */
signed char tablecopyto[6][6][6][6] = {
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, 3, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, 3, 4, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, 3, 4, 5, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
    {{{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}, {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}}},
};
int filtermodsizetable[10] = {4, 8, 4, 4, 8, 8, 4, 8, 4, 4};

extern "C" void SNDMIXI_fxinit(MIXFXFILTHEADER* header) {
    FXMODULEVIEW* module;

    sndfx.idle = 3000;
    memset(sndfx.samples, 0, sizeof(sndfx.samples[0]));
    if (header->version == 10) {
        FXfilterindex = 0;
        module = (FXMODULEVIEW*)plisthead;
        while (module->type) {
            module += filtermodsizetable[module->type];
            FXfilterindex++;
        }
    }
}

extern "C" void SNDMIXI_modlapifxadd(int count) {
    int done[6] = {0, 0, 0, 0, 0, 0};
    sndfx.idle++;
    float* dry = sndmix.alignedWork[0];
    float* wet = sndmix.alignedWork[1];
    int filters = SNDI_getb(&pheaderinfo->filtercount[validstructoutputs - 1], 4);
    if (filters)
        SFILTER_initSOURCE((SRCSTATE*)pfilterlist[FXfilterindex], sndfx.samples[0]);
    if (filters) {
        for (int i = 0; i < sndmix.outputs; i++) {
            if (done[i] == 0 && phead[i + 1]) {
                phead[i + 1]->process(phead[i + 1], count, dry, wet, i + 1);
                sndmix.scalemix(count, 1.0f, wet, sndmix.alignedMix[i]);
                done[i] = 1;
                int j;
                signed char* copyto = tablecopyto[validstructoutputs - 1][sndmix.outputs - 1][i];
                for (j = 0; j < sndmix.outputs; copyto++, j++) {
                    if (*copyto >= 0) {
                        sndmix.scalemix(count, 1.0f, wet, sndmix.alignedMix[*copyto]);
                        done[*copyto] = 1;
                    }
                }
            }
        }
    }
    memset(sndfx.samples, 0, count * 4);
}

extern "C" {
extern int sndfxnummodules[3];
void MIXI_reverbblock(REVERBSTATE*, int, float*, float*);
}

extern "C" void SNDMIXI_fxadd(int count) {
    float* in;
    float* out;
    int n;
    int left;
    int module;
    REVERBSTATE* reverb;
    int stage;
    int i;

    module = 0;
    sndfx.idle++;
    in = sndfx.samples[0];
    out = sndfx.samples[0];
    for (stage = 0; stage < 3; stage++) {
        for (i = 0; i < sndfxnummodules[stage]; module++, i++) {
            reverb = &sndfb[module];
            if (stage == 1) {
                if (i == 0)
                    out = sndfx.samples[1];
                else if (i == 1)
                    in = sndfx.samples[1];
            } else if (stage == 2) {
                if (i == 0) {
                    out = sndfx.samples[2];
                    in = sndfx.samples[0];
                } else if (i == 1) {
                    in = sndfx.samples[2];
                }
            }
            for (left = count; left > 0;) {
                n = left;
                if (reverb->writepos <= 0)
                    reverb->writepos = reverb->length;
                if (reverb->readpos <= 0)
                    reverb->readpos = reverb->length;
                if (reverb->writepos < n)
                    n = reverb->writepos;
                if (reverb->readpos < n)
                    n = reverb->readpos;
                MIXI_reverbblock(reverb, n, in + (count - left), out + (count - left));
                left -= n;
                reverb->writepos -= n;
                reverb->readpos -= n;
            }
        }
    }
    for (i = 0; i < sndmix.outputs; i++) {
        if (i == 5)
            continue;
        if ((i & 1) && sndfxnummodules[1])
            sndmix.scalemix(count, 1.0f, sndfx.samples[2], sndmix.alignedMix[i]);
        else if (sndfxnummodules[2])
            sndmix.scalemix(count, 1.0f, sndfx.samples[1], sndmix.alignedMix[i]);
        else
            sndmix.scalemix(count, 1.0f, sndfx.samples[0], sndmix.alignedMix[i]);
    }
    memset(sndfx.samples, 0, count * 4);
}

extern "C" void* MIX_getwetbuffer(void) {
    return sndfx.samples;
}
