// A fragment of shadow.cpp (0x8008144c): CCharacterShadow's weak IsDrawEnabled
// (inline in the original; defined out of line first to keep the text order),
// then CCharacterShadow::Draw (unless the
// configuration's switch at +2 disables shadows or drawing is off: copies the
// owner's (+100) world box, fades the alpha (+108, from +104) by the camera
// distance over g_FadeDistance, widens the box by g_ShadowScale, sets its
// height to the projection distance and drops its centre to the projection
// height, fades again between the z-delta limits and, when the box is
// visible, appends the shadow to the draw context's list at +244), then
// CCharacterShadow's destructor and constructor. The constructor sets up the shadow's box volume (+16), draw
// flag (+96) and two values (+100: 0, +104: 1, +108: 0) and, the first time,
// loads the shadow image (the level's resource 11 names it at +404; resource
// 13 may give another at +532 when +524 is set, and the fade distance,
// alpha, projection distance, scale, projection height and z delta range at
// +540.. in steps of 8) and makes it the compartments' shadow texture. The
// classes, functions and globals are named by the symbols (the globals are
// file-local in the original and declared extern here, except g_texture);
// the classes are game/CCharacterShadow.h (on CVolBox.h; IVolume's and
// ISceneNode's weak copies are weak duplicates, and IVolume's weak table's
// RTTI record is parked as a stripped .sdata object); the resource,
// configuration, camera and list views and the meaning of the first values
// are inferred (the configuration view's size only keeps it out of the
// small-data area). CCharacterShadow has no base class (its RTTI record lists
// none). InitClass,
// after them, is empty, and the file's static initialiser is empty too (it
// constructs g_texture, whose inline constructor does nothing; the source is
// named shadow.cpp because the initialiser's name comes from it, and the unit
// defines g_texture, file-local as in the image). The rest of the file is in
// other units.
#include "game/LevelFileContents.h"
class CDrawContext;
struct ShapeFile;

namespace std {

}

#include "game/CVector3.h"




#include "game/IVolume.h"


#include "game/ISceneNode.h"
#include "game/CCharacterShadow.h"


/* inferred: the draw context's camera (+212) and shadow list (+244) */
#include "game/CDrawContext.h"
#include "game/CCamera.h"
#include "game/DwiContainers.h"


/* inferred: the configuration's shadow switch at +2 */
struct ShadowConfigView {
    unsigned char unknown0[2];
    bool m_noShadows;
    unsigned char unknown3[61];
};

extern ShadowConfigView g_config;

#include "game/CTexture.h"


#include "game/CCompartment.h"


ShapeFile* TLT_LoadFileFromLevelBigFile(const char*, int*);

struct ShapeFile;
// The file's globals in the original's section order.
static float g_zDeltaMin;
static ShapeFile* g_pImageData;
extern ShapeFile* g_pImageData;
// The file's globals in the original's section order.
static float g_FadeDistance = 30.0f;
static float g_ShadowAlpha = 0.25f;
static float g_ProjectionDistance = 3.0f;
static float g_ProjectionHeight = 1.5f;
static float g_ShadowScale = 1.5f;
static float g_zDeltaMax = 1.0f;
extern float g_FadeDistance;
extern float g_ShadowAlpha;
extern float g_ProjectionDistance;
extern float g_ShadowScale;
extern float g_ProjectionHeight;
extern float g_zDeltaMin;
extern float g_zDeltaMax;
static CTexture g_texture;


__declspec(weak) bool CCharacterShadow::IsDrawEnabled() const {
    return m_drawEnabled;
}

void CCharacterShadow::Draw(CDrawContext& context) {
    if (g_config.m_noShadows)
        return;
    if (!IsDrawEnabled())
        return;
    const CVolBox* volume = (const CVolBox*)m_owner->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
    m_box = *volume;
    CVector3 centre = m_box.m_center;
    CVector3 camera;
    context.m_camera->GetPosition(camera);
    float z = centre.d.v[2];
    float dx = centre.d.v[0] - camera.d.v[0];
    float dy = centre.d.v[1] - camera.d.v[1];
    float dz = z - camera.d.v[2];
    float distance = sqrtf(dx * dx + dy * dy + dz * dz);
    if (distance >= g_FadeDistance)
        return;
    m_value6C = m_alpha * (g_ShadowAlpha * (1.0f - distance / g_FadeDistance));
    float bottom = m_box.m_halfHeight;
    m_box.SetWidth(g_ShadowScale * m_box.GetWidth());
    m_box.SetDepth(g_ShadowScale * m_box.GetDepth());
    m_box.SetHeight(g_ProjectionDistance);
    centre.d.v[2] = g_ProjectionHeight + ((z - bottom) - 0.5f * g_ProjectionDistance);
    m_box.SetCenter(centre);
    float delta = (centre.d.v[2] - 0.5f * g_ProjectionDistance) - camera.d.v[2];
    if (delta > g_zDeltaMax)
        return;
    if (delta > g_zDeltaMin)
        m_value6C *= (g_zDeltaMax - delta) / (g_zDeltaMax - g_zDeltaMin);
    if (m_box.TestVisibility(context)) {
        dwi::fast_vec<CCharacterShadow*>* list = context.m_shadows;
        list->m_data[list->m_size++] = this;
    }
}

CCharacterShadow::~CCharacterShadow() {
}

CCharacterShadow::CCharacterShadow() {
    m_drawEnabled = true;
    m_owner = 0;
    m_alpha = 1.0f;
    m_value6C = 0.0f;
    if (!g_pImageData) {
        g_pImageData = TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTSettingsResource, TLT_FindNextResourceByType((TLTResourceID)11, 0))->shadowImage.value, 0);
        LevelFileContentsStruct_* resource = TLT_FindNextResourceByType((TLTResourceID)13, 0);
        if (TLT_RESOURCE_DATA(TLTLevelResource, resource)->hasShadow.value) {
            g_pImageData = TLT_LoadFileFromLevelBigFile(TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowImage.value, 0);
            g_FadeDistance = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowFadeDistance.value;
            g_ShadowAlpha = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowAlpha.value;
            g_ProjectionDistance = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowProjectionDistance.value;
            g_ShadowScale = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowScale.value;
            g_ProjectionHeight = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowProjectionHeight.value;
            g_zDeltaMin = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowZDeltaMin.value;
            g_zDeltaMax = TLT_RESOURCE_DATA(TLTLevelResource, resource)->shadowZDeltaMax.value;
        }
        if (g_pImageData) {
            g_texture.Set(g_pImageData, false);
            CCompartment::SetShadowTexture(g_texture);
        }
    }
}

void CCharacterShadow::InitClass() {
}
