// Super Distortion - from the General Guitar Gadgets ISD9 schematic, using its part numbers.
#pragma once
#include "../Pedal.h"
inline void buildSuperDistortion(Board& b) {
    using namespace parts;
    const double Vcc = 8.4;                                 // 9 V less the 1N914 in the supply (D3)
    {   Circuit& c = b.stage(); c.V("Vcc", Vcc);
        c.R("Vcc", "Vbb", 10e3); c.R("Vbb", "0", 10e3); c.C("Vbb", "0", 47e-6);                             // R1 R2 C1
        c.R("in", "0", 1.5e6); c.R("in", "r3", 1e3); c.C("r3", "bq", 47e-9); c.R("bq", "Vbb", 511e3);       // R19 R3 C2 R4
        c.npn("Vcc", "bq", "e", Q2N4401); c.R("e", "0", 10e3);                                              // Q1 R6
        c.C("e", "p3", 47e-9); c.R("p3", "Vbb", 100e3); c.opamp("p3", "p2", "out", JRC4558, Vcc);           // C4 R8 IC1
        c.C("p2", "c3", 220e-9); c.R("c3", "Vbb", 470); c.C("p2", "out", 220e-12);                          // C3 R5 C5
        c.R("p2", "dr1", 33e3); c.pot("dr1", "out", "out", 250e3, Taper::Lin, Drive);                       // R7 DRIVE (R9)
    }
    {   Circuit& c = b.stage();
        c.C("in", "c6", 470e-9); c.R("c6", "n", 2.2e3); c.diodes("n", "0", D1N4148, 1, 1); c.C("n", "0", 10e-9);        // C6 R10 D1 D2 C7
        c.R("n", "r11", 2.2e3); c.C("r11", "hp", 27e-9); c.R("hp", "0", 6.8e3);                             // R11 C9 R12
        c.R("n", "lp", 6.8e3); c.C("lp", "0", 100e-9);                                                      // R13 C8
        c.pot("lp", "tw", "hp", 20e3, Taper::W, Tone);                                                      // TONE (R14, "EQ" taper)
        c.pot("vol1", "vw", "tw", 100e3, Taper::Lin, Volume); c.R("vol1", "0", 1e3);                        // VOLUME (R15) R16
        c.R("vw", "r17", 10e3); c.C("r17", "out", 100e-9); c.R("out", "0", 1.5e6);                          // R17 C10 R18
    }
}
inline const PedalDef SuperDistortion = { "Super Distortion", "JRC4558D, 1N914 to ground", {{Drive, "Drive"}, {Tone, "Tone"}, {Volume, "Volume"}}, 0.874, buildSuperDistortion };
