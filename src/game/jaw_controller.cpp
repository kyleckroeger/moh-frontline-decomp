// jaw_controller.cpp: CJawController's
// SetMotionType, which stores the jaw type and sets the motion's timing and
// amplitude values for it (types 1 to 7, others reset to a long idle; some
// types take a random count), keeping the previous blend target and starting a new
// one, and Update, which advances the motion by the elapsed ticks (at 59.94
// per second), starts the next phase or idles when one ends, and turns the
// phase position into the jaw value (a quarter sine wave scaled between the
// low and high weights). The class, functions and EJawType are named by
// the mangled symbols; the members are inferred
// (CJawController.h), and the case order follows the code
// layout. The constants are entries of the file's .sdata2 pool and the switch
// table is in .data. Last, the constructor clears the values (floats and
// words) and sets the previous target to -1 and the rest flag.
unsigned int MathFunRandomUI32Raw();
extern "C" double sin(double);

#include "game/CJawController.h"

void CJawController::SetMotionType(EJawType type) {
    m_type = type;
    switch (m_type) {
    case 5:
        m_openTime = 0.4f;
        m_closeTime = 1.0f;
        m_pauseTime = 5.0f;
        m_lowWeight = 0.0f;
        m_highWeight = 1.0f;
        m_cycles = 10;
        m_previousTarget = m_target;
        m_target = 6;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 2.0f;
        m_resting = 1;
        break;
    case 6:
        m_openTime = 6.0f;
        m_closeTime = 8.0f;
        m_pauseTime = 4.0f;
        m_lowWeight = 0.0f;
        m_highWeight = 0.4f;
        m_cycles = MathFunRandomUI32Raw() % 5 + 5;
        m_previousTarget = m_target;
        m_target = 1;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 2.0f;
        m_resting = 1;
        break;
    case 2:
        m_openTime = 0.6f;
        m_closeTime = 0.4f;
        m_pauseTime = 0.2f;
        m_lowWeight = 0.1f;
        m_highWeight = 0.5f;
        m_cycles = MathFunRandomUI32Raw() % 10 + 5;
        m_previousTarget = m_target;
        m_target = 1;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 2.0f;
        m_resting = 1;
        break;
    case 3:
        m_openTime = 0.4f;
        m_closeTime = 0.4f;
        m_pauseTime = 0.1f;
        m_lowWeight = 0.15f;
        m_highWeight = 0.5f;
        m_cycles = MathFunRandomUI32Raw() % 10 + 5;
        m_previousTarget = m_target;
        m_target = 9;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 1.0f;
        m_resting = 1;
        break;
    case 7:
        m_openTime = 0.4f;
        m_closeTime = 0.4f;
        m_pauseTime = 0.1f;
        m_lowWeight = 0.15f;
        m_highWeight = 0.5f;
        m_cycles = 10;
        m_previousTarget = m_target;
        m_target = 9;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 0.1f;
        m_resting = 1;
        break;
    case 4:
        m_openTime = 0.2f;
        m_closeTime = 0.5f;
        m_pauseTime = 0.0f;
        m_lowWeight = 0.2f;
        m_highWeight = 0.8f;
        m_cycles = 6;
        m_previousTarget = m_target;
        m_target = 9;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 1.5f;
        m_resting = 1;
        break;
    case 1:
        m_openTime = 0.15f;
        m_closeTime = 5.0f;
        m_pauseTime = 0.0f;
        m_lowWeight = 0.0f;
        m_highWeight = 0.7f;
        m_cycles = 1;
        m_previousTarget = m_target;
        m_target = 9;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 0.0f;
        m_resting = 1;
        break;
    default:
        m_openTime = 0.0f;
        m_closeTime = 86400.0f;
        m_pauseTime = 0.0f;
        m_lowWeight = 0.0f;
        m_highWeight = 0.0f;
        m_cycles = 1;
        m_previousTarget = m_target;
        m_target = 9;
        m_cyclesLeft = m_cycles;
        m_timeLeft = m_restTime = 0.0f;
        m_resting = 0;
        break;
    }
}

void CJawController::Update(int ticks) {
    m_weight = 0.0f;
    if (m_timeLeft <= 0.0f && m_cycles == 0)
        return;
    m_timeLeft -= (float)ticks / 59.94f;
    if (m_resting) {
        if (m_timeLeft <= 0.0f)
            m_resting = 0;
    } else if (m_timeLeft <= 0.0f) {
        if (m_cyclesLeft) {
            m_closeStart = m_closeTime;
            m_openStart = m_closeStart + m_openTime;
            m_timeLeft = m_openStart + m_pauseTime;
            m_cyclesLeft--;
        } else if (m_type == 4) {
            m_closeStart = 86400.0f;
            m_openStart = 0.5f + m_closeStart;
            m_timeLeft = 0.5f + m_openStart;
            m_cycles = 1;
            m_cyclesLeft = 1;
            m_highWeight = 0.5f;
        } else if (m_type == 1) {
            m_timeLeft = 86400.0f;
            m_resting = 1;
        } else {
            m_cyclesLeft = m_cycles;
            m_timeLeft = m_restTime;
            m_resting = 1;
        }
    } else if (m_timeLeft > m_closeStart && m_timeLeft < m_openStart) {
        m_weight = 1.0f - (m_timeLeft - m_closeStart) / (m_openStart - m_closeStart);
    } else if (m_timeLeft <= m_closeStart) {
        m_weight = m_timeLeft / m_closeStart;
    }
    m_weight *= (float)sin(0.017453292f * (90.0f * m_weight));
    m_weight = m_weight * (m_highWeight - m_lowWeight) + m_lowWeight;
}

CJawController::CJawController()
    : m_closeStart(0.0f), m_openStart(0.0f), m_openTime(0.0f), m_closeTime(0.0f), m_pauseTime(0.0f), m_cyclesLeft(0),
      m_cycles(0), m_lowWeight(0.0f), m_highWeight(0.0f), m_previousTarget(-1), m_target(0), m_timeLeft(0.0f),
      m_weight(0.0f), m_restTime(0.0f), m_resting(1), m_type(0) {
}
