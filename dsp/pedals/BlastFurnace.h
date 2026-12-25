// Blast Furnace - from kanengomibako's "MT Zone" schematic (Sept. 2021), using its part numbers.
// The input buffer (J1 to J8) feeds the effect input (J9). VCOM is taken as a stiff 4.5 V: 200 uF hold it there.
#pragma once
#include "../Pedal.h"
inline void buildBlastFurnace(Board& b) {
    using namespace parts;
    auto rails = [](Circuit& c) { c.V("9V", 9); c.V("Vc", 4.5); };
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "n1", 10e3); c.C("n1", "g", 47e-9); c.R("g", "Vc", 1e6); c.njf("9V", "g", "s", J112); c.R("s", "0", 10e3);    // R59 C42 R58 Q11 R60
        c.C("s", "b1", 10e-6); c.R("b1", "0", 100e3); c.R("b1", "fx", 1e3); c.R("fx", "0", 2.2e6);                              // C1 R3 R1 R99
        c.C("fx", "p5", 15e-9); c.R("p5", "Vc", 100e3); c.opamp("p5", "m", "out", JRC4558, 9);                                  // C33 R43 U3B
        c.R("m", "out", 220e3); c.C("m", "out", 100e-12);                                                                       // R44 C32
        c.C("m", "a", 27e-9); c.C("a", "q", 10e-9); c.R("q", "Vc", 47e3); c.npn("9V", "q", "e", Q2SC1815); c.R("e", "0", 10e3); c.R("e", "a", 2.2e3);  // C34 C35 R53 Q10 R54 R46
    }
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "n", 10e3); c.R("n", "Vc", 10e3); c.C("n", "Vc", 47e-9); c.C("n", "p", 33e-9); c.R("p", "Vc", 100e3);         // R45 R42 C31 C29 R40
        c.opamp("p", "m", "out", JRC4558, 9); c.R("m", "g", 1e3); c.C("g", "0", 10e-6); c.C("m", "out", 47e-12);                // U3A R41 C30 C28
        c.pot("m", "d", "d", 250e3, Taper::Log, Drive); c.R("d", "out", 1e3);                                                   // DIST R51
    }
    {   Circuit& c = b.stage(); rails(c);
        c.C("in", "c27", 10e-6); c.R("c27", "clip", 2.2e3); c.diodes("clip", "0", D1N4148, 1, 1);                               // C27 R33 D3 D4
        c.R("clip", "n", 10e3); c.R("n", "n2", 4.7e3); c.C("n2", "0", 15e-9); c.C("n", "p", 1e-6); c.R("p", "Vc", 100e3);       // R32 R31 C23 C21 R29
        c.opamp("p", "m", "out", JRC4558, 9); c.R("m", "out", 3.3e3); c.C("m", "out", 47e-12);                                  // U4B R30 C22
        c.C("m", "a", 15e-9); c.C("a", "q", 1.5e-9); c.R("q", "Vc", 47e3); c.npn("9V", "q", "e", Q2SC1815); c.R("e", "0", 10e3); c.R("e", "a", 1e3);        // C24 C25 R36 Q8 R37 R34: the high peak
        c.C("m", "a7", 220e-9); c.C("a7", "q7", 47e-9); c.R("q7", "Vc", 470e3); c.npn("9V", "q7", "e7", Q2SC1815); c.R("e7", "0", 10e3); c.R("e7", "a7", 470);  // C20 C17 R25 Q7 R24 R27: the low peak
    }
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "m", 22e3); c.opamp("Vc", "m", "o4", JRC4558, 9); c.R("m", "o4", 22e3); c.C("m", "o4", 10e-12);               // R28 U4A R26 C18
        // Low and High, boost or cut through gyrators
        c.R("o4", "P", 22e3); c.opamp("P", "N", "out", JRC4558, 9); c.R("N", "out", 22e3); c.C("N", "out", 10e-12);             // R14 U1A R15 C10
        c.pot("P", "lw", "N", 100e3, Taper::W, Knob4); c.C("lw", "a", 220e-9); c.R("a", "u", 2.2e3); c.C("a", "q", 47e-9); c.R("q", "Vc", 100e3); c.opamp("q", "u", "u", JRC4558, 9);   // LOW C8 R12 C9 R13 U1B
        c.pot("P", "hw", "N", 100e3, Taper::W, Tone); c.R("hw", "h", 2.2e3); c.C("h", "0", 10e-9);                              // HIGH R61 C44
    }
    {   Circuit& c = b.stage(); rails(c);
        // Sweepable middle
        c.C("in", "mid", 1e-6); c.R("mid", "m1", 330); c.pot("m1", "mw", "m3", 100e3, Taper::W, Knob5); c.R("m3", "c37", 330); c.C("c37", "o2", 1e-6);  // C11 R50 MIDDLE R49 C37
        c.opamp("mw", "bu", "bu", JRC4558, 9); c.C("bu", "c36", 22e-9); c.R("c36", "f3", 2.2e3);                                // U2B C36 R48
        c.pot("F", "F", "f3", 50e3, Taper::RevLog, Knob6); c.pot("F", "F", "g3", 50e3, Taper::RevLog, Knob6); c.R("g3", "0", 2.2e3); c.C("F", "0", 8.2e-9);   // MID FREQ (dual) R62 C43
        c.C("F", "p", 100e-9); c.R("p", "Vc", 1e6);                                                                             // C38 R39
        c.R("mid", "m", 47e3); c.opamp("p", "m", "o2", JRC4558, 9); c.R("m", "o2", 47e3); c.C("m", "o2", 100e-12);                // R38 U2A R35 C26
        c.C("o2", "lev3", 10e-6); c.pot("0", "lw", "lev3", 50e3, Taper::Log, Volume); c.R("lw", "out", 1e3);                    // C5 LEVEL R0
    }
}
inline const PedalDef BlastFurnace = { "Blast Furnace", "NJM4558 x4, 1N4148 to ground",
    {{Drive, "Dist"}, {Volume, "Level"}, {Knob4, "Low"}, {Knob5, "Middle"}, {Knob6, "Mid Freq"}, {Tone, "High"}}, 1.539, buildBlastFurnace };
