// random.cpp: the game's own 192-bit add-with-carry random generator (the same algorithm as the sound
// library's iSNDrandom in srandom.c). Compiled with GC 1.3 (the original keeps `addi r7,r4,0`, which 1.3.2 folds).
// Step 1's first carry-in is zero: `c = a + 1; ... b + c - 1` is the accepted no-op pair (docs/SourceForms.md) that
// leaves the original's `addi rX,rY,0`; steps 2-4 reuse the carry-in parameter as the sum.
unsigned long seed[6] = { 0xf22d0e56, 0x883126e9, 0xc624dd2f, 0x0702c49c, 0x9e353f7d, 0x6fdf3b64 };

static inline unsigned char addc2(unsigned long* dst, unsigned long b, unsigned long c) {
    unsigned long const a = *dst;
    c = (unsigned char)c;
    c += b + a;
    unsigned char carry = 1;
    if (!(c < a)) carry = 0;
    *dst = c;
    return carry;
}
static inline unsigned char addc(unsigned long* dst, unsigned long b, unsigned long a) {
    unsigned long c = a + 1;
    c = b + c - 1;
    unsigned char carry = 0;
    if (c < b || c < a) carry = 1;
    *dst = c;
    return carry;
}
extern "C" long random(void) {
    unsigned short carry = 0;
    carry = addc(&seed[4], seed[5], seed[4]);
    carry = addc2(&seed[3], seed[4], carry);
    carry = addc2(&seed[2], seed[3], carry);
    carry = addc2(&seed[1], seed[2], carry);
    unsigned long result = carry;
    result += seed[1] + seed[0];
    seed[0] = result;
    if (++seed[5] == 0 && ++seed[4] == 0 && ++seed[3] == 0 && ++seed[2] == 0 &&
        ++seed[1] == 0) {
        ++seed[0];
        ++result;
    }
    return result;
}
