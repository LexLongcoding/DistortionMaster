// Spirit Distortion - from the PedalPCB "Parentheses Fuzz" schematic, using its part numbers.
// Octave fuzz into an LM308 distortion into a MOSFET boost. The octave and boost footswitches are the two switches;
// the clipping selector is the four-way rotary option.
#pragma once
#include "../Pedal.h"
inline void buildSpiritDistortion(Board& b) {
    using namespace parts;
    auto filter = [](Circuit& c, const char* from) {
        c.R("V+", "Vb", 10e3); c.R("Vb", "0", 10e3); c.C("Vb", "0", 10e-6);                                 // R18 R19 C12
        c.C(from, "a", 22e-9); c.R("a", "Vb", 1e6); c.R("a", "p3", 1e3); c.C("p3", "0", 1e-9);              // C8 R16 R17 C10
    };
    {   Circuit& c = b.stage(); c.V("V+", 8.75);                                                            // 9 V less the 1N5817 (D100)
        c.currentSteps = true;
        // Input buffer
        c.R("in", "0", 1e6); c.C("in", "0", 100e-12); c.R("in", "r2", 1e3); c.C("r2", "g1", 100e-9); c.R("g1", "0", 1e6);   // R1 C1 R2 C2 R3
        c.njf("V+", "g1", "buf", PF5102); c.R("buf", "0", 10e3);                                            // Q1 R4
        // Octave: Q2 gain, Q3 phase splitter, D1/D2 full-wave rectifier, Q4 follower
        c.C("buf", "b2", 100e-9); c.R("V+", "b2", 470e3); c.R("b2", "0", 47e3);                             // C3 R5 R6
        c.npn("c2", "b2", "e2", Q2N5089); c.R("V+", "c2", 22e3); c.R("e2", "0", 2.2e3);                     // Q2 R7 R8
        c.pnp("c3", "c2", "e3", Q2N5087); c.R("V+", "e3", 10e3); c.R("c3", "0", 10e3);                      // Q3 R9 R10
        c.C("e3", "a1", 100e-9); c.C("c3", "a2", 100e-9); c.R("a1", "m", 100e3); c.R("a2", "m", 100e3);     // C4 C5 R11 R12
        c.R("V+", "m", 47e3); c.R("m", "0", 47e3);                                                          // R13 R14
        c.diodes("a1", "b4", DGe, 1, 0); c.diodes("a2", "b4", DGe, 1, 0);                                   // D1 D2
        c.npn("V+", "b4", "e4", Q2N5089); c.R("e4", "0", 10e3);                                             // Q4 R15
        c.C("buf", "oct1", 1e-6); c.C("e4", "oct3", 1e-6); c.pot("oct1", "octw", "oct3", 50e3, Taper::Lin, Knob4);  // C6 C7 OCTAVE
        c.contact("octw", "out", Switch1, true); c.contact("oct1", "out", Switch1, false);                  // octave footswitch
        filter(c, "out");                                                                                   // as a load: see below
    }
    {   // Distortion. Its input network is linear and the op-amp draws no current, so the section above can carry a copy of that
        // network as its load and this one can take the resulting voltage as its input. The split is exact, and halves the work.
        Circuit& c = b.stage(); c.V("V+", 8.75); c.copiesLoad = true;
        filter(c, "in");
        c.opamp("p3", "p2", "out", LM308, 8.75);                                                            // IC1 C15
        c.pot("out", "p2", "p2", 100e3, Taper::Log, Drive); c.C("p2", "out", 100e-12);                      // DISTORTION C14
        c.R("p2", "g20", 560); c.C("g20", "0", 4.7e-6); c.R("p2", "g21", 47); c.C("g21", "0", 2.2e-6);      // R20 C9 R21 C13
    }
    {   Circuit& c = b.stage(); c.V("V+", 8.75);
        c.C("in", "c16", 4.7e-6); c.R("c16", "clip", 1e3);                                                  // C16 R22
        static const DiodeModel both = Circuit::inSeries(D1N4148, DLED);                                    // D3 + D4
        c.diodePair("clip", "0", D1N4148, both, Knob6, 1); c.diodePair("clip", "0", D1N4148, D1N4148, Knob6, 2); c.diodePair("clip", "0", DGe, DGe, Knob6, 3);   // position 1 is open
        c.pot("t", "clip", "clip", 100e3, Taper::Log, Tone); c.R("t", "f", 1.5e3); c.C("f", "0", 3.3e-9);   // FILTER R23 C17: up is darker, as on the pedal
        c.C("f", "g5", 22e-9); c.R("g5", "0", 1e6); c.njf("V+", "g5", "s5", PF5102); c.R("s5", "0", 10e3);  // C18 R24 Q5 R25
        c.C("s5", "amp3", 1e-6); c.pot("0", "dist", "amp3", 100e3, Taper::Log, Volume);                     // C19 AMPLITUDE
        // Boost
        c.contact("dist", "bin", Switch2, true); c.R("bin", "0", 1e6); c.C("bin", "0", 100e-12); c.R("bin", "r27", 1e3); c.C("r27", "g6", 1e-6);  // R26 C20 R27 C21
        c.R("d6", "g6", 470e3); c.R("g6", "0", 470e3); c.R("V+", "d6", 10e3); c.R("s6", "0", 470); c.njf("d6", "g6", "s6", BS170);                // R28 R29 R30 R31 Q6
        c.C("d6", "bst3", 10e-6); c.pot("0", "bw", "bst3", 100e3, Taper::Log, Knob5);                       // C22 BOOST
        c.contact("bw", "out", Switch2, true); c.contact("dist", "out", Switch2, false);                    // boost footswitch
    }
}
inline const PedalDef SpiritDistortion = { "Spirit Distortion", "Octave fuzz, LM308, BS170 boost",
    {{Drive, "Distortion"}, {Tone, "Filter"}, {Volume, "Amplitude"}, {Knob4, "Octave"}, {Knob6, "Clipping", {"Open", "Si + LED", "Silicon", "Germanium"}}, {Knob5, "Boost"}, {Switch1, "Octave"}, {Switch2, "Boost"}}, 1.296, buildSpiritDistortion };
