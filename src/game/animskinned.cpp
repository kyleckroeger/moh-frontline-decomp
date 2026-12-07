// animskinned.cpp, the whole file. The weak CAnimSkinned::AsAnimSkinned
// (the object itself) comes first. CAnimSkinned's
// UpdateSkeletonMatrices traverses the skeleton (+3252) for the frame
// (+3280) under a unit matrix pushed on g_matStack, then widens the bounds
// it reports (when asked for) by 0.1 on each side. BindSkeleton clears +3320
// and the vector at +3288, copies each bone's three short offsets (+1312 of
// the skeleton, its bone count at +6) scaled by 16 into the array at +3336,
// binds the skeleton to the cluster object (+3232) and keeps it. SetRotation,
// ExtractRotation and ExtractTranslation keep or report the rotation (+12)
// and the extracted rotation (+3828) and translation (+3832, copied as a
// double pair) flagged by bits 0 and 1 of +3824. UpdateAnimation runs the
// base update, blends the skeleton frames, copies a flag of the animation
// data (+2612) unless +3265 is set, extracts the motion's rotation and
// translation for the current state and updates the floating bone. Init
// initialises the header (+4), the base, the render (+2624), cluster and
// geometry (+2644) objects and keeps the frame source (+3260) when given;
// Draw takes a matrix cache entry for the cluster and flags the render object
// when the entry is new before the base draw; InitClass is empty.
// Then the destructor, the constructor (builds the CAnimated part: its
// table, 16 animation channels, two matrices whose inline constructors
// initialise the matrix class once, and two vector arrays; then its own table,
// a count of 80 at +3280 and two pointers to its own storage) and the static
// initialisation of the skinned-animation matrix cache (constructed with 16,
// 384 and 192; the meaning of the arguments is not known).
// The classes, functions and globals are named by the symbols; the virtuals
// are declared in table order (__vt__12CAnimSkinned, emitted here with the
// RTTI records; CAnimated's table is keyed on UpdateAnimation, defined
// elsewhere, and its inline destructor is a weak duplicate); the members, the
// structures' fields and the C functions' parameter types are inferred (the
// frame is embedded at +3280; m_frame only marks its start, its size unknown,
// and its first word is the count the constructor sets; the cache slot
// follows animated_bind.cpp). CAnimated's members are the constructor's view
// with the skeleton code's names (the header, rotation, motion channels,
// state machine, animation data, render and geometry objects).
#include "game/CMatrix.h"
#include "game/CharSkel.h"
#include "game/CAnimSkinned.h"
class CDrawContext;
class CAnimObject;


struct CharFrame_t;




/* inferred: the animation data; its first flag bit is copied to +3264 */
struct AnimDataView {
    unsigned char unknown00[16];
    unsigned char flag : 1;
};




struct TUInt128;

void DMRenderInitObject(DMRenderObject_T*, TUInt128*, TUInt128*, unsigned long);
void DMClusterInitObject(DMClusterObject_T*, float (*)[3][4], float (*)[3][4], unsigned long);
void DMRenderBindClusterObj(DMRenderObject_T*, DMClusterObject_T*);
void DMGeomSetNodeState(DMGeometryState_T*, long, long);
void DMRenderSetFlags(DMRenderObject_T*, unsigned long);
void DMClusterBindSkeleton(DMClusterObject_T*, CharSkel_t*);
void DMClusterSkelTraverse(CharFrame_t*, CharSkel_t*, CMatrix*, CVector3*, CVector3*);

extern "C" {
void AnimInitHeader(unsigned short*, short, unsigned short, short); /* the count is passed unextended */
unsigned short AnimStGetCurrentState(void*);
void BlendSkelFrames(void*, AnimDataView*);
bool AnimMotCalcAnimRot(unsigned short*, void*, AnimDataView*, long*, unsigned short, int);
bool AnimMotCalcAnimPos(unsigned short*, void*, AnimDataView*, CVector3*, unsigned short, int);
bool AnimMotCalcFloatingBone(unsigned short*, void*, AnimDataView*, void*, void*, unsigned long, int);
}

class CMatrixStack {
public:
    void PushUnit();
    void Pop();
};

extern CMatrixStack* g_matStack;

struct AnimCacheVectorView;
struct AnimCacheMatrixView;

struct AnimCacheSlotView {
    AnimCacheSlotView(AnimCacheVectorView* v, AnimCacheMatrixView* m) : vectors(v), matrices(m) {}

    AnimCacheVectorView* vectors;
    AnimCacheMatrixView* matrices;
};

class CAnimMatrixCache {
public:
    CAnimMatrixCache(int, int, int);
    AnimCacheSlotView GetEntry(void*, bool&);
    void Update();

    unsigned char unknown00[36];
};


extern class CAnimMatrixCache g_animSkinnedCache;

/* inferred file-private view: ExtractTranslation copies the vector as this
   union of a double pair and four floats (the shared CVector3Pair struct
   schedules the copy differently) */
union CVector3PairView {
    double pair[2];
    float v[4];
};



class CAnimMorph;
class CAnimSkinned;


__declspec(weak) CAnimSkinned* CAnimSkinned::AsAnimSkinned() {
    return this;
}

void CAnimSkinned::UpdateSkeletonMatrices(CMatrix* matrices, CVector3* min, CVector3* max) {
    g_matStack->PushUnit();
    DMClusterSkelTraverse((CharFrame_t*)m_frame, m_skeleton, matrices, min, max);
    g_matStack->Pop();
    if (min) {
        min->x -= 0.1f;
        min->y -= 0.1f;
        min->z -= 0.1f;
    }
    if (max) {
        max->x += 0.1f;
        max->y += 0.1f;
        max->z += 0.1f;
    }
}

void CAnimSkinned::BindSkeleton(CharSkel_t* skeleton) {
    m_value0cf8 = 0;
    m_offset.x = 0.0f;
    m_offset.y = 0.0f;
    m_offset.z = 0.0f;
    CopyOffsets(skeleton);
    DMClusterBindSkeleton(&m_cluster, skeleton);
    m_skeleton = skeleton;
}

void CAnimSkinned::SetRotation(long rotation) {
    m_rotation = rotation;
}

bool CAnimSkinned::ExtractTranslation(CVector3* translation) {
    if (m_extractFlags & 2) {
        *(CVector3PairView*)translation = *(CVector3PairView*)&m_extractedTranslation;
        return 1;
    }
    return 0;
}

bool CAnimSkinned::ExtractRotation(long* rotation) {
    if (m_extractFlags & 1) {
        *rotation = m_extractedRotation;
        return 1;
    }
    return 0;
}

void CAnimSkinned::UpdateAnimation(float time) {
    CAnimated::UpdateAnimation(time);
    BlendSkelFrames(m_frame, ((AnimDataView*)m_weightList));
    if (!m_stateFlag)
        m_lipSyncLock = ((AnimDataView*)m_weightList)->flag;
    unsigned short state = AnimStGetCurrentState(m_stateMachine);
    m_extractedRotation = 0;
    if (AnimMotCalcAnimRot(&m_header, m_channels, ((AnimDataView*)m_weightList), &m_extractedRotation, state, 0))
        m_extractFlags = 1;
    m_extractedTranslation.x = m_extractedTranslation.y = m_extractedTranslation.z = 0.0f;
    if (AnimMotCalcAnimPos(&m_header, m_channels, ((AnimDataView*)m_weightList), &m_extractedTranslation, state, 0))
        m_extractFlags |= 2;
    AnimMotCalcFloatingBone(&m_header, m_channels, ((AnimDataView*)m_weightList), (char*)m_root + 24, (char*)m_root + 44,
                            0xffff, 1);
}

void CAnimSkinned::Init(CAnimObject* object, unsigned short count, CharFrame_t* frame) {
    AnimInitHeader(&m_header, 0, count, 16);
    CAnimated::Init(object, count);
    DMRenderInitObject(&m_render, 0, 0, 0);
    DMClusterInitObject(&m_cluster, 0, 0, 0);
    DMRenderBindClusterObj(&m_render, &m_cluster);
    DMGeomSetNodeState(&m_render.geometry, 0, 0);
    if (frame)
        m_root = (AnimRootView*)frame;
}

void CAnimSkinned::Draw(CDrawContext& context) {
    g_animSkinnedCache.Update();
    bool created;
    AnimCacheSlotView slot = g_animSkinnedCache.GetEntry(this, created);
    m_cluster.matrices[0] = (float (*)[3][4])slot.matrices;
    m_cluster.count = 192;
    if (created)
        DMRenderSetFlags(&m_render, 1);
    CAnimated::Draw(context);
}

void CAnimSkinned::InitClass() {
}

CAnimSkinned::~CAnimSkinned() {
}

CAnimSkinned::CAnimSkinned() {
    m_frameCount = 80;
    m_storagePtr = m_storage;
    m_root = (AnimRootView*)&m_frameCount;
}

CAnimMatrixCache g_animSkinnedCache(16, 384, 192);
