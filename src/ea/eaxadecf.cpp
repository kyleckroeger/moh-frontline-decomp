// decodexac and SND::CEAXABLKDecf, the EA-XA block decoder to float samples.
// decodexac decodes a request's 15-byte blocks (a filter/shift byte and 14
// bytes of two 4-bit codes) into float samples through the filter
// coefficients (xafilterf) and the per-shift sample table (xatablef), keeping
// the last two samples in the request. CEAXABLKDecf: allocation
// through the CODA hooks, construction, feeding a block of input and decoding,
// and the decoder state accessors (GetState returns the two previous samples
// by value, SetState restores them). CEAXABLKDecf, XAFSTATE, MXAPACKETF and
// decodexac are named by the mangled symbols; the members are inferred from
// offsets and are not original.
namespace SND {
extern void* (*CODANew)(unsigned long);
extern void (*CODADelete)(void*);

/* inferred: a decode request */
struct MXAPACKETF {
    int count;
    float previous;
    float previous2;
    unsigned char* in;
    float* out;
};

/* The XA ADPCM filter coefficients and the per-shift sample table. */
float xafilterf[8] = {0.0f, 0.9375f, 1.796875f, 1.53125f, 0.0f, 0.0f, -0.8125f, -0.859375f};

float xatablef[256] = {
    0.0f, 4096.0f, 8192.0f, 12288.0f, 16384.0f, 2.048e+04f, 24576.0f, 28672.0f,
    -32768.0f, -28672.0f, -24576.0f, -2.048e+04f, -16384.0f, -12288.0f, -8192.0f, -4096.0f,
    0.0f, 2048.0f, 4096.0f, 6144.0f, 8192.0f, 1.024e+04f, 12288.0f, 14336.0f,
    -16384.0f, -14336.0f, -12288.0f, -1.024e+04f, -8192.0f, -6144.0f, -4096.0f, -2048.0f,
    0.0f, 1024.0f, 2048.0f, 3072.0f, 4096.0f, 5.12e+03f, 6144.0f, 7168.0f,
    -8192.0f, -7168.0f, -6144.0f, -5.12e+03f, -4096.0f, -3072.0f, -2048.0f, -1024.0f,
    0.0f, 512.0f, 1024.0f, 1536.0f, 2048.0f, 2.56e+03f, 3072.0f, 3584.0f,
    -4096.0f, -3584.0f, -3072.0f, -2.56e+03f, -2048.0f, -1536.0f, -1024.0f, -512.0f,
    0.0f, 256.0f, 512.0f, 768.0f, 1024.0f, 1.28e+03f, 1536.0f, 1792.0f,
    -2048.0f, -1792.0f, -1536.0f, -1.28e+03f, -1024.0f, -768.0f, -512.0f, -256.0f,
    0.0f, 128.0f, 256.0f, 384.0f, 512.0f, 6.4e+02f, 768.0f, 896.0f,
    -1024.0f, -896.0f, -768.0f, -6.4e+02f, -512.0f, -384.0f, -256.0f, -128.0f,
    0.0f, 64.0f, 128.0f, 192.0f, 256.0f, 3.2e+02f, 384.0f, 448.0f,
    -512.0f, -448.0f, -384.0f, -3.2e+02f, -256.0f, -192.0f, -128.0f, -64.0f,
    0.0f, 32.0f, 64.0f, 96.0f, 128.0f, 1.6e+02f, 192.0f, 224.0f,
    -256.0f, -224.0f, -192.0f, -1.6e+02f, -128.0f, -96.0f, -64.0f, -32.0f,
    0.0f, 16.0f, 32.0f, 48.0f, 64.0f, 8e+01f, 96.0f, 112.0f,
    -128.0f, -112.0f, -96.0f, -8e+01f, -64.0f, -48.0f, -32.0f, -16.0f,
    0.0f, 8.0f, 16.0f, 24.0f, 32.0f, 4e+01f, 48.0f, 56.0f,
    -64.0f, -56.0f, -48.0f, -4e+01f, -32.0f, -24.0f, -16.0f, -8.0f,
    0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 2e+01f, 24.0f, 28.0f,
    -32.0f, -28.0f, -24.0f, -2e+01f, -16.0f, -12.0f, -8.0f, -4.0f,
    0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 1e+01f, 12.0f, 14.0f,
    -16.0f, -14.0f, -12.0f, -1e+01f, -8.0f, -6.0f, -4.0f, -2.0f,
    0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f,
    -8.0f, -7.0f, -6.0f, -5.0f, -4.0f, -3.0f, -2.0f, -1.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};

void decodexac(MXAPACKETF* packet) {
    unsigned char* start = packet->in;
    packet->out[-2] = packet->previous2;
    packet->out[-1] = packet->previous;
    while (packet->count > 0) {
        float* filter;
        int ix;
        float c0;
        float c1;
        int i;

        filter = &xafilterf[*packet->in >> 4];
        packet->count -= 28;
        c0 = filter[0];
        ix = (*packet->in & 0xF) * 16;
        c1 = filter[4];
        packet->in++;
        for (i = 0; i < 14; i++) {
            unsigned char b = packet->in[i];
            float* out = packet->out;
            out[0] = out[-2] * c1 + (out[-1] * c0 + (&xatablef[ix])[b >> 4]);
            out = packet->out;
            out[1] = out[-1] * c1 + (out[0] * c0 + (&xatablef[ix])[b & 0xF]);
            packet->out += 2;
        }
        packet->in += 14;
    }
    packet->previous2 = packet->out[-2];
    packet->previous = packet->out[-1];
    packet->in = start;
}

struct XAFSTATE {
    float previous0;
    float previous1;
};

class CEAXABLKDecf {
public:
    CEAXABLKDecf();
    void* operator new(unsigned long);
    void operator delete(void*);
    int Feed(void*, int, int);
    int Decode(float**, int);
    XAFSTATE GetState();
    void SetState(XAFSTATE*);

    int field0;
    int field4;
    int m_frames;
    int m_bytes;
    float* m_read;
    char field14[16];
    float m_buffer[28];
    int m_count;
    XAFSTATE m_state;
    void* m_data;
    float* m_out;
};

// GetState and SetState follow Decode in their own unit.

void* CEAXABLKDecf::operator new(unsigned long size) {
    return CODANew(size);
}

void CEAXABLKDecf::operator delete(void* p) {
    CODADelete(p);
}

CEAXABLKDecf::CEAXABLKDecf() {
    m_bytes = 0;
    m_frames = 0;
    field4 = 0;
    m_state.previous0 = 0.0f;
    m_state.previous1 = 0.0f;
}

int CEAXABLKDecf::Feed(void* data, int bytes, int frames) {
    if (!data)
        return -1;
    if (m_frames)
        return -1;
    m_frames = frames;
    m_bytes = bytes;
    m_data = data;
    return 0;
}

// The original calls decodexac here; the pragma keeps it out of line.
#pragma dont_inline on
int CEAXABLKDecf::Decode(float** out, int count) {
    int const wanted = count;
    int done = 0;
    int remaining;
    int rest;
    int i;
    m_out = *out;
    if (!m_frames)
        return 0;
    remaining = wanted < m_frames ? wanted : m_frames;
    if (field4) {
        int n = field4 <= remaining ? field4 : remaining;
        for (i = 0; i < n; i++) {
            *m_out = *m_read;
            m_out++;
            m_read++;
        }
        done = n;
        remaining -= n;
        m_frames -= n;
        field4 -= n;
    }
    {
        int samples = remaining / 28 * 28;
        m_count = samples;
        rest = remaining - m_count;
        if (m_count > 0) {
            decodexac((MXAPACKETF*)&m_count);
            done += samples;
            m_frames -= samples;
            m_data = (char*)m_data + samples / 28 * 15;
        }
    }
    if (rest > 0) {
        float* save = m_out;
        m_out = m_buffer;
        m_count = rest;
        decodexac((MXAPACKETF*)&m_count);
        m_frames -= rest;
        m_data = (char*)m_data + 15;
        m_read = m_out + m_count;
        field4 = -m_count;
        m_out -= 28;
        for (i = 0; i < rest; i++)
            save[i] = m_out[i];
        done += rest;
    }
    if (m_frames <= 0)
        field4 = 0;
    return done;
}

#pragma dont_inline reset

XAFSTATE CEAXABLKDecf::GetState() {
    XAFSTATE state;

    state.previous0 = m_state.previous0;
    state.previous1 = m_state.previous1;
    return state;
}

void CEAXABLKDecf::SetState(XAFSTATE* state) {
    m_state = *state;
}
}
