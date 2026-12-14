// GCSW_VD, the software video display. RCMP::GCSW_VD_create allocates a GCSW_VD through the RCMP
// system's allocator hook and constructs it inline: decoder, frame, display target and buffer kept,
// and the picture centred on the target (half the target height, as the target is interlaced).
// Completing a draw releases the frame to the decoder, redrawing waits for the retrace and converts
// the frame's Y, U and V planes (stored after the header or at an offset it gives) into the display
// buffer at the position, Draw stores the frame and redraws, the scale setter is empty and the
// position setter stores integer coordinates. YUV_convert clips the destination rectangle to the
// display, skipping clipped source rows and columns in the three planes, and writes each source row
// twice through YUV_WriteRow into the uncached (0x40000000) mirror of the buffer. YUV_WriteRow packs
// Y, U and V bytes into 32-bit Y0-U-Y1-V words: one at a time until the destination is 16-byte
// aligned, then eight at a time through the write-gather pipe (0xCC008000) with single-word steps for
// the rest of the row.
//
// The functions and GCSW_VD, VIDEO_DRIVER, DECODER, FRAME, rcmp_sys and _GXRenderModeObj are named by
// the symbols and the virtual functions are declared in the order of __vt__7GCSW_VD; the members, the
// allocator hook (as in audioplayer.cpp), the constructors and the frame-header view are inferred from
// offsets.
//
// This is the whole of swvideodisplaylist.cpp, from the last function to the first: the original was
// compiled with deferred inlining, which emits functions in reverse source order.

/* inferred view */
struct _GXRenderModeObj {
    unsigned char unknown00[4];
    unsigned short fbWidth;
    unsigned short efbHeight;
};

/* inferred view of the decoded frame's header */
struct FrameHeaderView {
    unsigned char unknown00[4];
    short width;
    short height;
    unsigned char unknown08[4];
    unsigned char unknown0c_0 : 3;
    unsigned char external : 1;
    unsigned char unknown0c_1 : 4;
    unsigned char unknown0d[3];
    int dataOffset;
};

namespace RCMP {

class FRAME {
public:
    unsigned char unknown00[4];
    FrameHeaderView* header;
};

class DECODER {
public:
    void ReleaseFrame(FRAME*);
};

class RCMP_SYSTEM {
public:
    virtual ~RCMP_SYSTEM();

    void* (*m_alloc)(const char*, int, int, int, int);
    void (*m_free)(void*);
    int m_userValue;
};

extern RCMP_SYSTEM rcmp_sys;

class VIDEO_DRIVER {
public:
    VIDEO_DRIVER(DECODER* decoder) : m_decoder(decoder) {}
    virtual ~VIDEO_DRIVER() {}
    virtual void SetPosition(float, float, float) = 0;
    virtual void SetScale(float, float) = 0;
    virtual void Draw(FRAME*) = 0;
    virtual void ReDraw() = 0;
    virtual void CompleteDraw();
    static void* operator new(unsigned long size) { void* p = rcmp_sys.m_alloc("", size, 0, 0, rcmp_sys.m_userValue); return p; }
    static void operator delete(void* p) { rcmp_sys.m_free(p); }

    DECODER* m_decoder;
};

VIDEO_DRIVER* GCSW_VD_create(DECODER*, FRAME*, _GXRenderModeObj*, void*);

}

class GCSW_VD : public RCMP::VIDEO_DRIVER {
public:
    GCSW_VD(RCMP::DECODER* decoder, RCMP::FRAME* frame, _GXRenderModeObj* target, void* buffer)
        : RCMP::VIDEO_DRIVER(decoder), m_target(target), m_buffer(buffer) {
        m_frame = frame;
        FrameHeaderView* header = frame->header;
        _GXRenderModeObj* t = m_target;
        int w = header->width;
        int fw = t->fbWidth;
        int eh = t->efbHeight / 2;
        int h = header->height;
        m_x = (fw - w) / 2;
        m_y = (eh - h) / 2;
    }
    virtual ~GCSW_VD();
    virtual void SetPosition(float, float, float);
    virtual void SetScale(float, float);
    virtual void Draw(RCMP::FRAME*);
    virtual void ReDraw();
    virtual void CompleteDraw();

    RCMP::FRAME* m_frame;
    _GXRenderModeObj* m_target;
    void* m_buffer;
    int m_x;
    int m_y;
};

extern "C" void VIWaitForRetrace(void);
static int YUV_convert(unsigned char**, int, int, int, int, int, void*, int, int, int);
static void YUV_WriteRow(unsigned char*, unsigned char*, unsigned char*, char*, int);

extern "C" void GXRedirectWriteGatherPipe(void*);
extern "C" void GXRestoreWriteGatherPipe(void);

#define WG (*(volatile unsigned int*)0xCC008000)

// inferred: packs two pixels into the caller's word and stores it
static inline void Put(unsigned char* y, unsigned char* u, unsigned char* v, char* dst, int i, int j, unsigned int& p) {
    p = y[j] << 24;
    p |= u[i] << 16;
    p |= y[j + 1] << 8;
    p |= v[i];
    ((unsigned int*)dst)[i] = p;
}

RCMP::VIDEO_DRIVER* RCMP::GCSW_VD_create(DECODER* decoder, FRAME* frame, _GXRenderModeObj* target, void* buffer) {
    return new GCSW_VD(decoder, frame, target, buffer);
}

GCSW_VD::~GCSW_VD() {
}

static void YUV_WriteRow(unsigned char* y, unsigned char* u, unsigned char* v, char* dst, int width) {
    int n = width >> 1;
    int i = 0;
    int j = 0;
    unsigned int a, b, c, d;

    for (;;) {
        if (i >= n || !((int)dst & 15))
            break;
        Put(y, u, v, dst, i, j, a);
        i++;
        j = i * 2;
    }
    if (i <= n) {
        GXRedirectWriteGatherPipe(dst);
        for (;;) {
            if (i + 8 < n) {
                unsigned char* yp = y + j;
                unsigned char* up = u + i;
                unsigned char* vp = v + i;

                a = yp[0] << 24;
                b = yp[2] << 24;
                a |= yp[1] << 8;
                c = yp[4] << 24;
                c |= yp[5] << 8;
                b |= yp[3] << 8;
                d = yp[6] << 24;
                b |= up[1] << 16;
                d |= yp[7] << 8;
                c |= up[2] << 16;
                a |= up[0] << 16;
                d |= up[3] << 16;
                a |= vp[0];
                b |= vp[1];
                c |= vp[2];
                d |= vp[3];
                WG = a;
                WG = b;
                WG = c;
                WG = d;
                b = yp[10] << 24;
                a = yp[8] << 24;
                b |= yp[11] << 8;
                c = yp[12] << 24;
                c |= yp[13] << 8;
                a |= yp[9] << 8;
                a |= up[4] << 16;
                d = yp[14] << 24;
                d |= yp[15] << 8;
                b |= up[5] << 16;
                c |= up[6] << 16;
                d |= up[7] << 16;
                b |= vp[5];
                a |= vp[4];
                c |= vp[6];
                d |= vp[7];
                WG = a;
                WG = b;
                WG = c;
                WG = d;
                i += 8;
                j = i * 2;
            } else if (i < n) {
                Put(y, u, v, dst, i, j, a);
                i++;
                j = i * 2;
            } else {
                break;
            }
        }
        GXRestoreWriteGatherPipe();
    }
}

static int YUV_convert(unsigned char** planes, int x, int y, int stride, int width, int height, void* dst, int maxw, int maxh,
                       int pitch) {
    char* uncached = (char*)dst + 0x40000000;
    int halfwidth = width >> 1;
    int i;

    if (x < 0) {
        int d = -x;
        width -= d;
        planes[0] += d;
        planes[1] += d / 2;
        planes[2] += d / 2;
        x = 0;
    }
    if (y < 0) {
        int d = -y;
        int offset = d;
        offset *= stride;
        height -= d;
        planes[0] += offset;
        planes[1] += (d / 2) * (stride / 2);
        planes[2] += (d / 2) * (stride / 2);
        y = 0;
    }
    if (x + width > maxw)
        width -= x + width - maxw;
    if (y + height > maxh)
        height -= y + height - maxh;
    for (i = 0; i < height; i++) {
        unsigned char* yrow = planes[0] + i * width;
        unsigned char* urow = planes[1] + halfwidth * (i >> 1);
        unsigned char* vrow = planes[2] + halfwidth * (i >> 1);

        YUV_WriteRow(yrow, urow, vrow, uncached + x * 2 + pitch * 2 * (y + i * 2), width);
        YUV_WriteRow(yrow, urow, vrow, uncached + x * 2 + pitch * 2 * (y + (i * 2 + 1)), width);
    }
    return 0;
}

void GCSW_VD::SetPosition(float x, float y, float) {
    m_x = x;
    m_y = y;
}

void GCSW_VD::SetScale(float, float) {
}

void GCSW_VD::Draw(RCMP::FRAME* frame) {
    m_frame = frame;
    ReDraw();
}

void GCSW_VD::ReDraw() {
    unsigned short stride = (m_target->fbWidth + 15) & ~15;
    FrameHeaderView* header = m_frame->header;
    void* buffer = m_buffer;
    unsigned char* data;
    unsigned char* planes[3];
    int width;
    int height;

    if (header->external)
        data = (unsigned char*)header + header->dataOffset;
    else
        data = (unsigned char*)header + 16;
    width = header->width;
    height = header->height;
    planes[0] = data;
    planes[1] = data + width * height;
    planes[2] = planes[1] + (width / 2) * (height / 2);
    VIWaitForRetrace();
    YUV_convert(planes, m_x, m_y, width, width, height, buffer, m_target->fbWidth, m_target->efbHeight / 2, stride);
}

void GCSW_VD::CompleteDraw() {
    m_decoder->ReleaseFrame(m_frame);
    m_frame = 0;
}
