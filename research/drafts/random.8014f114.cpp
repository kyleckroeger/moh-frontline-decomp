// tier A run 2026-12-02: [tB] 23 -> 21 under GC 1.3: sum = c; sum += b + a; step 1 as sum = b + (sum -= 1) on the accepted no-op pair; colours left (tracers are 1.3.2-only).
unsigned long seed[6] = { 0xf22d0e56, 0x883126e9, 0xc624dd2f, 0x0702c49c, 0x9e353f7d, 0x6fdf3b64 };



static inline unsigned char addc2(unsigned long* dst, unsigned long b, unsigned char c) {
    unsigned long const a = *dst;
    unsigned long sum = a + c;
    sum = b + sum;
    unsigned char carry;
    carry = 1;
    if (!(sum < a)) carry = 0;
    *dst = sum;
    return carry;
}
static inline unsigned char addc(unsigned long* dst, unsigned long* src, unsigned long c) {
    unsigned long sum;
    unsigned long a = *dst;
    unsigned long b = *src;
    sum = a + 1;
    sum = b + (sum -= 1);
    unsigned char carry = 0;
    if (sum < b || sum < a) carry = 1;
    *dst = sum;
    return carry;
}
extern "C" long random(void) {
    unsigned char carry = 0;
    carry = addc(&seed[4], &seed[5], carry);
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
