// CAIFilterRealEulerDirection: a direction as three angles, shared by every file that uses it.
//
// From the original: the name and CalculateAngleDiff (AIFilter.cpp). Inferred: the members (CalculateAngleDiff reads the
// pitch and the yaw; AIObject.cpp sets the yaw) and the size, 12 bytes.
#ifndef GAME_CAIFILTERREALEULERDIRECTION_H
#define GAME_CAIFILTERREALEULERDIRECTION_H

class CAIFilterRealPosition;

class CAIFilterRealEulerDirection {
public:
    void CalculateAngleDiff(const CAIFilterRealPosition&, const CAIFilterRealPosition&, float*, float*) const;

    float pitch;
    float roll;
    float yaw;
};

#endif
