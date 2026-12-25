// Params.h - the host-visible parameters. Knobs and switches are generic slots; the selected pedal names them.
#pragma once
#include "Pedals.h"
enum Param { pModel = 0, pKnob, pSwitch1 = pKnob + NumKnobs, pSwitch2, pBypass, pCount };
struct ParamInfo { const char *name, *symbol; float def, min, max; };
constexpr ParamInfo kParams[pCount] = {
    {"Pedal", "pedal", 0, 0, kMaxPedals - 1},
    {"Drive", "drive", 5, 0, 10}, {"Tone", "tone", 5, 0, 10}, {"Volume", "volume", 5, 0, 10},
    {"Knob 4", "knob4", 5, 0, 10}, {"Knob 5", "knob5", 5, 0, 10}, {"Knob 6", "knob6", 5, 0, 10},
    {"Switch 1", "switch1", 0, 0, 1}, {"Switch 2", "switch2", 0, 0, 1},
    {"Bypass", "bypass", 0, 0, 1},
};
inline bool slotInUse(int slot) { for (const PedalDef* p : kPedals) for (const Control& c : p->controls) if (c.slot == slot) return true; return false; }
inline int pedalIndex(float v) { return std::min(std::max((int)std::lround(v), 0), kNumPedals - 1); }
