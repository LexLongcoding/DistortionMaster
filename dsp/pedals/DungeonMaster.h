// Dungeon Master - from the "Death Metal" simulator schematic. The drawing runs from +4.5 and -4.5 V with ground in the
// middle; here -4.5 V is "0" and the middle is "Vm", which is the same circuit. It has no drive control: the gain is fixed, flat out.
// The drawing does not name the op-amps or the input JFET. A clone parts list gives them: IC1-2 4558, Q1 2N5457 (or J201),
// Q2-Q7 2N5088 (or 2N5089), D2-D3 1N4148. Its D1 (1N5817 / 1N4001) is supply protection and is not simulated.
#pragma once
#include "../Pedal.h"
inline void buildDungeonMaster(Board& b) {
    using namespace parts;
    auto rails = [](Circuit& c) { c.V("V+", 9); c.V("Vm", 4.5); };
    // Series-resonant leg to the middle: C into a transistor gyrator
    auto gyrator = [](Circuit& c, const std::string& a, double cap, double rb, double re) { const std::string q = a + "b", e = a + "e";
        c.C(a.c_str(), q.c_str(), cap); c.R(q.c_str(), "Vm", rb); c.npn("V+", q.c_str(), e.c_str(), Q2N5088); c.R(e.c_str(), "0", 10e3); c.R(e.c_str(), a.c_str(), re); };
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "n1", 10e3); c.C("n1", "0", 120e-12); c.C("n1", "g", 47e-9); c.R("g", "Vm", 1e6);
        c.R("V+", "d", 5.1e3); c.njf("d", "g", "s", J2N5457); c.R("s", "0", 10e3);                          // R38
        c.C("s", "p", 47e-9); c.R("p", "Vm", 75e3); c.opamp("p", "m", "out", JRC4558, 9); c.R("m", "out", 220e3); c.C("m", "out", 100e-12);
        c.C("m", "a", 27e-9); gyrator(c, "a", 220e-12, 47e3, 2e3);
    }
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "n", 10e3); c.R("n", "Vm", 10e3); c.C("n", "Vm", 47e-9); c.C("n", "p", 33e-9); c.R("p", "Vm", 100e3);     // C20 C19
        c.opamp("p", "m", "out", JRC4558, 9); c.R("m", "out", 120e3); c.C("m", "out", 50e-12); c.R("m", "g", 470); c.C("g", "0", 10e-6);
    }
    {   Circuit& c = b.stage(); rails(c);
        c.C("in", "c1", 10e-6); c.R("c1", "clip", 2e3); c.diodes("clip", "0", D1N4148, 1, 1);
        c.R("clip", "n", 47e3); c.C("n", "p", 1e-6); c.R("p", "Vm", 100e3);
        c.opamp("p", "m", "out", JRC4558, 9); c.R("m", "out", 3.3e3); c.C("m", "out", 50e-12);
        c.C("m", "a", 13e-9); gyrator(c, "a", 47e-9, 470e3, 330);                                           // Q4
        c.C("m", "d", 1.5e-6); gyrator(c, "d", 47e-9, 470e3, 330);                                          // Q3
    }
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "P", 22e3); c.opamp("P", "N", "out", JRC4558, 9); c.R("N", "out", 22e3); c.C("N", "out", 50e-12);
        c.pot("P", "gw", "N", 100e3, Taper::Log, Knob4); c.C("gw", "a", 470e-9); gyrator(c, "a", 47e-9, 100e3, 1e3);        // GUTS
        c.pot("P", "pw", "N", 100e3, Taper::Log, Knob5); c.C("pw", "d", 68e-9); gyrator(c, "d", 1.8e-9, 100e3, 2e3);        // PAIN
        c.pot("P", "sw", "N", 100e3, Taper::Log, Tone); c.R("sw", "r5", 2e3); c.C("r5", "0", 8.2e-9);                       // SCREAM R5 C2
    }
    {   Circuit& c = b.stage(); rails(c);
        c.C("in", "rip3", 10e-6); c.pot("0", "rw", "rip3", 100e3, Taper::Lin, Volume);                      // R.I.P.
        c.C("rw", "q", 220e-9); c.R("q", "Vm", 100e3); c.npn("V+", "q", "e", Q2N5088); c.R("e", "0", 10e3);
        c.C("e", "o", 10e-6); c.R("o", "0", 100e3); c.R("o", "out", 100);
    }
}
inline const PedalDef DungeonMaster = { "Dungeon Master", "Fixed gain, 1N4148 to ground", {{Knob4, "Guts"}, {Knob5, "Pain"}, {Tone, "Scream"}, {Volume, "R.I.P."}}, 0.960, buildDungeonMaster };
