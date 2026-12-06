// CJawController: a soldier's jaw motion (CSoldierObject +0x4440), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: no table; the constructor, SetMotionType and Update, all out of line
// (jaw_controller.cpp). Member functions and EJawType from the mangled names.
//
// Inferred, not in any mangled name: the data members (jaw_controller.cpp's, named by offset: the motion's
// timing and amplitude values, the jaw value range at +0x1c/+0x20). 0x40 bytes.
#ifndef GAME_CJAWCONTROLLER_H
#define GAME_CJAWCONTROLLER_H

enum EJawType {};

class CJawController {
public:
    CJawController();
    void SetMotionType(EJawType);
    void Update(int);

    float m_value00;
    float m_value04;
    float m_value08;
    float m_value0c;
    float m_value10;
    int m_value14;
    int m_value18;
    float m_value1c;
    float m_value20;
    int m_value24;
    int m_value28;
    float m_value2c;
    float m_value30;
    float m_value34;
    int m_value38;
    int m_value3c;
};

#endif
