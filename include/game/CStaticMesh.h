// CStaticMesh: a drawable mesh (the static, hierarchy and animated objects own one), shared by every
// file that uses it (PortReadiness step 3.3).
//
// From the original: __vt__11CStaticMesh (0x8018b4f0): the destructor, Draw, EnableLighting,
// IsLightingEnabled, EnableFogging, IsFoggingEnabled. The four flag accessors, the default constructor
// and DrawNode are weak copies (inline in the original's header); the flag accessors and the default
// constructor are inline here with the bodies of the fragments that place them (Soldier_object_lit,
// staticmesh_head, weaponfactory, staticobjfactory). DrawNode (800 bytes, placed by staticmesh_mshnode_copy.cpp)
// is only declared. Out of line (staticmesh.cpp): Draw, SetLightVolume, InitClass, the destructor, the
// constructor from a StaticMesh, both Init.
//
// Inferred, not in any mangled name: the member names; the mesh at +4 (the constructor's StaticMesh*),
// the lighting and fogging flags as the top two bits of +8 (bool bitfields as the accessors' views
// have them). SetLightVolume is static, as every view declares it. 0xc bytes.
#ifndef GAME_CSTATICMESH_H
#define GAME_CSTATICMESH_H

class CDrawContext;
class CRenderList;
class CScreen;
struct StaticMesh;
struct MSHNode;
struct BPDLightVolume;

class CStaticMesh {
public:
    CStaticMesh() : m_mesh(0) {
        m_lighting = 1;
        m_fogging = 1;
    }
    CStaticMesh(StaticMesh*, bool);
    virtual ~CStaticMesh();
    virtual void Draw(CDrawContext&, int);
    virtual void EnableLighting(bool enable) { m_lighting = enable; }
    virtual bool IsLightingEnabled() { return m_lighting; }
    virtual void EnableFogging(bool enable) { m_fogging = enable; }
    virtual bool IsFoggingEnabled() { return m_fogging; }

    void DrawNode(MSHNode&, unsigned long);
    static void SetLightVolume(BPDLightVolume*);
    static void InitClass(CRenderList*, CScreen*);
    void Init();
    void Init(void*, bool);

    StaticMesh* m_mesh;
    bool m_lighting : 1;
    bool m_fogging : 1;
    unsigned char m_flags : 6;
};

#endif
