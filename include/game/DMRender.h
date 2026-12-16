// DMRender: the display-mesh library's render, geometry-state and cluster records, shared by every file that
// holds or reads them (PortReadiness step 3.3; CAnimated holds one of each).
//
// From the original: the record names (DMRenderObject_T, DMGeometryState_T, DMClusterObject_T, DMGeomPartData_T,
// DMMorphObject_T) come from the mangled names of the DM functions that take them. Everything else is inferred:
// the members as their own files lay them out (dmrender.cpp the render record with the geometry state at +0x14,
// dmgeom.cpp the geometry state and the part list, dmcluster.cpp the cluster record, dmmorph.cpp the morph record). The light directions and colours are CVector4
// arrays of 3 and 4 (the CAnimSkinned/CAnimMorph constructors build them at +0xd8 and +0x108 with
// __ct__8CVector4Fv); dmrender.cpp's own views of them (a four-float record and a double pair) are its spellings.
// Sizes: render 0x260 (CAnimated +0xa40..+0xca0 holds one), geometry state 0x24, cluster 0x10.
#ifndef GAME_DMRENDER_H
#define GAME_DMRENDER_H

#include "game/CMatrix.h"
#include "game/CVector4.h"

class CDMesh;
struct CharSkel_t;

struct DMGeometryState_T {
    unsigned long dirty;
    unsigned char nodes[32];
};

// One listed part: its index in the mesh and its blended display list, when dmmorph.cpp made one (dmgeom.cpp clears
// both). dmesh.cpp draws the list in place of the mesh's own.
struct DMGeomPartData_T {
    unsigned short part;
    unsigned short listSize;
    void* list;
};

struct DMClusterObject_T {
    unsigned long count;
    float (*matrices[2])[3][4];
    CharSkel_t* skeleton;
};

// dmmorph.cpp: the 64 target weights, the target count and the most active at once. 0x108 bytes.
struct DMMorphObject_T {
    float weights[64];
    unsigned long count;
    unsigned long maxActive;
};

// The lighting block for DMLightingUpdate (colours 0 to 255, with the alpha; dmrender.cpp copies each colour as two doublewords).
struct DMLighting_T {
    float colors[3][4];
    float ambient[4];
    float directions[3][3];
};

struct DMRenderObject_T {
    int field000;
    unsigned long flags;
    unsigned long pendingFlags;
    CDMesh* mesh;
    int field010;
    DMGeometryState_T geometry;             // +0x14
    unsigned char field038[8];
    CMatrix viewProj;                       // +0x40
    CMatrix localToCamera;                  // +0x80
    float (*clusterMatrices)[3][4];         // +0xc0
    int field0C4;
    float scale[3];
    unsigned long reject2d;
    CVector4 lights[3];                     // +0xd8: camera-space light directions
    CVector4 colors[4];                     // +0x108: the three light colours, then the ambient
    unsigned char field148[8];
    unsigned long partCount;                // +0x150
    DMGeomPartData_T partData[32];
    DMClusterObject_T* cluster;             // +0x254
    DMMorphObject_T* morph;
    int field25C;
};

#endif
