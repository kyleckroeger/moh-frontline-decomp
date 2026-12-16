#include "game/DMRender.h"

/* Inferred: a mesh node (its variants) and a variant (its parts). */
struct DMNodeView {
    unsigned char unknown00[16];
    unsigned short first;
    unsigned char count;
    unsigned char unknown13;
};

#include "game/CDMesh.h"

void DMGeomSetNodeState(DMGeometryState_T* state, long node, long value) {
    if (state->nodes[node] != value) {
        state->nodes[node] = value;
        state->dirty |= 1 << node;
    }
}

void DMGeomResetState(DMGeometryState_T* state) {
    for (int i = 0; i < 32; i++) {
        unsigned char* node = &state->nodes[i];
        *node = 0xff;
        state->dirty |= 1 << i;
    }
}

int DMGeomBuildPartList(DMGeomPartData_T* parts, CDMesh* mesh, DMGeometryState_T* state) {
    DMGeomPartData_T* part;
    int count;
    unsigned long i;
    unsigned short* index;
    DMNodeView* entry;
    count = 0;
    if (state) {
        for (i = 0; i < mesh->m_nodeCount; i++) {
            unsigned long variant = state->nodes[i];
            if (variant != 0xff && variant < mesh->m_nodes[i].count) {
                entry = &mesh->m_variants[variant + mesh->m_nodes[i].first];
                index = &mesh->m_partIndices[entry->first];
                part = parts;
                unsigned long total = entry->count;
                for (unsigned long n = 0; n < total; n++, parts++, count++) {
                    if (index[n] != 0xffff) {
                        part[n].part = index[n];
                        part[n].listSize = 0;
                        part[n].list = 0;
                    }
                }
            }
        }
    }
    return count;
}
