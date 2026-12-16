// CLightVolumeManager: the light volumes an object is inside (a member of CStaticObject at +0x260),
// shared by every file that uses it (PortReadiness step 3.3).
//
// Evidence: the mangled names GetVolume__19CLightVolumeManagerFv, Update__19CLightVolumeManagerFf,
// AddVolume/RemoveVolume__19CLightVolumeManagerFP14BPDLightVolume, Reset, and the out-of-line constructor and
// destructor (__ct__/__dt__19CLightVolumeManagerFv; CAnimObject's constructor and destructor call them).
// Inferred, not in any mangled name: the members and the size, 24 bytes, as the defining file
// (lightvolman_volumes.cpp, decisions (c) and (as)) uses them: the four volumes the object is inside, the volume it
// was lit by before, and the blend fraction between the two. Its containers: CStaticObject +0x260, CAnimObject
// +0x24b8, CThrownBullet +0xd4 (thrownbullet's own view gives it 0x1c; the 4 bytes after it stay CThrownBullet
// padding).
#ifndef GAME_CLIGHTVOLUMEMANAGER_H
#define GAME_CLIGHTVOLUMEMANAGER_H

struct BPDLightVolume;

class CLightVolumeManager {
public:
    CLightVolumeManager();
    ~CLightVolumeManager();
    BPDLightVolume* GetVolume();
    void FadeFrom(BPDLightVolume* first);
    void Update(float);
    void AddVolume(BPDLightVolume*);
    void RemoveVolume(BPDLightVolume*);
    void Reset();

    BPDLightVolume* m_volumes[4];       // +0x00
    BPDLightVolume* m_previous;         // +0x10
    float m_fade;                       // +0x14
};

#endif
