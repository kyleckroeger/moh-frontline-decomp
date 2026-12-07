// CLine3: a line segment (start, end, direction start->end), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: out of line (cdbgeom.cpp): GetProjection, GetSquaredDistanceBetweenSegments,
// IsDegenerate. Weak (inline) copies: the constructor from two points (placed by player_vec_sub.cpp),
// SetSD (cdbgeom_vector.cpp) and the destructor (debug_picker.cpp), whose bodies these follow. The
// constructor sets the end points through SetSE, inline everywhere. 0x40 bytes, 16-byte aligned.
//
// Inferred, not in any mangled name: the member names (m_start, m_end, m_dir as 26 matched views
// spell them; the cached length and squared length with their valid flags as cdbgeom_vector.cpp
// names them), SetSE and the getters. CVector3 must be complete before this header.
// The explicit self-checking operator= is inferred from player_updateai/player_respawn: with the implicit
// assignment their copies take another float register, so the original declared one (no symbol: inline).
// GetLengthSq/GetLength fill the cached lengths on first use (inferred inlines, ruling 11; names and bodies as
// capsule_capsule, fiber and plane_ctor have them), so the cache members are mutable; GetLength uses MSL's sqrtf (game/msl_sqrtf.h, through CVector3.h).
#ifndef GAME_CLINE3_H
#define GAME_CLINE3_H

class CLine3 {
public:
    CLine3() {}
    CLine3(CVector3 start, CVector3 end) { SetSE(start, end); }
    ~CLine3() {}
    CLine3& operator=(const CLine3& other) {
        if (&other != this) {
            m_start = other.m_start;
            m_end = other.m_end;
            m_dir = other.m_dir;
            m_length = other.m_length;
            m_lengthSq = other.m_lengthSq;
            m_lengthValid = other.m_lengthValid;
            m_lengthSqValid = other.m_lengthSqValid;
        }
        return *this;
    }
    void SetSE(CVector3 start, CVector3 end) {
        m_start = start;
        m_end = end;
        m_dir.x = m_end.x - m_start.x;
        m_dir.y = m_end.y - m_start.y;
        m_dir.z = m_end.z - m_start.z;
        m_lengthValid = 0;
        m_lengthSqValid = 0;
    }
    void SetSD(CVector3 start, CVector3 dir) {
        m_start = start;
        m_dir = dir;
        m_end.x = start.x + dir.x;
        m_end.y = start.y + dir.y;
        m_end.z = start.z + dir.z;
        m_lengthValid = 0;
        m_lengthSqValid = 0;
    }
    CVector3 GetStart() const { return m_start; }
    CVector3 GetEnd() const { return m_end; }
    CVector3 GetDirection() const { return m_dir; }
    void GetProjection(CVector3, CVector3&, float&) const;
    float GetSquaredDistanceBetweenSegments(const CLine3&, float&, float&, float*) const;
    bool IsDegenerate() const;
    float GetLengthSq() const {
        if (!m_lengthSqValid) {
            m_lengthSq = m_dir.LengthSq();
            m_lengthSqValid = 1;
        }
        return m_lengthSq;
    }
    float GetLength() const {
        if (!m_lengthValid) {
            m_length = sqrtf(GetLengthSq());
            m_lengthValid = 1;
        }
        return m_length;
    }

    CVector3 m_start;
    CVector3 m_end;
    CVector3 m_dir;
    mutable float m_length;
    mutable float m_lengthSq;
    mutable unsigned char m_lengthValid;
    mutable unsigned char m_lengthSqValid;
} __attribute__((aligned(16)));

#endif
