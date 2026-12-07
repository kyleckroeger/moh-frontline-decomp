// CConfigFile: a text configuration file read into memory, split into [sections] and looked up by key; shared by
// every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names). Inferred: the result types, the members, the
// section record and the inline FindValue (no symbol; declared inline here and defined by configfile.cpp, z3).
#ifndef GAME_CCONFIGFILE_H
#define GAME_CCONFIGFILE_H

// One section: its name and its text.
class CConfigSection {
public:
    CConfigSection() : m_name(0), m_end(0) {}

    char* m_name;
    char* m_start;
    char* m_end;
};

class CConfigFile {
public:
    CConfigFile(const char*);
    ~CConfigFile();
    bool SetSection(const char*);
    bool GetBool(const char*, bool);
    bool GetString(const char*, char*, int);
    inline char* FindValue(const char* key);

    CConfigSection m_sections[64];
    int m_count;
    int m_current;                          // the section SetSection chose, or -1
    char* m_data;
};

#endif
