// dmmorph.cpp, the whole file (0x800f6f9c..0x800f77ac): morph targets of deformable meshes.
//
// DMMorphBlendDisplayLists blends the display lists' vertices with the (at most four) strongest morph weights into a
// buffer of the blend cache, _blendCache: sixteen entries, each with two memory buffers of 19456 bytes. The static
// initialiser builds the cache and registers its destructor.
//
// The classes, functions and globals are named by the mangled symbols; BufferCacheData's destructor is implicit (a
// weak symbol in the original). Members, views and the inline helpers are inferred.
#include <math.h>

extern "C" void MEM_free(void*);
void* DWI_alloc(const char*, int, int);

#include "game/CMemBuffer.h"
#include "game/CBlendBufferCache.h"
#include "game/DMRender.h"
#include "game/CPartBin.h"

inline void CMemBuffer::Allocate(int size) {
    if (m_owned)
        MEM_free(m_data);
    m_data = DWI_alloc("Animation memory buffer", size, 1024);
    m_size = size;
    m_used = 0;
    m_owned = true;
}

CMemBuffer::~CMemBuffer() {
    if (m_owned)
        MEM_free(m_data);
}

CMemBuffer::CMemBuffer() {
    m_data = 0;
    m_size = 0;
    m_used = 0;
    m_owned = false;
}

CBlendBufferCache::~CBlendBufferCache() {
    delete[] m_entries;
}

CBlendBufferCache::BufferCacheData::BufferCacheData() : m_owner(0), m_frame(0) {
}

inline CBlendBufferCache::CBlendBufferCache(int count, int size) : m_count(count), m_bufferSize(size), m_current(0) {
    m_entries = new BufferCacheData[count];
    for (int i = 0; i < count; i++) {
        m_entries[i].m_buffers[0].Allocate(size);
        m_entries[i].m_buffers[1].Allocate(size);
    }
}

CBlendBufferCache _blendCache(16, 19456);

/* inferred: the buffers of owner's entry, or of the free or longest-unused one */
inline CMemBuffer* CBlendBufferCache::GetBuffer(void* owner) {
    int best = 0;
    int bestFrame = 0;
    for (int i = 0; i < m_count; i++) {
        BufferCacheData* entry = &m_entries[i];
        if (entry->m_owner == owner) {
            m_entries[i].m_frame = 0;
            return &m_entries[i].m_buffers[m_current];
        }
        if (entry->m_owner == 0) {
            best = i;
            bestFrame = 0x7fffffff;
        } else if (entry->m_frame > bestFrame) {
            best = i;
            bestFrame = entry->m_frame;
        }
    }
    m_entries[best].m_owner = owner;
    m_entries[best].m_frame = 0;
    return &m_entries[best].m_buffers[m_current];
}

#pragma pack(push, 1)
struct DMVec3s {
    short x, y, z;
};

struct DMPrimHeader {
    char cmd;
    unsigned short count;
};

struct DMSrcVertex {
    unsigned char attr;
    unsigned short pos;
    unsigned short nrm;
    unsigned short tex;
};

struct DMDstVertex {
    unsigned char attr;
    DMVec3s pos;
    DMVec3s nrm;
    unsigned short tex;
};
#pragma pack(pop)

struct DMMorphTargetIndex {
    unsigned short pos;
    unsigned short nrm;
};

struct DMBlendWeight {
    unsigned long index;
    float weight;
};

static inline void AddWeight(DMBlendWeight* weights, DMBlendWeight*& next, unsigned long& count, unsigned long i, float weight) {
    if (count < 4) {
        next->index = i;
        count++;
        next->weight = weight;
        next++;
    } else {
        unsigned long smallest = count - 1;
        double last = fabs(next[-1].weight);
        float smallestWeight = last;
        for (unsigned long j = 0; j < count; j++) {
            if (fabs(weights[j].weight) < smallestWeight) {
                smallest = j;
                smallestWeight = fabs(weights[j].weight);
            }
        }
        if (fabs(weight) > smallestWeight) {
            weights[smallest].index = i;
            weights[smallest].weight = weight;
        }
    }
}

/* inferred: gathers the (at most four) strongest morph weights, adds the base
   shape with weight 1 after them, and returns the count with the base shape */
static inline unsigned long GetWeights(DMMorphObject_T* morph, DMBlendWeight* weights, DMBlendWeight*& next) {
    unsigned long count = 0;
    if (morph) {
        next = weights;
        for (unsigned long i = 0; i < morph->count - 1; i++) {
            if (morph->weights[i] >= 0.05f)
                AddWeight(weights, next, count, i, morph->weights[i]);
        }
    }
    weights[count].index = 0;
    weights[count].weight = 1.0f;
    count++;
    return count;
}

/* inferred: adds a scaled delta, each component truncated to a short */
static inline void AddScaled(DMVec3s& out, const DMVec3s& delta, float weight) {
    out.x += (short)(delta.x * weight);
    out.y += (short)(delta.y * weight);
    out.z += (short)(delta.z * weight);
}

/* inferred: appends a value to the buffer */
template <class T>
inline void Append(CMemBuffer* buffer, const T& value) {
    *(T*)((char*)buffer->m_data + buffer->m_used) = value;
    buffer->m_used += sizeof(T);
}

void DMMorphBlendDisplayLists(DMRenderObject_T* object) {
    DMBlendWeight weights[32];
    CDMesh* mesh = object->mesh;
    DMBlendWeight* next;
    DMMorphObject_T* morph = object->morph;
    unsigned long count = GetWeights(morph, weights, next);
    if (count == 0)
        return;
    CPartBin* targets = mesh->m_parts;
    CDMeshListRecord* base = targets[0].m_lists;
    CMemBuffer* buffer = _blendCache.GetBuffer(object);
    int vertexIndex = 0;
    buffer->m_used = 0;
    object->partData[0].list = buffer->m_data;
    char* end = (char*)base->list + base->size * 32;
    char* prim = (char*)base->list;
    while (*prim && prim != end) {
        Append(buffer, *(DMPrimHeader*)prim);
        DMSrcVertex* src = (DMSrcVertex*)(prim + 3);
        DMSrcVertex* last = src + ((DMPrimHeader*)prim)->count;
        for (; src != last; src++) {
            DMDstVertex vertex;
            vertex.attr = src->attr;
            DMVec3s* p = &((DMVec3s*)mesh->m_positions)[src->pos];
            DMVec3s* n = &((DMVec3s*)mesh->m_normals)[src->nrm];
            vertex.pos.x = p->x;
            vertex.pos.y = p->y;
            vertex.pos.z = p->z;
            vertex.nrm.x = n->x;
            vertex.nrm.y = n->y;
            vertex.nrm.z = n->z;
            vertex.tex = src->tex;
            /* the last weight is the base shape, already copied */
            for (unsigned long j = 0; j < count - 1; j++) {
                DMMorphTargetIndex* index = &((DMMorphTargetIndex*)targets[weights[j].index].m_lists->list)[vertexIndex];
                AddScaled(vertex.pos, ((DMVec3s*)mesh->m_positions)[index->pos], weights[j].weight);
                AddScaled(vertex.nrm, ((DMVec3s*)mesh->m_normals)[index->nrm], weights[j].weight);
            }
            vertexIndex++;
            Append(buffer, vertex);
        }
        prim = (char*)last;
    }
    while (buffer->m_used & 31) {
        Append<char>(buffer, 0);
    }
    object->partData[0].listSize = buffer->m_used;
}

void DMMorphSetMaxActiveTargets(DMMorphObject_T* object, unsigned long count) {
    object->maxActive = count;
}

void DMMorphInitObject(DMMorphObject_T* object, unsigned long count) {
    object->count = count;
    for (unsigned long i = 0; i < object->count; i++)
        object->weights[i] = 0.0f;
}
