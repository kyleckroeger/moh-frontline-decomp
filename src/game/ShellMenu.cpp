// CShellMenu accessors: the current stage, mission, difficulty and controller
// setting, the stage and mission setters, the difficulty setter (unless
// locked: a flag at +533 records whether difficulty 1 is chosen, and the lock
// is set once the flag at +6568 is) and the controller-setting setter.
// CShellMenu is named by the mangled symbols; the members are inferred from
// the accessors' offsets and named after them (the shared CShellMenu.h). The
// controller options at +532: the target null-checks their address before each
// store, which ControllerOptionsView::Set's this check reproduces. The rest of
// the file is not part of this unit.
#include "game/CShellMenu.h"

unsigned int CShellMenu::Get_currentStage() {
    return m_currentStage;
}

unsigned int CShellMenu::Get_currentMission() {
    return m_currentMission;
}

unsigned char CShellMenu::Get_currentDifficulty() {
    return m_currentDifficulty;
}

unsigned char CShellMenu::Get_currentControllerSetting() {
    return m_currentControllerSetting;
}

void CShellMenu::Set_currentStage(unsigned int stage) {
    m_currentStage = stage;
}

void CShellMenu::Set_currentMission(unsigned int mission) {
    m_currentMission = mission;
}

void CShellMenu::Set_currentDifficulty(unsigned char difficulty) {
    m_currentDifficulty = difficulty;
    if (m_difficultyLocked)
        return;
    if (m_currentDifficulty == 1)
        m_options.Set(1, true);
    else
        m_options.Set(1, false);
    if (m_flag6568)
        m_difficultyLocked = 1;
}

void CShellMenu::Set_currentControllerSetting(unsigned char setting) {
    m_currentControllerSetting = setting;
}
