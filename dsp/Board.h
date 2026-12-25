// Board.h - one pedal as a chain of circuits.
//
// An op-amp output is a stiff voltage source: nothing after it can load what comes before it. Cutting the
// board at those points is therefore exact, and several small Newton solves are much cheaper than one large one.
// (test/validate_spice.py runs the uncut pedal in ngspice to confirm it.) Inside a section everything is solved together.
// A section may also end where the next one starts with a linear network, if a copy of that network is added as its load
// (Circuit::copiesLoad; see SpiritDistortion.h). Name the last node of a section "out" and the first node of the next one "in".
#pragma once
#include "Circuit.h"
class Board {
public:
    Circuit& stage() { st.emplace_back(); return st.back(); }
    bool finish() { bool ok = !st.empty(); for (Circuit& c : st) ok = c.finish() && ok; return ok; }
    void reset(double fs, const double* x) { double v = 0; for (Circuit& c : st) v = c.reset(fs, x, v); }
    void setControls(const double* x) { for (Circuit& c : st) c.setControls(x); }
    void copyRunning(const Board& o) { for (size_t k = 0; k < st.size(); k++) st[k].copyRunning(o.st[k]); }
    inline double process(double v) { for (Circuit& c : st) v = c.process(v); return v; }
    std::string spice() const { std::string t; for (size_t k = 0; k < st.size(); k++) t += st[k].spice((int)k); return t; }
    std::vector<Circuit> st;
};
