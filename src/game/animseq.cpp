// animseq.cpp (0x80066094): animation sequences, per-channel playback state
// over an opcode stream. AnimSeqGetOpcodeParameter, AnimSeqScaleDuration,
// AnimSeqSetRate, AnimSeqGetFrameCount, AnimSeqGetLife and AnimSeqGrow (the
// time steps by the rate and the next frame is parsed); AnimSeqStart starts a
// sequence on a frame list: the rate is the list's frame rate / 16 (1 when
// not above 0), the time starts at the rate and the life at 0, the frame count
// is unknown (0xffff), and the first two frames are parsed (the second is the
// first again, with a nonzero result, when the list ends). _AnimSeqParseToEnd
// (file-local) starts the same way (parsing with the flag set), then reads
// opcodes until the target or an end opcode, counting frames (their life) and
// skipping the extra word of the 0xe000 family; user opcodes go to the skip
// callback. _ParseForFrame (file-local) reads opcodes up to the next frame
// (returned; 0xffff at the end): loop push/count/jump-back opcodes keep a
// two-level loop stack (+32), a step opcode adds to the time, two opcodes set
// flag bits, user opcodes go to the user or skip callback; the life advances
// by the time given. AnimSeqAnimInfo_t and AnimSeqFrameList_t are the shared
// game/AnimRuntime.h; the result's meaning and the inline rate helper are
// inferred.
#include "game/AnimRuntime.h"

static void _AnimSeqParseToEnd(AnimSeqAnimInfo_t*, AnimSeqFrameList_t*, unsigned short);
static unsigned short _ParseForFrame(AnimSeqAnimInfo_t*, float, unsigned char);
bool _AnimDoUserOpcodeSkipCallback(unsigned short);
bool _AnimDoUserOpcodeCallback(unsigned short);

extern "C" {
AnimSeqAnimInfo_t* _AnimSeq_CurrentInfo;
}

// Inferred helper: the body of AnimSeqSetRate, inlined into
// AnimSeqScaleDuration.
static inline void SetRate(AnimSeqAnimInfo_t* info, float rate) {
    info->time = info->time * rate / info->rate;
    info->life = info->life * rate / info->rate;
    info->rate = rate;
}

extern "C" int AnimSeqGetOpcodeParameter(void) {
    AnimSeqAnimInfo_t* info = _AnimSeq_CurrentInfo;
    unsigned int word = info->list->opcodes[info->position];
    unsigned int value;

    info->position++;
    value = word & 0xFFF;
    if (word & 0x800)
        value |= 0xF000;
    if ((word & 0x1000) == 0x1000) {
        value <<= 16;
        value += info->list->opcodes[info->position];
        info->position++;
    }
    return value;
}

extern "C" void AnimSeqScaleDuration(AnimSeqAnimInfo_t* info, float scale) {
    if (info->frames == 0xFFFF) {
        AnimSeqAnimInfo_t end;

        _AnimSeqParseToEnd(&end, info->list, 0xFFFF);
        info->frames = end.frames;
    }
    float duration = 0.0625f * ((float)info->frames * (float)info->list->framerate);

    SetRate(info, duration * scale / (float)info->frames);
}

extern "C" void AnimSeqSetRate(AnimSeqAnimInfo_t* info, float rate) {
    SetRate(info, rate);
}

extern "C" unsigned short AnimSeqGetFrameCount(AnimSeqFrameList_t* list) {
    AnimSeqAnimInfo_t end;

    _AnimSeqParseToEnd(&end, list, 0xFFFF);
    return end.frames;
}

extern "C" float AnimSeqGetLife(AnimSeqFrameList_t* list) {
    AnimSeqAnimInfo_t end;

    _AnimSeqParseToEnd(&end, list, 0xFFFF);
    return end.life;
}

extern "C" bool AnimSeqGrow(AnimSeqAnimInfo_t* info, float dt) {
    bool ended = false;
    float step = info->time;
    info->time -= dt;
    if (info->time < 0.0f) {
        while (info->time < 0.0f && !ended) {
            info->frame0 = info->frame1;
            info->frame1 = _ParseForFrame(info, step, 0);
            if (info->frame1 == 0xFFFF) {
                ended = true;
                info->frame1 = info->frame0;
            }
            info->time += info->rate;
            step = info->rate;
        }
        info->life += info->rate - info->time;
    } else {
        info->life += dt;
    }
    if (!ended)
        info->lerp = (info->rate - info->time) / info->rate;
    else
        info->lerp = 1.0f;
    return ended;
}

// AnimSeqStart, _AnimSeqParseToEnd and _ParseForFrame follow in the original
// file (unit animseq_start).

extern "C" int AnimSeqStart(AnimSeqAnimInfo_t* info, AnimSeqFrameList_t* list) {
    int ended = 0;
    info->list = list;
    info->rate = list->framerate;
    info->rate *= 0.0625f;
    if (info->rate <= 0.0f)
        info->rate = 1.0f;
    info->frames = 0xffff;
    info->framesParsed = 0;
    info->life = 0.0f;
    info->time = info->rate;
    info->position = 0;
    info->loopDepth = 0;
    info->flags = 0;
    info->frame0 = _ParseForFrame(info, 0.0f, 0);
    info->frame1 = _ParseForFrame(info, 0.0f, 0);
    info->lerp = 0.0f;
    if (info->frame1 == 0xffff) {
        ended = 1;
        info->frame1 = info->frame0;
    }
    return ended;
}

static void _AnimSeqParseToEnd(AnimSeqAnimInfo_t* info, AnimSeqFrameList_t* list, unsigned short target) {
    bool done = false;
    info->list = list;
    info->rate = list->framerate;
    info->rate *= 0.0625f;
    if (info->rate <= 0.0f)
        info->rate = 1.0f;
    info->frames = 0xffff;
    info->framesParsed = 0;
    info->life = 0.0f;
    info->time = info->rate;
    info->position = 0;
    info->loopDepth = 0;
    info->flags = 0;
    info->frame0 = _ParseForFrame(info, 0.0f, 1);
    info->frame1 = _ParseForFrame(info, 0.0f, 1);
    info->lerp = 0.0f;
    if (info->frame1 == 0xffff)
        info->frame1 = info->frame0;
    info->life += 2.0f * info->time;
    while (!done) {
        unsigned short op = info->list->opcodes[info->position];
        info->position++;
        if ((op & 0xc000) == 0xc000) {
            if (op == target)
                done = true;
            if (!(op & 0x800)) {
                switch (op) {
                case 0xc000:
                    info->life -= info->time;
                case 0xc001:
                    if (info->frames == 0xffff)
                        info->frames = info->framesParsed;
                    done = true;
                    break;
                case 0xc002:
                case 0xc003:
                case 0xc004:
                case 0xc005:
                case 0xc006:
                    break;
                default:
                    if ((op & 0xe000) == 0xe000 && (op & 0x1000) == 0x1000)
                        info->position++;
                    break;
                }
            } else {
                _AnimSeq_CurrentInfo = info;
                _AnimDoUserOpcodeSkipCallback(op);
            }
        } else {
            info->life += info->time;
            info->framesParsed++;
        }
    }
}

static unsigned short _ParseForFrame(AnimSeqAnimInfo_t* info, float time, unsigned char skip) {
    unsigned short frame = 0xffff;
    bool done = false;
    while (!done) {
        unsigned short op = info->list->opcodes[info->position];
        info->position++;
        if ((op & 0xc000) == 0xc000) {
            if (!(op & 0x800)) {
                switch (op) {
                case 0xc000:
                case 0xc001:
                    if (info->frames == 0xffff)
                        info->frames = info->framesParsed;
                    done = true;
                    break;
                case 0xc002:
                    info->loopDepth++;
                    info->loops[info->loopDepth - 1].position = info->position;
                    info->loops[info->loopDepth - 1].count = 0;
                    info->loops[info->loopDepth - 1].life = info->life + time;
                    break;
                case 0xc003: {
                    unsigned int word = info->list->opcodes[info->position];
                    info->position++;
                    int value = word & 0xfff;
                    if (word & 0x800)
                        value |= 0xf000;
                    if ((word & 0x1000) == 0x1000) {
                        value <<= 16;
                        value += info->list->opcodes[info->position];
                        info->position++;
                    }
                    unsigned short count = value;
                    if (info->loops[info->loopDepth - 1].count == 0)
                        info->loops[info->loopDepth - 1].count = count;
                    else
                        info->loops[info->loopDepth - 1].count--;
                    if (info->loops[info->loopDepth - 1].count != 0) {
                        info->position = info->loops[info->loopDepth - 1].position;
                        time = 0.0f;
                        info->life = info->loops[info->loopDepth - 1].life;
                    } else {
                        info->loopDepth--;
                    }
                    break;
                }
                case 0xc004: {
                    unsigned int word = info->list->opcodes[info->position];
                    info->position++;
                    int value = word & 0xfff;
                    if (word & 0x800)
                        value |= 0xf000;
                    if ((word & 0x1000) == 0x1000) {
                        value <<= 16;
                        value += info->list->opcodes[info->position];
                        info->position++;
                    }
                    info->time += 0.0625f * value;
                    break;
                }
                case 0xc005:
                    info->flags |= 1;
                    info->flags |= 8;
                    break;
                case 0xc006:
                    info->flags |= 4;
                    info->flags |= 32;
                    break;
                default:
                    if ((op & 0xe000) == 0xe000 && (op & 0x1000) == 0x1000)
                        info->position++;
                    break;
                }
            } else {
                bool handled;
                _AnimSeq_CurrentInfo = info;
                if (skip == 0)
                    handled = _AnimDoUserOpcodeCallback(op);
                else
                    handled = _AnimDoUserOpcodeSkipCallback(op);
                if (!handled && (op & 0x1000) == 0x1000)
                    info->position++;
            }
        } else {
            info->framesParsed++;
            frame = op;
            done = true;
        }
    }
    info->life += time;
    return frame;
}
