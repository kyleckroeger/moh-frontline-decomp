// CMotionBlur: the motion-blur amount, static only (motionblur.cpp). From the original: the name and both functions.
#ifndef GAME_CMOTIONBLUR_H
#define GAME_CMOTIONBLUR_H

class CRenderList;

class CMotionBlur {
public:
    static void SetAmount(float);
    static void Init(CRenderList*);
};

#endif
