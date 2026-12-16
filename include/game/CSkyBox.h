// CSkyBox: the sky box, one scene node with six textured faces (skybox.cpp).
//
// From the original: the name, the functions, the base and the statics (symbols). Inferred: the members and the nested
// vertex record's layout (SVertex is named by its constructor's symbol).
#ifndef GAME_CSKYBOX_H
#define GAME_CSKYBOX_H

#include "game/CMatrix.h"
#include "game/CTexture.h"
#include "game/ISceneNode.h"

class CRenderList;
class CScreen;
class CDrawContext;
struct ShapeFile;

class CSkyBox : public ISceneNode {
public:
    struct SVertex {
        SVertex();

        float x, y, z;
        float unknown0c;
        float u, v;
        float unknown18[2];
    } __attribute__((aligned(16)));

    CSkyBox();
    virtual ~CSkyBox();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const { return true; }
    virtual bool IsDrawEnabled() const { return m_drawEnabled; }
    void SetTextures();
    static void DestroyInstance();
    static CSkyBox* GetInstance();
    static CSkyBox* CreateInstance();
    static void InitClass(CRenderList*, CScreen*);

    int data24;
    CTexture m_textures[6];
    ShapeFile* m_shapes[6];
    bool m_drawEnabled;
    SVertex m_vertices[6][10];
    int m_vertexCounts[6];
    unsigned char unknown948[8];
    CMatrix m_matrix;
    CMatrix m_matrix2;

    static CRenderList* sm_pRenderList;
    static CScreen* sm_pScreen;
    static CSkyBox* sm_pSingleton;
};

#endif
