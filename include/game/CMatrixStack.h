// CMatrixStack: a stack of matrices (the renderer's model-view stacks; s_currentStack is the one in use); shared by
// every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the functions and the static (mangled names). Inferred: the members and their names
// (matstack.cpp, which defines the functions).
#ifndef GAME_CMATRIXSTACK_H
#define GAME_CMATRIXSTACK_H

class CMatrix;
class CVector3;

class CMatrixStack {
public:
    CMatrixStack();
    ~CMatrixStack();
    static void InitClass();
    static void EndClass();
    void Allocate(unsigned long);
    void SetCurrent();
    void Reset();
    void Push();
    void PushUnit();
    void Pop();
    void Ident();
    void Load(const CMatrix*);
    void Store(CMatrix*);
    void ScaleRow(CVector3);
    // Inferred inlines (no symbols); each defined by the files that use them (z3): the top matrix and the transforms
    // applied to it (IStudioFuncs, TibPolygon_process, TibText, dmcluster_init, dmrender).
    inline CMatrix& Current();
    inline void PreTranslate(CVector3 v);
    inline void RotateX(float angle);
    inline void RotateY(float angle);
    inline void RotateZ(float angle);

    unsigned long m_size;                   // +0x0: matrices allocated
    int m_index;                            // the top
    CMatrix* m_stack;

    static CMatrixStack* s_currentStack;
};

#endif
