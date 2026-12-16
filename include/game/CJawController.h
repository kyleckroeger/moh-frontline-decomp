// CJawController: a soldier's jaw motion (CSoldierObject +0x4440), shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: no table; the constructor, SetMotionType and Update, all out of line
// (jaw_controller.cpp). Member functions and EJawType from the mangled names.
//
// Inferred, not in any mangled name: the data members, from Update (jaw_controller.cpp): a cycle's time left counts down through an opening (from
// m_openStart) and a closing (from m_closeStart); a run of cycles ends in a rest. The weight and the two targets are what the soldier and
// the player model pass to the head's SetBlendTargetWeight. Times in seconds. 0x40 bytes.
#ifndef GAME_CJAWCONTROLLER_H
#define GAME_CJAWCONTROLLER_H

enum EJawType {};

class CJawController {
public:
    CJawController();
    void SetMotionType(EJawType);
    void Update(int);

    float m_closeStart;                     // the time left when the mouth starts to close
    float m_openStart;
    float m_openTime;                       // +0x08: how long it opens, closes and waits before the next
    float m_closeTime;
    float m_pauseTime;
    int m_cyclesLeft;
    int m_cycles;
    float m_lowWeight;
    float m_highWeight;
    int m_previousTarget;                   // +0x24: a blend target of the head, or -1
    int m_target;
    float m_timeLeft;
    float m_weight;
    float m_restTime;
    int m_resting;                          // +0x38: no motion until the time left runs out
    int m_type;
};

#endif
