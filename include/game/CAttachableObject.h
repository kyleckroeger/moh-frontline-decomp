// CAttachableObject: a static object other objects can be attached to (up to ten, each with its attach matrix, flag
// and script id); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name, the base (CStaticObject), the functions and the table (mangled names; the destructor
// and GetObjectType are weak copies). Inferred: the members (attachobject.cpp, which defines the functions).
#ifndef GAME_CATTACHABLEOBJECT_H
#define GAME_CATTACHABLEOBJECT_H

#include "game/CStaticObject.h"
#include "game/CMatrix.h"

class CStaticMesh;
class CDrawContext;
class CAnimObject;
class CPlayerObject;
class ISceneNode;

class CAttachableObject : public CStaticObject {
public:
    virtual ~CAttachableObject() {}
    CAttachableObject(CStaticMesh*, int, int, int, int, int, CStaticObject::MotionFrame*);
    CAttachableObject();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void CommitAI();
    virtual void AttemptUpdate(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext&);
    virtual bool IsVisible(CDrawContext&) const;
    virtual int GetObjectType() const { return 1; }

    void UpdateAttachedObjects();
    bool DetachObject(ISceneNode*);
    int AttachObject(CAnimObject*, int);
    int AttachObject(CPlayerObject*, int, bool);
    int AttachObject(CStaticObject*, int);
    void UpdateAttachedObject(int);

    ISceneNode* m_attached[10];             // +0x280: the attached objects
    unsigned char unknown2a8[8];
    CMatrix m_attachMatrix[10];
    int m_attachFlag[10];
    int m_attachScriptId[10];
};

#endif
