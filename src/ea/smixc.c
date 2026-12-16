// mixc: add a scaled channel into a mix buffer.
extern "C" void mixc(int count, float gain, float* source, float* dest) {
    int i;

    for (i = 0; i < count; i++)
        dest[i] = dest[i] + gain * source[i];
}
