// CCompartment's visibility and draw-enabled queries and the shared shadow
// texture setter, and DrawShadows (unless the configuration turns shadows
// off, each shadow of the draw context's list is made current and drawn on
// the compartment's tree from its root). CCompartment, CTexture,
// g_CptShadowBin, g_config and the shadow globals are named by the symbols
// (g_config's 20-byte size too; its view must keep that size); the members
// and the shadow-bin, draw-context, shadow-list and configuration views
// are inferred from offsets; the class is CCompartment.h's. The rest of the file is not part of this
// unit.
class CTexture;
class CPTNode;
class CCharacterShadow;

/* Inferred: the draw context's shadow list (a vector of shadow pointers). */
#include "game/CVector3.h"
#include "game/CDrawContext.h"
#include "game/DwiContainers.h"


/* Inferred: the configuration flag that turns character shadows off. */
struct ConfigView {
    unsigned char unknown00[2];
    bool noShadows;
    unsigned char unknown03[17];
};

extern ConfigView g_config;
extern bool g_bShadowSet;
extern CCharacterShadow* g_pCurrentShadow;

struct CptShadowBinView {
    unsigned char unknown00[32];
    CTexture* texture;
};

extern CptShadowBinView g_CptShadowBin;

#include "game/CPTFile.h"
#include "game/CCompartment.h"


bool CCompartment::IsVisible(CDrawContext&) const {
    return true;
}

bool CCompartment::IsDrawEnabled() const {
    return m_drawEnabled;
}

void CCompartment::SetShadowTexture(CTexture& texture) {
    g_CptShadowBin.texture = &texture;
}

void CCompartment::DrawShadows(CDrawContext& context) {
    if (!g_config.noShadows) {
        dwi::fast_vec<CCharacterShadow*>* shadows = context.m_shadows;
        for (CCharacterShadow** it = shadows->m_data; it != shadows->m_data + shadows->m_size; it++) {
            g_bShadowSet = false;
            g_pCurrentShadow = *it;
            DrawNodeShadows(*m_header->m_nodes, **it);
        }
    }
}
