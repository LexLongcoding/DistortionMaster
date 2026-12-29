// Shadow - an original circuit: two LM301 stages and a 2N5088 follower. Part numbers follow its build guide.
// The two switches swap the parts that are socketed on the real board: C7 (220 pF or 470 pF) and the LED (or a 1N4148).
// C5 and C8 are the 33 pF compensation capacitors, which set the op-amps' bandwidth and slew rate in the LM301 model.
#pragma once
#include "../Pedal.h"
inline void buildShadow(Board& b) {
    using namespace parts;
    auto rails = [](Circuit& c) { c.V("V+", 8.75); c.R("V+", "Vref", 10e3); c.R("Vref", "0", 10e3); c.C("Vref", "0", 47e-6); };  // 9 V less the 1N5817 (D4), R8 R9 C11
    {   Circuit& c = b.stage(); rails(c);
        c.R("in", "0", 1e6); c.C("in", "p", 100e-9); c.C("p", "0", 100e-12); c.R("p", "Vref", 470e3);       // R1 C1 C2 R2
        c.opamp("p", "m", "out", LM301, 8.75);                                                              // IC1 C5
        c.pot("m", "out", "out", 500e3, Taper::Log, Drive); c.C("m", "out", 47e-12);                        // GAIN C4
        c.diodePair("out", "m", D1N4148, DLED, Switch2, 0, 2);                                              // D1, LED
        c.diodePair("out", "m", D1N4148, D1N4148, Switch2, 1, 2);                                           // D1, 1N4148 in the LED's socket
        c.R("m", "r3", 2.2e3); c.C("r3", "v3", 100e-9); c.pot("0", "0", "v3", 10e3, Taper::Lin, Knob4);     // R3 C3 VOICE: up is more gain for the mids and highs
    }
    {   Circuit& c = b.stage(); rails(c);
        c.C("in", "c6", 100e-9); c.R("c6", "m", 22e3); c.opamp("Vref", "m", "out", LM301, 8.75);            // C6 R4 IC2 C8
        c.R("m", "out", 220e3); c.diodes("m", "out", D1N4148, 1, 1);                                        // R5 D2 D3
        c.C("m", "out", 220e-12); c.switchedC("m", "out", 250e-12, Switch1);                                // C7: 220 pF, or 470 pF with the switch on
    }
    {   Circuit& c = b.stage(); c.V("V+", 8.75);
        c.R("in", "n", 3.3e3); c.pot("t1", "n", "n", 100e3, Taper::Log, Tone); c.C("t1", "0", 47e-9);       // R6 TONE C9
        c.npn("V+", "n", "e", Q2N5088); c.R("e", "0", 10e3);                                                // Q1 R7
        c.C("e", "vol3", 1e-6); c.pot("0", "out", "vol3", 100e3, Taper::Log, Volume);                       // C10 VOLUME
    }
}
inline const PedalDef Shadow = { "Shadow", "Twin LM301, LED and 1N4148, 2N5088",
    {{Drive, "Gain"}, {Knob4, "Voice"}, {Tone, "Tone"}, {Volume, "Volume"}, {Switch1, "Dark"}, {Switch2, "Compress"}}, 2.497, buildShadow };
