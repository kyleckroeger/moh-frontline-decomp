// CObjLocationCollisionMap: an animated object's hit boxes mapped to hit locations (per box: the location reported, its
// priority when boxes overlap, whether it is enabled), built from its CObjLocationCollisionData; shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: the name, the constructor and LocationInfo with its weak constructor (mangled names), the size
// (0x124, AnimObjFactory's view). Inferred: the members and their names (location_collision.cpp, which defines the
// constructor; animated_volume.cpp picks the location by them).
#ifndef GAME_COBJLOCATIONCOLLISIONMAP_H
#define GAME_COBJLOCATIONCOLLISIONMAP_H

struct CObjLocationCollisionData;

class CObjLocationCollisionMap {
public:
    struct LocationInfo {
        LocationInfo() {}

        int m_location;                     // the hit location the box reports
        int m_priority;                     // +0x04: the higher wins where boxes overlap
        bool m_enabled;                     // +0x08
    };

    CObjLocationCollisionMap(const CObjLocationCollisionData& data);

    LocationInfo m_info[24];
    int m_count;                            // +0x120
};

#endif
