// _ProximityData: an object's proximity-trigger state (the trigger masks and BSP leafs, this check and the last one;
// GetProximityData of the BSGO_* classes); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name (CheckLeafsTriggers__FPC12_PropBSPLeafRC8CVector3P14_ProximityDatabb). Inferred: the
// members and their names (proxtrig_leafs.cpp, which defines CheckLeafsTriggers).
#ifndef GAME__PROXIMITYDATA_H
#define GAME__PROXIMITYDATA_H

struct _PropBSPLeaf;

struct _ProximityData {
    unsigned int previousTriggers;
    unsigned int triggers;                  // +0x04: the triggers the object is inside (a mask)
    _PropBSPLeaf* previousLeaf;
    _PropBSPLeaf* leaf;                     // +0x0c
};

#endif
