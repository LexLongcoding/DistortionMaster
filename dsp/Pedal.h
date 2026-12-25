// Pedal.h - what the plugin needs to know about one pedal.
#pragma once
#include "Board.h"
#include "Parts.h"
// Host parameters are fixed slots, so adding a pedal never changes the plugin's parameter list and old sessions keep loading.
// Drive, Tone and Volume are shared by every pedal that has them. Knob4-6 and Switch1-2 mean whatever the selected pedal says they mean.
enum Slot { Drive = 0, Tone, Volume, Knob4, Knob5, Knob6, Switch1, Switch2, NumSlots };
constexpr int NumKnobs = 6;
static_assert(NumSlots == Circuit::Slots, "slots");

struct Control { Slot slot; const char* label; std::vector<const char*> steps = {}; };     // shown in this order; steps = names of a rotary switch's positions
struct PedalDef {
    const char* name;                                       // shown in the drop-down
    const char* info;                                       // one line under it
    std::vector<Control> controls;
    double level;                                           // loudness match at noon (test/engine levels prints it)
    void (*build)(Board&);
};
