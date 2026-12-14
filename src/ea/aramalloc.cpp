// ARAM allocator (aramalloc.cpp): pool managers, pools and allocations. A pool
// keeps a free list and a used list of ARAM ranges; range nodes come from a
// BPoolMan. ARAM_alloc_node rounds the request up to the manager's alignment
// and tries each pool in turn: a low request (direction 0) takes the first free
// range from the start of the pool's free list that is large enough, a high
// request (0x100) the first one from its end. A sentinel node of size 0xffffffff
// on the stack ends each search. The range is split (from its start or its end)
// or removed, and a node from the manager's node pool records the allocation on
// the pool's used list. The record layouts are inferred from offsets; the type,
// member and inline names are not original (ARAM_POOL_MANAGER and ARAM_DIRECTION
// are named by the mangled symbols).
struct ARAM_POOL;

enum ARAM_DIRECTION {};

struct BNode {
    BNode* next;
};

struct BList {
    BNode* head;
    BNode* tail;
};

struct BPoolMan {
    void* next;
    void* tail;
    BList free;
    unsigned int size;
};

struct ARAM_NODE {
    ARAM_NODE* next;
    ARAM_NODE* prev;
    unsigned int start;
    unsigned int size;
    ARAM_POOL* pool;
    unsigned char unknown14[8];
};

struct ARAM_POOL_MANAGER {
    ARAM_POOL* next;
    ARAM_POOL* prev;
    unsigned int align;
    int field0C;
    BPoolMan* nodes;
};

struct ARAM_LIST {
    ARAM_NODE* head;
    ARAM_NODE* tail;
};

struct ARAM_POOL {
    ARAM_POOL* next;
    ARAM_POOL* prev;
    ARAM_LIST free;
    ARAM_LIST used;
    char* name;
};

// The list head doubles as the sentinel node of the ring (head = next,
// tail = prev); the append works on it through a node pointer.
static inline void AramListAppend(ARAM_LIST* list, ARAM_NODE* node) {
    ARAM_NODE* pos = (ARAM_NODE*)list;
    ARAM_NODE* last = pos->prev;

    pos->prev = node;
    last->next = node;
    node->next = pos;
    node->prev = last;
}

extern "C" {
extern int mb_default;
void* MEM_alloc(const char*, int, int);
BPoolMan* NEW_BPoolMan(unsigned int, unsigned int);
char* strcpy(char*, const char*);
void PRINT_string(int, const char*, ...);
void BFree(BPoolMan*, void*);
}

static inline void AramNodeUnlink(ARAM_NODE* node) {
    ARAM_NODE* next = node->next;
    ARAM_NODE* prev = node->prev;

    prev->next = next;
    next->prev = prev;
}

// Put the node that ends a search at the end or at the start of a free list.
static inline void AramAddSentinelLast(ARAM_LIST* list, ARAM_NODE* sentinel) {
    ARAM_NODE* last;
    ARAM_NODE* pos = (ARAM_NODE*)list;

    sentinel->size = 0xffffffff;
    last = pos->prev;
    pos->prev = sentinel;
    last->next = sentinel;
    sentinel->next = pos;
    sentinel->prev = last;
}

static inline void AramAddSentinelFirst(ARAM_LIST* list, ARAM_NODE* sentinel) {
    ARAM_NODE* first;
    ARAM_NODE* pos = (ARAM_NODE*)list;

    sentinel->size = 0xffffffff;
    first = pos->next;
    pos->next = sentinel;
    first->prev = sentinel;
    sentinel->prev = pos;
    sentinel->next = first;
}

// Inline list pop (inferred: the target inlines it); 0 when the list is empty.
static inline BNode* BListPop(BList* list) {
    BNode* node;

    if (list->head == list->tail) {
        node = 0;
    } else {
        if (list->head == list->tail)
            list->tail = (BNode*)list;
        node = list->head;
        list->head = node->next;
    }
    return node;
}

static inline ARAM_NODE* AramNewFreeRange(ARAM_POOL_MANAGER* manager, unsigned int start, unsigned int size) {
    ARAM_NODE* node = (ARAM_NODE*)BListPop(&manager->nodes->free);

    node->start = start;
    node->size = size;
    return node;
}

extern "C" ARAM_POOL_MANAGER* ARAM_NEW_poolmanager(unsigned int align, unsigned int maxnodes, int unused,
                                                   const char* name) {
    ARAM_POOL_MANAGER* manager = (ARAM_POOL_MANAGER*)MEM_alloc(name, 20, mb_default);

    manager->next = (ARAM_POOL*)manager;
    manager->prev = (ARAM_POOL*)manager;
    manager->align = align;
    manager->nodes = NEW_BPoolMan(maxnodes, 28);
    manager->field0C = 0;
    return manager;
}

extern "C" ARAM_POOL* ARAM_NEW_pool(ARAM_POOL_MANAGER* manager, unsigned int start, unsigned int size,
                                    const char* name) {
    ARAM_POOL* pool = (ARAM_POOL*)MEM_alloc(name, 28, mb_default);
    ARAM_POOL* tail;
    ARAM_NODE* node;

    pool->name = (char*)MEM_alloc("ARAM Pool Name", 28, mb_default);
    strcpy(pool->name, name);
    if (start & (manager->align - 1)) {
        PRINT_string(2, "ARAMStartAddress is not Aligned\n");
        start = start + (manager->align - 1) & ~(manager->align - 1);
    }
    if (size & (manager->align - 1)) {
        PRINT_string(2, "ARAMMemorySize is not Aligned\n");
        size &= ~(manager->align - 1);
    }
    tail = manager->prev;
    manager->prev = pool;
    tail->next = pool;
    pool->next = (ARAM_POOL*)manager;
    pool->prev = tail;
    pool->free.head = (ARAM_NODE*)&pool->free;
    pool->free.tail = (ARAM_NODE*)&pool->free;
    pool->used.head = (ARAM_NODE*)&pool->used;
    pool->used.tail = (ARAM_NODE*)&pool->used;
    node = AramNewFreeRange(manager, start, size);
    AramListAppend(&pool->free, node);
    return pool;
}

static inline ARAM_NODE* AramRecord(ARAM_POOL_MANAGER* manager, ARAM_POOL* pool, unsigned int address,
                                    unsigned int size) {
    BList* list = &manager->nodes->free;
    ARAM_NODE* node = (ARAM_NODE*)BListPop(list);

    if (!node) {
        PRINT_string(2, "Out Of ARAM malloc nodes add to your MaxNumberOfMallocs with ARAM_NEW_poolmanager\n");
        return 0;
    }
    node->size = size;
    node->start = address;
    node->pool = pool;
    AramListAppend(&pool->used, node);
    return node;
}

static inline ARAM_NODE* AramAllocLow(ARAM_POOL_MANAGER* manager, ARAM_POOL* pool, unsigned int size) {
    unsigned int address;
    ARAM_NODE* node;
    ARAM_NODE sentinel;

    AramAddSentinelLast(&pool->free, &sentinel);
    for (node = pool->free.head;; node = node->next) {
        if (node->size >= size) {
            AramNodeUnlink(&sentinel);
            if (&sentinel == node)
                return 0;
            if (node->size > size) {
                address = node->start;
                node->start = address + size;
                node->size -= size;
            } else {
                address = node->start;
                AramNodeUnlink(node);
                BFree(manager->nodes, node);
            }
            break;
        }
    }
    return AramRecord(manager, pool, address, size);
}

static inline ARAM_NODE* AramAllocHigh(ARAM_POOL_MANAGER* manager, ARAM_POOL* pool, unsigned int size) {
    unsigned int address;
    ARAM_NODE* node;
    ARAM_NODE sentinel;

    AramAddSentinelFirst(&pool->free, &sentinel);
    for (node = pool->free.tail;; node = node->prev) {
        if (node->size >= size) {
            AramNodeUnlink(&sentinel);
            if (&sentinel == node)
                return 0;
            if (node->size > size) {
                address = node->start + (node->size -= size);
            } else {
                address = node->start;
                AramNodeUnlink(node);
                BFree(manager->nodes, node);
            }
            break;
        }
    }
    return AramRecord(manager, pool, address, size);
}

static ARAM_NODE* ARAM_alloc_node(ARAM_POOL_MANAGER* manager, const char* name, unsigned int size,
                                  ARAM_DIRECTION direction) {
    ARAM_NODE* node = 0;
    ARAM_POOL* pool;

    size = size + (manager->align - 1) & ~(manager->align - 1);
    if (direction == 0) {
        for (pool = manager->next; pool != (ARAM_POOL*)manager; pool = pool->next) {
            node = AramAllocLow(manager, pool, size);
            if (node)
                break;
        }
    } else if (direction == 0x100) {
        for (pool = manager->next; pool != (ARAM_POOL*)manager; pool = pool->next) {
            node = AramAllocHigh(manager, pool, size);
            if (node)
                break;
        }
    }
    return node;
}

extern "C" unsigned int ARAM_alloc(ARAM_POOL_MANAGER* manager, const char* name, unsigned int size, ARAM_DIRECTION direction) {
    ARAM_NODE* node = ARAM_alloc_node(manager, name, size, direction);
    if (!node) {
        PRINT_string(2, "\nOut Of ARAM!!\n PoolManager 0x%p Size %d Type %d\n DebugString %s", manager, size, direction, name);
        return 0;
    }
    return node->start;
}
