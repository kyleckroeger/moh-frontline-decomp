// BulletDecal: a bullet-hole decal (a textured quad, its next in the manager's list and its bin) and its vertex
// record; shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the names (InitBulletDecalFromCollision__19CBulletDecalManagerFP11BulletDecalPC12SClsnContactb,
// the weak __ct__11BulletDecalFv). Inferred: the members, the vertex layout and the inline constructor (decal.cpp).
#ifndef GAME_BULLETDECAL_H
#define GAME_BULLETDECAL_H

// A vertex's colour bytes.
struct SDecalColor {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    void Set(unsigned char ar, unsigned char ag, unsigned char ab, unsigned char aa) {
        r = ar;
        g = ag;
        b = ab;
        a = aa;
    }
};

struct SDecalVertex {
    float x, y, z;
    SDecalColor color;                      // +0x0c
    float u, v;
};

class BulletDecal {
public:
    BulletDecal() {
        m_vertices[0].color.Set(0, 0, 0, 128);
        m_vertices[1].color.Set(0, 0, 0, 128);
        m_vertices[2].color.Set(0, 0, 0, 128);
        m_vertices[3].color.Set(0, 0, 0, 128);
    }

    SDecalVertex m_vertices[4];
    BulletDecal* m_next;                    // +0x60
    int m_bin;
};

#endif
