// The sound library's random generator state: six words seeded by adding a
// value to each original word (iSNDrandom steps it with add-with-carry).
unsigned int SNDIrandseedorig[6] = {0xf22d0e56, 0x883126e9, 0xc624dd2f, 0x0702c49c, 0x9e353f7d, 0x6fdf3b64};
unsigned int SNDIrandseed[6];

void SNDI_randomseed(unsigned int seed) {
    SNDIrandseed[0] = seed + SNDIrandseedorig[0];
    SNDIrandseed[1] = seed + SNDIrandseedorig[1];
    SNDIrandseed[2] = seed + SNDIrandseedorig[2];
    SNDIrandseed[3] = seed + SNDIrandseedorig[3];
    SNDIrandseed[4] = seed + SNDIrandseedorig[4];
    SNDIrandseed[5] = seed + SNDIrandseedorig[5];
}

// iSNDrandom: 192-bit add-with-carry step (GC 1.3, see the forms note in src/ea/random.cpp, same algorithm).
static inline unsigned char addc2(unsigned int* dst, unsigned int b, unsigned int c) {
    unsigned int const a = *dst;
    c = (unsigned char)c;
    c += b + a;
    unsigned char carry;
    carry = 1;
    if (!(c < a)) carry = 0;
    *dst = c;
    return carry;
}
static inline unsigned char addc(unsigned int* dst, unsigned int* src, unsigned int c, unsigned int a) {
    c = *src;
    unsigned int b = c;
    c = a + 1;
    c = b + c - 1;
    unsigned char carry = 0;
    if (c < b || c < a) carry = 1;
    *dst = c;
    return carry;
}
static inline unsigned int add0(unsigned int* dst, unsigned int b, unsigned char c) {
    unsigned int sum = c;
    unsigned int const a = *dst;
    sum += b + a;
    *dst = sum;
    return sum;
}
int iSNDrandom(void) {
    unsigned short carry = 0;
    carry = addc(&SNDIrandseed[4], &SNDIrandseed[5], carry, SNDIrandseed[4]);
    carry = addc2(&SNDIrandseed[3], SNDIrandseed[4], carry);
    carry = addc2(&SNDIrandseed[2], SNDIrandseed[3], carry);
    carry = addc2(&SNDIrandseed[1], SNDIrandseed[2], carry);
    unsigned int result = carry;
    result += SNDIrandseed[1] + SNDIrandseed[0];
    SNDIrandseed[0] = result;
    if (++SNDIrandseed[5] == 0 && ++SNDIrandseed[4] == 0 && ++SNDIrandseed[3] == 0 && ++SNDIrandseed[2] == 0 &&
        ++SNDIrandseed[1] == 0) {
        ++SNDIrandseed[0];
        ++result;
    }
    return result;
}
