/* EA's stagpat.c: SNDBANKI_playtimbre starts one timbre of a patch on the first render mode that
   has a free voice: the voice record is filled from the timbre header (pan with optional random
   spread, pitch from the root key, detune and random pitch, volume with random spread scaled by the
   play volume, fine tune, envelope and its first step, random start offsets, the play options'
   fields and the timbre's channel voices), the pitch, effect level and volume are calculated and
   the platform plays it; on failure its voices are freed and the next render mode is tried (success
   ends the search). SNDBANKI_playpatch plays a patch: it takes a new patch key that no active voice
   uses, parses the patch's timbres and starts every timbre whose volume and key ranges hold the
   play options (one random detune for the whole patch), drops the voices that are already over,
   tags the remaining voices with the patch key and marks the last one; when a timbre fails or
   nothing is left the started voices are stopped. The functions and
   SNDIPATCHHEADER/SNDPLAYOPTS/TAGGEDPATCH are named by the mangled symbols; their members are
   inferred. Locals are declared in the order that gives the original's registers; in
   SNDBANKI_playpatch one function-level 'i' serves the key search, the voice tagging and the stop
   loops (the tagging loop's 'i = 0' re-assigns it, so the compiler shares that zero with the stored
   0, as in the original). */
#include "game/SNDBank.h"
#include "game/SNDSystem.h"

struct TAGGEDPATCH;

struct SNDPLAYOPTS {
    signed char field00;
    signed char field01;
    signed char key;
    signed char volume;
    unsigned char field04;
    signed char field05;
    unsigned char unknown0006[2];
    unsigned short field08;
    short field0a;
    unsigned short field0c;
    unsigned short field0e;
    unsigned char unknown0010[2];
    unsigned short field12;
    unsigned short field14;
    unsigned short field16;
};

int SNDI_validrendermode(int*, SNDIPATCHHEADER*);
void SNDPLATFORM_getvoicerange(int, int*, int*);
int SNDVOICEI_alloc(int, int, int*, int, int);
int randrange(int);
unsigned short SNDI_pantoazimuth(int);
unsigned int iSNDrandom();
void iSNDcalcpitch(int);
void SNDI_calcfxlevel(int, int);
void iSNDcalcvol(int);
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER*, void*, int, int, int, int, int);
void SNDVOICEI_free(int);

int SNDBANKI_playtimbre(int handle, int bank, void* data, SNDPLAYOPTS* options, SNDIPATCHHEADER* header, int key,
                        int volume, int detune) {
    int iter;
    int low;
    int high;
    int result;
    int mode;
    int start;
    SNDVOICEVIEW* v;
    int voice;
    int field01;
    int field05;
    int pan;
    int level;
    int i;
    result = -9;
    start = options->field00;
    start <<= 16;
    field01 = options->field01;
    field05 = options->field05;
    iter = 0;
    while (1) {
        mode = SNDI_validrendermode(&iter, header);
        if (!mode)
            break;
        SNDPLATFORM_getvoicerange(mode, &low, &high);
        voice = SNDVOICEI_alloc(header->channels, header->priority, &result, low, high);
        if (voice >= 0) {
            v = &sndgs.voices[voice];
            pan = header->pan;
            if (header->panRandom) {
                pan += randrange(header->panRandom);
                if (pan < 0)
                    pan = 0;
                else if (pan > 127)
                    pan = 127;
            }
            v->baseAzimuth = SNDI_pantoazimuth(pan);
            v->detune = header->detune;
            v->detune -= (header->rootKey - key) * 100;
            if (detune)
                v->detune += detune;
            if (header->detuneRandom)
                v->detune += randrange(header->detuneRandom);
            v->volumeCurve = header->volumeCurve;
            v->wheelCurve = header->wheelCurve;
            v->fadeRate = 0;
            v->volume = start;
            level = header->volume;
            if (header->volumeRandom)
                level += randrange(header->volumeRandom);
            if (level > 127)
                level = 127;
            if (level < 0)
                level = 0;
            v->soundVolume = level * volume / 127;
            v->wheelRange = header->wheelRange * 100;
            v->pitchWheel = field01;
            v->envelope = header->envelope;
            v->envLevel = header->envelopeLevel << 16;
            v->envStage = 0;
            v->envStages = header->envStages;
            v->unknown52 = header->unknown0e;
            v->envTime = v->envelope[0];
            if (v->envTime < 0)
                v->envTime = 0x7fffffff;
            v->envRate = ((v->envelope[1] << 16) - v->envLevel) / v->envTime;
            v->volLfo = header->volLfo;
            v->pitchLfo = header->pitchLfo;
            v->volLfoLength = header->volLfoLength;
            v->pitchLfoLength = header->pitchLfoLength;
            v->pitchLfoDepth = header->pitchLfoDepth;
            if (header->volLfoRandom)
                v->volLfoPhase = iSNDrandom() % header->volLfoRandom;
            else
                v->volLfoPhase = 0;
            if (header->pitchLfoRandom)
                v->pitchLfoPhase = iSNDrandom() % header->pitchLfoLength;
            else
                v->pitchLfoPhase = 0;
            v->timeMult = options->field0e;
            v->pitchMult = options->field0c;
            v->pitch = 0;
            iSNDcalcpitch(voice);
            v->bank = handle;
            v->patch = bank;
            v->azimuth = v->baseAzimuth + options->field08;
            v->elevation = options->field0a;
            v->loopEnd = header->loopEnd;
            v->length = header->length;
            v->rate = header->rate;
            v->type = header->type;
            v->channelCount = header->channels;
            v->rendermode = mode;
            for (i = 0; i < header->channels; i++)
                v->azimuths[i] = header->azimuths[i];
            v->dryLevel = options->field04;
            v->fxSend = header->fxSend;
            v->fxLevel[0] = field05;
            SNDI_calcfxlevel(0, voice);
            iSNDcalcvol(voice);
            if (SNDPLATFORM_playtimbre(header, data, voice, options->field0e, options->field12, options->field14,
                                       options->field16) < 0) {
                for (i = 0; i < header->channels; i++)
                    SNDVOICEI_free(sndgs.voices[voice].channels[i]);
                result = -9;
            } else
                break;
        }
    }
    return result;
}

int SNDI_parsetimbre(void**, SNDIPATCHHEADER*);
void SNDBANKI_userdatacallback(SNDIPATCHHEADER*, int);
extern "C" int SNDover(int);
extern "C" void SNDstop(int);
int SNDVOICEI_get(int);

int SNDBANKI_playpatch(void* data, TAGGEDPATCH* patch, int handle, int bank, SNDPLAYOPTS* options) {
    int* out;
    unsigned char patchKey;
    int* h;
    void* p = patch;
    SNDVOICEVIEW* voice = 0;
    int count = 0;
    int randomized = 0;
    int detune = 0;
    int volume;
    int key;
    int result = -9;
    int more;
    SNDGSVIEW* gs;
    int handles[12];
    int i;
    SNDIPATCHHEADER header;

    if (!patch)
        return -8;
    if (!data)
        data = patch;
    key = options->key;
    volume = options->volume;
    p = (char*)patch + 4;
    static unsigned char freekey = 0;
    gs = &sndgs;
    SNDVOICEVIEW* voices = gs->voices;
    int n = gs->voiceCount;
retry:
    if (++freekey == 0)
        ++freekey;
    patchKey = freekey;
    {
        SNDVOICEVIEW* v = voices;
        for (i = 0; i < n; i++) {
            if (v->state && v->patchKey == patchKey)
                goto retry;
            v++;
        }
    }
    h = handles;
    out = h;
    do {
        more = SNDI_parsetimbre(&p, &header);
        if (!randomized) {
            if (header.detuneRange)
                detune = randrange(header.detuneRange);
            randomized = 1;
        }
        if (volume >= header.lowVelocity && volume <= header.highVelocity && key >= header.lowKey && key <= header.highKey) {
            result = SNDBANKI_playtimbre(handle, bank, data, options, &header, key, volume, detune);
            if (result < 0)
                goto stop;
            *out++ = result;
            count++;
            SNDBANKI_userdatacallback(&header, 1);
        }
    } while (more);
    {
        int* src = h;
        int* dst = h;
        int started = count;
        count = 0;
        for (int j = 0; j < started; j++) {
            if (!SNDover(*src)) {
                count++;
                *dst++ = *src;
            }
            src++;
        }
    }
    if (count == 0)
        goto stop;
    if (count == 1) {
        int index = SNDVOICEI_get(handles[0]);
        if (index >= 0) {
            SNDVOICEVIEW* single = &gs->voices[index];
            single->patchKey = 0;
            single->lastOfPatch = 0;
        }
    } else {
        for (i = 0; i < count; i++) {
            int index = SNDVOICEI_get(*h);
            if (index >= 0) {
                voice = &gs->voices[index];
                voice->patchKey = patchKey;
                voice->lastOfPatch = 0;
            }
            h++;
        }
        voice->lastOfPatch = 1;
    }
    return result;
stop:
    for (i = 0; i < count; i++) {
        SNDstop(*h);
        h++;
    }
    return result;
}
