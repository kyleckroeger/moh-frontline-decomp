// Runtime Gecko_ExceptionPPC.cp: the C++ exception unwinder. No reference has the throw and unwind code, so it is
// reconstructed from the disassembly; __register_fragment and __unregister_fragment follow the Wind Waker decompilation
// (CC0). The names of the functions and of fragmentinfo are from the symbols; the records, their fields and the inline
// helpers are inferred from the offsets.
//
// __register_fragment records a program's table of exception index ranges; ExPPC_FindExceptionRecord finds the exception
// record and the action list for a return address: the fragment whose code holds it, a binary search of the function
// index, then the record's code ranges (8-byte ranges when bit 3 of the record's flags is set, else 6-byte ones).
// ExPPC_NextAction steps to the next action and pops to the caller's frame at the end of a list (bit 7).
// ExPPC_PopStackFrame restores the caller's saved registers into the throw context (FPRs as 16-byte slots when bit 1 of
// the flags is set, their count in bits 6-10, the GPR count in the top 5 bits) and returns its return address.
// ExPPC_UnwindStack runs the actions up to the catcher: it destroys locals, members and arrays, deletes pointers and
// passes on an active catch block's object.
//
// __throw saves the registers into a ThrowContext and calls ExPPC_ThrowHandler, which for a rethrow first takes over the
// active catch block's exception, then looks for a catch block of the thrown type, unwinds to it and gives it the
// exception object; a specification that does not allow the type goes to its handler instead, which calls __unexpected.
// ExPPC_LongJump restores the registers and jumps to the handler. __end__catch destroys the caught object. __unexpected
// calls std::unexpected, and passes on what that throws if the specification allows it, or std::bad_exception if the
// specification lists that (in two spellings).
//
// `#pragma exception_terminate` gives a function (or the inline expansion it is in) an exception action that ends the
// program: nothing that a destructor throws during unwinding may leave ExPPC_UnwindStack or ExPPC_HandleUnexpected. The
// pragma and its places are read from the original's exception tables.
//
// The functions are in reverse image order (the compiler emits deferred functions from the last to the first), except
// the two assembly functions, which are emitted first, in source order.
#include "NMWException.h"
#include "__ppc_eabi_linker.h"

#pragma exceptions on

typedef struct ProcessInfo {
    __eti_init_info* exception_info;
    char* TOC;
    int active;
} ProcessInfo;

typedef struct FragmentInfo {
    struct ExceptionTableIndex* exception_start;
    struct ExceptionTableIndex* exception_end;
    char* code_start;
    char* code_end;
    char* data_start;
    char* data_end;
    char* TOC;
    int active;
} FragmentInfo;

typedef struct ExceptionTableIndex {
    unsigned long functionoffset;
    unsigned long functionsize;
    unsigned long exceptionoffset;
} ExceptionTableIndex;

typedef struct ExceptionRangeSmall {
    unsigned short start;
    unsigned short end;
    unsigned short action;
} ExceptionRangeSmall;

typedef struct ExceptionRangeLarge {
    unsigned long start;
    unsigned short size;
    unsigned short action;
} ExceptionRangeLarge;

typedef struct MWExceptionInfo {
    char* exception_record;
    char* current_function;
    char* action_pointer;
    char* code_start;
    char* data_start;
    char* TOC;
} MWExceptionInfo;

typedef struct ActionIterator {
    MWExceptionInfo info;
    char* current_SP;
    char* current_FP;
    long current_R31;
} ActionIterator;

typedef unsigned char exaction_type;

typedef struct FPRSave {
    double d;
    float ps[2];
} FPRSave;

typedef struct ThrowContext {
    FPRSave FPR[32];
    long GPR[32];
    long CR;
    char* SP;
    char* FP;
    char* throwSP;
    char* returnaddr;
    char* throwtype;
    void* location;
    void* dtor;
    void* catchinfo;
} ThrowContext;

typedef struct CatchInfo {
    void* location;
    void* typeinfo;
    void* dtor;
    void* sublocation;
    long pointercopy;
    void* stacktop;
} CatchInfo;

typedef void (*DtorFunc)(void*, short);
typedef void (*DeleteFunc)(void*);

/* the action records (the first byte is the action, bit 7 ends the list) */
typedef struct ex_branch {
    unsigned char action;
    unsigned char unused;
    unsigned short target;
} ex_branch;

typedef struct ex_destroylocal {
    unsigned char action;
    unsigned char unused;
    short local;
    void* dtor;
} ex_destroylocal;

typedef struct ex_destroylocalcond {
    unsigned char action;
    unsigned char flags;
    short cond;
    short local;
    short unused;
    void* dtor;
} ex_destroylocalcond;

typedef struct ex_destroylocalpointer {
    unsigned char action;
    unsigned char flags;
    short pointer;
    void* dtor;
} ex_destroylocalpointer;

typedef struct ex_destroylocalarray {
    unsigned char action;
    unsigned char unused;
    short localarray;
    unsigned short elements;
    unsigned short element_size;
    void* dtor;
} ex_destroylocalarray;

typedef struct ex_destroymember {
    unsigned char action;
    unsigned char flags;
    short objectptr;
    long offset;
    void* dtor;
} ex_destroymember;

typedef struct ex_destroymembercond {
    unsigned char action;
    unsigned char flags;
    short cond;
    short objectptr;
    short unused;
    long offset;
    void* dtor;
} ex_destroymembercond;

typedef struct ex_destroymemberarray {
    unsigned char action;
    unsigned char flags;
    short objectptr;
    long offset;
    long elements;
    long element_size;
    void* dtor;
} ex_destroymemberarray;

typedef struct ex_deletepointer {
    unsigned char action;
    unsigned char flags;
    short objectptr;
    void* deletefunc;
} ex_deletepointer;

typedef struct ex_deletepointercond {
    unsigned char action;
    unsigned char flags;
    short cond;
    short objectptr;
    short unused;
    void* deletefunc;
} ex_deletepointercond;

typedef struct ex_activecatchblock {
    unsigned char action;
    unsigned char unused;
    short cinfo_ref;
} ex_activecatchblock;

typedef struct ex_specification {
    unsigned char action;
    unsigned char unused;
    unsigned short specs;
    long pcoffset;
    long cinfo_ref;
    char* spec[1];
} ex_specification;

typedef struct ex_catchblock {
    unsigned char action;
    unsigned char unused;
    unsigned short unused2;
    char* catch_type;
    unsigned short catch_pcoffset;
    short cinfo_ref;
} ex_catchblock;

typedef struct ex_catchblock_32 {
    unsigned char action;
    unsigned char unused;
    unsigned short unused2;
    char* catch_type;
    long catch_pcoffset;
    long cinfo_ref;
} ex_catchblock_32;

namespace std {
class exception {
public:
    exception() {}
    virtual ~exception() {}
    virtual const char* what() const { return "exception"; }
};

class bad_exception : public exception {
public:
    bad_exception() {}
    virtual ~bad_exception() {}
    virtual const char* what() const { return "bad_exception"; }
};

void unexpected();
void terminate();
}

extern "C" char __throw_catch_compare(const char* throwtype, const char* catchtype, long* offset_result);

static void ExPPC_ThrowHandler(ThrowContext* context);
static void ExPPC_LongJump(register ThrowContext* context, register void* newRTOC, register void* newPC);

static ProcessInfo fragmentinfo[1];

int __register_fragment(struct __eti_init_info* info, char* TOC) {
    ProcessInfo* f;
    int i;

    for (i = 0, f = fragmentinfo; i < 1; ++i, ++f) {
        if (f->active == 0) {
            f->exception_info = info;
            f->TOC = TOC;
            f->active = 1;
            return i;
        }
    }

    return -1;
}

void __unregister_fragment(int fragmentId) {
    ProcessInfo* f;
    if (fragmentId >= 0 && fragmentId < 1) {
        f = &fragmentinfo[fragmentId];
        f->exception_info = 0;
        f->TOC = 0;
        f->active = 0;
    }
}

static inline int ExPPC_FindExceptionFragment(char* returnaddr, FragmentInfo* frag) {
    ProcessInfo* f;
    int i;
    __eti_init_info* eti_info;

    for (i = 0, f = fragmentinfo; i < 1; ++i, ++f) {
        if (f->active) {
            for (eti_info = f->exception_info;; ++eti_info) {
                if (eti_info->code_size == 0)
                    break;
                if (returnaddr >= (char*)eti_info->code_start
                    && returnaddr < (char*)eti_info->code_start + eti_info->code_size) {
                    frag->exception_start = (ExceptionTableIndex*)eti_info->eti_start;
                    frag->exception_end = (ExceptionTableIndex*)eti_info->eti_end;
                    frag->code_start = 0;
                    frag->code_end = 0;
                    frag->data_start = 0;
                    frag->data_end = 0;
                    frag->TOC = f->TOC;
                    frag->active = f->active;
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void ExPPC_FindExceptionRecord(char* returnaddr, MWExceptionInfo* info) {
    FragmentInfo* fragment;
    FragmentInfo frag;
    ExceptionTableIndex *exceptionindex, *p;
    unsigned long returnoffset;
    long i, m, n;

    info->exception_record = 0;
    info->action_pointer = 0;

    if (ExPPC_FindExceptionFragment(returnaddr, &frag) == 0)
        return;
    fragment = &frag;

    info->code_start = fragment->code_start;
    info->data_start = fragment->data_start;
    info->TOC = fragment->TOC;

    returnoffset = returnaddr - fragment->code_start;
    exceptionindex = fragment->exception_start;
    for (i = 0, n = fragment->exception_end - fragment->exception_start;;) {
        if (i > n)
            return;
        p = &exceptionindex[m = (i + n) / 2];

        if (returnoffset < p->functionoffset) {
            n = m - 1;
        } else if (returnoffset > p->functionoffset + (p->functionsize & 0x7FFFFFFF)) {
            i = m + 1;
        } else {
            break;
        }
    }

    info->current_function = fragment->code_start + p->functionoffset;
    info->exception_record = (p->functionsize >> 31) ? (char*)&p->exceptionoffset
                                                     : fragment->data_start + p->exceptionoffset;

    returnoffset -= p->functionoffset;

    if ((*(unsigned short*)info->exception_record >> 3) & 1) {
        ExceptionRangeLarge* range = (ExceptionRangeLarge*)(info->exception_record + 4);
        for (; range->start != 0; range++) {
            unsigned long start = range->start;
            unsigned long end = start + range->size * 4;
            if (start <= returnoffset && end >= returnoffset) {
                info->action_pointer = info->exception_record + range->action;
                break;
            }
        }
    } else {
        ExceptionRangeSmall* range = (ExceptionRangeSmall*)(info->exception_record + 2);
        for (; range->start != 0; range++) {
            if (range->start <= returnoffset && range->end >= returnoffset) {
                info->action_pointer = info->exception_record + range->action;
                break;
            }
        }
    }
}

static exaction_type ExPPC_NextAction(ActionIterator* iter) {
    char* SP;
    char* callers_SP;
    char* return_addr;
    exaction_type action;
    unsigned short flags;

    for (;;) {
        if (iter->info.action_pointer == 0
            || ((action = *(exaction_type*)iter->info.action_pointer) & 0x80) != 0) {
            flags = *(unsigned short*)iter->info.exception_record;
            SP = iter->current_SP;
            callers_SP = *(char**)SP;
            if ((flags >> 11) != 0)
                iter->current_R31 = *(long*)(callers_SP - ((flags >> 3) & 0xF8) - 4);
            return_addr = *(char**)(callers_SP + 4);
            ExPPC_FindExceptionRecord(return_addr, &iter->info);
            if (iter->info.exception_record == 0)
                std::terminate();
            iter->current_SP = callers_SP;
            iter->current_FP = ((*(unsigned short*)iter->info.exception_record >> 4) & 1) ? (char*)iter->current_R31
                                                                                         : iter->current_SP;
            if (iter->info.action_pointer == 0)
                continue;
        } else {
            switch (action) {
            case 2:
                iter->info.action_pointer += 8;
                break;
            case 3:
                iter->info.action_pointer += 12;
                break;
            case 4:
                iter->info.action_pointer += 8;
                break;
            case 5:
                iter->info.action_pointer += 12;
                break;
            case 6:
            case 7:
                iter->info.action_pointer += 12;
                break;
            case 8:
                iter->info.action_pointer += 16;
                break;
            case 9:
                iter->info.action_pointer += 20;
                break;
            case 10:
                iter->info.action_pointer += 8;
                break;
            case 11:
                iter->info.action_pointer += 12;
                break;
            case 12:
                iter->info.action_pointer += 12;
                break;
            case 16:
                iter->info.action_pointer += 16;
                break;
            case 13:
                iter->info.action_pointer += 4;
                break;
            case 15:
                iter->info.action_pointer += 12 + ((unsigned short*)iter->info.action_pointer)[1] * 4;
                break;
            default:
                std::terminate();
            }
        }

        action = *(exaction_type*)iter->info.action_pointer & 0x7F;
        if (action == 1) {
            iter->info.action_pointer = iter->info.exception_record + ((unsigned short*)iter->info.action_pointer)[1];
            action = *(exaction_type*)iter->info.action_pointer & 0x7F;
        }
        return action;
    }
}

static char* ExPPC_PopStackFrame(ThrowContext* context, MWExceptionInfo* info) {
    char* SP;
    char* callers_SP;
    char* FPR_save_area;
    char* GPR_save_area;
    FPRSave* ps_area;
    int i, j, has_ps, saved_FPRs, saved_GPRs;

    SP = context->SP;
    callers_SP = *(char**)SP;
    has_ps = (*(unsigned short*)info->exception_record >> 1) & 1;
    saved_FPRs = (*(unsigned short*)info->exception_record >> 6) & 0x1F;
    if (has_ps) {
        ps_area = (FPRSave*)(callers_SP - saved_FPRs * 16);
        FPR_save_area = (char*)ps_area;
    } else {
        FPR_save_area = callers_SP - saved_FPRs * 8;
    }
    if (has_ps) {
        for (i = 32 - saved_FPRs, j = 0; i < 32; ++i, ++j) {
            context->FPR[i].ps[0] = ps_area[j].ps[0];
            context->FPR[i].ps[1] = ps_area[j].ps[1];
            context->FPR[i].d = ps_area[j].d;
        }
    } else {
        for (i = 32 - saved_FPRs, j = 0; i < 32; ++i, ++j)
            context->FPR[i].d = ((double*)FPR_save_area)[j];
    }
    GPR_save_area = FPR_save_area;
    saved_GPRs = *(unsigned short*)info->exception_record >> 11;
    GPR_save_area -= saved_GPRs * 4;
    for (i = 32 - saved_GPRs, j = 0; i < 32; ++i, ++j)
        context->GPR[i] = ((long*)GPR_save_area)[j];

    context->SP = callers_SP;
    return *(char**)(callers_SP + 4);
}

static void ExPPC_UnwindStack(ThrowContext* context, MWExceptionInfo* info, void* catcher) {
    char* ap;
    int action;

#pragma exception_terminate
    for (;;) {
        if ((ap = info->action_pointer) == 0) {
            ExPPC_FindExceptionRecord(ExPPC_PopStackFrame(context, info), info);
            if (info->exception_record == 0)
                std::terminate();
            context->FP = ((*(unsigned short*)info->exception_record >> 4) & 1) ? (char*)context->GPR[31]
                                                                               : context->SP;
            continue;
        }

        action = *(exaction_type*)ap;
        switch (action & 0x7F) {
        case 1:
            info->action_pointer = info->exception_record + ((ex_branch*)ap)->target;
            break;
        case 2: {
            ex_destroylocal* p = (ex_destroylocal*)ap;
            ((DtorFunc)p->dtor)(context->FP + p->local, -1);
            info->action_pointer += sizeof(ex_destroylocal);
            break;
        }
        case 3: {
            ex_destroylocalcond* p = (ex_destroylocalcond*)ap;
            char cond;
            if (p->flags >> 7)
                cond = (char)context->GPR[p->cond];
            else
                cond = *(char*)(context->FP + p->cond);
            if (cond)
                ((DtorFunc)p->dtor)(context->FP + p->local, -1);
            info->action_pointer += sizeof(ex_destroylocalcond);
            break;
        }
        case 4: {
            ex_destroylocalpointer* p = (ex_destroylocalpointer*)ap;
            void* pointer;
            if (p->flags >> 7)
                pointer = (void*)context->GPR[p->pointer];
            else
                pointer = *(void**)(context->FP + p->pointer);
            ((DtorFunc)p->dtor)(pointer, -1);
            info->action_pointer += sizeof(ex_destroylocalpointer);
            break;
        }
        case 5: {
            ex_destroylocalarray* p = (ex_destroylocalarray*)ap;
            int size;
            int elements;
            elements = p->elements;
            size = p->element_size;
            char* ptr = context->FP + p->localarray;
            ptr += size * elements;
            while (elements > 0) {
                ptr -= size;
                ((DtorFunc)p->dtor)(ptr, -1);
                elements--;
            }
            info->action_pointer += sizeof(ex_destroylocalarray);
            break;
        }
        case 6: {
            ex_destroymember* p = (ex_destroymember*)ap;
            char* object;
            if (p->flags >> 7)
                object = (char*)context->GPR[p->objectptr];
            else
                object = *(char**)(context->FP + p->objectptr);
            ((DtorFunc)p->dtor)(object + p->offset, 0);
            info->action_pointer += sizeof(ex_destroymember);
            break;
        }
        case 7: {
            ex_destroymember* p = (ex_destroymember*)ap;
            char* object;
            if (p->flags >> 7)
                object = (char*)context->GPR[p->objectptr];
            else
                object = *(char**)(context->FP + p->objectptr);
            ((DtorFunc)p->dtor)(object + p->offset, -1);
            info->action_pointer += sizeof(ex_destroymember);
            break;
        }
        case 8: {
            ex_destroymembercond* p = (ex_destroymembercond*)ap;
            char* object;
            short cond;
            if ((p->flags >> 6) & 1)
                object = (char*)context->GPR[p->objectptr];
            else
                object = *(char**)(context->FP + p->objectptr);
            if (p->flags >> 7)
                cond = (short)context->GPR[p->cond];
            else
                cond = *(short*)(context->FP + p->cond);
            if (cond)
                ((DtorFunc)p->dtor)(object + p->offset, 0);
            info->action_pointer += sizeof(ex_destroymembercond);
            break;
        }
        case 9: {
            ex_destroymemberarray* p = (ex_destroymemberarray*)ap;
            long size;
            long elements;
            char* ptr;
            if (p->flags >> 7)
                ptr = (char*)context->GPR[p->objectptr];
            else
                ptr = *(char**)(context->FP + p->objectptr);
            elements = p->elements;
            size = p->element_size;
            ptr += p->offset;
            ptr += size * elements;
            while (elements > 0) {
                ptr -= size;
                ((DtorFunc)p->dtor)(ptr, -1);
                elements--;
            }
            info->action_pointer += sizeof(ex_destroymemberarray);
            break;
        }
        case 10: {
            ex_deletepointer* p = (ex_deletepointer*)ap;
            void* pointer;
            if (p->flags >> 7)
                pointer = (void*)context->GPR[p->objectptr];
            else
                pointer = *(void**)(context->FP + p->objectptr);
            ((DeleteFunc)p->deletefunc)(pointer);
            info->action_pointer += sizeof(ex_deletepointer);
            break;
        }
        case 11: {
            ex_deletepointercond* p = (ex_deletepointercond*)ap;
            void* pointer;
            char cond;
            if ((p->flags >> 6) & 1)
                pointer = (void*)context->GPR[p->objectptr];
            else
                pointer = *(void**)(context->FP + p->objectptr);
            if (p->flags >> 7)
                cond = (char)context->GPR[p->cond];
            else
                cond = *(char*)(context->FP + p->cond);
            if (cond)
                ((DeleteFunc)p->deletefunc)(pointer);
            info->action_pointer += sizeof(ex_deletepointercond);
            break;
        }
        case 12:
            if (catcher == ap)
                return;
            info->action_pointer = ap + 12;
            break;
        case 16:
            if (catcher == ap)
                return;
            info->action_pointer = ap + 16;
            break;
        case 13: {
            CatchInfo* catchinfo = (CatchInfo*)(context->FP + ((ex_activecatchblock*)ap)->cinfo_ref);
            if (catchinfo->dtor) {
                if (context->location == catchinfo->location)
                    context->dtor = catchinfo->dtor;
                else
                    ((DtorFunc)catchinfo->dtor)(catchinfo->location, -1);
            }
            info->action_pointer += sizeof(ex_activecatchblock);
            break;
        }
        case 15:
            if (catcher == ap)
                return;
            info->action_pointer = ap + (12 + ((ex_specification*)ap)->specs * 4);
            break;
        default:
            std::terminate();
        }

        if (action & 0x80)
            info->action_pointer = 0;
    }
}

static inline int ExPPC_IsInSpecification(char* extype, ex_specification* spec) {
    long offset;
    int i;

    for (i = 0; i < spec->specs; i++) {
        if (__throw_catch_compare(extype, spec->spec[i], &offset))
            return 1;
    }
    return 0;
}

extern "C" void __unexpected(CatchInfo* catchinfo) {
    ex_specification* unexp = (ex_specification*)catchinfo->stacktop;

#pragma exception_magic
    try {
        std::unexpected();
    } catch (...) {
        if (ExPPC_IsInSpecification((char*)((CatchInfo*)&__exception_magic)->typeinfo, unexp))
            throw;
        if (ExPPC_IsInSpecification("!bad_exception!!", unexp))
            throw std::bad_exception();
        if (ExPPC_IsInSpecification("!std::bad_exception!!", unexp))
            throw std::bad_exception();
    }
    std::terminate();
}

static inline exaction_type ExPPC_CurrentAction(const ActionIterator* iter) {
    if (iter->info.action_pointer == 0)
        return 0;
    return *(exaction_type*)iter->info.action_pointer & 0x7F;
}

static inline void ExPPC_HandleUnexpected(ThrowContext* context, MWExceptionInfo* info, ex_specification* spec) {
    CatchInfo* catchinfo;

#pragma exception_terminate
    ExPPC_UnwindStack(context, info, spec);
    catchinfo = (CatchInfo*)(context->FP + spec->cinfo_ref);
    catchinfo->location = context->location;
    catchinfo->typeinfo = context->throwtype;
    catchinfo->dtor = context->dtor;
    catchinfo->stacktop = spec;
    ExPPC_LongJump(context, info->TOC, info->current_function + spec->pcoffset);
}

static void ExPPC_ThrowHandler(ThrowContext* context) {
    ActionIterator iter;
    MWExceptionInfo info;
    exaction_type action;
    CatchInfo* catchinfo;
    long offset;

    ExPPC_FindExceptionRecord(context->returnaddr, &info);
    if (info.exception_record == 0)
        std::terminate();
    context->FP = ((*(unsigned short*)info.exception_record >> 4) & 1) ? (char*)context->GPR[31] : context->SP;

    if (context->throwtype == 0) {
        iter.info = info;
        iter.current_SP = context->SP;
        iter.current_FP = context->FP;
        iter.current_R31 = context->GPR[31];
        for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
            switch (action) {
            case 13:
                break;
            case 0:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 15:
            case 16:
                continue;
            case 1:
            case 14:
            default:
                std::terminate();
            }
            break;
        }
        catchinfo = (CatchInfo*)(iter.current_FP + ((ex_activecatchblock*)iter.info.action_pointer)->cinfo_ref);
        context->throwtype = (char*)catchinfo->typeinfo;
        context->location = catchinfo->location;
        context->dtor = 0;
        context->catchinfo = catchinfo;
    } else {
        context->catchinfo = 0;
    }

    iter.info = info;
    iter.current_SP = context->SP;
    iter.current_FP = context->FP;
    iter.current_R31 = context->GPR[31];
    for (action = ExPPC_CurrentAction(&iter);; action = ExPPC_NextAction(&iter)) {
        switch (action) {
        case 16:
            if (__throw_catch_compare(context->throwtype, ((ex_catchblock_32*)iter.info.action_pointer)->catch_type, &offset))
                break;
            continue;
        case 12:
            if (__throw_catch_compare(context->throwtype, ((ex_catchblock*)iter.info.action_pointer)->catch_type, &offset))
                break;
            continue;
        case 15:
            if (!ExPPC_IsInSpecification(context->throwtype, (ex_specification*)iter.info.action_pointer))
                ExPPC_HandleUnexpected(context, &info, (ex_specification*)iter.info.action_pointer);
            continue;
        case 0:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 13:
            continue;
        case 1:
        case 14:
        default:
            std::terminate();
        }
        break;
    }

    if (action == 16) {
        ex_catchblock_32* catchblock = (ex_catchblock_32*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock);
        catchinfo = (CatchInfo*)(context->FP + catchblock->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock->catch_pcoffset);
    } else {
        ex_catchblock* catchblock = (ex_catchblock*)iter.info.action_pointer;
        ExPPC_UnwindStack(context, &info, catchblock);
        catchinfo = (CatchInfo*)(context->FP + catchblock->cinfo_ref);
        catchinfo->location = context->location;
        catchinfo->typeinfo = context->throwtype;
        catchinfo->dtor = context->dtor;
        if (*context->throwtype == '*') {
            catchinfo->sublocation = &catchinfo->pointercopy;
            catchinfo->pointercopy = *(long*)context->location + offset;
        } else {
            catchinfo->sublocation = (char*)context->location + offset;
        }
        ExPPC_LongJump(context, info.TOC, info.current_function + catchblock->catch_pcoffset);
    }
}

extern "C" void __end__catch(CatchInfo* catchinfo) {
    if (catchinfo->location && catchinfo->dtor)
        ((void (*)(void*, short))catchinfo->dtor)(catchinfo->location, -1);
}

static asm void ExPPC_LongJump(register ThrowContext* context, register void* newRTOC, register void* newPC) {
    nofralloc
    mr r8, newPC
    mr r2, newRTOC
    lwz r0, context->CR
    mtcrf 255, r0
    lmw r13, context->GPR[13]
    addi r7, r3, 232
    psq_lx f14, r0, r7, 0, 0
    lfd f14, 224(r3)
    addi r7, r3, 248
    psq_lx f15, r0, r7, 0, 0
    lfd f15, 240(r3)
    addi r7, r3, 264
    psq_lx f16, r0, r7, 0, 0
    lfd f16, 256(r3)
    addi r7, r3, 280
    psq_lx f17, r0, r7, 0, 0
    lfd f17, 272(r3)
    addi r7, r3, 296
    psq_lx f18, r0, r7, 0, 0
    lfd f18, 288(r3)
    addi r7, r3, 312
    psq_lx f19, r0, r7, 0, 0
    lfd f19, 304(r3)
    addi r7, r3, 328
    psq_lx f20, r0, r7, 0, 0
    lfd f20, 320(r3)
    addi r7, r3, 344
    psq_lx f21, r0, r7, 0, 0
    lfd f21, 336(r3)
    addi r7, r3, 360
    psq_lx f22, r0, r7, 0, 0
    lfd f22, 352(r3)
    addi r7, r3, 376
    psq_lx f23, r0, r7, 0, 0
    lfd f23, 368(r3)
    addi r7, r3, 392
    psq_lx f24, r0, r7, 0, 0
    lfd f24, 384(r3)
    addi r7, r3, 408
    psq_lx f25, r0, r7, 0, 0
    lfd f25, 400(r3)
    addi r7, r3, 424
    psq_lx f26, r0, r7, 0, 0
    lfd f26, 416(r3)
    addi r7, r3, 440
    psq_lx f27, r0, r7, 0, 0
    lfd f27, 432(r3)
    addi r7, r3, 456
    psq_lx f28, r0, r7, 0, 0
    lfd f28, 448(r3)
    addi r7, r3, 472
    psq_lx f29, r0, r7, 0, 0
    lfd f29, 464(r3)
    addi r7, r3, 488
    psq_lx f30, r0, r7, 0, 0
    lfd f30, 480(r3)
    addi r7, r3, 504
    psq_lx f31, r0, r7, 0, 0
    lfd f31, 496(r3)
    mtlr r8
    lwz r1, context->throwSP
    lwz r3, context->SP
    lwz r3, 0(r3)
    stw r3, 0(r1)
    blr
}

extern "C" asm void __throw(char* throwtype, void* location, void* dtor) {
    ThrowContext throwcontext;
    fralloc
    stmw r13, throwcontext.GPR[13]
    stfd f14, throwcontext.FPR[14].d
    addi r3, r1, 256
    psq_stx f14, r0, r3, 0, 0
    stfd f15, throwcontext.FPR[15].d
    addi r3, r1, 272
    psq_stx f15, r0, r3, 0, 0
    stfd f16, throwcontext.FPR[16].d
    addi r3, r1, 288
    psq_stx f16, r0, r3, 0, 0
    stfd f17, throwcontext.FPR[17].d
    addi r3, r1, 304
    psq_stx f17, r0, r3, 0, 0
    stfd f18, throwcontext.FPR[18].d
    addi r3, r1, 320
    psq_stx f18, r0, r3, 0, 0
    stfd f19, throwcontext.FPR[19].d
    addi r3, r1, 336
    psq_stx f19, r0, r3, 0, 0
    stfd f20, throwcontext.FPR[20].d
    addi r3, r1, 352
    psq_stx f20, r0, r3, 0, 0
    stfd f21, throwcontext.FPR[21].d
    addi r3, r1, 368
    psq_stx f21, r0, r3, 0, 0
    stfd f22, throwcontext.FPR[22].d
    addi r3, r1, 384
    psq_stx f22, r0, r3, 0, 0
    stfd f23, throwcontext.FPR[23].d
    addi r3, r1, 400
    psq_stx f23, r0, r3, 0, 0
    stfd f24, throwcontext.FPR[24].d
    addi r3, r1, 416
    psq_stx f24, r0, r3, 0, 0
    stfd f25, throwcontext.FPR[25].d
    addi r3, r1, 432
    psq_stx f25, r0, r3, 0, 0
    stfd f26, throwcontext.FPR[26].d
    addi r3, r1, 448
    psq_stx f26, r0, r3, 0, 0
    stfd f27, throwcontext.FPR[27].d
    addi r3, r1, 464
    psq_stx f27, r0, r3, 0, 0
    stfd f28, throwcontext.FPR[28].d
    addi r3, r1, 480
    psq_stx f28, r0, r3, 0, 0
    stfd f29, throwcontext.FPR[29].d
    addi r3, r1, 496
    psq_stx f29, r0, r3, 0, 0
    stfd f30, throwcontext.FPR[30].d
    addi r3, r1, 512
    psq_stx f30, r0, r3, 0, 0
    stfd f31, throwcontext.FPR[31].d
    addi r3, r1, 528
    psq_stx f31, r0, r3, 0, 0
    mfcr r3
    stw r3, throwcontext.CR
    lwz r3, 0(r1)
    lwz r4, 4(r3)
    stw r3, throwcontext.SP
    stw r3, throwcontext.throwSP
    stw r4, throwcontext.returnaddr
    lwz r3, throwtype
    stw r3, throwcontext.throwtype
    lwz r3, location
    stw r3, throwcontext.location
    lwz r3, dtor
    stw r3, throwcontext.dtor
    la r3, throwcontext
    bl ExPPC_ThrowHandler
    nop
    frfree
    blr
}
