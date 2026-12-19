extern "C" int MEMCLASS_create(int, const char*, void*, int, int, int, int, bool, bool, bool);

// MEM_init (meminit.cpp) reads the result.
extern "C" int MEM_initadr(void* address, int size) {
    return MEMCLASS_create(0, "RAM", address, size, 32, 32, 0, 0, 0, 1);
}
