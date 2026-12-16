// UISStack.c (0x80085a8c, whole file): UISStackProcess, the UI script
// interpreter. A screen script is byte code run on a downward-addressed
// parameter stack (UISStackInfo_t: pc at +16, stack top at +12); each opcode
// byte selects one case. The opcode numbers, the called functions and the
// type names come from the mangled symbols and the original jump table; the
// operand meanings, record views and field names are inferred. Operands are
// big-endian immediates read byte by byte from the script. The case order is
// the original code layout order. Case 0x6a is a no-op (an int-to-pointer
// conversion of the top slot).
#include <string.h>
#include "game/UIStudio.h"
#include "game/UISString_t.h"

void UISAddThreadAction(UISInfo_t*, UISThreadActionT, UISThreadGroupInfoT*, long, UISParam_t*);
void UISLoadRateFnc(UISInfo_t*, UISScreen_t*, UISControlInfo_t*, unsigned long, unsigned char*, unsigned long);
void UISUnloadRateFnc(UISInfo_t*, UISControlInfo_t*, unsigned long);
void UISLoadAdvRateFnc(UISInfo_t*, UISScreen_t*, UISControlInfo_t*, UISControlInfo_t*, unsigned long, unsigned char*,
                       unsigned char*, unsigned long, float, unsigned long);
unsigned long UISFindRateFnc(UISInfo_t*, UISControlInfo_t*, unsigned long);
UISControlInfo_t* UISFindSiblingEnableControl(UISScreen_t*, UISControlInfo_t*);
void UISStringFormat(UISScrData_t*, UISString_t*, UISString_t*, unsigned long, UISParam_t*);
void UISUpdateVisibility(UISInfo_t*, UISScreen_t*, unsigned long, void*, unsigned long);

static UISParam_t uisFormatStringStack[20];
// The file's globals in the original's section order.
unsigned char uisEventNotProcess;
extern unsigned char uisEventNotProcess;

#define LONGC(v)                           \
    {                                      \
        unsigned char b0 = *stack->pc;     \
        stack->pc++;                       \
        unsigned char b1 = *stack->pc;     \
        stack->pc++;                       \
        unsigned char b2 = *stack->pc;     \
        stack->pc++;                       \
        unsigned char b3 = *stack->pc;     \
        stack->pc++;                       \
        v = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3; \
    }
#define LONG(v)                            \
    {                                      \
        unsigned long b0 = *stack->pc;     \
        stack->pc++;                       \
        unsigned long b1 = *stack->pc;     \
        stack->pc++;                       \
        unsigned long b2 = *stack->pc;     \
        stack->pc++;                       \
        unsigned long b3 = *stack->pc;     \
        stack->pc++;                       \
        v = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3; \
    }
inline short ReadShort(UISStackInfo_t* stack) {
    unsigned long b1;
    unsigned long b0 = *stack->pc;
    stack->pc++;
    b1 = *stack->pc;
    stack->pc++;
    return (b0 << 8) | b1;
}
#define SHORT() ReadShort(stack)
#define POP() (*--stack->sp)
#define PUSH(m, x) stack->sp->m = (x); stack->sp++

inline unsigned char* UISScrAddr(UISScreen_t* screen, long offset) {
    return (unsigned char*)screen->data + offset;
}
long UISStackProcess(UISInfo_t* info, UISParam_t* param, UISStackInfo_t* stack, UISScreen_t* screen,
                     UISControlInfo_t* control) {
    UISThreadGroupInfoT group;
    long bits;
    UISParam_t arg;
    UISParam_t value;
    while (stack->pc != 0) {
        UISParam_t* sp = stack->sp;
        unsigned char op = *stack->pc;
        stack->pc++;
        switch (op) {
        case 2:
        case 0x71: {
            unsigned char count = *stack->pc;
            stack->pc++;
            UISParam_t* params = stack->sp - count;
            group.screen.group = params[-1].u;
            group.screen.id = params[-1].u >> 16;
            group.screen.parentGroup = screen->group;
            group.screen.parentId = screen->id;
            UISAddThreadAction(info, (UISThreadActionT)0, &group, count, params);
            while (count--)
                stack->sp--;
            stack->sp--;
            break;
        }
        case 3: {
            long l8 = POP().value;
            unsigned long v = POP().u;
            unsigned short lo = v;
            unsigned short hi = v >> 16;
            if (lo == 0xffff) {
                lo = screen->group;
                hi = screen->id;
            }
            group.screen.group = lo;
            group.screen.id = hi;
            group.control.control = l8;
            UISAddThreadAction(info, (UISThreadActionT)1, &group, 0, 0);
            break;
        }
        case 8: {
            unsigned long v = POP().u;
            unsigned short lo = v;
            unsigned short hi = v >> 16;
            if (lo == 0xffff) {
                lo = screen->group;
                hi = screen->id;
            }
            group.screen.group = lo;
            group.screen.id = hi;
            UISAddThreadAction(info, (UISThreadActionT)3, &group, 0, 0);
            break;
        }
        case 88: {
            unsigned char kind = *stack->pc;
            stack->pc++;
            unsigned char* a = 0;
            unsigned char* b = 0;
            UISControlInfo_t* c0 = (UISControlInfo_t*)POP().p;
            UISControlInfo_t* c1 = (UISControlInfo_t*)POP().p;
            if (kind >= 5) {
                if (kind >= 6)
                    b = UISScrAddr(screen, POP().value);
                a = UISScrAddr(screen, POP().value);
            }
            unsigned long u0 = POP().u;
            float f = POP().f;
            unsigned long u1 = POP().u;
            unsigned long x = POP().u;
            UISLoadAdvRateFnc(info, screen, c0, c1, x, a, b, u0, f, u1);
            break;
        }
        case 6: {
            UISControlInfo_t* c = (UISControlInfo_t*)POP().p;
            unsigned long b = POP().u;
            unsigned char* x = UISScrAddr(screen, POP().value);
            unsigned long a = POP().u;
            UISLoadRateFnc(info, screen, c, a, x, b);
            break;
        }
        case 7: {
            UISControlInfo_t* a = (UISControlInfo_t*)POP().p;
            UISUnloadRateFnc(info, a, POP().u);
            break;
        }
        case 10: {
            long n = POP().value;
            long idx = POP().value;
            long b = POP().value;
            long a = POP().value;
            UISParam_t* params = stack->sp - n;
            info->plugins[idx]((void*)a, b, n, params, params - 1);
            break;
        }
        case 0x76: {
            long n = POP().value;
            stack->sp--;
            UISParam_t* params = stack->sp - n;
            *(long*)&group = params[0].value;
            UISAddThreadAction(info, (UISThreadActionT)9, &group, n, params + 1);
            break;
        }
        case 11: {
            unsigned short id0 = screen->group;
            unsigned short id1 = screen->id;
            long n = POP().value;
            stack->sp--;
            UISParam_t* params = stack->sp - n;
            info->message(params[0].value, id0, id1, n, params + 1, params - 1);
            break;
        }
        case 12: {
            long n = POP().value;
            *(long*)&group = POP().value;
            group.control.list = POP().value;
            UISAddThreadAction(info, (UISThreadActionT)7, &group, n, stack->sp - n);
            break;
        }
        case 13:
            sp->p = screen->data;
            stack->sp++;
            break;
        case 14: {
            UISString_t* dst = POP().string;
            UISString_t* src = POP().string;
            unsigned long n = POP().u;
            if (dst->length < n)
                n = dst->length;
            if (src->length < n)
                n = src->length;
            strncpy(dst->chars, src->chars, n);
            break;
        }
        case 15:
        case 16: {
            long v;
            LONG(v);
            PUSH(value, v);
            break;
        }
        case 17: {
            LONG(bits);
            PUSH(f, *(float*)&bits);
            break;
        }
        case 18:
            sp[-1].value = (long)sp[-1].f;
            break;
        case 19:
            sp[-1].f = (float)sp[-1].value;
            break;
        case 20:
            sp[-2].value = (long)sp[-2].f;
            break;
        case 21:
            sp[-2].f = (float)sp[-2].value;
            break;
        case 106:
            sp[-1].p = (void*)sp[-1].value;
            break;
        case 24:
            sp[-1].value = *sp[-1].words;
            break;
        case 25:
            *sp[-1].words = sp[-2].value;
            stack->sp -= 2;
            break;
        case 105:
            sp[-1].p = &sp[sp[-1].value - 1];
            break;
        case 26:
            sp[-1] = (sp - 1)[sp[-1].value];
            break;
        case 27:
            {
                long idx = sp[-1].value - 1;
                sp[idx].value = sp[-2].value;
            }
            stack->sp -= 2;
            break;
        case 28: {
            unsigned long a = POP().u;
            unsigned long b = POP().u;
            PUSH(u, a & b);
            break;
        }
        case 29: {
            unsigned long a = POP().u;
            unsigned long b = POP().u;
            PUSH(u, a | b);
            break;
        }
        case 30: {
            unsigned long a = POP().u;
            PUSH(u, ~a);
            break;
        }
        case 31: {
            long a = POP().value;
            long b = POP().value;
            PUSH(value, a && b);
            break;
        }
        case 32: {
            long a = POP().value;
            long b = POP().value;
            PUSH(value, a || b);
            break;
        }
        case 33: {
            long a = POP().value;
            PUSH(value, !a);
            break;
        }
        case 34:
            sp[-1].value = __abs(sp[-1].value);
            break;
        case 35: {
            float a = POP().f;
            PUSH(f, a < 0.0f ? -a : a);
            break;
        }
        case 36:
            stack->sp[-1].value = -sp[-1].value;
            break;
        case 37:
            sp[-2].value += sp[-1].value;
            stack->sp--;
            break;
        case 38:
            stack->sp[-2].value -= stack->sp[-1].value;
            stack->sp--;
            break;
        case 39:
            sp[-2].value *= sp[-1].value;
            stack->sp--;
            break;
        case 40:
            sp[-2].value /= sp[-1].value;
            stack->sp--;
            break;
        case 41: {
            float a = POP().f;
            PUSH(f, -a);
            break;
        }
        case 42:
            sp[-2].f += sp[-1].f;
            stack->sp--;
            break;
        case 43:
            sp[-2].f -= sp[-1].f;
            stack->sp--;
            break;
        case 44:
            sp[-2].f *= sp[-1].f;
            stack->sp--;
            break;
        case 45:
            sp[-2].f /= sp[-1].f;
            stack->sp--;
            break;
        case 46:
            sp[-1].value++;
            break;
        case 47:
            sp[-1].value--;
            break;
        case 48:
            sp[-1].f += 1.0f;
            break;
        case 49:
            sp[-1].f -= 1.0f;
            break;
        case 50:
            sp[-2].value = sp[-1].value <= sp[-2].value;
            stack->sp--;
            break;
        case 51:
            sp[-2].value = sp[-1].value >= sp[-2].value;
            stack->sp--;
            break;
        case 52:
            sp[-2].value = sp[-1].value < sp[-2].value;
            stack->sp--;
            break;
        case 53:
            sp[-2].value = sp[-1].value > sp[-2].value;
            stack->sp--;
            break;
        case 54:
            sp[-2].value = sp[-1].value == sp[-2].value;
            stack->sp--;
            break;
        case 55:
            sp[-2].value = sp[-1].value != sp[-2].value;
            stack->sp--;
            break;
        case 56:
            sp[-2].value = sp[-1].f <= sp[-2].f;
            stack->sp--;
            break;
        case 57:
            sp[-2].value = sp[-1].f >= sp[-2].f;
            stack->sp--;
            break;
        case 58:
            sp[-2].value = sp[-1].f < sp[-2].f;
            stack->sp--;
            break;
        case 59:
            sp[-2].value = sp[-1].f > sp[-2].f;
            stack->sp--;
            break;
        case 60:
            sp[-2].value = sp[-1].f == sp[-2].f;
            stack->sp--;
            break;
        case 61:
            sp[-2].value = sp[-1].f != sp[-2].f;
            stack->sp--;
            break;
        case 62: {
            long offset = POP().value;
            if (POP().u != 0)
                stack->pc += offset;
            break;
        }
        case 63: {
            long offset = POP().value;
            if (POP().u == 0)
                stack->pc += offset;
            break;
        }
        case 64:
            {
                long offset = POP().value;
                stack->pc += offset;
            }
            break;
        case 65:
            sp[0] = sp[-1];
            stack->sp++;
            break;
        case 66:
            stack->sp--;
            break;
        case 67: {
            long offset;
            LONG(offset);
            PUSH(p, stack->pc);
            stack->pc = (unsigned char*)screen->data + offset;
            break;
        }
        case 68:
            stack->pc = (unsigned char*)POP().p;
            break;
        case 69: {
            unsigned char count = *stack->pc;
            stack->pc++;
            unsigned long id = *(unsigned long*)(*POP().words + (long)screen->data);
            if (id != -1) {
                group.screen.group = id;
                group.screen.id = id >> 16;
                group.screen.parentGroup = screen->group;
                group.screen.parentId = screen->id;
                UISAddThreadAction(info, (UISThreadActionT)0, &group, count, stack->sp - count);
                while (count--)
                    stack->sp--;
            }
            break;
        }
        case 70: {
            long v;
            long* entry = (long*)(*POP().words + (long)screen->data);
            if (POP().value < entry[0]) {
                v = entry[1] + (long)screen->data;
                group.control.index = 0;
                group.control.done = 0;
                group.control.control = v;
                group.control.list = (long)(entry);
                group.screen.screenGroup = screen->group;
                group.screen.screenId = screen->id;
                UISAddThreadAction(info, (UISThreadActionT)6, &group, 0, 0);
            }
            break;
        }
        case 9:
            group.control.control = (long)UISFindSiblingEnableControl(screen, control);
            group.control.index = 0;
            group.control.done = 0;
            group.control.list = 0;
            group.screen.screenGroup = screen->group;
            group.screen.screenId = screen->id;
            UISAddThreadAction(info, (UISThreadActionT)5, &group, 0, 0);
            break;
        case 71: {
            long v = POP().value;
            long* list = POP().words;
            arg.value = POP().value;
            long* entry = (long*)(*list + (long)screen->data);
            if (arg.value < entry[0]) {
                long c = entry[arg.value + 2];
                UISControlInfo_t* ctl = (UISControlInfo_t*)(c + (long)screen->data);
                if (control != ctl || ctl->enable == 0) {
                    group.control.index = v;
                    group.control.done = 0;
                    group.control.control = (long)ctl;
                    group.control.list = (long)(entry);
                    group.screen.screenGroup = screen->group;
                    group.screen.screenId = screen->id;
                    UISAddThreadAction(info, (UISThreadActionT)5, &group, 1, &arg);
                }
            }
            break;
        }
        case 72:
            group.screen.group = screen->parentGroup;
            group.screen.id = screen->parentId;
            UISAddThreadAction(info, (UISThreadActionT)3, &group, 0, 0);
            break;
        case 73: {
            UISString_t* s = POP().string;
            if (s != 0)
                stack->sp[-1].value = s->length;
            else
                stack->sp[-1].value = 0;
            break;
        }
        case 74: {
            long c = 0;
            unsigned long index = POP().u;
            UISString_t* s = POP().string;
            if (s != 0 && index < s->length)
                c = s->chars[index];
            stack->sp[-1].value = c;
            break;
        }
        case 75: {
            long c = POP().value;
            unsigned long index = POP().u;
            UISString_t* s = POP().string;
            if (s != 0 && index < s->length)
                s->chars[index] = c;
            break;
        }
        case 76: {
            unsigned long n = POP().u;
            for (unsigned long i = 0; i < n; i++) {
                if (i < 20)
                    uisFormatStringStack[n - i - 1] = POP();
                else
                    stack->sp--;
            }
            UISString_t* fmt = POP().string;
            UISString_t* dst = POP().string;
            UISStringFormat(screen->data, dst, fmt, n, uisFormatStringStack);
            break;
        }
        case 77:
            value = POP();
            *(long*)&group = POP().value;
            UISAddThreadAction(info, (UISThreadActionT)2, &group, 1, &value);
            break;
        case 78:
            stack->pc += 4;
            break;
        case 82: {
            long t = stack->sp[-1].value;
            stack->sp[-1].value = stack->sp[-2].value;
            stack->sp[-2].value = t;
            break;
        }
        case 79:
            uisEventNotProcess = 0;
            break;
        case 80:
            uisEventNotProcess = 1;
            break;
        case 81:
        case 0x70: {
            unsigned long n;
            unsigned char count = *stack->pc;
            stack->pc++;
            n = info->modalCount;
            if (n < info->modalCapacity) {
                UISParam_t* params = stack->sp - count;
                group.screen.group = params[-1].u;
                group.screen.id = params[-1].u >> 16;
                group.screen.parentGroup = screen->group;
                group.screen.parentId = screen->id;
                UISAddThreadAction(info, (UISThreadActionT)0, &group, count, params);
                while (count--)
                    stack->sp--;
                stack->sp--;
                UISModal_t* saved = &info->modals[n];
                saved->saved.pc = stack->pc;
                saved->saved.sp = stack->sp;
                saved->saved.base = stack->base;
                saved->saved.end = stack->end;
                saved->saved.start = stack->start;
                saved->param = param;
                saved->stack = stack;
                stack->base = saved->saved.sp;
                saved->group = group.screen.group;
                saved->id = group.screen.id;
                saved->from = screen;
                saved->control = control;
                info->modalCount++;
                return 3;
            }
            while (count--)
                stack->sp--;
            break;
        }
        case 84:
            {
                long v = POP().value;
                group.control.index = 0;
                group.control.done = 0;
                group.control.control = v;
                group.control.list = 0;
            }
            group.screen.screenGroup = screen->group;
            group.screen.screenId = screen->id;
            UISAddThreadAction(info, (UISThreadActionT)5, &group, 0, 0);
            break;
        case 85:
        case 0x6b: {
            long offset;
            LONG(offset);
            short index = SHORT();
            UISParam_t* top = stack->sp;
            offset += top[index].value;
            if (op == 0x6b) {
                top->value = offset;
                stack->sp++;
            } else {
                *top = *(UISParam_t*)offset;
                stack->sp++;
            }
            break;
        }
        case 86: {
            long offset;
            LONG(offset);
            short index = SHORT();
            offset += stack->sp[index].value;
            *(long*)offset = sp[-1].value;
            stack->sp--;
            break;
        }
        case 87: {
            long offset;
            LONG(offset);
            short index = SHORT();
            offset += stack->sp[index].value;
            stack->sp->value = offset;
            stack->sp++;
            break;
        }
        case 90:
            sp[-2].value %= sp[-1].value;
            stack->sp--;
            break;
        case 91:
        case 93:
        case 95:
        case 97:
        case 0x6c:
        case 0x6d:
        case 0x6e: {
            long* array = 0;
            long index = 0;
            long scale = 1;
            long dims;
            long extra = 0;
            switch (op) {
            case 97:
                extra = 1;
                array = sp[sp[-1].value - 1].words;
                break;
            case 91:
            case 0x6c:
                extra = 1;
                array = &sp[sp[-1].value - 1].value;
                break;
            case 93:
            case 0x6d:
                array = sp[-1].words;
                extra = 1;
                break;
            case 95:
            case 0x6e: {
                extra = 0;
                long offset;
                LONG(offset);
                short slot = SHORT();
                offset += stack->sp[slot].value;
                array = (long*)offset;
                break;
            }
            }
            dims = array[0];
            for (long i = 1; i <= dims; i++) {
                long size = array[i];
                long sub = sp[-(i + extra)].value;
                if (sub >= size || sub < 0)
                    sub = size - 1;
                index += scale * sub;
                scale *= size;
            }
            if (op == 0x6c || op == 0x6d || op == 0x6e)
                sp[-(dims + extra)].p = &array[1 + dims + index];
            else
                sp[-(dims + extra)].value = array[1 + dims + index];
            stack->sp -= dims - (1 - extra);
            break;
        }
        case 92:
        case 94:
        case 96:
        case 98: {
            long i;
            long* array = 0;
            long index = 0;
            long scale = 1;
            long extra = 0;
            long dims;
            switch (op) {
            case 98:
                extra = 1;
                array = sp[sp[-1].value - 1].words;
                break;
            case 92:
                extra = 1;
                array = &sp[sp[-1].value - 1].value;
                break;
            case 94:
                array = sp[-1].words;
                extra = 1;
                break;
            case 96: {
                extra = 0;
                long offset;
                LONG(offset);
                short slot = SHORT();
                offset += stack->sp[slot].value;
                array = (long*)offset;
                break;
            }
            }
            dims = array[0];
            for (i = 1; i <= dims; i++) {
                long size = array[i];
                long sub = sp[-(1 + i + extra)].value;
                if (sub >= size || sub < 0)
                    sub = size - 1;
                index += scale * sub;
                scale *= size;
            }
            array[1 + dims + index] = sp[-1 - extra].value;
            stack->sp -= 1 + dims + extra;
            break;
        }
        case 99: {
            long n;
            LONGC(n);
            for (long i = 0; i < n; i++)
                sp[i] = sp[-1];
            stack->sp += n;
            break;
        }
        case 100:
        {
            long n;
            LONGC(n);
            stack->sp -= n;
        }
            break;
        case 101: {
            long i;
            long n;
            LONGC(n);
            for (i = 0; i < n; i++)
                sp[i] = sp[i - n];
            stack->sp += n;
            break;
        }
        case 102:
        case 103:
        case 104: {
            long* array = 0;
            long dims;
            long total = 1;
            long extra = 0;
            int i;
            switch (op) {
            case 102:
                extra = 1;
                array = &sp[sp[-1].value - 1].value;
                break;
            case 103:
                array = sp[-1].words;
                extra = 1;
                break;
            case 104: {
                extra = 0;
                long offset;
                LONG(offset);
                short slot = SHORT();
                offset += stack->sp[slot].value;
                array = (long*)offset;
                break;
            }
            }
            dims = array[0];
            for (i = 1; i <= dims; i++)
                total *= array[i];
            for (i = 0; i < total; i++)
                array[1 + dims + i] = sp[-1 - extra].value;
            stack->sp -= extra + 1;
            break;
        }
        case 111:
            {
                unsigned long n = sp[-1].u;
                if (n < screen->data->mapCount)
                    sp[-1].p = (char*)(UISMapView*)screen->data->maps + n * 12;
                else
                    sp[-1].value = 0;
            }
            break;
        case 89: {
            long offset;
            LONG(offset);
            short index = SHORT();
            unsigned char show = *stack->pc;
            stack->pc++;
            offset += stack->sp[index].value;
            UISUpdateVisibility(info, screen, show, (void*)offset, sp[-1].u);
            stack->sp--;
            break;
        }
        case 0x73: {
            UISControlInfo_t* c = (UISControlInfo_t*)POP().p;
            unsigned long r = UISFindRateFnc(info, c, POP().u);
            PUSH(value, info->rateCount > r);
            break;
        }
        case 0x72:
            {
                long l12 = POP().value;
                unsigned long v = POP().u;
                group.screen.group = v;
                group.screen.id = v >> 16;
                group.screen.parentGroup = screen->group;
                group.screen.parentId = screen->id;
                *(long*)&group.screen.screenId = l12;
            }
            UISAddThreadAction(info, (UISThreadActionT)8, &group, 0, 0);
            break;
        case 0x74: {
            long on = POP().value;
            long bit = POP().value;
            unsigned long mask = bit >= 0 ? 1 << bit : 0xffffffff;
            if (on != 0)
                info->eventMask |= mask;
            else
                info->eventMask &= ~mask;
            break;
        }
        case 0x75: {
            long bit = POP().value;
            PUSH(u, info->eventMask & (1 << bit));
            break;
        }
        }
    }
    return 0;
}
