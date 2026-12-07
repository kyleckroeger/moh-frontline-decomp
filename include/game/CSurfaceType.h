// CSurfaceType: the surface types' table (sound, particle, decal, shoot-through), static only; shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types (surfacetype.cpp, which
// defines them).
#ifndef GAME_CSURFACETYPE_H
#define GAME_CSURFACETYPE_H

class CDB;

class CSurfaceType {
public:
    static bool IsShootThru(int);
    static int GetSoundIndex(int);
    static int GetParticleCRC(int);
    static int GetDecalIndex(int);
    static void InitClass(CDB*);
};

#endif
