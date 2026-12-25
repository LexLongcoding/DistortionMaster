// Bat - from the ElectroSmash schematic, using its part numbers.
#pragma once
#include "../Pedal.h"
inline void buildBat(Board& b) {
    using namespace parts;
    {   Circuit& c = b.stage();
        c.V("9V", 9); c.R("9V", "V+", 47); c.load("V+", .001); c.C("V+", "0", 100.1e-6);                    // R10 C11 C12
        c.R("V+", "Vb", 100e3); c.R("Vb", "0", 100e3); c.C("Vb", "0", 1e-6);                                // R11 R12 C13
        c.R("in", "0", 1e6); c.C("in", "a", 22e-9); c.R("a", "Vb", 1e6); c.R("a", "p3", 1e3); c.C("p3", "0", 1e-9);     // R1 C1 R2 R3 C2
        c.opamp("p3", "p2", "out", LM308, 8.95);                                                            // U1, C3 (30p) sets its bandwidth and slew rate
        c.pot("out", "p2", "p2", 100e3, Taper::Log, Drive); c.C("p2", "out", 100e-12);                      // DISTORTION C4
        c.R("p2", "g1", 47); c.C("g1", "0", 2.2e-6); c.R("p2", "g2", 560); c.C("g2", "0", 4.7e-6);          // R4 C5 R5 C6
    }
    {   Circuit& c = b.stage(); c.V("V+", 8.95);
        c.C("in", "c7", 4.7e-6); c.R("c7", "clip", 1e3); c.diodes("clip", "0", D1N4148, 1, 1);              // C7 R6 D1 D2
        c.pot("t", "clip", "clip", 100e3, Taper::Log, Tone); c.R("t", "f", 1.5e3); c.C("f", "0", 3.3e-9);   // TONE R7 C8: up is darker, as on the pedal
        c.C("f", "g", 22e-9); c.R("g", "0", 1e6); c.njf("V+", "g", "s", J2N5458); c.R("s", "0", 10e3);      // C9 R8 Q1 R9
        c.C("s", "vol3", 1e-6); c.pot("0", "out", "vol3", 100e3, Taper::Log, Volume);                       // C10 VOLUME
    }
}
inline const PedalDef Bat = { "Bat", "LM308, 1N914 to ground", {{Drive, "Distortion"}, {Tone, "Filter"}, {Volume, "Volume"}}, 1.363, buildBat };
