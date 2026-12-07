// CLightVolumeManager: the light volumes an object is inside (a member of CStaticObject at +0x260),
// shared by every file that uses it (PortReadiness step 3.3).
//
// Evidence: the mangled names GetVolume__19CLightVolumeManagerFv, Update__19CLightVolumeManagerFf,
// AddVolume/RemoveVolume__19CLightVolumeManagerFP14BPDLightVolume, Reset, and the out-of-line constructor and
// destructor (__ct__/__dt__19CLightVolumeManagerFv; CAnimObject's constructor and destructor call them). Inferred: the size (4 bytes, the
// space the CStaticObject views leave for it) and the member, not named by any view.
// Open (hB8, 2026-12-07): the defining file, lightvolman_volumes.cpp, gives the class 24 bytes (m_volumes[4],
// m_previous, m_fade) and thrownbullet's view 0x1c. The containers here keep the rest as padding right after it
// (CStaticObject unknown264, CAnimObject unknown24bc, CThrownBullet unknown0d8); growing this class means shrinking
// those in the same change.
#ifndef GAME_CLIGHTVOLUMEMANAGER_H
#define GAME_CLIGHTVOLUMEMANAGER_H

struct BPDLightVolume;

class CLightVolumeManager {
public:
    CLightVolumeManager();
    ~CLightVolumeManager();
    BPDLightVolume* GetVolume();
    void Update(float);
    void AddVolume(BPDLightVolume*);
    void RemoveVolume(BPDLightVolume*);
    void Reset();

    unsigned char unknown00[4];
};

#endif
