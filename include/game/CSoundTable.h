// CSoundTable: the level's sound event table (the global g_soundMapSingleton), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the mangled names of both GetSoundEvent lookups (const), Init(int, int), EndianSwap, the
// destructor, the nested SKey, SSoundParms and SAnimEntry (offsetPtr<Q211CSoundTable4SKey> and the others, and
// PlayScriptedSound's `const CSoundTable::SSoundParms&`), g_soundMapSingleton's size (8 bytes).
// Inferred, not in any mangled name: the members, the record layouts and their names. The defining file is
// soundtable.cpp (decision (c)): SSoundParms is 14 bytes (its event records are indexed at that stride, and SAnimEntry
// holds one after a 2-byte id); its fields are named from PlayScriptedSound's event words (the same words thrownbullet.cpp
// and UserInterface.cpp fill with a random sound number, a pitch, the azimuth, the distance and 32767 times the volume), and the byte at +2 is a named union
// (decision (g)): soundtable.cpp's copy moves it as one byte, PlayScriptedSound (sound.cpp) reads its bit-fields.
// The nested EndianSwap helpers are declared inline here and defined by soundtable.cpp, the only file that uses them
// (decision (z3); they need its ChangeEndian helpers). FileView/DataView are the two loaded files' headers.
#ifndef GAME_CSOUNDTABLE_H
#define GAME_CSOUNDTABLE_H

#include "game/GamePtr32.h"

class CSoundTable {
public:
    // A key of the event table: three lookup values and the index of the event's SSoundParms.
    struct SKey {
        inline void EndianSwap();

        short m_values[4];
    };
    // One sound event's parameters.
    struct SSoundParms {
        inline void EndianSwap();

        SSoundParms& operator=(const SSoundParms& other) {
            m_soundMin = other.m_soundMin;
            m_soundMax = other.m_soundMax;
            m_mode.m_byte = other.m_mode.m_byte;
            m_pitchMin = other.m_pitchMin;
            m_pitchMax = other.m_pitchMax;
            m_volume = other.m_volume;
            m_scale = other.m_scale;
            m_value4 = other.m_value4;
            return *this;
        }

        signed char m_soundMin;             // +0x0: one of this range of sounds is picked
        signed char m_soundMax;            // +0x1
        union {
            signed char m_byte;
            struct {
                signed char m_type14 : 1;
                signed char m_flag40 : 1;
                signed char m_scheduled : 1;
                signed char m_positioned : 1;
                signed char m_kind : 4;
            } m_bits;
        } m_mode;                           // +0x2
        short m_pitchMin;                   // +0x4
        short m_pitchMax;
        short m_volume;                     // +0x8
        short m_scale;
        short m_value4;                     // +0xc
    };
    // An animation sound: its id and parameters.
    struct SAnimEntry {
        inline void EndianSwap();

        short m_id;
        SSoundParms m_parms;                // +0x2
    };

    // The two loaded files' headers.
    struct FileView {
        unsigned char unknown00[4];
        int m_counts[5];
        GAME_PTR32(SKey) m_keys;
        GAME_PTR32(SSoundParms) m_parms;
    };
    struct DataView {
        unsigned char unknown00[8];
        int m_counts[3];
        GAME_PTR32(SAnimEntry) m_entries;
    };

    CSoundTable() : m_file(0) {}
    ~CSoundTable();
    bool GetSoundEvent(int, SSoundParms*) const;
    bool GetSoundEvent(int, int, int, SSoundParms*) const;
    void Init(int, int);
    void EndianSwap();

    FileView* m_file;
    DataView* m_data;
};

extern CSoundTable g_soundMapSingleton;

#endif
