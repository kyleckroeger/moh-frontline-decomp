// CCollision: the result of a collision test between two scene nodes (their contacts), shared by every file
// that uses it (PortReadiness step 3.3).
//
// From the original: no table; the constructors, destructor, operator=, ClearContacts, Test, SwapOrder and
// AddContact, all out of line (collision.cpp). Member functions and parameter types from the mangled names,
// result types from collision.cpp.
//
// Inferred, not in any mangled name: the data members, as collision.cpp (the class's own file) names them:
// the two nodes, the bisected time (+8) and its scale (+0xc; ten other views call +0xc the time, but Test
// bisects +8), the test flags at +0x10 (bit 0 m_scaleTime, which 26 views call m_line; bit 1 m_single; two
// bits m_volume), the test result at +0x14 (16 views' m_result; collision.cpp's data14), the contact list and
// its count. SClsnContact is collision.cpp's contact record (no shared header yet). 0x20 bytes.
#ifndef GAME_CCOLLISION_H
#define GAME_CCOLLISION_H

class ISceneNode;
struct SClsnContact;

class CCollision {
public:
    CCollision();
    CCollision(const CCollision& other);
    ~CCollision();
    CCollision& operator=(const CCollision& other);
    void ClearContacts();
    int Test(float&);
    void SwapOrder();
    void AddContact(const SClsnContact& contact);
    // View-only inline accessors (no symbol in the original; ruling 11):
    // name inferred from static_obj_commit and static_obj_pathbegin: the node that isn't `node`
    ISceneNode* GetOther(const void* node) const { return m_first == node ? m_second : m_first; }
    // name inferred from Soldier_object_attach
    SClsnContact* GetContact() const { return m_contacts; }

    ISceneNode* m_first;
    ISceneNode* m_second;
    float m_time;
    float m_scale;
    unsigned char m_scaleTime : 1;          // +0x10
    unsigned char m_single : 1;
    unsigned char m_volume : 2;
    int m_result;                           // +0x14
    SClsnContact* m_contacts;               // +0x18
    int m_numContacts;
};

#endif
