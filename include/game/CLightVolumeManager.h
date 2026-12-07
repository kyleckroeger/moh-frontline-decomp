// CLightVolumeManager: the light volumes an object is inside (a member of CStaticObject at +0x260),
// shared by every file that uses it (PortReadiness step 3.3).
//
// Evidence: the mangled names GetVolume__19CLightVolumeManagerFv, Update__19CLightVolumeManagerFf,
// AddVolume/RemoveVolume__19CLightVolumeManagerFP14BPDLightVolume, Reset, and the out-of-line constructor and
// destructor (__ct__/__dt__19CLightVolumeManagerFv; CAnimObject's constructor and destructor call them). Inferred: the size (4 bytes, the
// space the CStaticObject views leave for it) and the member, not named by any view.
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
