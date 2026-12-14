// mB 2026-12-06: moved onto the unit's shared headers (cdbobject_line preamble, CLine3.h, CVolBox.h, CDBFile.h, DwiContainers.h fast_vec; CPlane view as the landed cdbobject_trigroups): score 1 unchanged.
// real2 (2026-11-12): 1 real line, unchanged: the split point is mid.Scale(GetDirection(), t); mid.Add(GetStart()) and SetSE uses m_dir.Sub (the original's CVector3 members), replacing an invented scaling constructor, operator* and operator+= (direct field arguments: 590-607).
// A fragment of cdbobject.cpp (0x8006ff68): CCDBObject's line test (the root
// branch node's test of the line, gathering tri groups into a vector over
// 2048 entries of stack storage, whose marks are negated again; timed in
// profiler bin 24 with the second OSGetTick call of each pair unused, as in
// the image), the weak dwi::fast_vec<CDBTriGroup*> destructor (emitted after
// its first use, which inlines it), the fiber test (sets the collision's line
// flag, tests the fiber's line through the line-test virtual and records
// this object in the contact on a result of 2; profiler bin 28) and
// GetExtents (the stored minimum and maximum). The file name is this
// project's; the original record is cdbobject.cpp and the functions around
// these are not part of this unit. The classes come from the mangled
// symbols; IVolume's virtual functions are declared in the order of
// __vt__7IVolume and CCDBObject redeclares them with its destructor first
// (defined elsewhere, so its virtual table is not emitted here). The
// collision flag, the contact's object at +40, the vector's storage
// constructor, the tri group's mark, the data's root node, the extents at +8
// and +24 and the profiler bin fields are inferred views; the templates are
// declared only, and the tests return int-sized results (inferred).
class CMatrix;
// Inferred: CVector3 as four floats overlaid with two doubles (its copies
// move doubleword pairs).


#include "game/CVector3.h"

class CTriangle;
class CPlane;
class CLine3;
class CVolBox;
class CVolSphere;
class CVolCapsule;
class CCDBObject;
class CWorldVolume;
class CAnimatedVolume;

class IVolume;
class CVolFiber;

// Inferred: the contact's colliding object at +40.
#include "game/SClsnContact.h"


#include "game/CCollision.h"


#include "game/IVolume.h"


class CCSGVolume : public IVolume {};

#include "game/CVolFiber.h"


extern "C" void MEM_free(void*);
extern "C" unsigned int OSGetTick();

#include "game/DwiContainers.h"
namespace dwi {
// Inferred: the vector over caller storage (inline constructor; the
// destructor frees the storage only when the vector owns it).

}

#include "game/CDBFile.h"

struct CDBBranchNode;

// Inferred: the collision data's root branch node at +48.
struct CDBDataView {
    unsigned char unknown00[48];
    CDBBranchNode* m_root;
};

// The profiler bins (24 bytes each; time at +8 and count at +20 inferred).
struct SProfileBin {
    SProfileBin();

    int unknown00;
    int unknown04;
    int m_time;
    int unknown0c;
    int unknown10;
    int m_count;
};

class CPlane {
public:
    CPlane(CVector3, float);
    CPlane(const struct CDBPlane& p);
    ~CPlane() {}
    float Dist(const CVector3& v) const {
        return m_normal.d.v[0] * v.d.v[0] + m_normal.d.v[1] * v.d.v[1] + m_normal.d.v[2] * v.d.v[2] - m_d;
    }
    CVector3 m_normal;
    float m_d;
} __attribute__((aligned(16)));
inline CPlane::CPlane(const CDBPlane& p) : m_normal((const float(&)[3])p.m_normal), m_d(p.m_d) {}
#include "game/CVolBox.h"
struct CDBBox;
class CCDBVolBox : public CVolBox {
public:
    CCDBVolBox(const CDBBox&);
    virtual ~CCDBVolBox() {}
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
};
struct SLocalFrame {
    SLocalFrame() {}
    ~SLocalFrame() {}

    const CDBBranchNode* m_node;
    CLine3 m_line;
};
int TestCollisionWithTriGroup(const CDBTriGroup&, const CLine3&, CCollision&, bool);
extern SProfileBin g_ProfileBins[31];

template <class T>
int TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup*>&, const T&, CCollision&, bool);

class CCDBObject : public IVolume {
public:
    virtual ~CCDBObject();
    virtual IVolume* Create() const;
    virtual void TransformedCopy(const IVolume&, const CMatrix&);
    virtual int TestCollision(const IVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CVolBox&, CCollision&, bool) const;
    virtual int TestCollision(const CVolSphere&, CCollision&, bool) const;
    virtual int TestCollision(const CVolCapsule&, CCollision&, bool) const;
    virtual int TestCollision(const CCDBObject&, CCollision&, bool) const;
    virtual int TestCollision(const CVolFiber&, CCollision&, bool) const;
    virtual int TestCollision(const CAnimatedVolume&, CCollision&, bool) const;
    virtual int TestCollision(const CWorldVolume&, CCollision&, bool) const;
    virtual int TestCollision(CVector3, CCollision&, bool) const;
    virtual int TestCollision(const CLine3&, CCollision&, bool) const;
    virtual int TestCollision(const CPlane&, CCollision&, bool) const;
    virtual int TestCollision(const CTriangle&, CCollision&, bool) const;
    template <class T>
    int TestCDBBranchNodeCollision(const CDBBranchNode&, const T&, CCollision&, bool, dwi::fast_vec<CDBTriGroup*>&) const;
    template <class T>
    int TestCDBLeafNodeCollision(const CDBLeafNode&, const T&, CCollision&, bool, dwi::fast_vec<CDBTriGroup*>&) const;

    void GetExtents(CVector3&, CVector3&) const;

    CDBDataView* m_data;
    CVector3 m_min;
    CVector3 m_max;
};

int CCDBObject::TestCollision(const CLine3& other, CCollision& collision, bool flag) const {
    g_ProfileBins[24].m_time -= OSGetTick();
    OSGetTick();
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    int result = TestCDBBranchNodeCollision(*m_data->m_root, other, collision, flag, groups);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    OSGetTick();
    g_ProfileBins[24].m_time += OSGetTick();
    g_ProfileBins[24].m_count++;
    return result;
}

int CCDBObject::TestCollision(const CVolFiber& other, CCollision& collision, bool flag) const {
    g_ProfileBins[28].m_time -= OSGetTick();
    collision.m_scaleTime = 1;
    int result = TestCollision(other.GetLine(), collision, flag);
    if (result == 2 && collision.m_contacts)
        collision.m_contacts->m_object = this;
    g_ProfileBins[28].m_time += OSGetTick();
    g_ProfileBins[28].m_count++;
    return result;
}

void CCDBObject::GetExtents(CVector3& minimum, CVector3& maximum) const {
    minimum = m_min;
    maximum = m_max;
}

template <>
inline int CCDBObject::TestCDBLeafNodeCollision<CLine3>(const CDBLeafNode& leaf, const CLine3& line, CCollision& collision, bool flag,
                                                       dwi::fast_vec<CDBTriGroup*>& groups) const {
    OSGetTick();
    g_ProfileBins[25].m_time -= OSGetTick();
    CCDBVolBox box(leaf.m_box);
    int result = 1;
    if (box.TestCollision(line, collision, false) != 1) {
        for (int i = 0; i < leaf.m_groupCount; i++) {
            CDBTriGroup* group = leaf.m_groups[i];
            if (group->m_count > 0) {
                group->m_count = -group->m_count;
                groups.push_back(group);
                int r = TestCollisionWithTriGroup(*group, line, collision, flag);
                if (r > result && (result = r) == 3)
                    break;
            }
        }
    }
    g_ProfileBins[25].m_time += OSGetTick();
    g_ProfileBins[25].m_count++;
    OSGetTick();
    return result;
}


template <>
int CCDBObject::TestCDBBranchNodeCollision<CLine3>(const CDBBranchNode& root, const CLine3& line, CCollision& collision, bool flag,
                                                  dwi::fast_vec<CDBTriGroup*>& groups) const {
    int result = 1;
    int t[1];
    for (int k = 0; k < 1; k++) t[k] = -OSGetTick();
    SLocalFrame storage[20];
    SLocalFrame* base = storage;
    dwi::fast_vec<SLocalFrame> stack(storage, 20, 11);
    SLocalFrame start;
    start.m_node = &root;
    start.m_line = line;
    stack.push_back(start);
    while (stack.size() != 0) {
        SLocalFrame cur = stack.back();
        stack.pop_back();
        const CDBNode* first = 0;
        const CDBNode* second = 0;
        CPlane plane(cur.m_node->m_plane);
        float d0 = plane.Dist(cur.m_line.GetStart());
        float d1 = plane.Dist(cur.m_line.GetEnd());
        CLine3 front;
        CLine3 back;
        if (d0 >= 0.0f) {
            first = cur.m_node->m_front;
            if (d1 < 0.0f) {
                second = cur.m_node->m_back;
                float t = d0 / (d0 - d1);
                CVector3 mid;
                mid.Scale(cur.m_line.GetDirection(), t);
                mid.Add(cur.m_line.GetStart());
                front.SetSE(cur.m_line.m_start, mid);
                back.SetSE(mid, cur.m_line.m_end);
            } else {
                front.SetSE(cur.m_line.m_start, cur.m_line.m_end);
            }
        } else {
            first = cur.m_node->m_back;
            if (d1 >= 0.0f) {
                second = cur.m_node->m_front;
                float t = -d0 / (d1 - d0);
                CVector3 mid;
                mid.Scale(cur.m_line.GetDirection(), t);
                mid.Add(cur.m_line.GetStart());
                back.SetSE(cur.m_line.m_start, mid);
                front.SetSE(mid, cur.m_line.m_end);
            } else {
                back = cur.m_line;
            }
        }
        if (first) {
            if (first->m_type == 1) {
                SLocalFrame frame;
                if (first == cur.m_node->m_front)
                    frame.m_line = front;
                else
                    frame.m_line = back;
                frame.m_node = (const CDBBranchNode*)first;
                stack.push_back(frame);
            } else {
                int r = TestCDBLeafNodeCollision(*(const CDBLeafNode*)first, line, collision, flag, groups);
                if (r > result) {
                    result = r;
                    if (result == 3)
                        break;
                }
            }
        }
        if (second) {
            if (second->m_type == 1) {
                SLocalFrame frame;
                if (second == cur.m_node->m_front)
                    frame.m_line = front;
                else
                    frame.m_line = back;
                frame.m_node = (const CDBBranchNode*)second;
                stack.push_back(frame);
            } else {
                int r = TestCDBLeafNodeCollision(*(const CDBLeafNode*)second, line, collision, flag, groups);
                if (r > result) {
                    result = r;
                    if (result == 3)
                        break;
                }
            }
        }
    }
    t[0] += OSGetTick();
    return result;
}
