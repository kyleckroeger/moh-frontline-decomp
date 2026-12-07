// PopUpMessage: one on-screen prompt or hint (text, placement, colour, display time), kept by PopUpMessageHandler;
// shared by every file that uses it (PortReadiness step 3.3).
//
// From the original: the name and the member functions (mangled names). Inferred: the size (76 bytes, the stride of
// the views' arrays), the result types and the members and their names (popup.cpp, which defines the functions).
#ifndef GAME_POPUPMESSAGE_H
#define GAME_POPUPMESSAGE_H

class PopUpMessage {
public:
    PopUpMessage();
    ~PopUpMessage();
    void Reset();
    void Set_placement(unsigned char);
    void Set_screenLocs(unsigned short, unsigned short);
    void Set_property(unsigned char);
    void Set_onScreenTime(float);
    void Set_textSize(unsigned char);
    void Set_rgba(unsigned char, unsigned char, unsigned char, unsigned char);
    void Set_top(unsigned short);
    void Set_bottom(unsigned short);
    void ChangeAvailability(unsigned char);
    void SetString(const char*);
    unsigned char Available();
    unsigned char Get_placement();
    unsigned short Get_screenLocX();
    unsigned short Get_screenLocY();
    unsigned char Get_property();
    float Get_onScreenTime();
    unsigned char Get_r();
    unsigned char Get_g();
    unsigned char Get_b();
    unsigned char Get_a();
    unsigned short Get_top();
    char* GetString();
    void MoveTop();
    void Scroll();
    void UpdateDisplayTime(float);

    unsigned char placement;
    unsigned short screenLocX;
    unsigned short screenLocY;
    unsigned char property;
    float onScreenTime;
    unsigned short textSize;
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
    unsigned short top;
    unsigned short bottom;
    unsigned short field16;
    unsigned char available;
    char string[50];
};

#endif
