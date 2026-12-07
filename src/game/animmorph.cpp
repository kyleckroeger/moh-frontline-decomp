// The end of animmorph.cpp (0x80064ca0), from the static LLCharObjCompositeMorph on,
// as one unit (merged 2026-11-13 by agent undef from animmorph_weight, animmorph_dtor
// and animmorph; LLCharObjCompositeMorph prepended 2026-12-02 by agent tC).
// LLCharObjCompositeMorph decodes the first frame's morph targets into the weights
// (cleared to 0, then each byte-swapped entry: target (entry & 63) + 1, weight
// 2 * ((entry >> 6) / 1024) - 0.5) and blends every later frame's decoded targets
// into them by the frame's weight. CAnimMorph::UpdateAnimation runs
// the base update, then composites the morph weights (the morph object at
// +3280 starts with them) from the animation's frame list (+2612) when it
// has frames, flagging the render object (+2624) and marking the weights
// set (+3552); otherwise it clears the 64 weights once when they are marked.
// SetBlendTargetWeight stores a blend target's weight and flags the render
// object for an update when the weight changed. Init initialises the header
// (+4), the base, the frame source (+3260), the render, cluster (+3232) and
// morph objects (64 targets, 12 active), the geometry state (+2644) and marks
// the weights. Draw updates the morph matrix cache, binds the cluster's
// matrices and blends the display lists when the object's screen size is large
// enough. Then the destructor (the inline CAnimated destructor), the
// constructor (the CAnimated part: 16 animation channels, two matrices whose
// inline constructors initialise the matrix class once, two vector arrays), the
// weak empty CVector4 and AnimChannel_t constructors and the static
// initialisation of the morph matrix cache (16, 384, 8, as the skinned one).
// The unit is built with RTTI on and declares the destructor first, so it emits
// and owns the file's table (__vt__10CAnimMorph, CAnimated's slots in table
// order) and RTTI records. The classes, functions and globals are named by the
// mangled symbols; the members, the structures' fields and the C functions'
// parameter types are inferred from offsets and calls (the render object as in
// animated_bind.cpp, the header and its unextended count as in
// animskinned_skeleton.cpp, the CAnimated part as in animskinned.cpp).
#include "game/CMatrix.h"
#include "game/CAnimMorph.h"

class CDrawContext;
class CAnimObject;
struct CharFrame_t;
struct CharSkel_t;
struct TUInt128;
struct AnimMotFrameList_t;
class CAnimSkinned;




struct AnimCacheMatrixView;



void DMRenderSetFlags(DMRenderObject_T*, unsigned long);
void DMRenderInitObject(DMRenderObject_T*, TUInt128*, TUInt128*, unsigned long);
void DMClusterInitObject(DMClusterObject_T*, float (*)[3][4], float (*)[3][4], unsigned long);
void DMRenderBindClusterObj(DMRenderObject_T*, DMClusterObject_T*);
void DMMorphInitObject(DMMorphObject_T*, unsigned long);
void DMRenderBindMorphObj(DMRenderObject_T*, DMMorphObject_T*);
void DMMorphSetMaxActiveTargets(DMMorphObject_T*, unsigned long);
void DMGeomSetNodeState(DMGeometryState_T*, long, long);
void DMMorphBlendDisplayLists(DMRenderObject_T*);

extern "C" void AnimInitHeader(unsigned short*, short, unsigned short, short);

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

/* inferred: a single-use assigning inline (name and body inferred). The original's last
   stack slot holds a dead copy of the view position below the argument copies, so
   'left = view' ran inside an inline that copied the vector through a local (the
   second-level Assign form accepted 2026-11-12, with the shared header's reference
   operator=). */
inline void Assign(CVector3& d, const CVector3& s) { CVector3 t = s; d = t; }



class CDrawContext {
public:
    unsigned char unknown000[192];
    CMatrix* m_localToWorld;
    CMatrix* m_worldToView;
    CMatrix* m_viewToScreen;
};

struct AnimCacheVectorView;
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

extern CAnimMatrixCache g_animMorphCache;

/* CAnimated's virtuals in table order (__vt__10CAnimMorph); its destructor is inline
   (weak in the original) and its table is keyed elsewhere (UpdateAnimation). */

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
        AnimCacheSlotView slot = g_animMorphCache.GetEntry(this, fresh);
        m_cluster.matrices[0] = (float (*)[3][4])slot.matrices;
        m_cluster.count = 8;
        if (fresh)
            DMRenderSetFlags(&m_render, 1);
        CMatrix* world = context.m_localToWorld;
        CVector3 position;
        position.x = world->pos.x;
        position.y = world->pos.y;
        position.z = world->pos.z;
        CVector3 view;
        context.m_worldToView->TransformPoint(view, position);
        CVector3 left;
        Assign(left, view);
        left.x -= 1.0f;
        CVector3 right = view;
        right.x += 1.0f;
        CVector4 a;
        context.m_viewToScreen->Transform(a, left);
        CVector4 b;
        context.m_viewToScreen->Transform(b, right);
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
