// loop16 nB 2026-12-14: 6 -> 0, held for a ruling (see the comment at `if (depth--)`).
// A fragment of dmcluster.cpp (0x800f53c0): DMClusterSkelTraverseHeirarchy
// walks a skeleton's bones in order: the cluster matrix stack is popped back
// to each bone's parent depth, the bone's position is transformed by the
// parent's matrix, a matrix rotated by the bone's three 16-bit angles is
// placed there and loaded as the bone's frame, and the result is stored to
// the output matrix and the scratch matrix after the root's; the transformed
// positions' bounds are returned when asked. The functions, classes and
// globals are named by the symbols; _dmeshStack, _scratchMats and
// _matrix_rot_yzx are file-local in the original and declared extern here;
// the skeleton, bone and orientation views are inferred. The rest of the file
// is in other units.
#include "game/CVector3.h"

#include "game/CMatrix.h"

class CMatrixStack {
public:
    void Store(CMatrix*);
    void Load(const CMatrix*);
    void Push();
    void Pop();
    CMatrix& Top() { return m_matrices[m_top]; }

    unsigned char unknown00[4];
    int m_top;
    CMatrix* m_matrices;
};

extern CMatrixStack* _dmeshStack; // file-local in the original
extern CMatrix _scratchMats[128]; // file-local in the original
void _matrix_rot_yzx(CMatrix&, long, long, long); // file-local in the original

/* inferred: a bone (16 bytes): position and parent depth */
struct CharBone_t {
    float x;
    float y;
    float z;
    int parent;
};

/* inferred: the bone count (+6) and the bones (+32) */
struct CharSkel_t {
    unsigned char unknown00[6];
    unsigned short count;
    unsigned char unknown08[24];
    CharBone_t bones[1];
};

/* inferred: a bone's three angles */
struct CharOrient3_t {
    short a;
    short b;
    short c;
};

static inline void TransformByTop(CVector3& p) { _dmeshStack->m_matrices[_dmeshStack->m_top].TransformPoint(p, p); }

void DMClusterSkelTraverseHeirarchy(CharOrient3_t* orient, CharSkel_t* skeleton, CMatrix* matrices, CVector3* minimum, CVector3* maximum) {
    CMatrix* scratch;
    int depth;
    short a;
    short b;
    short c;
    unsigned int count;
    CharBone_t* bone;
    CVector3 pos;
    CVector3 low;
    CVector3 high;
    count = skeleton->count;
    bone = skeleton->bones;
    bone->z = 0.0f;
    scratch = _scratchMats;
    _dmeshStack->Store(scratch);
    scratch++;
    depth = 0;
    low.d.v[3] = 3.4028235e38f;
    low.d.v[2] = 3.4028235e38f;
    low.d.v[1] = 3.4028235e38f;
    low.d.v[0] = 3.4028235e38f;
    // OPEN QUESTION, not landable as it is. The test is always false, so only the step to -1 takes effect, and the compiler
    // removes the test and the assignment after it has allocated registers. The original needs some such test here: the
    // block boundary it leaves is what keeps the second constant's load below the first four stores. What the original
    // tested and guarded is unknown; the assignment is a placeholder. research/notes/dmcluster-hier-row74.md.
    if (depth--)
        depth = 0;
    high.d.v[0] = high.d.v[1] = high.d.v[2] = high.d.v[3] = -3.4028235e38f;
    while (count--) {
        a = orient->a;
        b = orient->b;
        c = orient->c;
        orient++;
        while (depth > bone->parent) {
            _dmeshStack->Pop();
            depth--;
        }
        pos.Set(bone->x, bone->y, bone->z);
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
