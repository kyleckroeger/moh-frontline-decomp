// A fragment of UserInterface.cpp (0x800bcbcc): UserInterface::
// UpdateCompassRotation damps the compass's angular velocity (+2040; by 0.95
// per whole time step), takes the player's normalised forward direction, the
// angle between it and the reference direction (+8; half a turn further when
// the flag at +2068 is set, mirrored by the sign of a cross-product term), the
// shortest signed difference to the shown angle (+2044), and integrates the
// velocity towards it, keeping the shown angle within one half turn. The
// classes and functions are named by the symbols; the members, the
// direction view and the player's GetForward slot (its table order) are
// inferred.
extern "C" {
#include <math.h>
double acos(double);
}

#include "game/CVector3.h"

#include "game/CPlayerObject.h"


#include "game/UserInterface.h"


void UserInterface::UpdateCompassRotation(CPlayerObject* player, float time) {
    for (int i = 0; i < time; i++)
        m_compassVelocity *= 0.95f;
    CVector3 forward;
    player->GetForward(forward);
    float length = sqrtf(forward.d.v[0] * forward.d.v[0] + forward.d.v[1] * forward.d.v[1] + forward.d.v[2] * forward.d.v[2]);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        forward.d.v[0] *= scale;
        forward.d.v[1] *= scale;
        forward.d.v[2] *= scale;
    }
    float cosine = acos(m_referenceX * forward.d.v[0] + m_referenceY * forward.d.v[1] + m_referenceZ * forward.d.v[2]);
    float angle = cosine;
    if (m_compassFlipped)
        angle += 3.1415927f;
    if (forward.d.v[1] * m_referenceZ - forward.d.v[2] * m_referenceY > forward.d.v[0])
        angle *= -1.0f;
    float difference = 0.0f;
    if (angle > m_compassAngle) {
        difference = angle - m_compassAngle;
        if (difference > 3.1415927f)
            difference -= 6.2831855f;
    } else if (angle < m_compassAngle) {
        difference = angle - m_compassAngle;
        if (difference < -3.1415927f)
            difference = 6.2831855f + difference;
    }
    if (difference < 0.0f) {
        m_compassVelocity += difference;
        m_compassAngle += 0.016683352f * (m_compassVelocity * time);
    } else if (difference > 0.0f) {
        m_compassVelocity += difference;
        m_compassAngle += 0.016683352f * (m_compassVelocity * time);
    }
    float shown = m_compassAngle;
    if (shown > 3.1415927f)
        shown = -6.2831855f + shown;
    else if (shown < -3.1415927f)
        shown = 6.2831855f + shown;
    m_compassAngle = shown;
}
