// FONT_switchcase, a file-local helper that gives the other case of an ASCII
// or Latin-1 letter (0 for any other character), the 8-bit text entry points
// (FONT_drawtexta and FONT_getrecta forward to the templated drawers for
// unsigned char text, FONT_drawtexta with no user data), and the weak
// FONT_getrectx<unsigned char> instance: the bounding box of a text in font
// units scaled by the font's scale, walking its glyphs (found through their
// table slot, else by binary search; a missing glyph tries the other case,
// then the 127 glyph, and a newline moves down one line), each placed after
// its kerning against the previous character and its offsets, advancing by
// its (wide) advance; outputs left/top/width/height (0 when empty); and the
// weak FONT_drawtextx<unsigned char>, which walks the glyphs the same way
// between the current driver's begin/end hooks, drawing each glyph through
// the driver or queuing it for the extended driver's batched draw (128 at a
// time, with the user data and a first-batch flag when given). The file
// is compiled with -inline on, -fp_contract off and -use_lmw_stmw off. FONT,
// the functions and the template names come from the mangled symbols; the
// font and glyph records (game/FontFile.h) and the local helper are inferred, as are the
// result types; the driver views are inferred from the calls. The rest of the
// file is in other units.
#include "game/FontFile.h"

/* inferred: one queued glyph of a batched draw */
struct FONTBATCH {
    FONTCHAR* glyph;
    float x;
    float y;
};

/* inferred: the current driver's glyph draw and begin/end hooks, and the
   extended driver's batched draws (with and without user data) */
struct FONTDRIVER {
    void (*draw)(FONT*, FONTCHAR*, float, float);
    void (*begin)(FONT*);
    void (*end)(FONT*);
};

struct FONTDRIVEREXT {
    void* unknown00;
    void (*drawbatch)(FONT*, FONTBATCH*, int);
    void* unknown08;
    void (*drawbatchuser)(FONT*, FONTBATCH*, int, void*, int);
    unsigned char unknown10[12];
};

extern FONTDRIVER* FONTcurrentdriver;
extern FONTDRIVEREXT FONTcurrentdriverext;

extern "C" {
void* FONT_bsearch(int, char*, int, int);
int FONT_getkern(FONT*, FONTCHAR*, unsigned char);
}

static int FONT_switchcase(int ch) {
    if (ch >= 'A' && ch <= 'Z')
        return ch + 32;
    if (ch >= 'a' && ch <= 'z')
        return ch - 32;
    if (ch >= 0xc0 && ch <= 0xd6)
        return ch + 32;
    if (ch >= 0xd8 && ch <= 0xde)
        return ch + 32;
    if (ch >= 0xe0 && ch <= 0xf6)
        return ch - 32;
    if (ch >= 0xf8 && ch <= 0xfe)
        return ch - 32;
    return 0;
}

/* inferred: a glyph by character code, from its slot when the table is
   indexed by code - 32, otherwise by binary search */
static inline FONTCHAR* FONT_findchar(FONT* font, int ch) {
    int stride = 12;
    char* table = (char*)font + font->table;
    if (font->flags & 0x40000)
        stride = 16;
    int count = font->count;
    if (ch - 32 < count) {
        FONTCHAR* glyph = (FONTCHAR*)(table + (ch - 32) * stride);
        if (glyph->code == ch)
            return glyph;
    }
    return (FONTCHAR*)FONT_bsearch(ch, table, count, stride);
}

template <class T> void FONT_drawtextx(FONT* font, float x, float y, const T* text, void* user) {
    FONTBATCH batch[128];
    float scaleX;
    float scaleY;
    float startX;
    int count = 0;
    int first = 1;
    int prev = 0;
    startX = x;
    if (FONTcurrentdriver->begin)
        FONTcurrentdriver->begin(font);
    scaleX = font->m_scaleX;
    scaleY = font->m_scaleY;
    while (*text) {
        FONTCHAR* glyph = FONT_findchar(font, *text);
        if (!glyph) {
            if (*text == '\n') {
                prev = 0;
                text++;
                x = startX;
                y += (int)(scaleY * (font->ascent + font->descent));
                continue;
            }
            int other = FONT_switchcase(*text);
            if (other)
                glyph = FONT_findchar(font, other);
            if (!glyph)
                glyph = FONT_findchar(font, 127);
            if (!glyph) {
                text++;
                continue;
            }
        }
        int kern = FONT_getkern(font, glyph, prev);
        x += kern * scaleX;
        if (FONTcurrentdriverext.drawbatch) {
            FONTBATCH* entry = &batch[count++];
            entry->glyph = glyph;
            entry->x = x;
            entry->y = y;
            if (count == 128) {
                if (user) {
                    FONTcurrentdriverext.drawbatchuser(font, batch, count, user, first);
                    first = 0;
                } else {
                    FONTcurrentdriverext.drawbatch(font, batch, count);
                }
                count = 0;
            }
        } else {
            FONTcurrentdriver->draw(font, glyph, x, y);
        }
        if (font->flags & 0x40000)
            x += glyph->wideAdvance * scaleX;
        else
            x += glyph->advance * scaleX;
        prev = *text;
        text++;
    }
    if (count) {
        if (user)
            FONTcurrentdriverext.drawbatchuser(font, batch, count, user, first);
        else
            FONTcurrentdriverext.drawbatch(font, batch, count);
    }
    if (FONTcurrentdriver->end)
        FONTcurrentdriver->end(font);
}

template <class T> void FONT_getrectx(FONT* font, const T* text, float* x, float* y, float* w, float* h) {
    float scaleX = font->m_scaleX;
    float scaleY = font->m_scaleY;
    float penX = 0.0f;
    float penY = 0.0f;
    float minX = 1.0e7f;
    float maxX = -1.0e7f;
    float minY = 1.0e7f;
    float maxY = -1.0e7f;
    int prev = 0;
    while (*text) {
        FONTCHAR* glyph = FONT_findchar(font, *text);
        if (!glyph) {
            if (*text == '\n') {
                prev = 0;
                text++;
                penX = 0.0f;
                penY += (int)(scaleY * (font->ascent + font->descent));
                continue;
            }
            int other = FONT_switchcase(*text);
            if (other)
                glyph = FONT_findchar(font, other);
            if (!glyph)
                glyph = FONT_findchar(font, 127);
            if (!glyph) {
                text++;
                continue;
            }
        }
        int kern = FONT_getkern(font, glyph, prev);
        penX += kern * scaleX;
        float left = penX + glyph->xOffset * scaleX;
        float top = penY + glyph->yOffset * scaleY;
        if (left < minX)
            minX = left;
        if (top < minY)
            minY = top;
        float right = left + glyph->width * scaleX;
        float bottom = top + glyph->height * scaleY;
        if (right > maxX)
            maxX = right;
        if (bottom > maxY)
            maxY = bottom;
        if (font->flags & 0x40000)
            penX += glyph->wideAdvance * scaleX;
        else
            penX += glyph->advance * scaleX;
        prev = *text;
        text++;
    }
    if (x)
        *x = maxX > minX ? minX : 0.0f;
    if (y)
        *y = maxY > minY ? minY : 0.0f;
    if (w)
        *w = maxX > minX ? maxX - minX : 0.0f;
    if (h)
        *h = maxY > minY ? maxY - minY : 0.0f;
}

extern "C" {
int FONT_drawtexta(FONT* font, float x, float y, const unsigned char* text) {
    FONT_drawtextx<unsigned char>(font, x, y, text, 0);
}

int FONT_getrecta(FONT* font, const unsigned char* text, float* x, float* y, float* w, float* h) {
    FONT_getrectx<unsigned char>(font, text, x, y, w, h);
}
}
