// CVector4: four floats, shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: __ct__8CVector4Fv is a weak empty constructor (0x8006567c), the one the CAnimSkinned and
// CAnimMorph constructors pass to __construct_array for the DM render record's light and colour arrays; so the
// default constructor is an empty inline here. Inferred: the members (x, y, z, w, as all six matched views name
// them). 16 bytes.
#ifndef GAME_CVECTOR4_H
#define GAME_CVECTOR4_H

class CVector4 {
public:
    CVector4() {}
    CVector4(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}    // inferred from dmrender.cpp

    float x;
    float y;
    float z;
    float w;
};

#endif
