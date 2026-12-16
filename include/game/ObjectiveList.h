// ObjectiveList: the level's objectives (theObjectiveList, Pause.cpp), shown by the pause screen and counted by the shell.
//
// From the original: the global's name and its size, 0x324 bytes (a count and 100 entries of 8). Inferred: the record
// names and the members, from Pause.cpp, which fills and draws the list.
#ifndef GAME_OBJECTIVELIST_H
#define GAME_OBJECTIVELIST_H

struct ObjectiveView {
    const char* text;               // the message's text (umTable)
    unsigned char length;           // +0x04: the message's length
    bool completed;                 // +0x05
};

struct ObjectiveListView {
    // Inferred inline helper: clearing the list in one needs it for the register use.
    void Clear() {
        count = 0;
        for (int i = 0; i < 100; i++) {
            objectives[i].completed = false;
            objectives[i].text = 0;
            objectives[i].length = 0;
        }
    }

    unsigned int count;
    ObjectiveView objectives[100];
};

extern ObjectiveListView theObjectiveList;

#endif
