// animmorph.cpp, the whole file (0x80064c9c..0x800656b8): CAnimMorph, an animated mesh with morph targets (the
// soldier's head).
//
// The weak CAnimMorph::AsAnimMorph comes first. LLCharObjCompositeMorph decodes the first frame's morph targets into
// the weights and blends every later frame's into them by the frame's weight. UpdateAnimation runs the base update,
// then composites the weights from the animation's frame list when it has frames, else clears them once. Draw binds
// the morph matrix cache's matrices and blends the display lists when the object's screen size is large enough. The
// static initialiser builds the cache (16, 384, 8).
//
// The unit owns the class's virtual table and RTTI records (the destructor is its key function). The classes,
// functions and globals are named by the mangled symbols; the members, the structures' fields and the C functions'
// parameter types are inferred from offsets and calls.
#include "game/CMatrix.h"
#include "game/CAnimMorph.h"
#include "game/CDrawContext.h"
#include "game/CAnimMatrixCache.h"

class CDrawContext;
class CAnimObject;
struct CharFrame_t;
struct CharSkel_t;
struct TUInt128;
struct AnimMotFrameList_t;
class CAnimSkinned;

void DMRenderSetFlags(DMRenderObject_T*, unsigned long);
void DMRenderInitObject(DMRenderObject_T*, TUInt128*, TUInt128*, unsigned long);
void DMClusterInitObject(DMClusterObject_T*, float (*)[3][4], float (*)[3][4], unsigned long);
void DMRenderBindClusterObj(DMRenderObject_T*, DMClusterObject_T*);
void DMMorphInitObject(DMMorphObject_T*, unsigned long);
void DMRenderBindMorphObj(DMRenderObject_T*, DMMorphObject_T*);
void DMMorphSetMaxActiveTargets(DMMorphObject_T*, unsigned long);
void DMGeomSetNodeState(DMGeometryState_T*, long, long);
void DMMorphBlendDisplayLists(DMRenderObject_T*);

extern "C" void AnimInitHeader(AnimObjHdr_t*, short, unsigned short, short);

__declspec(weak) CAnimMorph* CAnimMorph::AsAnimMorph() {
    return this;
}

/* inferred: an animation frame: its blend weight (+8) and morph data (+76: a byte-swapped
   count, then that many byte-swapped entries) */
struct AnimMotFrame_t {
    unsigned char unknown00[8];
    float weight;
    unsigned char unknown0c[64];
    unsigned short* morph;
};

/* inferred: the frame list starts with its frame count */
struct AnimMotFrameList_t {
    unsigned short count;
    AnimMotFrame_t frames[1];
};

/* inferred: swaps a short's two bytes through a byte view (the morph data
   is stored in the other byte order) */
inline void ChangeEndian(short& value) {
#ifndef GAME_LITTLE_ENDIAN
    unsigned char bytes[2];
    *reinterpret_cast<short*>(bytes) = value;
    unsigned char c = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = c;
    value = *reinterpret_cast<short*>(bytes);
#endif
}

inline void ChangeEndian(unsigned short& value) {
    ChangeEndian(*reinterpret_cast<short*>(&value));
}

/* inferred inlines: the decode is expanded once directly and once inside the
   blend of each later frame */
inline void DecodeMorphFrame(float* weights, unsigned short* data) {
    for (int i = 0; i < 64; i++)
        weights[i] = 0.0f;
    unsigned short count = data[0];
    ChangeEndian(count);
    for (unsigned int i = 0; i < count; i++) {
        unsigned short entry = data[i + 1];
        ChangeEndian(entry);
        int target = entry & 63;
        target++;
        weights[target] = 2.0f * (((unsigned int)entry >> 6) / 1024.0f) - 0.5f;
    }
}

inline void CompositeFrame(float* weights, AnimMotFrame_t* f) {
    float frame[64];
    DecodeMorphFrame(frame, f->morph);
    float w;
    float weight = f->weight;
    int j = 64;
    float* in = frame;
    float* out = weights;
    while (j--) {
        w = *out;
        *out = w + weight * (*in - w);
        out++;
        in++;
    }
}

static void LLCharObjCompositeMorph(float* weights, AnimMotFrameList_t* list) {
    unsigned int count = list->count;
    if (count == 0)
        return;
    DecodeMorphFrame(weights, list->frames[0].morph);
    for (int i = 1; i < count; i++)
        CompositeFrame(weights, &list->frames[i]);
}
extern CAnimMatrixCache g_animMorphCache;

void CAnimMorph::UpdateAnimation(float time) {
    CAnimated::UpdateAnimation(time);
    if (((AnimMotFrameList_t*)m_weightList)->count) {
        LLCharObjCompositeMorph(m_morph.weights, (AnimMotFrameList_t*)m_weightList);
        DMRenderSetFlags(&m_render, 1);
        m_weightsSet = true;
    } else if (m_weightsSet) {
        for (int i = 0; i < 64; i++)
            m_morph.weights[i] = 0.0f;
        m_weightsSet = false;
    }
}

void CAnimMorph::SetBlendTargetWeight(unsigned long target, float weight) {
    float old = m_morph.weights[target];
    m_morph.weights[target] = weight;
    if (weight != old)
        DMRenderSetFlags(&m_render, 1);
}

void CAnimMorph::Init(CAnimObject* object, unsigned short count, CharFrame_t* frame) {
    AnimInitHeader(&m_header, 2, count, 4);
    CAnimated::Init(object, count);
    m_root = (AnimRootView*)frame;
    DMRenderInitObject(&m_render, 0, 0, 0);
    DMClusterInitObject(&m_cluster, 0, 0, 0);
    DMRenderBindClusterObj(&m_render, &m_cluster);
    DMMorphInitObject(&m_morph, 64);
    DMRenderBindMorphObj(&m_render, &m_morph);
    DMMorphSetMaxActiveTargets(&m_morph, 12);
    DMGeomSetNodeState(&m_render.geometry, 0, 0);
    m_weightsSet = true;
}

void CAnimMorph::Draw(CDrawContext& context) {
    if (m_mesh) {
        g_animMorphCache.Update();
        bool fresh;
        AnimCacheSlot slot = g_animMorphCache.GetEntry(this, fresh);
        m_cluster.matrices[0] = (float (*)[3][4])slot.matrices;
        m_cluster.count = 8;
        if (fresh)
            DMRenderSetFlags(&m_render, 1);
        CMatrix* world = (CMatrix*)(context.m_localToWorld);
        CVector3 position;
        position.d.v[0] = world->pos.d.v[0];
        position.d.v[1] = world->pos.d.v[1];
        position.d.v[2] = world->pos.d.v[2];
        CVector3 view;
        context.m_worldToCamera->TransformPoint(view, position);
        CVector3 left = view;
        left.d.v[0] -= 1.0f;
        CVector3 right = view;
        right.d.v[0] += 1.0f;
        CVector4 a;
        context.m_cameraToClip->Transform(a, left);
        CVector4 b;
        context.m_cameraToClip->Transform(b, right);
        a.x /= a.w;
        a.y /= a.w;
        b.x /= b.w;
        b.y /= b.w;
        float dy = b.y - a.y;
        float dx = b.x - a.x;
        if (dx * dx + dy * dy > 1.5f)
            DMMorphBlendDisplayLists(&m_render);
        CAnimated::Draw(context);
    }
}

CAnimMorph::~CAnimMorph() {
}

CAnimMorph::CAnimMorph() {
}

CAnimMatrixCache g_animMorphCache(16, 384, 8);
