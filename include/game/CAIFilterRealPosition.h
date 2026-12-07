// CAIFilterRealPosition: an AI filter position (x, y, z), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the four distance members are out of line (AIFilter.cpp); the default
// constructor is a weak empty copy (__ct__21CAIFilterRealPositionFv, 4 bytes), so it is inline here.
// 16 bytes (decision (ct)): AITankObject's constructor builds `m_positions[3]` through __construct_array with
// element size 16 and this class's own constructor, and every holder's members after a position start 16 bytes
// on (the views that padded from +0xc were re-checked byte-exact). The fourth word is never read.
//
// Inferred, not in any mangled name: the member names (x, y, z, as 33 matched views spell them).
// CAIFilterRealVector3 (CAIFilterRealVector3.h) derives from it; that header defines the inlines below that need it.
#ifndef GAME_CAIFILTERREALPOSITION_H
#define GAME_CAIFILTERREALPOSITION_H

class CVector3;
class CAIFilterRealVector3;

class CAIFilterRealPosition {
public:
    CAIFilterRealPosition() {}
    // View-only inlines (no symbol; ruling 11), each in the form of the units named. The copies load z, y, x
    // and store x, y, z, as five matched views write them (the implicit copy schedules differently there);
    // operator= declares y first (AIObject, AIObject_setlocation, ObstacleAvoidance's CopyPosition have this form).
    CAIFilterRealPosition(const CAIFilterRealPosition& o) {                   // inferred from PathNodeList_closest
        float z_ = o.z;
        float y_ = o.y;
        float x_ = o.x;
        x = x_;
        y = y_;
        z = z_;
    }
    CAIFilterRealPosition(float ax, float ay, float az) { x = ax; y = ay; z = az; } // inferred from ObstacleAvoidance
    CAIFilterRealPosition(CVector3 v);                                       // AIFilter_queries; CAIFilterRealVector3.h
    CAIFilterRealPosition& operator=(const CAIFilterRealPosition& o) {      // inferred from AIObject, PathNodeList_closest
        float y_;
        float z_ = o.z;
        y_ = o.y;
        float x_ = o.x;
        x = x_;
        y = y_;
        z = z_;
        return *this;
    }
    void Set(float nx, float ny, float nz) { x = nx; y = ny; z = nz; }       // inferred from CoverPoint_peek
    CAIFilterRealPosition& operator+=(const CAIFilterRealVector3& v);         // ObstacleAvoidance; CAIFilterRealVector3.h
    CAIFilterRealPosition operator+(const CAIFilterRealVector3& v) const;     // ObstacleAvoidance; CAIFilterRealVector3.h
    float GetDistance(const CAIFilterRealPosition& other) const;             // PathNodeList_closest; CAIFilterRealVector3.h
    float GetDistanceXYReal(const CAIFilterRealPosition&) const;
    float GetDistanceXYZReal(const CAIFilterRealPosition&) const;
    float GetDistanceSquaredXYReal(const CAIFilterRealPosition&) const;
    float GetDistanceSquaredXYZReal(const CAIFilterRealPosition&) const;

    float x;
    float y;
    float z;
    float w;                                                                 // unused fourth word (decision (ct))
};

#endif
