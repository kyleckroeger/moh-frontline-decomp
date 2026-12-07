// The whole of motionblur.cpp: the motion-blur render bin, a CRenderBin
// registered with the render list whose IsUsed reports whether a blur amount
// is set (its destructor, IsUsed and an empty Link), CMotionBlur's SetAmount
// and Init, and the static initialisation of the bin. CRenderBinData,
// CRenderBin, CBlurBin and CMotionBlur are named by the mangled symbols and
// the RTTI; members, the 113 bin priority and the base layout are inferred.
// CBlurBin's destructor is its key function, so its table and type
// information are emitted here; the weak copies of CRenderBin's inline
// destructor, Render and Init it references are weak duplicates, linked to
// the original copies (IsUsed, declared only, is CRenderBin's key function,
// so its table is not emitted here).
#include "game/CRenderBin.h"

#include "game/CRenderList.h"

class CBlurBin : public CRenderBin {
public:
    CBlurBin() { m_priority = 113; }
    virtual ~CBlurBin();
    virtual void Link(CDmaTag*, CDmaPacket&);
    virtual bool IsUsed();
};

class CMotionBlur {
public:
    static void SetAmount(float);
    static void Init(CRenderList*);
};

static CRenderList* g_pRenderList;
static float g_BlurAmount;
static CBlurBin g_BlurBin;

__declspec(weak) CBlurBin::~CBlurBin() {
}

bool CBlurBin::IsUsed() {
    return g_BlurAmount != 0.0f;
}

void CBlurBin::Link(CDmaTag*, CDmaPacket&) {
}

void CMotionBlur::SetAmount(float amount) {
    g_BlurAmount = amount;
}

void CMotionBlur::Init(CRenderList* list) {
    g_pRenderList = list;
    list->Register(g_BlurBin);
}
