// dmcluster.cpp, the whole file (0x800f4e98..0x800f5860): the matrices of skinned ("cluster") meshes. The file is
// compiled with -inline auto,deferred: functions are emitted in reverse source order, so the source runs from the
// end of the image to its start.
//
// DMClusterSkelTraverse starts the file's matrix stack at the frame's position and turn and walks the skeleton;
// DMClusterSkelTraverseHeirarchy fills each bone's matrix and the bounds of the bone positions.
// DMClusterSynthesizeMatrices builds the mesh's extra bones: each takes its parent's scratch matrix, turned by the
// bone's angles blended from a base orientation set (the mesh's own or the skeleton's) towards the frame's.
//
// The functions, classes and globals are named by the symbols; members, the frame and synthesized-bone views and
// the stack's inline accessors (shared with IStudioFuncs.cpp) are inferred. CMatrix's default constructor takes a
// default argument, unknown here: its array wrapper __defctor__7CMatrixFv is used by the static initialiser.
#include "game/CVector3.h"
#include "game/CMatrix.h"
#include "game/CMatrixStack.h"
#include "game/CharSkel.h"
#include "game/CDMesh.h"

float MathSinf(float);
float MathCosf(float);

static CMatrixStack* _dmeshStack;
static CMatrix _scratchMats[128];
extern CMatrixStack* g_matStack;

struct DMClusterObject_T {
    unsigned long count;
    float (*matrices[2])[3][4];
    CharSkel_t* skeleton;
};

struct CharOrient3_t {
    short a;
    short b;
    short c;
};

/* inferred: one synthesized bone: the bone, its parent and the blend (4.12) */
struct DMSynthEntry {
    unsigned char bone;
    unsigned char parent;
    unsigned short t;
};

/* inferred: the frame's position, turn and orientations */
struct CharFrame_t {
    unsigned char unknown00[8];
    CVector3 position;
    unsigned char unknown18[16];
    int turn;
    unsigned char unknown2c[12];
    CharOrient3_t* orients;
};

inline CMatrix& CMatrixStack::Current() {
    return m_stack[m_index];
}

inline void CMatrixStack::PreTranslate(CVector3 v) {
    Current().PreTranslate(v);
}

inline void CMatrixStack::RotateX(float angle) {
    Current().RotateX(angle);
}

inline void CMatrixStack::RotateY(float angle) {
    Current().RotateY(angle);
}

inline void CMatrixStack::RotateZ(float angle) {
    Current().RotateZ(angle);
}

static void _matrix_rot_yzx(CMatrix& m, long ay, long az, long ax);
void DMClusterSkelTraverseHeirarchy(CharOrient3_t*, CharSkel_t*, CMatrix*, CVector3*, CVector3*);

void DMClusterInit() {
    _dmeshStack = new CMatrixStack;
    _dmeshStack->Allocate(16);
}

void DMClusterShutdown() {
    delete _dmeshStack;
}

void DMClusterSynthesizeMatrices(unsigned long index, DMClusterObject_T* cluster, CDMesh* mesh, CharOrient3_t* orients) {
    DMSynthEntry* entry;
    int count;
    float (*out)[3][4];
    CharOrient3_t* base;
    int bone;
    unsigned long t;
    CMatrix* mats;
    out = cluster->matrices[index];
    mats = &_scratchMats[1];
    if (mesh->m_version == 1)
        base = (CharOrient3_t*)(short*)mesh->m_jointPositions;
    else
        base = (CharOrient3_t*)cluster->skeleton->shorts;
    count = mesh->m_refCount;
    entry = (DMSynthEntry*)(unsigned char*)mesh->m_refs;
    while (count > 0) {
        bone = entry->bone;
        int parent = entry->parent;
        count--;
        t = entry->t;
        entry++;
        CharOrient3_t* from = &base[bone];
        CharOrient3_t* to = &orients[bone];
        long a = from->a * 16;
        long b = from->b * 16;
        long c = from->c * 16;
        long da = to->a - a;
        long db = to->b - b;
        long dc = to->c - c;
        da = (da << 16) >> 16;
        db = (db << 16) >> 16;
        dc = (dc << 16) >> 16;
        CMatrix m(mats[parent]);
        _matrix_rot_yzx(m, a + ((da * t) >> 12), b + ((db * t) >> 12), c + ((dc * t) >> 12));
        m.SetPos(mats[bone].pos);
        CMatrix top;
        g_matStack->Store(&top);
        CMatrix result;
        result.Multiply(m, top);
        result.GetGAMECUBEMatrix34(*out);
        out++;
    }
}

/* inferred: transforms a point by the matrix on top of the stack */
static inline void TransformByTop(CVector3& p) { _dmeshStack->m_stack[_dmeshStack->m_index].TransformPoint(p, p); }

void DMClusterSkelTraverseHeirarchy(CharOrient3_t* orient, CharSkel_t* skeleton, CMatrix* matrices, CVector3* minimum, CVector3* maximum) {
    CMatrix* scratch;
    int depth;
    short a;
    short b;
    short c;
    unsigned int count;
    CharSkelEntry_t* bone;
    CVector3 pos;
    CVector3 low;
    CVector3 high;
    count = skeleton->jointcount;
    bone = skeleton->entries;
    bone->c = 0.0f;
    scratch = _scratchMats;
    _dmeshStack->Store(scratch);
    scratch++;
    depth = 0;
    low.d.v[3] = 3.4028235e38f;
    low.d.v[2] = 3.4028235e38f;
    low.d.v[1] = 3.4028235e38f;
    low.d.v[0] = 3.4028235e38f;
    // GUESSED LINE (accepted 2026-12-14, docs/Remaining.md). The test is always false, so all it does is step depth to -1;
    // the compiler removes the rest after allocating registers. The original needs some such block boundary here, as it loads
    // the second constant only after the first four stores. What it really tested is unknown.
    // research/notes/dmcluster-hier-row74.md.
    if (depth--)
        depth = 0;
    high.d.v[0] = high.d.v[1] = high.d.v[2] = high.d.v[3] = -3.4028235e38f;
    while (count--) {
        a = orient->a;
        b = orient->b;
        c = orient->c;
        orient++;
        while (depth > bone->d) {
            _dmeshStack->Pop();
            depth--;
        }
        pos.Set(bone->a, bone->b, bone->c);
        _dmeshStack->Push();
        depth++;
        TransformByTop(pos);
        CMatrix matrix;
        _dmeshStack->Store(&matrix);
        _matrix_rot_yzx(matrix, a, b, c);
        matrix.SetPos(pos);
        _dmeshStack->Load(&matrix);
        for (int i = 0; i < 3; i++) {
            if (low[i] > pos[i])
                low[i] = pos[i];
            else if (high[i] < pos[i])
                high[i] = pos[i];
        }
        _dmeshStack->Store(matrices);
        *scratch = *matrices;
        bone++;
        matrices++;
        scratch++;
    }
    if (minimum) {
        minimum->d.v[0] = low.d.v[0];
        minimum->d.v[1] = low.d.v[1];
        minimum->d.v[2] = low.d.v[2];
    }
    if (maximum) {
        maximum->d.v[0] = high.d.v[0];
        maximum->d.v[1] = high.d.v[1];
        maximum->d.v[2] = high.d.v[2];
    }
}

void DMClusterSkelTraverse(CharFrame_t* frame, CharSkel_t* skeleton, CMatrix* matrices, CVector3* a, CVector3* b) {
    _dmeshStack->SetCurrent();
    _dmeshStack->Reset();
    int turn = frame->turn >> 8;
    _dmeshStack->PreTranslate(frame->position);
    _dmeshStack->RotateY(0.0f);
    CMatrixStack* stack = _dmeshStack;
    stack->RotateZ(6.2831855f * turn / 65536.0f);
    _dmeshStack->RotateX(0.0f);
    DMClusterSkelTraverseHeirarchy(frame->orients, skeleton, matrices, a, b);
    g_matStack->SetCurrent();
}

void DMClusterInitObject(DMClusterObject_T* object, float (*matrices)[3][4], float (*matrices2)[3][4],
                         unsigned long count) {
    object->count = count;
    object->matrices[0] = matrices;
    object->matrices[1] = matrices2;
}

void DMClusterBindSkeleton(DMClusterObject_T* object, CharSkel_t* skeleton) {
    object->skeleton = skeleton;
}

/* Turns a matrix's three axes about Z, then X, then Y by 16-bit angles. The order of the statements and of the float declarations is the register allocation. ux, rx, uz, fy and fz each
 * hold a second value once the first is used up. The x components of the source axes are read through a cast, which
 * keeps each in one named float (a plain member read at offset 0 is loaded into a temporary of its own). */
static void _matrix_rot_yzx(CMatrix& m, long ay, long az, long ax) {
    float y = 6.2831855f * (float)ay / 65536.0f;
    float sy = MathSinf(y);
    float z = 6.2831855f * (float)az / 65536.0f;
    float sz = MathSinf(z);
    float x = 6.2831855f * (float)ax / 65536.0f;
    float sx = MathSinf(x);
    float cy = MathCosf(y);
    float cz = MathCosf(z);
    float cx = MathCosf(x);
    CVector3 right;
    CVector3 front;
    CVector3 up;
    CVector3 newRight;
    CVector3 newFront;
    CVector3 newUp;
    right = m.GetRight();
    front = m.GetFront();
    up = m.GetUp();
    float cfy;
    float cfz;
    float scfx;
    float fy;
    float fz;
    float snrx;
    float snry;
    float uy;
    float ry;
    float rz;
    float ux = ((float*)&up)[0];
    newUp.d.c.x = cz * ux;
    fz = front.d.c.z;
    float rx = ((float*)&right)[0];
    float uz = up.d.c.z;
    newUp.d.c.z = cz * uz;
    float sux = sz * ux;
    float snrz = sx;
    float suz = sz * uz;
    newRight.d.c.x = cz * rx;
    float fx = ((float*)&front)[0];
    uy = up.d.c.y;
    ry = right.d.c.y;
    fy = front.d.c.y;
    uz = cx * fx;
    newUp.d.c.y = cz * uy;
    newRight.d.c.y = cz * ry;
    ux = sz * rx;
    rx = newUp.d.c.y;
    newUp.d.c.x += ux;
    rz = right.d.c.z;
    float suy = sz;
    newRight.d.c.z = cz * rz;
    suy *= uy;
    float sfx = sx;
    cfy = cx * fy;
    cfz = cx * fz;
    rz = sz * rz;
    ry = sz * ry;
    newUp.d.c.y = rx + ry;
    newUp.d.c.z += rz;
    newRight.d.c.x -= sux;
    newRight.d.c.y -= suy;
    snrx = sx * newRight.d.c.x;
    snry = sx * newRight.d.c.y;
    newRight.d.c.z -= suz;
    snrz *= newRight.d.c.z;
    uz -= snrx;
    cfy -= snry;
    cfz -= snrz;
    sfx *= fx;
    float sfy = sx * fy;
    float sfz = sx * fz;
    newRight.d.c.x = cx * newRight.d.c.x;
    newRight.d.c.y = cx * newRight.d.c.y;
    newRight.d.c.z = cx * newRight.d.c.z;
    newFront.d.c.x = cy * uz;
    newFront.d.c.y = cy * cfy;
    float scfz = sy * cfz;
    newRight.d.c.x += sfx;
    newFront.d.c.z = cy * cfz;
    fz = sy * newUp.d.c.y;
    fy = sy * newUp.d.c.z;
    scfx = sy * uz;
    float scfy = sy * cfy;
    CVector3 add(sy * newUp.d.c.x, fz, fy);
    newFront.d.c.x += add.d.c.x;
    newFront.d.c.y += add.d.c.y;
    newFront.d.c.z += add.d.c.z;
    newUp.d.c.x = cy * newUp.d.c.x;
    newUp.d.c.y = cy * newUp.d.c.y;
    newUp.d.c.z = cy * newUp.d.c.z;
    newRight.d.c.y += sfy;
    newRight.d.c.z += sfz;
    newUp.d.c.x -= scfx;
    newUp.d.c.y -= scfy;
    newUp.d.c.z -= scfz;
    m.SetRight(newRight);
    m.SetFront(newFront);
    m.SetUp(newUp);
}
