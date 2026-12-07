// CDualConfig: the controller configuration screen and the button mapping it applies to the key maps
// (g_ControllerConfig); shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the functions (mangled names), the size (0x44, g_ControllerConfig). Inferred: the
// members and the inline constructor (ConfigGC.cpp, which defines the functions; its second names for the first three
// words were anonymous unions, which renumber the labels of every includer, so the header keeps one name each and
// ConfigGC casts).
#ifndef GAME_CDUALCONFIG_H
#define GAME_CDUALCONFIG_H

class CSprite;
class CFont;
class CUserMessageTable;

class CDualConfig {
public:
    CDualConfig() {
        data10 = 1;
        m_selected = 0;
        data18 = 0;
        m_applied = false;
        m_buttonFont = 0;
        m_active = false;
        m_flag0e = false;
        m_sprite = 0;
        m_horzAccum = 0.0f;
        m_vertAccum = 0.0f;
        m_player = 0;
        m_config = 1;
    }
    ~CDualConfig();
    void Init();
    void SetupButtonsForMultiplayerGame();
    void CopyDefaultConfig(int, char*);
    void GetDefaultCustomControllerValues(char*);
    void InitializeButtonMovementArray();
    void RunNewConfigRendererer();
    void DrawControl(char index);
    void DrawCurrentControl(char index);
    bool IsTriggerSelected();
    bool ConflictsWithTrigger(int i);
    bool HiddenByTrigger(int i);
    void DisplayControlsForNewConfigRendererer();
    void OnEnter();
    void SetUpDefaultConfig(int);
    bool GetAppliedState();
    void SetAppliedState(bool);
    void SetupButtonsForGame();
    void ApplyChanges();
    int WillBeUnassigned();
    void UnassignPreviousAssignedButton();
    void HandleButtonPress();
    void HandleAnalogButtonPress();

    CSprite* m_sprite;                      // +0x00 (a render bin: the destructor deletes it as one)
    CFont* m_buttonFont;                    // +0x04 (likewise)
    CFont* m_rowFont;                       // +0x08 (likewise)
    bool m_applied;                         // +0x0c
    bool m_active;                          // +0x0d: the new config renderer runs (ShellMenu_update)
    bool m_flag0e;
    unsigned char unknown0f;
    int data10;
    int m_selected;
    int data18;
    char m_rows[13];
    unsigned char unknown29[3];
    float m_horzAccum; /* inferred: analog value-change accumulator */
    float m_vertAccum; /* inferred: analog selection accumulator */
    int m_controllerSetting;                // +0x34
    int m_player;
    CUserMessageTable* m_texts;             // +0x3c
    int m_config;                           // +0x40
};

extern CDualConfig g_ControllerConfig;

#endif
