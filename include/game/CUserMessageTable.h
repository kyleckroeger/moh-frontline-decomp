// CUserMessageTable: a table of user (prompt) messages loaded from a text file and its index, shared by every file
// that uses it (PortReadiness step 3.3). CShellMenu holds one (+0x19c4).
//
// From the original: the mangled names of Load(char*, char*), Unload, the constructor and destructor (pumhandler.cpp).
// Inferred, not in any mangled name: the result types (void), the members and the size, 16 bytes, as the defining
// file pumhandler.cpp uses them (decision (c)); SUserMessage, the 8-byte message record. The lookups are inferred
// inlines (no symbol; ruling 11): GetMessage (unsigned id, as pumhandler and ShellMenu_sku use it) and GetText
// (signed id, the bsbifunc and ShellMenu card-prompt users), each with the body its users compile.
#ifndef GAME_CUSERMESSAGETABLE_H
#define GAME_CUSERMESSAGETABLE_H

struct SUserMessage {
    char* m_text;
    unsigned char m_length;
    unsigned char m_extra;
};

class CUserMessageTable {
public:
    void Unload();
    void CreateUMStructFromFile();
    void Load(char*, char*);
    ~CUserMessageTable();
    CUserMessageTable();

    char* GetMessage(unsigned int id) {
        if ((int)id < m_count)
            return m_messages[id].m_text;
        return 0;
    }
    char* GetText(int id) const { return id < m_count ? m_messages[id].m_text : 0; }

    SUserMessage* m_messages;           // +0x00
    char* m_text;
    unsigned char* m_index;
    int m_count;                        // +0x0c
};

#endif
