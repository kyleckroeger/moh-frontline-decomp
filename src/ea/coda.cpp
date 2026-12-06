// Allocation hooks for the sound library's CODA (codec) layer.
namespace SND {
void* (*CODANew)(unsigned long);
void (*CODADelete)(void*);

void CODASetNew(void* (*allocate)(unsigned long)) {
    CODANew = allocate;
}

void CODASetDelete(void (*release)(void*)) {
    CODADelete = release;
}
}
