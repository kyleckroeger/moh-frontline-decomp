// CCoverPoint: a place an AI soldier can take cover at: its trigger-table entry and which sides are taken (CoverPoint.cpp).
//
// From the original: the name and the out-of-line functions. Inferred: the members, the trigger entry's view and the
// inline helpers GetTypes (defined by CoverPoint.cpp, its only user) and GetFront (no symbols).
#ifndef GAME_CCOVERPOINT_H
#define GAME_CCOVERPOINT_H

#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterGlobal.h"

class CAIObject;
struct CoverPointTypes;

// The cover point's trigger entry: its position and orientation and the sides it offers.
struct CoverPointObjectView {
    unsigned char unknown00[16];
    float x;
    float y;
    float z;
    CQuaternion orientation;
    unsigned char unknown2c[68];
    union {
        int word;
        struct {
            unsigned char m_flag80 : 1;
            unsigned char m_flag40 : 1;
            unsigned char m_flag20 : 1;
            unsigned char m_flag10 : 1;
            unsigned char m_flag08 : 1;
            unsigned char m_flag04 : 1;
            unsigned char m_flag02 : 1;
            unsigned char m_flag01 : 1;
        } bits;
    } flags;

    void GetFront(CAIFilterRealVector3& v) const {
        CMatrix matrix;
        orientation.GetMatrix(matrix);
        matrix.GetFront((CVector3&)v);
    }
};

class CCoverPoint {
public:
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    bool FlagAsOccupied(COVERPOINT_TYPE);
    void Invalidate();
    bool ProvidesCover(const CAIFilterRealPosition&, const CAIFilterRealPosition*, const CAIObject*) const;
    COVERPOINT_WALK_MODE CheckLineCollision(const CAIFilterRealPosition&, const CAIFilterRealPosition&, CAIFilterRealPosition*) const;
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
    COVERPOINT_TYPE GetAvailablePeekPosition() const;
    CAIFilterRealVector3 GetPeekLocation();

    inline void GetTypes(CoverPointTypes& out) const;

    void GetFront(CAIFilterRealVector3& v) const { m_object->GetFront(v); }

    unsigned int m_occupied;
    CoverPointObjectView* m_object;
};

#endif
