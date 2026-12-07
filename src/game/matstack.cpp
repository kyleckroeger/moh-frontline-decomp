// CMatrixStack: a stack of matrices allocated as one aligned block, with the
// current stack and the global stack created at class initialisation.
// CMatrixStack, CMatrix and CVector3 are named by the mangled symbols; the
// members are inferred from offsets and are not original.
extern "C" int MEM_free(void*);
void* DWI_allocalign(const char*, int, int, int);

#include "game/CVector3.h"

#include "game/CMatrix.h"


#include "game/CMatrixStack.h"


CMatrixStack* g_matStack;
CMatrixStack* CMatrixStack::s_currentStack;

void CMatrixStack::ScaleRow(CVector3 scale) {
    CMatrix* matrix = &m_stack[m_index];

    matrix->right.d.v[0] *= scale.d.v[0];
    matrix->right.d.v[1] *= scale.d.v[0];
    matrix->right.d.v[2] *= scale.d.v[0];
    matrix->front.d.v[0] *= scale.d.v[1];
    matrix->front.d.v[1] *= scale.d.v[1];
    matrix->front.d.v[2] *= scale.d.v[1];
    matrix->up.d.v[0] *= scale.d.v[2];
    matrix->up.d.v[1] *= scale.d.v[2];
    matrix->up.d.v[2] *= scale.d.v[2];
}

void CMatrixStack::Store(CMatrix* matrix) {
    *matrix = m_stack[m_index];
}

void CMatrixStack::Load(const CMatrix* matrix) {
    m_stack[m_index] = *matrix;
}

void CMatrixStack::Ident() {
    m_stack[m_index].Ident();
}

void CMatrixStack::Pop() {
    m_index--;
}

void CMatrixStack::PushUnit() {
    m_stack[m_index + 1] = m_stack[m_index];
    m_index++;
    m_stack[m_index].Ident();
}

void CMatrixStack::Push() {
    m_stack[m_index + 1] = m_stack[m_index];
    m_index++;
}

void CMatrixStack::Reset() {
    m_index = 0;
    m_stack[m_index].Ident();
}

void CMatrixStack::SetCurrent() {
    if (s_currentStack != this)
        s_currentStack = this;
}

void CMatrixStack::Allocate(unsigned long count) {
    m_size = count;
    m_index = 0;
    m_stack = (CMatrix*)DWI_allocalign(0, count * sizeof(CMatrix), 16, 1024);
}

CMatrixStack::~CMatrixStack() {
    if (m_stack) {
        MEM_free(m_stack);
        m_stack = 0;
        m_size = 0;
        m_index = 0;
    }
}

CMatrixStack::CMatrixStack() : m_size(0), m_index(0), m_stack(0) {
}

void CMatrixStack::EndClass() {
    delete g_matStack;
}

void CMatrixStack::InitClass() {
    g_matStack = new CMatrixStack;
    g_matStack->Allocate(8);
    g_matStack->SetCurrent();
}

// The static initialisation runs the inline CMatrix constructor (CMatrix::
// InitClass on first use) for a file-level CMatrix that nothing else
// references; the object is not identified (no symbol survives), so its name
// is a placeholder.
static CMatrix s_unidentifiedMatrix;
