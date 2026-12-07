// BSGO_Basic: the base of the script's game objects, shared by every file that uses it (PortReadiness
// step 3.3).
//
// From the original: __vt__10BSGO_Basic (weak): Destroy, GetScriptData, GetSceneNode,
// GetProximityData, GetEmbeddedHitReactionInfo, all weak copies (Destroy does nothing, the others
// return 0). Destroy's one copy and the table follow objcreate_volumes' volume pools, so Destroy is
// declared here and defined __declspec(weak) there (decision (y)); GetScriptData likewise, placed by bsbifunc_fog; the
// others are inline. The table pointer is at +0xc, after 12 bytes of data, in every matched view.
//
// Inferred, not in any mangled name: the result types (pointers; 23 matched views say int for
// GetScriptData, 11 a pointer) and the data members, as the matched views name them: the script
// object at +0 (BSObject* m_object in 6 views, 3 other spellings) and the list links at +4 and +8
// (m_next 7 and next 5, m_prev 5). GetProximityData's result is
// the _ProximityData of CheckLeafsTriggers(const _PropBSPLeaf*, const CVector3&, _ProximityData*, bool,
// bool), as one matched view has it (the others: void* 5, a ProximityDataView* 4).
#ifndef GAME_BSGO_BASIC_H
#define GAME_BSGO_BASIC_H

class ISceneNode;
struct _ProximityData;
struct BSObject;

class BSGO_Basic {
public:
    // inline, clears the three words (every view that constructs one: objcreate_collvol/_german/_swap/_thrown,
    // player_ctor, thrown_obj, thrownbullet, weapon)
    BSGO_Basic() : m_object(0), m_next(0), m_prev(0) {}

    // inline; takes the object out of the doubly linked list whose head is passed (each kind's Destroy on itself,
    // objcreate_destroy). Name inferred from objcreate_destroy; a member because it works only on this object's
    // links (decision (ah)).
    void Unlink(BSGO_Basic*& head) {
        if (m_prev)
            m_prev->m_next = m_next;
        if (m_next)
            m_next->m_prev = m_prev;
        if (head == this)
            head = m_next;
    }

    BSObject* m_object;
    BSGO_Basic* m_next;
    BSGO_Basic* m_prev;

    virtual void Destroy(); // empty; its one weak copy (and so the table) is placed by objcreate_volumes (decision (y))
    virtual void* GetScriptData(); // returns 0; its one weak copy is placed by bsbifunc_fog (decision (y))
    virtual ISceneNode* GetSceneNode() { return 0; }
    virtual _ProximityData* GetProximityData() { return 0; }
    virtual void* GetEmbeddedHitReactionInfo() { return 0; }
};

#endif
