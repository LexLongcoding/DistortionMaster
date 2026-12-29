// Parts.h - the component library shared by all pedals. Typical datasheet values; real parts vary.
#pragma once
#include "Circuit.h"
namespace parts {
// Diodes: SPICE saturation current and emission coefficient
constexpr DiodeModel D1N4148 {"1N4148", 2.52e-9, 1.752};    // also 1N914, the same die
constexpr DiodeModel DGe     {"Ge",     2.0e-7,  1.3};      // germanium, turns on at about 0.3 V
constexpr DiodeModel DLED    {"LED",    2.6e-17, 2.0};      // red LED, 1.7 V at 5 mA
// Op-amps: gain-bandwidth, open-loop gain, how close the output gets to the + and - rails, slew rate in V/s
constexpr OpAmpModel LM308   {"LM308",   4e5,   3e5, 1.0, 1.0, .3e6};    // with the 30 pF compensation capacitor: 52 dB of gain left at 1 kHz, 0.3 V/us
constexpr OpAmpModel LM301   {"LM301",   9.1e5, 1.6e5, 1.3, 1.3, .45e6};  // with a 33 pF compensation capacitor: 1 MHz and 0.5 V/us at 30 pF, scaled
constexpr OpAmpModel JRC4558 {"JRC4558", 3e6,   1e5, 1.0, 1.0};
constexpr OpAmpModel M5223   {"M5223AL", 1e6,   1e5, 1.4, 0.1};          // single-supply type: its output goes down to ground but stops short of +9 V
// Transistors
constexpr JfetModel J2N5458 {"2N5458", 1.0e-3,   -2.4,   2.3e-3};
constexpr JfetModel J2N5457 {"2N5457", 1.125e-3, -1.372, 2.3e-3};
constexpr JfetModel PF5102  {"PF5102", 8.0e-3,   -1.1,   5e-3};
constexpr JfetModel J112    {"J112",   4.2e-3,   -2.9,   5e-3};
constexpr JfetModel BS170   {"BS170",  0.128,     2.0,   1e-2, true};
constexpr BjtModel  Q2SC1815 {"2SC1815-GR", 2.0e-14, 300, 4};
constexpr BjtModel  Q2SC2240 {"2SC2240",    5.0e-14, 350, 4};
constexpr BjtModel  Q2N4401  {"2N4401",     2.6e-14, 200, 4};
constexpr BjtModel  Q2N5088  {"2N5088",     5.9e-15, 580, 2};
constexpr BjtModel  Q2N5089  {"2N5089",     5.9e-15, 900, 2};
constexpr BjtModel  Q2N5087  {"2N5087",     6.7e-15, 350, 4, true};
}
