// Pedals.h - the pedals in the drop-down. To add one: write dsp/pedals/YourPedal.h, include it here, append it to the list.
// Append only: a session stores the position in this list, so do not reorder or remove entries.
#pragma once
#include "Pedal.h"
#include "pedals/Bat.h"
#include "pedals/SpiritDistortion.h"
#include "pedals/BlastFurnace.h"
#include "pedals/SuperDistortion.h"
#include "pedals/UnoDistortion.h"
#include "pedals/DungeonMaster.h"
#include "pedals/Shadow.h"

inline const PedalDef* const kPedals[] = { &Bat, &SpiritDistortion, &BlastFurnace, &SuperDistortion, &UnoDistortion, &DungeonMaster, &Shadow };
constexpr int kNumPedals = (int)(sizeof kPedals / sizeof *kPedals);
constexpr int kMaxPedals = 32;                              // size of the host's model parameter; leaves room without shifting automation
static_assert(kNumPedals <= kMaxPedals, "raise kMaxPedals");
constexpr double kAmpInput = 1e6;                           // every pedal drives a 1 M input, like the front of an amp
inline void buildPedal(int k, Board& b) { kPedals[k]->build(b); b.st.back().R("out", "0", kAmpInput); }
