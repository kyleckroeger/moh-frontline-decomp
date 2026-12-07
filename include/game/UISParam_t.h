// UISParam_t: one parameter word the UI system passes to a plug-in's process function (TibTextProcessFnc,
// TibPolyProcessFnc, GameMessage: the input and output parameter arrays); shared by every file that uses it
// (PortReadiness step 3.3).
//
// From the original: the name (DummyPluginProcessFnc__FPvUlUlP10UISParam_tP10UISParam_t and the others). Inferred:
// the member (a long, as every plug-in reads it).
#ifndef GAME_UISPARAM_T_H
#define GAME_UISPARAM_T_H

struct UISParam_t {
    long value;
};

#endif
