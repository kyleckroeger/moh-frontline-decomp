// CVector2: a 2D vector (x, y) with Rotate by a fixed-point angle; shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: the name and Rotate (Rotate__8CVector2FRC8CVector2l). Inferred: the members and the empty
// inline constructor (animmot.cpp's view).
#ifndef GAME_CVECTOR2_H
#define GAME_CVECTOR2_H

class CVector2 {
public:
    CVector2() {}
    void Rotate(const CVector2& source, long angle);

    float x;
    float y;
};

#endif
