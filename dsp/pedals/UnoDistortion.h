// Uno Distortion - from the ElectroSmash DS-1A schematic, using its part numbers.
// The drawing does not name the op-amp; it is taken as the M5223AL that ElectroSmash lists for this board.
#pragma once
#include "../Pedal.h"
inline void buildUnoDistortion(Board& b) {
    using namespace parts;
    auto rails = [](Circuit& c) { c.V("9V", 9); c.R("9V", "Vb", 10e3); c.R("Vb", "0", 10e3); c.C("Vb", "0", 47e-6); };   // R24 R25 C15
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "r1", 1e3); c.C("r1", "b1", 47e-9); c.R("b1", "Vb", 470e3); c.npn("9V", "b1", "e1", Q2SC2240); c.R("e1", "0", 10e3);  // R1 C1 R2 Q1 R3
        c.C("e1", "n4", 470e-9); c.R("n4", "Vb", 100e3); c.C("n4", "b2", 47e-9); c.R("b2", "0", 100e3);     // C2 R4 C3 R5
        c.npn("c2", "b2", "e2", Q2SC2240); c.R("9V", "c2", 10e3); c.R("e2", "0", 22);                       // Q2 R8 R9
        c.R("c2", "b2", 470e3); c.C("c2", "b2", 250e-12);                                                   // R7 C4
        c.C("c2", "n10", 68e-9); c.R("n10", "Vb", 100e3); c.R("n10", "p", 47e3); c.diodes("0", "p", D1N4148, 1, 0);    // C5 R10 R39 D8
        c.opamp("p", "out", "out", M5223, 9);
    }
    {   Circuit& c = b.stage();
        c.opamp("in", "m", "out", M5223, 9); c.R("m", "w", 100e3); c.C("w", "out", 100e-12);                // R11 C7
        c.pot("out", "w", "vr3", 100e3, Taper::Lin, Drive); c.R("vr3", "g", 4.7e3); c.C("g", "0", 470e-9);  // DISTORTION R13 C8
    }
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "r14", 2.2e3); c.C("r14", "n", 470e-9); c.diodes("n", "Vb", D1N4148, 1, 1); c.C("n", "0", 10e-9);    // R14 C9 D4 D5 C10
        c.R("n", "t1", 6.8e3); c.C("t1", "Vb", 100e-9); c.C("n", "c11", 22e-9); c.R("c11", "t3", 2.2e3); c.R("t3", "Vb", 6.8e3);       // R16 C12 C11 R15 R17
        c.pot("t1", "tw", "t3", 20e3, Taper::Lin, Tone); c.pot("Vb", "lw", "tw", 100e3, Taper::Lin, Volume);           // TONE LEVEL
        c.R("lw", "n19", 10e3); c.R("n19", "Vb", 1e6); c.C("n19", "b3", 47e-9); c.R("b3", "Vb", 1e6);       // R18 R19 C13 R20
        c.npn("9V", "b3", "e3", Q2SC2240); c.R("e3", "0", 10e3); c.R("e3", "r22", 1e3); c.C("r22", "out", 1e-6); c.R("out", "0", 100e3);  // Q3 R21 R22 C14 R23
    }
}
inline const PedalDef UnoDistortion = { "Uno Distortion", "Transistor boost, M5223AL, 1N4148 pair", {{Tone, "Tone"}, {Volume, "Level"}, {Drive, "Distortion"}}, 1.012, buildUnoDistortion };
