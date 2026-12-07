// SClsnContact: one contact of a collision test (CCollision's list), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the empty constructor is a weak copy (__ct__12SClsnContactFv, inline here, as collision.cpp
// has it); operator= has no symbol (inline, collision.cpp's body: every member but the link).
//
// Inferred, not in any mangled name: the members. +0 is the contact normal and +0x10 the contact point
// (hearingvolume reflects a direction about +0 and places a matrix at +0x10; 13 views say m_normal, 9 m_position;
// collision.cpp calls them the other way round but only copies them), the depth (+0x20, collision.cpp's name; 16
// views say m_separation), what was hit inside the volume (+0x24: the CDB tests store the CDBTri*, whose info word's
// 11-bit fields the surface readers take; animated volumes store the part index, which hierobject and anim_obj read
// as m_part; the other tests store 0; 12 views call it an int m_index), the volume touched (+0x28,
// `const IVolume* m_object` in 16 views) and the next contact (+0x2c). 0x30 bytes.
#ifndef GAME_SCLSNCONTACT_H
#define GAME_SCLSNCONTACT_H

// CVector3 must be complete before this header (the shared game/CVector3.h, or a file's own view).
class IVolume;
struct CDBTri;

struct SClsnContact {
    SClsnContact() {}
    SClsnContact& operator=(const SClsnContact& o) {
        m_depth = o.m_depth;
        m_normal = o.m_normal;
        m_position = o.m_position;
        m_tri = o.m_tri;
        m_object = o.m_object;
        return *this;
    }

    CVector3 m_normal;                          // +0x00
    CVector3 m_position;                        // +0x10
    float m_depth;                              // +0x20
    union {                                     // +0x24
        const CDBTri* m_tri;
        int m_part;
    };
    const IVolume* m_object;
    SClsnContact* m_next;                       // +0x2c
} __attribute__((aligned(16)));

// CCollision::AddContact(const SClsnContact&, int) needs SClsnContact complete: defined by whichever of CCollision.h
// and SClsnContact.h is included second (the same block is in both). View-only inline (no symbol; ruling 11), name
// and body inferred from animated_volume: a copy of the contact's depth, normal and position with the part index.
#if defined(GAME_CCOLLISION_H) && defined(GAME_SCLSNCONTACT_H) && !defined(GAME_CCOLLISION_ADDCONTACT_PART)
#define GAME_CCOLLISION_ADDCONTACT_PART
inline void CCollision::AddContact(const SClsnContact& source, int index) {
    SClsnContact contact;
    contact.m_depth = source.m_depth;
    contact.m_normal = source.m_normal;
    contact.m_position = source.m_position;
    contact.m_part = index;
    AddContact(contact);
}
#endif

#endif
