// UserInterface: the player's heads-up display (health, ammo, compass, radar, hit markers, score),
// embedded in CPlayerObject at +0xa70 (PortReadiness step 3.3).
//
// Evidence:
// - Not polymorphic: no __vt__13UserInterface. Out-of-line members (symbols): the constructor and
//   destructor (UserInterface.cpp), Init, Update, Draw, DrawCompass, DrawRadar, DrawScore,
//   DrawHitStatus, DrawBulletStats, DrawViewportEdge, DrawWeaponName, DrawFragCount (unmatched,
//   research/drafts), UpdateCompassRotation,
//   AddHitDirection (UserInterface_*.cpp units). The sprite and font pointers are statics
//   defined in UserInterface.cpp; headshotImages in UserInterface_score.
// - 0x824 bytes: UserInterface_init, _update and _score write +0x81c/+0x820; CPlayerObject's next
//   field after the interface is at +0x1294 (= 0xa70 + 0x824).
// - Field offsets: the matched views and the layout lint (research/layout/classes.tsv).
//
// Inferred, not in any mangled name: every field name and scalar type (UserInterface.cpp, the
// defining file, has only placeholders, so names are the majority of the other views', ties
// broken by the view that reads the field), and the unknown ranges.
#ifndef GAME_USERINTERFACE_H
#define GAME_USERINTERFACE_H

class CFont;
class CPlayerObject;
class CSprite;

class UserInterface {
public:
    UserInterface();
    ~UserInterface();
    void Init();
    void Update(float);
    void Draw(float);
    void DrawCompass();
    void DrawRadar();
    void DrawScore();
    void DrawHitStatus();
    void DrawBulletStats();
    void DrawViewportEdge();
    void DrawWeaponName(const char*);
    void DrawFragCount(bool);
    void UpdateCompassRotation(CPlayerObject*, float);
    void AddHitDirection(unsigned int);

    unsigned char unknown000[8];
    float m_referenceX;                    // +0x8
    float m_referenceY;
    float m_referenceZ;
    unsigned char unknown014[0x790];
    unsigned char flag7a4_7 : 1;           // +0x7a4 set by the constructor (UserInterface.cpp)
    unsigned char flag7a4_6 : 1;
    unsigned char flag7a4_5 : 1;
    unsigned char flag7a4_4 : 1;
    unsigned char flag7a4_low : 4;
    unsigned char unknown7a5[3];
    float m_hits[4];                       // +0x7a8 per hit direction (AddHitDirection's 1-4)
    unsigned char unknown7b8[4];
    int m_health;                          // +0x7bc
    float m_alpha;                         // +0x7c0
    float m_fadeIn;                        // +0x7c4
    float m_healthFade;                    // +0x7c8
    float m_ammoFade;                      // +0x7cc
    float m_nameFade;                      // +0x7d0
    int m_healthMode;                      // +0x7d4
    int m_ammoMode;                        // +0x7d8
    float m_healthTime;                    // +0x7dc
    float m_ammoTime;                      // +0x7e0
    float m_weaponTime;                    // +0x7e4
    float m_phase;                         // +0x7e8
    float m_value7ec;                      // +0x7ec
    unsigned char m_alwaysShow;            // +0x7f0
    unsigned char unknown7f1[3];
    float m_rumbleTime;                    // +0x7f4
    float m_compassVelocity;               // +0x7f8
    float m_compassAngle;                  // +0x7fc
    unsigned char m_letterBox;             // +0x800
    unsigned char unknown801[3];
    int m_reserve;                         // +0x804
    int m_clip;                            // +0x808
    void* m_weapon;                        // +0x80c
    int m_itemId;                          // +0x810
    unsigned char m_compassFlipped;        // +0x814
    unsigned char unknown815[3];
    int m_player;                          // +0x818
    float m_timeLeft;                      // +0x81c
    float m_timeFade;                      // +0x820

    static CSprite* healthSprite;
    static CSprite* compassSprite;
    static CSprite* ammoSprite;
    static CSprite* compassEdgeSprite;
    static CSprite* hitMeterSprite;
    static CSprite* blackSprite;
    static CSprite* dotSprite;
    static CSprite* greySprite;
    static CSprite* starSprite;
    static CSprite* circleSprite;
    static CSprite* headshotImages[20];
    static CFont* bulletText;
    static CFont* smallMPFont;
};

#endif
