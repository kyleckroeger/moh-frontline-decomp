// cdbobject.cpp: CCDBObject, a collision database (a tree of planes over groups of triangles) as a collision volume: its
// loading, its tests against the other volumes and lines, and the triangles near a sphere. Functions are in the reverse of
// the image's order (deferred code generation); the template instances follow in an order of the compiler's.
//
// Results: 1 apart, 2 in contact, 3 overlapping. The tests are timed in profiler bins 24 to 30; the other OSGetTick calls'
// results are not used, as in the image.
//
// Inferred: the inline helpers (GetDistanceFromPlane for a box and a sphere, Sq, GetLeafTris), SLocalFrame's members and the
// bins' meaning.
#include <math.h>
#undef fabs
#include "game/CVector3.h"
#include "game/CPlane.h"
#include "game/CLine3.h"
#include "game/SClsnContact.h"
#include "game/CCollision.h"
#include "game/IVolume.h"
#include "game/CVolBox.h"
#include "game/CCDBVolBox.h"
#include "game/CVolSphere.h"
#include "game/CVolCapsule.h"
#include "game/CAnimatedVolume.h"
#include "game/CCSGVolume.h"
#include "game/CVolFiber.h"
#include "game/GamePtr32.h"
#include "game/DwiContainers.h"
#include "game/CDBFile.h"
#include "game/CCDBTriangle.h"
#include "game/SProfileBin.h"

// Adds a loaded file's address to a pointer stored as an offset. Ahead of CCDBObject.h, because the instances come out in
// the reverse order of the templates' declarations.
template <class T> void offsetPtr(T*& pointer, int base) {
    if (pointer)
        pointer = GAME_FROM_ADDR32(T, GAME_ADDR32(pointer) + base);
}

#include "game/CCDBObject.h"

inline double fabs(double x) { return __fabs(x); }

extern "C" unsigned int OSGetTick();

static bool g_bDisablePassThru = true;

inline CPlane::CPlane(const CDBPlane& p) : m_normal((const float(&)[3])p.m_normal), m_d(p.m_d) {}

// The distance of a volume beyond a tree node's plane, signed by side, or 0 when the plane crosses it (inferred; the original
// keeps only the capsule's out of line, under this name). The sphere's also serves CAnimatedVolume.
inline float GetDistanceFromPlane(const CPlane& plane, const CVolSphere& sphere) {
    float distance = plane.Dist(sphere.GetCenter());
    float radius = sphere.GetRadius();
    float side = distance - radius;
    if (side > 0.0f)
        return side;
    side = distance + radius;
    if (side < 0.0f)
        return side;
    return 0.0f;
}

inline float GetDistanceFromPlane(const CPlane& plane, const CVolBox& box) {
    CVector3 r0, r1, r2;
    r2 = box.m_basisZ;
    r1 = box.m_basisY;
    r0 = box.m_basisX;
    CVector3 proj(r0.Dot(plane.m_normal), r1.Dot(plane.m_normal), r2.Dot(plane.m_normal));
    float width = (float)fabs(proj.d.v[0]);
    float depth = (float)fabs(proj.d.v[1]);
    float height = (float)fabs(proj.d.v[2]);
    float radius = width * box.m_halfWidth + depth * box.m_halfDepth + height * box.m_halfHeight;
    CVector3 r3 = box.m_center;
    float distance = plane.Dist(r3);
    float side = distance - radius;
    if (side > 0.0f)
        return side;
    side = distance + radius;
    if (side < 0.0f)
        return side;
    return 0.0f;
}

// Inferred: a square helper; without it the capsule test takes other registers.
inline float Sq(float x) { return x * x; }
static inline float GetDistanceFromPlane(const CPlane& plane, const CVolCapsule& capsule) {
    CVector3 start = capsule.m_line.GetStart();
    CVector3 end = capsule.m_line.GetEnd();
    float a = start.Dot(plane.m_normal) - plane.m_d;
    float b = end.Dot(plane.m_normal) - plane.m_d;
    if (a * b > Sq(capsule.m_radius)) {
        float fb = __fabs(b);
        float fa = __fabs(a);
        if (fa <= fb) {
            CVolSphere sphere(start, capsule.m_radius);
            return GetDistanceFromPlane(plane, sphere);
        } else {
            CVolSphere sphere(end, capsule.m_radius);
            return GetDistanceFromPlane(plane, sphere);
        }
    }
    return 0.0f;
}

// The tests of a volume against the tree's leaves and branches gather the tri groups it may touch; a gathered group's count is
// negated as its mark until the caller has tested the groups.
template <class T>
int CCDBObject::TestCDBLeafNodeCollision(const CDBLeafNode& leaf, const T& volume, CCollision& collision, bool flag,
                                         dwi::fast_vec<CDBTriGroup*>& groups) const {
    OSGetTick();
    CCDBVolBox box(leaf.m_box);
    int result = box.TestCollision(volume, collision, false);
    if (result != 1) {
        for (int i = 0; i < leaf.m_groupCount; i++) {
            CDBTriGroup* group = leaf.m_groups[i];
            if (group->m_count > 0) {
                group->m_count = -group->m_count;
                groups.push_back(group);
            }
        }
    }
    OSGetTick();
    return result;
}

template <class T>
int CCDBObject::TestCDBBranchNodeCollision(const CDBBranchNode& root, const T& volume, CCollision& collision, bool flag,
                                           dwi::fast_vec<CDBTriGroup*>& groups) const {
    OSGetTick();
    int result = 1;
    const CDBBranchNode* storage[20];
    dwi::fast_vec<const CDBBranchNode*> stack(storage, 20, 11);
    stack.push_back(&root);
    while (stack.size() != 0) {
        const CDBBranchNode* node = stack.back();
        stack.pop_back();
        CPlane plane(node->m_plane);
        float side = GetDistanceFromPlane(plane, volume);
        if (node->m_front && side >= 0.0f) {
            if (node->m_front->m_type == 1) {
                stack.push_back((const CDBBranchNode*)(CDBNode*)node->m_front);
            } else {
                int r = TestCDBLeafNodeCollision(*(const CDBLeafNode*)(CDBNode*)node->m_front, volume, collision, flag, groups);
                if (r > result)
                    result = r;
            }
        }
        if (node->m_back && side <= 0.0f) {
            if (node->m_back->m_type == 1) {
                stack.push_back((const CDBBranchNode*)(CDBNode*)node->m_back);
            } else {
                int r = TestCDBLeafNodeCollision(*(const CDBLeafNode*)(CDBNode*)node->m_back, volume, collision, flag, groups);
                if (r > result)
                    result = r;
            }
        }
    }
    OSGetTick();
    return result;
}

// Walks the vector through its members: with begin() and end() the compiler emits the instances later in the file.
template <class T>
int TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup*>& groups, const T& volume, CCollision& collision, bool flag) {
    int result = 1;
    for (CDBTriGroup* const* it = groups.m_data; it != groups.m_data + groups.m_size; it++) {
        CDBTriGroup* group = *it;
        CVector3 normal((const float(&)[3])group->m_normal);
        CPlane plane(normal, group->m_d);
        if (volume.TestCollision(plane, collision, false) != 1) {
            GAME_PTR32(CDBTri)* tris = group->m_tris;
            for (int i = 0; i < -group->m_count; i++, tris++) {
                CDBTri* tri = *tris;
                if (g_bDisablePassThru & tri->m_info.m_bytes.m_passThru)
                    break;
                CCDBTriangle triangle(*tri);
                int r = triangle.TestCollision(volume, collision, tri, flag);
                if (r > result) {
                    if ((result = r) == 3)
                        return result;
                }
            }
        }
    }
    return result;
}

int TestCollisionWithTriGroup(const CDBTriGroup& group, const CLine3& line, CCollision& collision, bool flag) {
    g_ProfileBins[26].m_time -= OSGetTick();
    int result = 1;
    CVector3 normal((const float(&)[3])group.m_normal);
    CPlane plane(normal, group.m_d);
    float a = plane.Dist(line.GetStart());
    float b = plane.Dist(line.GetEnd());
    if (a * b < 0.0f) {
        GAME_PTR32(CDBTri) const* tris = group.m_tris;
        for (int i = 0; i < -group.m_count; i++, tris++) {
            CDBTri* tri = *tris;
            CCDBTriangle triangle(*tri);
            CCollision local(collision);
            g_ProfileBins[27].m_time -= OSGetTick();
            int r = triangle.TestCollision(line, local, tri, flag);
            g_ProfileBins[27].m_time += OSGetTick();
            g_ProfileBins[27].m_count++;
            if (r != 1) {
                if (local.m_scale <= collision.m_scale) {
                    collision = local;
                    result = r;
                }
                if (result == 3) {
                    g_ProfileBins[26].m_time += OSGetTick();
                    g_ProfileBins[26].m_count++;
                    return result;
                }
            }
        }
    }
    g_ProfileBins[26].m_time += OSGetTick();
    g_ProfileBins[26].m_count++;
    return result;
}

CCDBObject::CCDBObject(CDB* db) : m_db(db) {
}

CCDBObject::CCDBObject(const CCDBObject& other) : m_db(other.m_db), m_min(other.m_min), m_max(other.m_max) {
}

void CCDBObject::DisablePassThru(bool disable) {
    g_bDisablePassThru = disable;
}

void CCDBObject::Init(CDB* db) {
    m_db = db;
    int base = GAME_ADDR32(m_db);
    offsetPtr(m_db->m_tris, base);
    offsetPtr(m_db->m_groups, base);
    offsetPtr(m_db->m_leaves, base);
    offsetPtr(m_db->m_branches, base);
    offsetPtr(m_db->m_materials, base);
    CDBTriGroup* group = m_db->m_groups;
    for (int i = 0; i < m_db->m_groupCount; i++) {
        for (int j = 0; j < group->m_count; j++) {
            offsetPtr(group->m_tris[j], base);
            CDBTri* tri = group->m_tris[j];
            offsetPtr(tri->m_verts[0], base);
            offsetPtr(tri->m_verts[1], base);
            offsetPtr(tri->m_verts[2], base);
        }
        group = (CDBTriGroup*)((char*)group + (group->m_count * 4 + 20));
    }
    CDBLeafNode* leaf = m_db->m_leaves;
    for (int i = 0; i < m_db->m_leafCount; i++) {
        for (int j = 0; j < leaf->m_groupCount; j++)
            offsetPtr(leaf->m_groups[j], base);
        leaf = (CDBLeafNode*)((char*)leaf + (leaf->m_groupCount * 4 + 68));
    }
    CDBBranchNode* branch = m_db->m_branches;
    for (int i = 0; i < m_db->m_branchCount; i++) {
        offsetPtr(branch->m_front, base);
        offsetPtr(branch->m_back, base);
        branch++;
    }
    if (m_db->m_leafCount > 0) {
        CDB* d = m_db;
        float x;
        float y;
        float z;
        float px;
        float py;
        float pz;
        float qx;
        float qy;
        float qz;
        px = d->m_position.x;
        py = d->m_position.y;
        pz = d->m_position.z;
        x = d->m_size.x * (0.5f * (float)fabs(d->m_rows[0].x)) + d->m_size.y * (0.5f * (float)fabs(d->m_rows[1].x)) + d->m_size.z * (0.5 * fabs(d->m_rows[2].x));
        y = d->m_size.x * (0.5f * (float)fabs(d->m_rows[0].y)) + d->m_size.y * (0.5f * (float)fabs(d->m_rows[1].y)) + d->m_size.z * (0.5 * fabs(d->m_rows[2].y));
        z = d->m_size.x * (0.5f * (float)fabs(d->m_rows[0].z)) + d->m_size.y * (0.5f * (float)fabs(d->m_rows[1].z)) + d->m_size.z * (0.5 * fabs(d->m_rows[2].z));
        m_min.d.v[0] = px - x;
        m_min.d.v[1] = py - y;
        m_min.d.v[2] = pz - z;
        qx = d->m_position.x;
        qy = d->m_position.y;
        qz = d->m_position.z;
        qx += x;
        qy += y;
        qz += z;
        m_max.d.v[0] = qx;
        m_max.d.v[1] = qy;
        m_max.d.v[2] = qz;
    } else {
        m_min.d.v[2] = 0.0f;
        m_min.d.v[1] = 0.0f;
        m_min.d.v[0] = 0.0f;
        m_max.d.v[2] = 0.0f;
        m_max.d.v[1] = 0.0f;
        m_max.d.v[0] = 0.0f;
    }
}

CCDBObject::~CCDBObject() {
}

int CCDBObject::TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

int CCDBObject::TestCollision(const CVolBox& other, CCollision& collision, bool flag) const {
    int result = 1;
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    if (TestCDBBranchNodeCollision(*m_db->m_branches, other, collision, flag, groups) != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    return result;
}

int CCDBObject::TestCollision(const CVolSphere& other, CCollision& collision, bool flag) const {
    g_ProfileBins[29].m_time -= OSGetTick();
    int result = 1;
    OSGetTick();
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    if (TestCDBBranchNodeCollision(*m_db->m_branches, other, collision, flag, groups) != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    OSGetTick();
    g_ProfileBins[29].m_time += OSGetTick();
    g_ProfileBins[29].m_count++;
    return result;
}

int CCDBObject::TestCollision(const CVolCapsule& other, CCollision& collision, bool flag) const {
    g_ProfileBins[30].m_time -= OSGetTick();
    int result = 1;
    OSGetTick();
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    if (TestCDBBranchNodeCollision(*m_db->m_branches, other, collision, flag, groups) != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    OSGetTick();
    g_ProfileBins[30].m_time += OSGetTick();
    g_ProfileBins[30].m_count++;
    return result;
}

int CCDBObject::TestCollision(const CAnimatedVolume& other, CCollision& collision, bool flag) const {
    int result = 1;
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    if (TestCDBBranchNodeCollision(*m_db->m_branches, other, collision, flag, groups) != 1)
        result = TestCollisionWithTriGroups(groups, other, collision, flag);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    return result;
}

int CCDBObject::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

// Inferred: a branch node and the part of the line inside it (80 bytes).
struct SLocalFrame {
    SLocalFrame() {}
    ~SLocalFrame() {}

    const CDBBranchNode* m_node;
    CLine3 m_line;
};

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
    // A profiling timer nothing reads. The original calls OSGetTick here and at the end, drops both results and keeps a trace
    // of the dead arithmetic; the one-element array and the loop are inferred (accepted 2026-12-14, docs/SourceForms.md).
    int ticks[1];
    for (int k = 0; k < 1; k++)
        ticks[k] = -OSGetTick();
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
    ticks[0] += OSGetTick();
    return result;
}

void CCDBObject::GetExtents(CVector3& minimum, CVector3& maximum) const {
    minimum = m_min;
    maximum = m_max;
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

int CCDBObject::TestCollision(const CLine3& other, CCollision& collision, bool flag) const {
    g_ProfileBins[24].m_time -= OSGetTick();
    OSGetTick();
    CDBTriGroup* storage[2048];
    dwi::fast_vec<CDBTriGroup*> groups(storage, 2048);
    int result = TestCDBBranchNodeCollision(*m_db->m_branches, other, collision, flag, groups);
    for (CDBTriGroup** group = groups.m_data; group != groups.m_data + groups.m_size; group++)
        (*group)->m_count = -(*group)->m_count;
    OSGetTick();
    g_ProfileBins[24].m_time += OSGetTick();
    g_ProfileBins[24].m_count++;
    return result;
}

namespace dwi {
// Inferred: dwi's linear search (the library has find_if and copy).
template <class I, class T>
inline I find(I first, I last, const T& value) {
    for (; first != last; first++)
        if (*first == value)
            break;
    return first;
}
}

/* Inferred inline helper (the name is this project's): the leaf's box is
   tested against the sphere, then each triangle of its tri groups; touching
   triangles not yet listed are appended, until the vector is full. */
inline void GetLeafTris(const CDBLeafNode& leaf, dwi::fast_vec<const CDBTri*>& tris, const CVolSphere& sphere) {
    CCDBVolBox box(leaf.m_box);
    CCollision collision;
    if (box.TestCollision(sphere, collision, false) != 1) {
        for (int i = 0; i < leaf.m_groupCount; i++) {
            CDBTriGroup* group = leaf.m_groups[i];
            for (int j = 0; j < group->m_count; j++) {
                if (tris.size() == tris.capacity())
                    return;
                const CDBTri* tri = group->m_tris[j];
                CCDBTriangle triangle(*tri);
                if (triangle.TestCollision(sphere, collision, tri, false) != 1) {
                    if (dwi::find(tris.begin(), tris.end(), tri) == tris.end())
                        tris.push_back(tri);
                }
            }
        }
    }
}

void CCDBObject::GetIntersectingTris(dwi::fast_vec<const CDBTri*>& tris, const CVolSphere& sphere) const {
    OSGetTick();
    const CDBBranchNode* storage[20];
    dwi::fast_vec<const CDBBranchNode*> stack(storage, 20, 11);
    stack.push_back(m_db->m_branches);  // the root branch node (+0x30)
    while (stack.size() != 0) {
        const CDBBranchNode* node = stack.back();
        stack.pop_back();
        CPlane plane(node->m_plane);
        float side = GetDistanceFromPlane(plane, sphere);
        if (node->m_front && side >= 0.0f) {
            if (node->m_front->m_type == 1) {
                stack.push_back((const CDBBranchNode*)(CDBNode*)node->m_front);
            } else {
                const CDBLeafNode* leaf = (const CDBLeafNode*)(CDBNode*)node->m_front;
                GetLeafTris(*leaf, tris, sphere);
            }
        }
        if (node->m_back && side <= 0.0f) {
            if (node->m_back->m_type == 1) {
                stack.push_back((const CDBBranchNode*)(CDBNode*)node->m_back);
            } else {
                const CDBLeafNode* leaf = (const CDBLeafNode*)(CDBNode*)node->m_back;
                GetLeafTris(*leaf, tris, sphere);
            }
        }
    }
    OSGetTick();
}
