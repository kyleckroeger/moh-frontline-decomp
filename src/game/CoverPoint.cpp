// CoverPoint.cpp: the AI's cover points.
// GetTypes maps a cover point record's byte-swapped flag word through a table
// of {flag, peek type} pairs to the peek types it offers (1 left, 2 right, 4
// over the top). GetAvailablePeekPosition keeps those not flagged occupied,
// reduced to 'avail & (1 - avail)' when more than one bit is left;
// FlagAsOccupied and FlagAsUnoccupied set and clear them.
// GetModifiedPosition starts from the record's position and, for types 1 and 2,
// steps 0.275 back from its front and 0.25 to one side; type 4 steps a full
// unit back. GetPeekLocation adds 0.8 units to the peek side (or up) to that
// position, one unit higher.
// CheckLineCollision returns 1 when the line from 'from' to 'to' is clear of
// the environment. Otherwise a point without left or right peek types tries
// 'from' moved 1.5 units to each side of its front, a peek point 0.8 units to
// its peek side; it returns 2 with the first clear position in 'out', else 0.
// ProvidesCover: a position gives no cover from a threat closer than 6 (XY), or
// when the facing is not within 30 degrees of the direction to the threat; with
// an AI object, every object of another (or no) team must also be at least 6
// from the AI, not closer than 6 or than the AI to the position, and not behind
// the facing within 18.
// Invalidate clears the record's flag bits and fires script event 62 on every AI
// object whose cover point is this one.
//
// Compiled with deferred inlining, so the image holds the functions in the
// reverse of this order. The classes, functions and
// cosCoverPointEffectiveAngle are named by the symbols. Inferred: the record,
// the object views, the flag and type meanings, and the inline helpers.
extern "C" {
#include <math.h>
}

struct BSObject;
class CAIFilterObject;

#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CQuaternion.h"
#include "game/CAIFilterRealPosition.h"
#include "game/CAIFilterRealVector3.h"
#include "game/CAIFilterGlobal.h"
#include "game/CoverPointTypes.h"

void DebugMsg(const char*, ...);
bool BSObjectTriggerEvent(BSObject*, unsigned short, void*, BSObject*, bool);


inline void ChangeEndian(int& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[4];
    *reinterpret_cast<int*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[3];
    bytes[3] = c;
    c = bytes[1];
    bytes[1] = bytes[2];
    bytes[2] = c;
    value = *reinterpret_cast<int*>(bytes);
#endif
}

inline float Dot(const CAIFilterRealVector3& a, const CVector3& b) { return a.x * b.d.v[0] + a.y * b.d.v[1] + a.z * b.d.v[2]; }

// A cover point's record in the level file. Its flag word is little-endian.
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

class CAIObject;

class CCoverPoint {
public:
    void FlagAsUnoccupied(COVERPOINT_TYPE);
    bool FlagAsOccupied(COVERPOINT_TYPE);
    void Invalidate();
    bool ProvidesCover(const CAIFilterRealPosition&, const CAIFilterRealPosition*, const CAIObject*) const;
    int CheckLineCollision(const CAIFilterRealPosition&, const CAIFilterRealPosition&, CAIFilterRealPosition*) const;
    void GetModifiedPosition(CAIFilterRealVector3&, COVERPOINT_TYPE) const;
    COVERPOINT_TYPE GetAvailablePeekPosition() const;
    CAIFilterRealVector3 GetPeekLocation();

    void GetTypes(CoverPointTypes& out) const {
        CoverPointTypes types;
        types.m_bits = m_object->flags.word;
        ChangeEndian(*(int*)&types.m_bits);
        struct { unsigned int mask; unsigned int type; } table[8] = {
            {0x01, 1}, {0x02, 2}, {0x04, 4}, {0x08, 4}, {0x10, 1}, {0x20, 2}, {0x40, 1}, {0x80, 2}};
        unsigned int bits = 0;
        for (int i = 0; i < 8; i++) {
            if (types.m_bits & table[i].mask)
                bits |= table[i].type;
        }
        types.m_bits = bits;
        types &= 0xff;
        out.m_bits = types.m_bits & (CoverPointTypes(1) | 2 | 4).m_bits;
        types.m_bits = out.m_bits;
    }

    void GetFront(CAIFilterRealVector3& v) const { m_object->GetFront(v); }

    unsigned int m_occupied;
    CoverPointObjectView* m_object;
};

struct AIFilterScriptView {
    unsigned char unknown00[12];
    BSObject* script;
};

class CAIObject {
public:
    static CAIObject* GetGlobalListStart();

    unsigned char unknown000[4];
    CAIObject* m_next;
    AIFilterScriptView* m_filter;
    unsigned char unknown00c[8];
    unsigned char m_team;
    unsigned char unknown015[3];
    CAIFilterRealPosition m_position;
    unsigned char unknown028[616];
    CCoverPoint* m_coverPoint;
};

// The cosine of 30 degrees, in radians.
static const float cosCoverPointEffectiveAngle = cos(0.5235988f);

COVERPOINT_TYPE CCoverPoint::GetAvailablePeekPosition() const {
    CoverPointTypes types;
    GetTypes(types);
    int avail = ~(m_occupied & 0xff);
    avail &= types.m_bits;
    if (avail <= 1)
        return (COVERPOINT_TYPE)avail;
    avail &= 1 - avail;
    return (COVERPOINT_TYPE)avail;
}

void CCoverPoint::GetModifiedPosition(CAIFilterRealVector3& position, COVERPOINT_TYPE type) const {
    position.Set(m_object->x, m_object->y, m_object->z);
    CoverPointObjectView* object = m_object;
    CMatrix matrix;
    object->orientation.GetMatrix(matrix);
    CAIFilterRealVector3 front;
    matrix.GetFront((CVector3&)front);
    switch (type) {
    case 1: {
        front *= 0.275f;
        position -= front;
        front *= 0.9090909f;
        float t = -front.x;
        front.x = front.y;
        front.y = t;
        position += front;
        break;
    }
    case 2: {
        front *= 0.275f;
        position -= front;
        front *= 0.9090909f;
        float t = front.x;
        front.x = -front.y;
        front.y = t;
        position += front;
        break;
    }
    case 3:
        break;
    case 4:
        front *= 1.0f;
        position -= front;
        break;
    }
}

bool CCoverPoint::FlagAsOccupied(COVERPOINT_TYPE type) {
    CoverPointTypes types;
    GetTypes(types);
    if (type & ~types.m_bits) {
        DebugMsg("Coverpoint flag error! cptTypes = %x cptPosition = %x\n", types.m_bits, type);
        return false;
    }
    m_occupied |= type;
    return true;
}

void CCoverPoint::FlagAsUnoccupied(COVERPOINT_TYPE type) {
    m_occupied &= ~type;
}

int CCoverPoint::CheckLineCollision(const CAIFilterRealPosition& from, const CAIFilterRealPosition& to, CAIFilterRealPosition* out) const {
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(from, to, 0)) {
        CAIFilterRealVector3 test;
        CoverPointTypes types;
        GetTypes(types);
        if (!(types & (CoverPointTypes(0x51) | 0xa2)).m_bits) {
            CAIFilterRealVector3 side;
            {
                GetFront(side);
                float t = side.x;
                side.x = -side.y;
                side.y = t;
                side *= 1.5f;
                test.x = from.x + side.x;
                test.y = from.y + side.y;
                test.z = from.z + side.z;
                if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(test, to, 0)) {
                    float z = test.z; float y = test.y; float x = test.x; out->x = x; out->y = y; out->z = z;
                    return 2;
                }
            }
            {
                GetFront(side);
                float t = -side.x;
                side.x = side.y;
                side.y = t;
                side *= 1.5f;
                test.x = from.x + side.x;
                test.y = from.y + side.y;
                test.z = from.z + side.z;
                if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(test, to, 0)) {
                    float z = test.z; float y = test.y; float x = test.x; out->x = x; out->y = y; out->z = z;
                    return 2;
                }
            }
            return 0;
        }
        CAIFilterRealVector3 side;
        GetFront(side);
        if ((types & 0x51).m_bits) {
            float t = side.x;
            side.x = -side.y;
            side.y = t;
        } else if ((types & 0xa2).m_bits) {
            float t = -side.x;
            side.x = side.y;
            side.y = t;
        }
        side *= 0.8f;
        test.x = from.x + side.x;
        test.y = from.y + side.y;
        test.z = from.z + side.z;
        if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(test, to, 0)) {
            float z = test.z; float y = test.y; float x = test.x; out->x = x; out->y = y; out->z = z;
            return 2;
        }
        return 0;
    }
    return 1;
}

bool CCoverPoint::ProvidesCover(const CAIFilterRealPosition& position, const CAIFilterRealPosition* threat,
                                const CAIObject* ai) const {
    if (position.GetDistanceSquaredXYReal(*threat) < 36.0f)
        return false;
    CoverPointObjectView* data = m_object;
    CMatrix matrix;
    data->orientation.GetMatrix(matrix);
    CVector3 front;
    front = matrix.GetFront();
    CAIFilterRealVector3 direction;
    direction.x = threat->x - position.x;
    direction.y = threat->y - position.y;
    direction.z = threat->z - position.z;
    direction.Normalize();
    if (Dot(direction, front) < cosCoverPointEffectiveAngle)
        return false;
    if (!ai)
        return true;
    float distance = position.GetDistanceSquaredXYReal(ai->m_position);
    for (CAIObject* object = CAIObject::GetGlobalListStart(); object; object = object->m_next) {
        if (object == ai)
            continue;
        if (object->m_team && object->m_team == ai->m_team)
            continue;
        if (ai->m_position.GetDistanceSquaredXYZReal(object->m_position) < 36.0f)
            return false;
        float other = position.GetDistanceSquaredXYReal(object->m_position);
        if (other < 36.0f || other < distance)
            return false;
        direction.x = object->m_position.x - position.x;
        direction.y = object->m_position.y - position.y;
        direction.z = object->m_position.z - position.z;
        direction.Normalize();
        if (Dot(direction, front) < 0.0f && other < 324.0f)
            return false;
    }
    return true;
}

void CCoverPoint::Invalidate() {
    CoverPointObjectView* data = m_object;
    data->flags.bits.m_flag08 = 0;
    data->flags.bits.m_flag40 = 0;
    data->flags.bits.m_flag80 = 0;
    data->flags.bits.m_flag01 = 0;
    data->flags.bits.m_flag02 = 0;
    data->flags.bits.m_flag04 = 0;
    data->flags.bits.m_flag10 = 0;
    data->flags.bits.m_flag20 = 0;
    for (CAIObject* object = CAIObject::GetGlobalListStart(); object; object = object->m_next) {
        if (object->m_coverPoint == this)
            BSObjectTriggerEvent(object->m_filter->script, 62, 0, 0, true);
    }
}

CAIFilterRealVector3 CCoverPoint::GetPeekLocation() {
    CAIFilterRealVector3 front;
    m_object->GetFront(front);
    CoverPointTypes types;
    GetTypes(types);
    if ((types & 0x51).m_bits) {
        float t = front.x;
        front.x = -front.y;
        front.y = t;
    } else if ((types & 0xa2).m_bits) {
        float t = -front.x;
        front.x = front.y;
        front.y = t;
    } else if ((types & 4).m_bits) {
        front.Set(0.0f, 0.0f, 1.0f);
    }
    front *= 0.8f;
    CAIFilterRealVector3 peek;
    CAIFilterRealVector3 position;
    GetModifiedPosition(position, (COVERPOINT_TYPE)types.m_bits);
    peek.Set(position.x + front.x, position.y + front.y, position.z + front.z);
    peek.z += 1.0;
    return peek;
}
