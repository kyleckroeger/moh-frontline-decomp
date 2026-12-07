// A fragment of cdbobject.cpp: CCDBObject's collision tests against
// CCSGVolume and IVolume (swapped: the collision order is reversed and the
// other volume tests this one) and against CAnimatedVolume, CVolCapsule,
// CVolSphere and CVolBox: the branch-node test of the collision data's root
// gathers tri groups into a vector over 2048 entries of stack storage, the
// groups are tested unless the branch test returned 1, and each gathered
// group's mark is negated again. The capsule and sphere tests are timed in
// profiler bins 30 and 29 (the second OSGetTick call of each pair is unused,
// as in the image). The tests return int-sized results here (inferred). The file name is this project's; the
// original record is cdbobject.cpp and the functions around these are not part of
// this unit. The classes come from the shared headers; the collision data's
// root is its first branch node (CDB m_branches). The vector's storage
// constructor and the tri group's mark are DwiContainers.h/CDBFile.h's; the
// templates are declared only.
#include "game/CVector3.h"
#include "game/CCollision.h"
#include "game/IVolume.h"
#include "game/CCSGVolume.h"

extern "C" void MEM_free(void*);
extern "C" unsigned int OSGetTick();

#include "game/DwiContainers.h"
namespace dwi {
// Inferred: the vector over caller storage (inline constructor; the
// destructor frees the storage only when the vector owns it).

}

#include "game/CDBFile.h"

// The profiler bins (24 bytes each; time at +8 and count at +20 inferred).
#include "game/SProfileBin.h"


template <class T>
int TestCollisionWithTriGroups(const dwi::fast_vec<CDBTriGroup*>&, const T&, CCollision&, bool);

#include "game/CCDBObject.h"

int CCDBObject::TestCollision(const CCSGVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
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

int CCDBObject::TestCollision(const IVolume& other, CCollision& collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}
