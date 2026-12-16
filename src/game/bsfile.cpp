// Behaviour-script class files: reading a class's code (.sin) and class (.cbs)
// files into memory (byte-swapping the header, strings, codes, states and their
// event and message handlers, then inheriting the parent class's lists), looking
// up a loaded class by name (reading it again if it is not yet loaded, or
// reading and linking a new one), closing a class's two files, and the empty
// initialisation and memory-requirement hooks. The records are
// game/BSCode.h's. In BSFileReadClass the swaps sit in small inline
// helpers and the short swap is spelled out (CHANGE_ENDIAN_SHORT): the
// original's stack slots and registers follow that inline structure
// (research/notes/bsfilereadclass-row85.md).
extern "C" int sprintf(char*, const char*, ...);
extern "C" unsigned long strlen(const char*);
extern "C" int stricmp(const char*, const char*);
void* TLT_LoadFileFromLevelBigFile(const char*, int*);
void TLT_CloseFile(void*);

inline void ChangeEndian(short& value) {
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
}

inline void ChangeEndian(int& value) {
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
}

inline void ChangeEndian(unsigned short& value) {
    ChangeEndian(*reinterpret_cast<short*>(&value));
}

template <class T> inline void ChangeEndian(T& value) {
    ChangeEndian(*reinterpret_cast<int*>(&value));
}

template <class T> inline void ChangeEndian(T*& value) {
    ChangeEndian(*reinterpret_cast<long*>(&value));
}

inline void SwapInPlace(int& value) {
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&value);
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
}

#include "game/BSCode.h"

// bsfile.cpp's .sbss: the registered script classes (between bsevents.cpp's and
// bsmachin.cpp's .sbss in link order).
BSClass_struct* g_pcClassList;

static inline BSClass_struct* BSFileFindClass(const char* name) {
    for (BSClass_struct* entry = g_pcClassList; entry; entry = entry->next) {
        if (stricmp(name, entry->name) == 0)
            return entry;
    }
    return 0;
}
inline void InheritLists(BSClass_struct** result, BSClass_struct* parent, int s, unsigned int index, unsigned int& j) {
    BSCode_struct* base = parent->codes;
    for (j = 0; j < index; j++)
        (*result)->codes[s].codeBases[j] = base[s].codeBases[j];
}

int BSUtilComputeClassMemoryRequirements(BSClass_struct*);

inline void SwapList(long* list, int n) {
    for (int k = 0; k < n; k++)
        ChangeEndian(*reinterpret_cast<int*>(&list[k]));
}
// The short swap spelled out (a macro, not the ChangeEndian(short&) inline): its bytes[] is then a local of the
// enclosing inline, at that inline's depth, as the original's slots need.
#define CHANGE_ENDIAN_SHORT(value) \
    { \
        unsigned char bytes[2]; \
        *reinterpret_cast<short*>(bytes) = (value); \
        unsigned char c = bytes[0]; \
        bytes[0] = bytes[1]; \
        bytes[1] = c; \
        (value) = *reinterpret_cast<short*>(bytes); \
    }

inline void SwapHeader(BSClass_struct* cls) {
    ChangeEndian(*reinterpret_cast<int*>(&cls->unknown48));
    ChangeEndian(*reinterpret_cast<int*>(&cls->instanceSize));
    CHANGE_ENDIAN_SHORT(*reinterpret_cast<short*>(&cls->codeCount));
    ChangeEndian(*reinterpret_cast<int*>(&cls->stringCount));
    ChangeEndian(*reinterpret_cast<long*>(&cls->strings));
}
inline void SwapArgs(BSCode_EventHandlerEntry_struct* arg, int count) {
    for (int k = 0; k < count; k++) {
        ChangeEndian(*reinterpret_cast<long*>(&arg->code));
        CHANGE_ENDIAN_SHORT(*reinterpret_cast<short*>(&arg->eventNumber));
        arg++;
    }
}
inline void SwapParams(BSCode_MessageHandlerEntry_struct* param, int count) {
    for (int k = 0; k < count; k++) {
        ChangeEndian(*reinterpret_cast<long*>(&param->code));
        ChangeEndian(*reinterpret_cast<long*>(&param->value));
        CHANGE_ENDIAN_SHORT(*reinterpret_cast<short*>(&param->message));
        param++;
    }
}
int BSFileReadClass(const char* name, bool, bool, BSClass_struct** result) {
    char path[100];
    int size;
    char message[256];
    BSClass_struct* parent;
    unsigned long lists;
    unsigned int j;
    sprintf(path, "%s.sin", name);
    char* code = (char*)TLT_LoadFileFromLevelBigFile(path, &size);
    int offset = 200;
    int v1 = *(int*)(code + 0x20);
    SwapInPlace(v1);
    *(int*)(code + 0x20) = v1;
    *result = (BSClass_struct*)(code + 100);
    SwapHeader(*result);
    BSClass_struct* cls;
    if ((*result)->debug != -1)
        sprintf(message, "ERROR:  script %s is a debugging version.  Incompatible with nondebug engine\n", path);
    (*result)->loaded = true;
    (*result)->next = 0;
    (*result)->codes = 0;
    (*result)->codeFile = code;
    cls = *result;
    if (cls->stringCount > 0) {
        cls->strings = (char**)(code + (int)cls->strings);
        offset = (*result)->stringCount * 4 + 200;
        for (int i = 0; i < (*result)->stringCount; i++) {
            ChangeEndian(*reinterpret_cast<long*>(&(*result)->strings[i]));
            (*result)->strings[i] = code + (int)(*result)->strings[i];
            unsigned long length = strlen((*result)->strings[i]) + 1;
            if (length & 3)
                length += 4 - (length & 3);
            offset += length;
        }
    } else {
        cls->strings = 0;
    }
    (*result)->codes = (BSCode_struct*)(code + offset);
    offset += (*result)->codeCount * sizeof(BSCode_struct);
    for (int s = 0; s < (*result)->codeCount; s++) {
        BSCode_struct* level = &(*result)->codes[s];
        ChangeEndian(level->codeBases);
        ChangeEndian(level->unknown04);
        ChangeEndian(level->stateCount);
        ChangeEndian(*reinterpret_cast<short*>(&level->contextSize));
        ChangeEndian(*reinterpret_cast<short*>(&level->initialState));
        level->codeBases = (int**)(code + offset);
        offset += (level->parentCount + 1) * 4;
        level->states = (BSStateView**)(code + offset);
        offset += level->stateCount * 4;
        for (j = 0; j < level->stateCount; j++) {
            ChangeEndian(*reinterpret_cast<long*>(&level->states[j]));
            if (level->states[j] != (BSStateView*)-1 && level->states[j] != (BSStateView*)-2) {
                level->states[j] = (BSStateView*)(code + offset);
                offset += sizeof(BSStateView);
            }
        }
        for (j = 0; j < level->stateCount; j++) {
            if (level->states[j] != (BSStateView*)-1 && level->states[j] != (BSStateView*)-2) {
                BSStateView* entry = level->states[j];
                ChangeEndian(*reinterpret_cast<void**>(&entry->code));
                ChangeEndian(*reinterpret_cast<short*>(&entry->parent));
                ChangeEndian(entry->events);
                ChangeEndian(entry->messages);
                if (level->states[j]->eventCount) {
                    level->states[j]->events = (BSCode_EventHandlerEntry_struct*)(code + offset);
                    int count = level->states[j]->eventCount;
                    offset += count * sizeof(BSCode_EventHandlerEntry_struct);
                    SwapArgs(level->states[j]->events, level->states[j]->eventCount);
                } else {
                    level->states[j]->events = 0;
                }
            }
        }
        for (j = 0; j < level->stateCount; j++) {
            BSStateView* entry = level->states[j];
            if (entry != (BSStateView*)-1 && entry != (BSStateView*)-2) {
                if (entry->messageCount) {
                    entry->messages = (BSCode_MessageHandlerEntry_struct*)(code + offset);
                    int count = level->states[j]->messageCount;
                    BSCode_MessageHandlerEntry_struct* param = level->states[j]->messages;
                    offset += count * sizeof(BSCode_MessageHandlerEntry_struct);
                    SwapParams(param, level->states[j]->messageCount);
                } else {
                    entry->messages = 0;
                }
            }
        }
    }
    sprintf(path, "%s.cbs", name);
    char* data = (char*)TLT_LoadFileFromLevelBigFile(path, &size);
    int v2 = *(int*)(data + 0x20);
    SwapInPlace(v2);
    *(int*)(data + 0x20) = v2;
    parent = 0;
    if (data[0x24]) {
        parent = BSFileFindClass(data + 0x24);
        int error;
        if (parent) {
            if (parent->loaded)
                error = 0;
            else
                error = BSFileReadClass(data + 0x24, true, false, &parent);
        } else {
            BSFileReadClass(data + 0x24, true, true, &parent);
            error = 0;
            BSClass_struct* added = parent;
            added->next = g_pcClassList;
            g_pcClassList = added;
        }
        if (error)
            return error;
        for (int s = 0; s < (*result)->codeCount; s++) {
            BSCode_struct* level = &(*result)->codes[s];
            if (s < parent->codeCount) {
                BSCode_struct* other = &parent->codes[s];
                for (int j = 0; j < level->stateCount; j++) {
                    if (level->states[j] == (BSStateView*)-2)
                        level->states[j] = other->states[j];
                    else if (level->states[j] == (BSStateView*)-1)
                        level->states[j] = 0;
                }
            }
        }
    }
    (*result)->classFile = data;
    int s = 0;
    offset = 100;
    int count = *(int*)(data + offset);
    offset += 4;
    SwapInPlace(count);
    for (; s < count; s++) {
        lists = *(unsigned long*)(data + offset);
        offset += 4;
        unsigned int index = (*result)->codes[s].parentCount;
        BSCode_struct* level = &(*result)->codes[s];
        ChangeEndian(lists);
        if (lists != 0) {
            level->codeBases[index] = (int*)(data + offset);
            offset += lists * 4;
            long* list = (long*)(*result)->codes[s].codeBases[index];
            SwapList(list, lists);
        } else {
            level->codeBases[index] = 0;
        }
        if (index) {
            if (!parent)
                return 5;
            InheritLists(result, parent, s, index, j);
        }
    }
    (*result)->instanceSize = BSUtilComputeClassMemoryRequirements(*result);
    return 0;
}

int BSFileGetClass(const char* name, BSClass_struct** result) {
    *result = BSFileFindClass(name);
    if (*result) {
        if ((*result)->loaded)
            return 0;
        return BSFileReadClass(name, true, false, result);
    }
    BSFileReadClass(name, true, true, result);
    BSClass_struct* entry = *result;
    entry->next = g_pcClassList;
    g_pcClassList = entry;
    return 0;
}

void BSFileDeleteClass(BSClass_struct* entry) {
    TLT_CloseFile(entry->classFile);
    TLT_CloseFile(entry->codeFile);
}

int BSInitFile() {
    return 0;
}

int BSFileGetMemoryRequirements() {
    return 0;
}
