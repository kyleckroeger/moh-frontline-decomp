// A fragment of Soldier_object.cpp (0x800ac9e4): CSoldierObject::Draw.
// Nothing is drawn while either of two configuration flags is set. The
// model's and the head's textures are bound; while the soldier fades out,
// past half the fade its weapons are removed once (after three quarters;
// RemoveWeapons' body, inlined) and both materials get an alpha override of
// 128 times the remaining fraction (also stored at +17464), which a cheat
// forces to 0. The object and the head are drawn with a copy of the draw
// context, then each skeleton node's attachment at the node's world matrix
// (static objects: their mesh, lit by the context's light volume, and the
// muzzle flash when it is the current weapon's mesh; meshes directly), the
// floating-bone object at the soldier's matrix offset and rotated by the
// head angles (with the mounted gun's muzzle flash while it fires, after
// which the firing state is cleared), and the shadow with the original
// context. The classes, functions and globals are named by the mangled
// symbols; the classes are the shared game/CSoldierObject.h (decision (s)).
// The draw-context layout (its implicit copy uses CMatrix's copy
// constructor), the alpha-override and skeleton helpers are inferred. The
// strings and constants are .sdata2 pool references. The rest of the file is
// in other units. Matching note: the static-object attachment case is the
// inline DrawAttached, so its mesh is an inline local, numbered above the
// weapon pointer of the inlined RemoveWeapons loop and coloured before it;
// the pointer then shares mesh's r24 as in the original.
#include "game/CSoldierObject.h"
#include "game/CStaticMesh.h"
#include "game/CStaticObject.h"
#include "game/CScene.h"

class CTexture;
class CWeapon;
struct BPDLightVolume;

/* inferred layout */
class CDrawContext {
public:
    CMatrix m_matrix0;
    CMatrix m_matrix1;
    CMatrix m_matrix2;
    CMatrix* m_object;
    int m_value0c4;
    int m_value0c8;
    int m_value0cc;
    int m_value0d0;
    int m_value0d4;
    int m_value0d8;
    CVector3 m_vector;
    int m_value0f0;
    int m_value0f4;
    BPDLightVolume* m_lightVolume;
    int m_value0fc;
    int m_value100;
    float m_value104;
    float m_value108;
    float m_value10c;
    float m_value110;
    int m_value114;
};

extern CScene g_scene;

class CWeaponFactory {
public:
    void DestroyWeapon(CWeapon*);

    unsigned char unknown00[28];
};

extern CWeaponFactory g_WeaponFactory;

struct ConfigView {
    unsigned char unknown00[3];
    bool m_flag3;
    bool m_flag4;
    unsigned char unknown05[15];
};

extern ConfigView g_config;

struct CheatsView {
    unsigned char unknown00[15];
    bool m_flag15;
};

extern CheatsView g_cheats;

/* RemoveWeapons' body (inlined here) */
inline void CSoldierObject::RemoveWeapons() {
    DetachObject("lt_hand");
    DetachObject("rt_hand");
    int i;
    for (i = 0; i < 9; i++) {
        if (m_weapons[i]) {
            if (g_scene.IsNodeInScene((ISceneNode*)m_weapons[i]))
                g_scene.Remove(*(ISceneNode*)m_weapons[i]);
            g_WeaponFactory.DestroyWeapon(m_weapons[i]);
            m_weapons[i] = 0;
        }
    }
    if (m_mmgWeapon) {
        g_WeaponFactory.DestroyWeapon(m_mmgWeapon);
        m_mmgWeapon = 0;
    }
}

/* inferred: a material's alpha override (the animated mesh's flags and alpha) */
inline void SetAlphaOverride(CAnimated& a, int value) {
    a.m_flags = (a.m_flags & ~0x100) | 0x100;
    a.m_alpha = value;
}

inline void SetMeshLight(BPDLightVolume* v) { CStaticMesh::SetLightVolume(v); }
inline void DrawAnimObject(CSoldierObject* o, CDrawContext& c) { o->CAnimObject::Draw(c); }

/* inferred: the static-object attachment case */
inline void DrawAttached(CSoldierObject* self, CDrawContext& local, CMatrix& matrix, CharSkel_t* skeleton, unsigned int i) {
    matrix.Multiply(self->m_matrices[skeleton->bones[i].boneIndex], self->m_tm);
    matrix.Multiply(self->m_handMatrices[i], matrix);
    CStaticObject* object = (CStaticObject*)self->m_attachments[i];
    object->SetTMLocalToWorld(matrix);
    CStaticMesh* mesh = ((CStaticObject*)self->m_attachments[i])->m_mesh;
    if (mesh->IsLightingEnabled())
        SetMeshLight(local.m_lightVolume);
    local.m_object = &matrix;
    if (((CStaticObject*)self->m_attachments[i])->IsDrawEnabled())
        mesh->Draw(local, 0);
    CStaticObject* weapon = (CStaticObject*)self->m_weapons[self->m_currentWeapon];
    if (weapon && mesh == weapon->m_mesh)
        self->DrawMuzzleFlash(local, (CWeapon*)weapon, false);
}

inline CharSkel_t* GetSkeleton(const CSoldierObject* o) { return o->m_skinned.m_skeleton; }

void CSoldierObject::Draw(CDrawContext& context) {
    CDrawContext local = context;
    if (g_config.m_flag3 || g_config.m_flag4)
        return;
    m_skinned.BindTexture(m_modelTexture, m_modelTextureFlag);
    m_head.BindTexture(m_headTexture, -1);
    if (m_fading && m_fadeTime > 0.5f * m_fadeDuration) {
        if (!m_weaponsRemoved && m_fadeTime > 0.75f * m_fadeDuration) {
            m_weaponsRemoved = true;
            RemoveWeapons();
        }
        float t = (m_fadeTime - 0.5f * m_fadeDuration) / (0.5f * m_fadeDuration);
        if (t >= 1.0f)
            t = 1.0f;
        float alpha = 1.0f - t;
        int value = 128.0f * alpha;
        SetAlphaOverride(m_skinned, value);
        SetAlphaOverride(m_head, value);
        m_shadow.m_alpha = alpha;
    }
    if (g_cheats.m_flag15) {
        SetAlphaOverride(m_skinned, 0);
        SetAlphaOverride(m_head, 0);
    }
    DrawAnimObject(this, local);
    m_head.Draw(local);
    CharSkel_t* skeleton = GetSkeleton(this);
    CMatrix matrix;
    for (unsigned int i = 0; i < skeleton->bonecount; i++) {
        if (m_attachTypes[i])
        switch (m_attachTypes[i]) {
        case 1:
            DrawAttached(this, local, matrix, skeleton, i);
            break;
        case 2:
            matrix.Multiply(m_matrices[skeleton->bones[i].boneIndex], m_tm);
            matrix.Multiply(m_handMatrices[i], matrix);
            local.m_object = &matrix;
            if (((CStaticMesh*)m_attachments[i])->IsLightingEnabled())
                SetMeshLight(local.m_lightVolume);
            ((CStaticMesh*)m_attachments[i])->Draw(local, 0);
            break;
        }
    }
    if (m_floatingBoneAttached && m_floatingObject) {
        CMatrix floating;
        floating = m_tm;
        floating.PreTranslate(m_skinned.m_headOffset);
        floating.RotateZ(-m_skinned.m_headAngleZ);
        floating.RotateY(-m_skinned.m_headAngleY);
        floating.RotateX(-m_skinned.m_headAngleX);
        floating.Multiply(m_floatingMatrix, floating);
        m_floatingObject->SetTMLocalToWorld(floating);
        if (m_firingMMG)
            DrawMuzzleFlash(local, m_mmgWeapon, true);
    }
    m_firingMMG = false;
    m_mmg = 0;
    m_shadow.Draw(context);
}
