/* sclcptch.c (0x8015df5c): iSNDdetunetolinear converts a detune in cents to
   a linear pitch factor (4096 at no detune: whole octaves double or halve it,
   the remaining cents index the sndcents table), and iSNDcalcpitch works out
   a voice's pitch - when it is not yet known, the detune plus the pitch-bend
   wheel (through the voice's bend table when it has one) and the LFO
   contribution, converted to a linear factor - and scales it by the voice's
   rate. The file is built without automatic inlining (-inline on, as sst.c
   in the same library): iSNDcalcpitch calls iSNDdetunetolinear rather than
   inlining it. sndgs and sndcents (the file's own data, declared extern here)
   are named by their symbols; sndgs's view and the voice record (128 bytes)
   are inferred. */
extern "C" char sndgs[];
extern "C" {
unsigned char sndcents[256] = {
    0, 1, 2, 2, 3, 4, 4, 5, 6, 7, 7, 8, 9, 9, 10, 11,
    12, 12, 13, 14, 14, 15, 16, 17, 17, 18, 19, 20, 20, 21, 22, 23,
    23, 24, 25, 26, 26, 27, 28, 29, 30, 30, 31, 32, 33, 33, 34, 35,
    36, 37, 37, 38, 39, 40, 41, 41, 42, 43, 44, 45, 45, 46, 47, 48,
    49, 50, 50, 51, 52, 53, 54, 55, 55, 56, 57, 58, 59, 60, 61, 61,
    62, 63, 64, 65, 66, 67, 67, 68, 69, 70, 71, 72, 73, 74, 75, 75,
    76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 86, 87, 88, 89, 90,
    91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106,
    107, 108, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 119, 120, 121, 122,
    123, 124, 125, 126, 127, 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138,
    139, 140, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 154, 155, 156,
    157, 158, 159, 160, 161, 163, 164, 165, 166, 167, 168, 169, 171, 172, 173, 174,
    175, 176, 178, 179, 180, 181, 182, 183, 185, 186, 187, 188, 189, 191, 192, 193,
    194, 196, 197, 198, 199, 200, 202, 203, 204, 205, 207, 208, 209, 210, 212, 213,
    214, 216, 217, 218, 219, 221, 222, 223, 225, 226, 227, 229, 230, 231, 232, 234,
    235, 236, 238, 239, 240, 242, 243, 245, 246, 247, 249, 250, 251, 253, 254, 255,
};
}

int iSNDdetunetolinear(int detune) {
    int scale = 4096;
    while (detune >= 1200) {
        scale <<= 1;
        detune -= 1200;
    }
    while (detune <= -1200) {
        scale >>= 1;
        detune += 1200;
    }
    int index = detune * 13981 >> 16;
    if (index < -255)
        index = -255;
    if (index < 0)
        return scale * (sndcents[index + 256] + 256) >> 9;
    return scale * (sndcents[index] + 256) >> 8;
}

/* inferred: a sound voice record (128 bytes) */
struct SNDVOICEVIEW {
    unsigned char unknown00[88];
    signed char wheel;
    unsigned char unknown59[3];
    unsigned char lfo;
    unsigned char unknown5d[11];
    signed char* wheelTable;
    unsigned char unknown6c[4];
    signed char* lfoTable;
    short lfoDepth;
    short bend;
    short detune;
    unsigned short pitch;
    unsigned short rate;
    unsigned short scaled;
};

int iSNDdetunetolinear(int);

void iSNDcalcpitch(int voice) {
    SNDVOICEVIEW* v = &(*(SNDVOICEVIEW**)(sndgs + 468))[voice];

    if (!v->pitch) {
        int detune = v->detune;
        short bend = v->bend;

        if (bend) {
            int wheel;

            if (v->wheelTable)
                wheel = v->wheelTable[v->wheel];
            else
                wheel = v->wheel;
            detune += ((wheel - 64) * bend) >> 6;
        }
        if (v->lfoTable)
            detune += (v->lfoDepth * (v->lfoTable[v->lfo] - 64)) >> 6;
        v->pitch = iSNDdetunetolinear(detune);
    }
    v->scaled = (v->pitch * v->rate) >> 12;
}
