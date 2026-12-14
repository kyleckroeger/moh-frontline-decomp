// A fragment of bsbifunc.cpp (0x8001e0f8): DisplayHint, which shows the player
// a hint for the first objective that is not complete. The file name is this
// project's; the original record is bsbifunc.cpp. With no objectives, or no
// hint for the objective, it shows string 729 of the string table. Each row of
// the hint table (filled by BIFunc_AddHint) holds two texts and then, in its
// third slot, the index of the text to show next; row 20 is used once every
// objective is complete. After showing a text it moves the index on to the
// row's next text, then sends a 40-byte sound event. The functions, the hint
// table, the objective number and umTable are named by the symbols; the views,
// the locals and the event's fields are inferred.
struct StringTableEntryView {
    const char* text;
    int unknown04;
};

struct StringTableView {
    StringTableEntryView* entries;
    unsigned char unknown04[8];
    int count;
};

struct AEMSEventView {
    int values[10];
};

extern StringTableView umTable;
extern const char* g_HintTextArray[20][3];
extern int g_iHighestObjectiveNumber;

bool GetObjectiveStatus(unsigned int);
void DisplayHintText(const char*);
void AEMS_SendEvent(void*);

static inline const char* GetString(int index) {
    if (umTable.count > index)
        return umTable.entries[index].text;
    return 0;
}

bool DisplayHint() {
    const char** texts;
    const char** slot;
    int objective;
    int next;
    if (g_iHighestObjectiveNumber == 0) {
        DisplayHintText(GetString(729));
        return true;
    }
    for (objective = 1; objective <= g_iHighestObjectiveNumber; objective++) {
        if (!GetObjectiveStatus(objective))
            break;
    }
    if (objective > g_iHighestObjectiveNumber)
        objective = 20;
    // Walk the row: the two texts, then the slot with the index.
    slot = g_HintTextArray[objective - 1];
    texts = slot++;
    if (texts[next = *(int*)++slot]) {
        DisplayHintText(texts[next]);
        do {
            next++;
            if (next >= 2)
                next -= 2;
        } while (!texts[next]);
        *(int*)slot = next;
    } else {
        DisplayHintText(GetString(729));
    }
    AEMSEventView event = {7, 3, 0, 0x1000, 0, 0, 2500, 0, 0, 0x7fff};
    AEMS_SendEvent(&event);
    return true;
}
