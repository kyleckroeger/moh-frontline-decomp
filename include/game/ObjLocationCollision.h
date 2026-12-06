// ObjLocationCollision.h: an animated object's location collision data (its hit boxes), as
// CAnimObjectFactory loads it (TLT_LoadFromRepository in AnimObjFactory.cpp) and converts it in
// place (EndianSwap(CObjLocationCollisionData&); little-endian on the disc, the swaps are skipped
// on the PC under GAME_LITTLE_ENDIAN). No offsets.
//
// Each box record starts with the image of a CVolBox (the runtime class, game/CVolBox.h),
// vtable slot included: the game swaps it with CVolBox::EndianSwap and hands it to
// CVolBox::TransformedCopy as an IVolume (animated_volume.cpp). Ruling 8 (Q7,
// research/notes/disc-formats.md): the image is declared as a plain record, the vtable slot a
// 32-bit field; the PC builds native CVolBox objects from it at load.
// CObjLocationCollisionData and CObjLocationCollisionBox are the game's names (the
// EndianSwap symbols); CVolBoxRecord and the field names are inferred.
#ifndef GAME_OBJLOCATIONCOLLISION_H
#define GAME_OBJLOCATIONCOLLISION_H

// The on-disc image of a CVolBox (0x50 bytes).
struct CVolBoxRecord {
    unsigned int vtable;               // the image's vtable slot (unused in the file)
    float halfWidth;                   // +0x04 (CVolBox m_halfWidth, m_halfDepth, m_halfHeight)
    float halfDepth;
    float halfHeight;
    float basis[3][4];                 // +0x10 three CVector3 images (m_basis)
    float center[4];                   // +0x40 a CVector3 image (m_center)
};

// One hit box (0x80 bytes).
struct CObjLocationCollisionBox {
    CVolBoxRecord box;
    char name[32];                     // +0x50 the location name (location_collision.cpp)
    int bone;                          // +0x70 the skeleton bone the box follows
    unsigned char unknown74[12];
};

struct CObjLocationCollisionData {
    CObjLocationCollisionBox boxes[24];
    int count;                         // +0xc00
    int field0c04;
};

#endif
