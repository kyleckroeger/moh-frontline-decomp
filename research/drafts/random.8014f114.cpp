// tier B run 2026-12-05: [bA] 21 -> 1 (same forms as iSNDrandom.8015f934.c) under GC 1.3 (compiler_version 1.3; GC 1.3 allocator tracer scratch/loop9/bA/tr13.py).
// Steps 2-4 reuse the carry-in parameter as the sum and step 1 reuses it too (first web = *src), with a passed as
// a 4th parameter: a reused variable's later web is a late '@' temp, which gives the original's colours (nmap: 0
// mismatching nodes). Left: step 1's `add r7,r7,r3` (orig `add r7,r3,r7`, operand order of c += b).
unsigned long seed[6] = { 0xf22d0e56, 0x883126e9, 0xc624dd2f, 0x0702c49c, 0x9e353f7d, 0x6fdf3b64 };



static inline unsigned char addc2(unsigned long* dst, unsigned long b, unsigned long c) {
    unsigned long const a = *dst;
    c = (unsigned char)c;
    c += b + a;
    unsigned char carry;
    carry = 1;
    if (!(c < a)) carry = 0;
    *dst = c;
    return carry;
}
static inline unsigned char addc(unsigned long* dst, unsigned long* src, unsigned long c, unsigned long a) {
    c = *src;
    unsigned long b = c;
    c = a + 1;
    c -= 1;
    c += b;
    unsigned char carry = 0;
    if (c < b || c < a) carry = 1;
    *dst = c;
    return carry;
}
static inline unsigned long add0(unsigned long* dst, unsigned long b, unsigned char c) {
    unsigned long sum = c;
    unsigned long const a = *dst;
    sum += b + a;
    *dst = sum;
    return sum;
}
extern "C" long random(void) {
    unsigned short carry = 0;
    carry = addc(&seed[4], &seed[5], carry, seed[4]);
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
