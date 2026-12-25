// Circuit.h - a small real-time circuit simulator.
//
// A pedal is described as a netlist (resistors, capacitors, pots, op-amps, diodes, transistors) using
// node names, exactly as you would read it off a schematic. The solver turns that netlist into the
// "nodal DK" state-space form once, whenever a pot moves. Per sample it only does a small matrix-vector
// product plus a Newton solve over the nonlinear parts, so the whole pedal is solved as ONE circuit:
// every stage loads the previous one, and pots interact with their neighbours as they do on the board.
//
// Conventions: volts, ohms, farads. Node "0" is ground, "in" is the guitar, "out" goes to the amp.
// Nothing here allocates after the netlist has been built, so it is safe on the audio thread.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// exp() written out, because the Windows compiler's own is several times slower and this is called millions of times a second.
// Relative error below 1e-11.
static inline double fastExp(double x) {
    if (x < -700) return 0; if (x > 80) x = 80;
    const double k = x * 1.4426950408889634; const int n = (int)(k < 0 ? k - .5 : k + .5); const double r = x - n * .6931471805599453;
    const double p = 1 + r * (1 + r * (1. / 2 + r * (1. / 6 + r * (1. / 24 + r * (1. / 120 + r * (1. / 720 + r * (1. / 5040 + r * (1. / 40320 + r * (1. / 362880)))))))));
    const int64_t bits = (int64_t)(n + 1023) << 52; double two; std::memcpy(&two, &bits, sizeof two); return p * two;
}
static inline double fastTanh(double x) {
    if (std::fabs(x) < .05) { const double q = x * x; return x * (1 - q * (1. / 3 - q * (2. / 15 - q * 17. / 315))); }
    if (x > 20) return 1; if (x < -20) return -1; const double e = fastExp(2 * x); return (e - 1) / (e + 1);
}

struct DiodeModel { const char* name; double Is, N; };
struct OpAmpModel { const char* name; double gbw, a0, dropHigh, dropLow, slew = 0; };   // drops: how far the output stays from each rail. slew: volts per second, 0 = not modelled
struct JfetModel  { const char* name; double beta, vto, lambda; bool mos = false; };      // mos: insulated gate (enhancement MOSFET, vto > 0)
struct BjtModel   { const char* name; double Is, bf, br; bool pnp = false; };

enum class Taper { Lin, Log, RevLog, W };                  // Boss/Japanese letters B, A, C, W

class Circuit {
public:
    static constexpr int MaxUnknowns = 72, MaxStates = 32, MaxPorts = 16, MaxCols = MaxStates + 2 + MaxPorts;
    static constexpr int Slots = 8;                       // pot positions 0..1, or switch states

    // ---------------------------------------------------------------- netlist
    void R(const char* a, const char* b, double ohms)            { if (node(a) != node(b)) res.push_back({node(a), node(b), 1 / ohms, -1, 0, 0, Taper::Lin}); }
    void C(const char* a, const char* b, double farads)          { cap.push_back({node(a), node(b), farads, 1.0, -1}); }
    void V(const char* a, double volts)                          { vsrc.push_back({node(a), volts}); }
    void load(const char* a, double amps)                        { isrc.push_back({node(a), amps}); }    // steady current drawn from a node

    // Three-lug pot. Turning it up raises the resistance from lug1 to the wiper.
    // For a pot wired as a variable resistor give the wiper the same node as the lug it is tied to.
    void pot(const char* lug1, const char* wiper, const char* lug3, double ohms, Taper t, int slot) {
        const int a = node(lug1), w = node(wiper), b = node(lug3);
        if (a != w) res.push_back({a, w, 0, slot, ohms, +1, t});
        if (w != b) res.push_back({w, b, 0, slot, ohms, -1, t});
    }
    // A capacitor that is only connected while a switch is on.
    void switchedC(const char* a, const char* b, double farads, int slot) { cap.push_back({node(a), node(b), farads, 1.0, slot}); }

    // One half of a changeover switch: connected while the switch is on (whenOn) or off (!whenOn).
    void contact(const char* a, const char* b, int slot, bool whenOn) { res.push_back({node(a), node(b), 0, slot, 0, whenOn ? 2 : -2, Taper::Lin}); }

    // nForward diodes in series pointing a -> b, and nReverse in series pointing b -> a (0 = none).
    void diodes(const char* a, const char* b, const DiodeModel& d, int nForward, int nReverse) {
        Port p; p.kind = Port::Diode; p.a = node(a); p.b = node(b);
        p.If = nForward ? d.Is : 0; p.af = d.N * Vt * std::max(1, nForward);
        p.Ir = nReverse ? d.Is : 0; p.ar = d.N * Vt * std::max(1, nReverse); p.nf = nForward; p.nr = nReverse;
        port.push_back(p);
    }
    // Different diodes each way, and/or a pair picked by a rotary switch: it is in circuit while the knob in `slot` points at `position` (0..positions-1).
    void diodePair(const char* a, const char* b, const DiodeModel& f, const DiodeModel& r, int slot = -1, int position = 0, int positions = 4) {
        Port p; p.kind = Port::Diode; p.a = node(a); p.b = node(b); p.If = f.Is; p.af = f.N * Vt; p.Ir = r.Is; p.ar = r.N * Vt; p.nf = p.nr = 1; p.slot = slot; p.pos = position; p.of = positions;
        port.push_back(p);
    }
    // Two different diodes in series behave as one with these constants.
    static DiodeModel inSeries(const DiodeModel& p, const DiodeModel& q) { const double n = p.N + q.N; return {"series", std::exp((p.N * std::log(p.Is) + q.N * std::log(q.Is)) / n), n}; }
    // Single-pole op-amp (gain-bandwidth and open-loop gain) whose output cannot pass the supply rails.
    void opamp(const char* plus, const char* minus, const char* output, const OpAmpModel& m, double vPos, double vNeg = 0) {
        const std::string x = std::string("x_") + output; const int nx = node(x.c_str());
        const double gm = 1e-3;
        oa.push_back({node(plus), node(minus), nx, node(output), m.slew > 0 ? 0 : gm});
        if (m.slew > 0) {                                                     // the input stage can only deliver so much current into the compensation capacitor
            Port q; q.kind = Port::Slew; q.a = node(plus); q.b = node(minus); q.hi = gm; q.lo = m.slew * gm / (2 * M_PI * m.gbw); port.push_back(q);
            Port o; o.kind = Port::Second; o.a = -1; o.b = nx; port.push_back(o); }
        res.push_back({nx, -1, gm / m.a0, -1, 0, 0, Taper::Lin});
        cap.push_back({nx, -1, gm / (2 * M_PI * m.gbw), 2.0 / 3.0, -1});      // slightly damped integration keeps the fast pole from ringing
        Port p; p.kind = Port::Clamp; p.a = nx; p.b = -1; p.hi = vPos - m.dropHigh; p.lo = vNeg + m.dropLow;
        port.push_back(p);
    }
    void njf(const char* drain, const char* gate, const char* source, const JfetModel& m) {
        Port g; g.kind = Port::JfetGS; g.a = node(gate); g.b = node(source); g.jm = &m; port.push_back(g);
        Port d; d.kind = Port::Second; d.a = node(drain); d.b = node(source); port.push_back(d);
    }
    // A PNP is the same device with every voltage and current reversed.
    void pnp(const char* collector, const char* base, const char* emitter, const BjtModel& m) {
        Port e; e.kind = Port::BjtBE; e.a = node(emitter); e.b = node(base); e.bm = &m; port.push_back(e);
        Port c; c.kind = Port::Second; c.a = node(collector); c.b = node(base); port.push_back(c);
    }
    void npn(const char* collector, const char* base, const char* emitter, const BjtModel& m) {
        Port e; e.kind = Port::BjtBE; e.a = node(base); e.b = node(emitter); e.bm = &m; port.push_back(e);
        Port c; c.kind = Port::Second; c.a = node(base); c.b = node(collector); port.push_back(c);
    }

    // ---------------------------------------------------------------- running
    // Call once after the netlist is complete. Returns false (with a message on stderr) if it is too large or has no output.
    bool finish() {
        nIn = node("in"); nOut = node("out");
        nn = (int)names.size(); ns = (int)cap.size(); np = (int)port.size();
        nu = nn + 1 + (int)vsrc.size() + (int)oa.size();
        if (nu > MaxUnknowns || ns > MaxStates || np > MaxPorts) { std::fprintf(stderr, "Circuit too large: %d unknowns, %d capacitors, %d nonlinear ports\n", nu, ns, np); return ok = false; }
        for (Port& p : port) { if (p.If) p.cf = critical(p.af, p.If); if (p.Ir) p.cr = critical(p.ar, p.Ir); if (p.bm) p.cf = critical(Vt, p.bm->Is); }
        return ok = true;
    }
    // Sample rate and all control positions. Solves the bias point, so it starts silent and settled.
    // `dc` is the resting voltage at the input. Returns the resting voltage at the output.
    double reset(double sampleRate, const double* positions, double dc = 0) {
        fs = sampleRate; std::memcpy(x, positions, sizeof x);
        build(true); std::fill(v, v + MaxPorts, 0.0); std::fill(s, s + MaxStates, 0.0);
        biasing = true; solve(dc, 1000); biasing = false; std::memcpy(last, v, sizeof last);                                                    // bias point: capacitors open
        double vc[MaxStates]; for (int k = 0; k < ns; k++) { vc[k] = 0; const double z[2] = {dc, 1};
            for (int j = 0; j < 2; j++) vc[k] += Vc[ns + j][k] * z[j];
            for (int j = 0; j < np; j++) vc[k] += Vc[ns + 2 + j][k] * i[j]; }
        double y = O[ns] * dc + O[ns + 1]; for (int j = 0; j < np; j++) y += O[ns + 2 + j] * i[j];
        build(false); for (int k = 0; k < ns; k++) s[k] = gc[k] * vc[k];
        return y;
    }
    // Move controls while running. Capacitor charge carries over, as in the real circuit.
    void setControls(const double* positions) { if (std::memcmp(x, positions, sizeof x)) { std::memcpy(x, positions, sizeof x); build(false); } }

    // Copy a running circuit of the same pedal without allocating.
    void copyRunning(const Circuit& o) {
        fs = o.fs; std::memcpy(x, o.x, sizeof x); std::memcpy(S, o.S, sizeof S); std::memcpy(P, o.P, sizeof P); std::memcpy(Vc, o.Vc, sizeof Vc);
        std::memcpy(O, o.O, sizeof O); std::memcpy(gc, o.gc, sizeof gc); std::memcpy(s, o.s, sizeof s); std::memcpy(v, o.v, sizeof v); std::memcpy(last, o.last, sizeof last); std::memcpy(i, o.i, sizeof i);
    }

    inline double process(double in) {
        for (int j = 0; j < np; j++) { const double q = v[j], step = q - last[j]; last[j] = q; if (std::fabs(step) < .02) v[j] = q + step; }     // start from where each voltage is heading
        solve(in, 60);
        double z[MaxStates] = {}, y = 0;
        const int n2 = (ns + 1) & ~1;                                         // even length, so it vectorises cleanly
        auto add = [&](int col, double q) { const double* c = S[col]; for (int k = 0; k < n2; k++) z[k] += c[k] * q; y += O[col] * q; };
        for (int j = 0; j < ns; j++) add(j, s[j]);
        add(ns, in); add(ns + 1, 1.0);
        for (int j = 0; j < np; j++) if (i[j] != 0) add(ns + 2 + j, i[j]);
        std::memcpy(s, z, sizeof(double) * ns);
        return y;
    }

    // ---------------------------------------------------------------- inspection (tests, documentation)
    int  numStates() const { return ns; }  int numPorts() const { return np; }  int numUnknowns() const { return nu; }
    bool currentSteps = false;                            // solver hint for circuits where rectifier diodes hand over to each other: steadier there, not elsewhere
    bool copiesLoad = false;                              // this section's input parts are already in the one before it, as its load
    int  worstIterations = 0;  long misses = 0, total = 0;
    double potOhms(size_t k) const { return 1 / conduct(res[k]); }
    // The same circuit as an ngspice deck, so an independent simulator can check this one.
    // `stage` numbers the nodes and parts of one board section; its input is the output of the section before.
    std::string spice(int stage = 0) const {
        std::string t; char b[512]; auto pre = [&](int q) { return "n" + std::to_string(q) + "_"; };
        auto n = [&](int k) { return k < 0 ? std::string("0") : k == nIn && !copiesLoad ? (stage ? pre(stage - 1) + "out" : std::string("n_in")) : pre(stage) + names[k]; };
        if (copiesLoad) t += "EIN" + std::to_string(stage) + " " + pre(stage) + "in 0 " + pre(stage - 1) + "out 0 1\n";
        auto put = [&](const char* f, auto... a) { std::snprintf(b, sizeof b, f, a...); t += b; };
        const size_t B = stage * 1000;                                       // part numbers
        for (size_t k = 0; k < res.size(); k++) put("R%zu %s %s %.9g\n", B + k, n(res[k].a).c_str(), n(res[k].b).c_str(), 1 / conduct(res[k]));
        for (size_t k = 0; k < cap.size(); k++) if (cap[k].slot < 0 || x[cap[k].slot] > .5) put("C%zu %s %s %.9g\n", B + k, n(cap[k].a).c_str(), n(cap[k].b).c_str(), cap[k].c);
        for (size_t k = 0; k < vsrc.size(); k++) put("V%zu %s 0 %.9g\n", B + k, n(vsrc[k].a).c_str(), vsrc[k].v);
        for (size_t k = 0; k < isrc.size(); k++) put("I%zu %s 0 %.9g\n", B + k, n(isrc[k].a).c_str(), isrc[k].v);
        for (size_t k = 0; k < oa.size(); k++) { if (oa[k].gm) put("G%zu 0 %s %s %s %.9g\n", B + k, n(oa[k].x).c_str(), n(oa[k].p).c_str(), n(oa[k].m).c_str(), oa[k].gm); put("E%zu %s 0 %s 0 1\n", B + k, n(oa[k].o).c_str(), n(oa[k].x).c_str()); }
        for (size_t k = 0; k < port.size(); k++) { const Port& p = port[k]; const std::string a = n(p.a), c = n(p.b); const size_t K = B + k;
            if (p.kind == Port::Diode) { if (!enabled(p)) continue;
                if (p.nf) put("DF%zu %s %s MF%zu\n.model MF%zu D(IS=%.9g N=%.9g)\n", K, a.c_str(), c.c_str(), K, K, p.If, p.af / Vt);
                if (p.nr) put("DR%zu %s %s MR%zu\n.model MR%zu D(IS=%.9g N=%.9g)\n", K, c.c_str(), a.c_str(), K, K, p.Ir, p.ar / Vt); }
            else if (p.kind == Port::Clamp) put("VH%zu h%zu 0 %.9g\nVL%zu l%zu 0 %.9g\nDH%zu %s h%zu MC%zu\nDL%zu l%zu %s MC%zu\n.model MC%zu D(IS=%g N=%.9g)\n", K, K, p.hi, K, K, p.lo, K, a.c_str(), K, K, K, K, a.c_str(), K, K, ClampI, ClampV / Vt);
            else if (p.kind == Port::Slew) put("B%zu 0 %s I=%.9g*tanh(V(%s,%s)*%.9g)\n", K, n(port[k + 1].b).c_str(), p.lo, a.c_str(), c.c_str(), p.hi / p.lo);
            else if (p.kind == Port::JfetGS && p.jm->mos) put("M%zu %s %s %s %s MM%zu L=1u W=1u\n.model MM%zu NMOS(LEVEL=1 KP=%g VTO=%g LAMBDA=%g)\n", K, n(port[k + 1].a).c_str(), a.c_str(), c.c_str(), c.c_str(), K, K, 2 * p.jm->beta, p.jm->vto, p.jm->lambda);
            else if (p.kind == Port::JfetGS) put("J%zu %s %s %s MJ%zu\n.model MJ%zu NJF(BETA=%g VTO=%g LAMBDA=%g IS=1e-14)\n", K, n(port[k + 1].a).c_str(), a.c_str(), c.c_str(), K, K, p.jm->beta, p.jm->vto, p.jm->lambda);
            else if (p.kind == Port::BjtBE) { const bool q = p.bm->pnp; put("Q%zu %s %s %s MQ%zu\n.model MQ%zu %s(IS=%g BF=%g BR=%g)\n", K, n(q ? port[k + 1].a : port[k + 1].b).c_str(), (q ? c : a).c_str(), (q ? a : c).c_str(), K, K, q ? "PNP" : "NPN", p.bm->Is, p.bm->bf, p.bm->br); } }
        return t;
    }

    static double taper(Taper t, double p) {
        p = std::min(1.0, std::max(0.0, p));
        if (t == Taper::Log)    return (std::pow(81.0, p) - 1) / 80;         // a 10 % (audio) taper at the half-way point
        if (t == Taper::W) { auto h = [](double q) { return (std::pow(9.0, q) - 1) / 16; }; return p < .5 ? h(2 * p) : 1 - h(2 - 2 * p); }   // slow at both ends, for boost/cut controls
        if (t == Taper::RevLog) return 1 - (std::pow(81.0, 1 - p) - 1) / 80;
        return p;
    }

private:
    static constexpr double Vt = 0.025852, ClampI = 2e-5, ClampV = 0.05;
    struct Res { int a, b; double g; int slot; double ohms; int dir; Taper t; };
    struct Cap { int a, b; double c, memory; int slot; };                    // memory 1 = trapezoidal
    struct Src { int a; double v; };
    struct Amp { int p, m, x, o; double gm; };
    struct Port { enum Kind { Diode, Clamp, JfetGS, BjtBE, Slew, Second } kind = Diode; int a = -1, b = -1; double If = 0, af = 1, Ir = 0, ar = 1, hi = 0, lo = 0, cf = 0, cr = 0;
                  int nf = 0, nr = 0, slot = -1, pos = 0, of = 1; const JfetModel* jm = nullptr; const BjtModel* bm = nullptr; };

    std::vector<std::string> names; std::vector<Res> res; std::vector<Cap> cap; std::vector<Src> vsrc, isrc; std::vector<Amp> oa; std::vector<Port> port;
    int nn = 0, nu = 0, ns = 0, np = 0, nIn = -1, nOut = -1; bool ok = false, biasing = false; double fs = 192000;
    double x[Slots] = {};
    alignas(32) double S[MaxCols][MaxStates] = {};    // [state | input | 1 | port current] -> next state
    alignas(32) double P[MaxCols][MaxPorts] = {};     //                                    -> port voltage
    double Vc[MaxCols][MaxStates] = {}, O[MaxCols] = {}, gc[MaxStates] = {};
    double s[MaxStates] = {}, v[MaxPorts] = {}, last[MaxPorts] = {}, i[MaxPorts] = {};

    int node(const char* name) {
        if (!std::strcmp(name, "0")) return -1;
        for (size_t k = 0; k < names.size(); k++) if (names[k] == name) return (int)k;
        names.push_back(name); return (int)names.size() - 1;
    }
    bool enabled(const Port& p) const { return p.slot < 0 || std::lround(x[p.slot] * (p.of - 1)) == p.pos; }
    double conduct(const Res& r) const {
        if (r.slot >= 0 && std::abs(r.dir) == 2) return (x[r.slot] > .5) == (r.dir > 0) ? 1.0 : 1e-12;       // switch contact
        if (r.slot < 0) return r.g;
        const double t = taper(r.t, x[r.slot]); return 1 / (r.ohms * (r.dir > 0 ? t : 1 - t) + 2.0);     // 2 ohms of contact resistance at the end stops
    }

    // Stamp the modified nodal matrix, eliminate it, and keep only the rows the audio loop needs.
    void build(bool bias) {
        double A[MaxUnknowns][MaxUnknowns + MaxCols]; const int w = nu + ns + 2 + np;
        for (int r = 0; r < nu; r++) std::fill(A[r], A[r] + w, 0.0);
        auto g2 = [&](int a, int b, double g) { if (a >= 0) A[a][a] += g; if (b >= 0) A[b][b] += g; if (a >= 0 && b >= 0) { A[a][b] -= g; A[b][a] -= g; } };
        for (int k = 0; k < nn; k++) A[k][k] += 1e-12;
        for (const Res& r : res) g2(r.a, r.b, conduct(r));
        for (int k = 0; k < ns; k++) { const Cap& c = cap[k]; const bool on = c.slot < 0 || x[c.slot] > .5;
            gc[k] = bias || !on ? 1e-12 : (1 + c.memory) * c.c * fs; g2(c.a, c.b, gc[k]);
            if (c.a >= 0) A[c.a][nu + k] += 1; if (c.b >= 0) A[c.b][nu + k] -= 1; }
        int row = nn; const int U = nu + ns, K = U + 1, I = U + 2;
        A[row][nIn] = A[nIn][row] = 1; A[row][U] = 1; row++;
        for (const Src& q : vsrc) { A[row][q.a] = A[q.a][row] = 1; A[row][K] = q.v; row++; }
        for (const Src& q : isrc) A[q.a][K] -= q.v;
        for (const Amp& q : oa) { if (q.p >= 0) A[q.x][q.p] -= q.gm; if (q.m >= 0) A[q.x][q.m] += q.gm;
            A[q.o][row] = 1; A[row][q.o] = 1; A[row][q.x] = -1; row++; }
        for (int j = 0; j < np; j++) { if (port[j].a >= 0) A[port[j].a][I + j] -= 1; if (port[j].b >= 0) A[port[j].b][I + j] += 1; }

        int perm[MaxUnknowns]; for (int r = 0; r < nu; r++) perm[r] = r;
        for (int c = 0; c < nu; c++) {
            int b = c; for (int r = c + 1; r < nu; r++) if (std::fabs(A[perm[r]][c]) > std::fabs(A[perm[b]][c])) b = r;
            std::swap(perm[c], perm[b]); double* pr = A[perm[c]]; const double inv = 1 / pr[c];
            for (int r = c + 1; r < nu; r++) { double* q = A[perm[r]]; const double f = q[c] * inv; if (f != 0) for (int k = c; k < w; k++) q[k] -= f * pr[k]; }
        }
        for (int c = nu - 1; c >= 0; c--) { double* pr = A[perm[c]]; const double inv = 1 / pr[c];
            for (int k = nu; k < w; k++) pr[k] *= inv;
            for (int r = 0; r < c; r++) { double* q = A[perm[r]]; const double f = q[c]; if (f != 0) for (int k = nu; k < w; k++) q[k] -= f * pr[k]; } }
        auto at = [&](int n, int col) { return n < 0 ? 0.0 : A[perm[n]][nu + col]; };
        const int cols = ns + 2 + np;
        for (int c = 0; c < cols; c++) {
            for (int k = 0; k < ns; k++) { const double m = cap[k].memory; Vc[c][k] = at(cap[k].a, c) - at(cap[k].b, c);
                S[c][k] = gc[k] * (1 + m) * Vc[c][k] - (c == k ? m : 0); }
            for (int j = 0; j < np; j++) P[c][j] = at(port[j].a, c) - at(port[j].b, c);
            O[c] = at(nOut, c);
        }
    }

    double limit(double from, double to, double a, double crit) const { return currentSteps && !biasing ? limitCurrent(from, to, a, crit) : limitVoltage(from, to, a, crit); }
    static double limitVoltage(double from, double to, double a, double crit) {     // classic SPICE junction step limiting
        if (to > crit && std::fabs(to - from) > 2 * a) { if (from > 0) { const double q = 1 + (to - from) / a; return q > 0 ? from + a * std::log(q) : crit; } return a * std::log(to / a); }
        return to;
    }
    static double limitCurrent(double from, double to, double a, double crit) {     // step in current rather than voltage while a junction conducts
        const double dv = to - from;
        if (from > crit) { const double q = 1 + dv / a; return std::fabs(dv) < .25 * a ? to : q > .02 ? from + a * std::log(q) : std::max(to, std::min(crit, from - 4 * a)); }
        return to > crit ? crit + a * std::log(1 + (to - crit) / a) : to;
    }
    static double expo(double q) { return fastExp(q); }

    // Newton solve for the voltages across, and currents through, every nonlinear part.
    inline void solve(double in, int maxIter) {
        double p[MaxPorts];
        for (int j = 0; j < np; j++) p[j] = P[ns][j] * in + P[ns + 1][j];
        for (int k = 0; k < ns; k++) { const double q = s[k]; const double* c = P[k]; for (int j = 0; j < np; j++) p[j] += c[j] * q; }
        const double (*K)[MaxPorts] = P + ns + 2;                            // K[j][m]: volts at port m per amp in port j
        int it = 0;
        for (;; it++) {
            double g[MaxPorts], cr[MaxPorts] = {};                           // slope, and cross-slope to the partner port
            for (int j = 0; j < np; j++) { const Port& q = port[j]; cr[j] = 0;
                switch (q.kind) {
                case Port::Diode: { if (q.slot >= 0 && !enabled(q)) { i[j] = g[j] = 0; break; } const double f = q.If ? q.If * expo(v[j] / q.af) : 0, r = !q.Ir ? 0 : q.Ir == q.If && q.ar == q.af ? q.If * q.If / f : q.Ir * expo(-v[j] / q.ar);
                    i[j] = f - q.If - r + q.Ir; g[j] = f / q.af + r / q.ar + 1e-13; break; }
                case Port::Clamp: if (v[j] < q.hi - 1 && v[j] > q.lo + 1) { i[j] = g[j] = 0; break; }
                    { const double f = ClampI * expo((v[j] - q.hi) / ClampV), r = ClampI * expo((q.lo - v[j]) / ClampV); i[j] = f - r; g[j] = (f + r) / ClampV; } break;
                case Port::JfetGS: { const JfetModel& m = *q.jm; double vds = v[j + 1], vgs = v[j]; const bool rev = vds < 0; if (rev) { vgs -= vds; vds = -vds; }
                    const double ov = vgs - m.vto, l = 1 + m.lambda * vds; double id = 0, gm = 0, gd = 0;
                    if (ov > 0) { if (vds >= ov) { id = m.beta * ov * ov * l; gm = 2 * m.beta * ov * l; gd = m.beta * ov * ov * m.lambda; }
                                  else { const double h = vds * (2 * ov - vds); id = m.beta * h * l; gm = 2 * m.beta * vds * l; gd = m.beta * (2 * (ov - vds) * l + h * m.lambda); } }
                    const double leak = m.mos ? 0 : 1e-14, e = v[j] < -.4 ? 0 : leak * expo(v[j] / Vt); i[j] = e - leak; g[j] = e / Vt + 1e-13; cr[j] = 0;             // d(gate)/d(vds) = 0
                    if (rev) { i[j + 1] = -id; cr[j + 1] = -gm; g[j + 1] = gm + gd; } else { i[j + 1] = id; cr[j + 1] = gm; g[j + 1] = gd; }
                    g[j + 1] += 1e-12; j++; break; }
                case Port::BjtBE: { const BjtModel& m = *q.bm; const bool off = v[j + 1] < -.4;                         // collector junction blocking, as nearly always: leave it out of the Newton step
                    const double f = m.Is * expo(v[j] / Vt), r = off ? 0 : m.Is * expo(v[j + 1] / Vt), ff = f - m.Is, rr = r - m.Is;
                    i[j] = ff / m.bf + ff - rr; i[j + 1] = rr / m.br - ff + rr; g[j] = f / Vt * (1 + 1 / m.bf) + 1e-13; cr[j] = off ? 0 : -r / Vt; g[j + 1] = off ? 0 : r / Vt * (1 + 1 / m.br) + 1e-13; cr[j + 1] = -f / Vt; j++; break; }
                case Port::Slew: { if (biasing) { i[j] = 0; g[j] = 1e-14; cr[j] = 0; i[j + 1] = q.hi * v[j]; g[j + 1] = 0; cr[j + 1] = q.hi; j++; break; }     // at rest it is inside its linear range
                    const double t = fastTanh(v[j] * q.hi / q.lo); i[j] = 0; g[j] = 1e-14; cr[j] = 0; i[j + 1] = q.lo * t; g[j + 1] = 0; cr[j + 1] = q.hi * (1 - t * t); j++; break; }
                case Port::Second: g[j] = 0; break; }
            }
            // residual, and the Jacobian over the parts that are actually conducting
            double r[MaxPorts], J[MaxPorts][MaxPorts + 1]; int act[MaxPorts], na = 0;
            for (int m = 0; m < np; m++) r[m] = p[m] - v[m];
            for (int j = 0; j < np; j++) { if (i[j] != 0) for (int m = 0; m < np; m++) r[m] += K[j][m] * i[j]; if (g[j] != 0) act[na++] = j; }
            alignas(16) double G[MaxPorts][MaxPorts];                         // G[a][m]: change of the voltage at port m per volt at active port a
            for (int a = 0; a < na; a++) { const int j = act[a]; const Port::Kind k = port[j].kind; const double gj = g[j]; const double* kj = K[j];
                const int o = k == Port::JfetGS || k == Port::BjtBE || k == Port::Slew ? j + 1 : k == Port::Second ? j - 1 : -1;
                if (o >= 0) { const double go = cr[o]; const double* ko = K[o]; for (int m = 0; m < np; m++) G[a][m] = kj[m] * gj + ko[m] * go; }
                else for (int m = 0; m < np; m++) G[a][m] = kj[m] * gj; }
            for (int a = 0; a < na; a++) { for (int b = 0; b < na; b++) J[a][b] = (a == b ? 1 : 0) - G[b][act[a]]; J[a][na] = r[act[a]]; }
            double inv[MaxPorts];
            for (int c = 0; c < na; c++) { int b = c; for (int q = c + 1; q < na; q++) if (std::fabs(J[q][c]) > std::fabs(J[b][c])) b = q;
                if (b != c) for (int k = c; k <= na; k++) std::swap(J[b][k], J[c][k]);
                const double* pv = J[c]; const double iv = inv[c] = 1 / pv[c];
                for (int q = c + 1; q < na; q++) { double* jq = J[q]; const double f = jq[c] * iv; if (f != 0) for (int k = c; k <= na; k++) jq[k] -= f * pv[k]; } }
            double d[MaxPorts] = {};
            for (int c = na - 1; c >= 0; c--) { double q = J[c][na]; for (int k = c + 1; k < na; k++) q -= J[c][k] * d[act[k]]; d[act[c]] = q * inv[c]; }
            for (int m = 0; m < np; m++) if (g[m] == 0) { double q = r[m]; for (int a = 0; a < na; a++) q += G[a][m] * d[act[a]]; d[m] = q; }

            if (it > 11 && !biasing) { const double k = it > 24 ? .25 : .5; for (int j = 0; j < np; j++) d[j] *= k; }      // hopping between two regions of a transistor: take shorter steps
            double err = 0; bool limited = false;
            for (int j = 0; j < np; j++) { const Port& q = port[j]; double t = v[j] + d[j]; const double want = t;
                switch (q.kind) {
                case Port::Diode: if (g[j] == 0) break; if (t > 0 && q.If) t = limit(v[j], t, q.af, q.cf); else if (t < 0 && q.Ir) t = -limit(-v[j], -t, q.ar, q.cr); break;
                case Port::Clamp: if (t > q.hi) t = v[j] < q.hi ? std::min(t, q.hi + 2 * ClampV) : std::min(t, v[j] + 2 * ClampV); else if (t < q.lo) t = v[j] > q.lo ? std::max(t, q.lo - 2 * ClampV) : std::max(t, v[j] - 2 * ClampV); break;
                case Port::JfetGS: t = q.jm->mos ? std::min(std::max(t, v[j] - 1), v[j] + 1) : limit(v[j], t, Vt, .5); break;
                case Port::Slew: if (!biasing && t * v[j] < 0 && std::fabs(d[j]) > q.lo / q.hi) t = 0; break;                  // tanh is steepest at zero, so never jump across it
                case Port::BjtBE: t = limit(v[j], t, Vt, q.cf); break;
                case Port::Second: if (port[j - 1].kind == Port::BjtBE) t = limit(v[j], t, Vt, port[j - 1].cf); break; }
                if (t != want) limited = true; { const bool blocked = (q.kind == Port::Diode && !q.Ir && t < -.15 && v[j] < -.15) || (q.kind == Port::Second && port[j - 1].kind == Port::BjtBE && t < -.4 && v[j] < -.4) || (q.kind == Port::Second && port[j - 1].kind == Port::Slew);
                if (!blocked) err = std::max(err, std::fabs(t - v[j])); } d[j] = t - v[j]; v[j] = t; }
            // carry the last step into the currents, so they match the final voltages to second order
            if ((err < (biasing ? 1e-9 : it > 11 ? 5e-5 : 2e-4) && !limited) || it + 1 >= maxIter) {
                for (int j = 0; j < np; j++) { double q = g[j] * d[j]; const Port::Kind k = port[j].kind;
                    if (k == Port::JfetGS || k == Port::BjtBE) q += cr[j] * d[j + 1]; else if (k == Port::Second) q += cr[j] * d[j - 1]; i[j] += q; }
                if (it + 1 >= maxIter) misses++;
                break;
            }
        }
        worstIterations = std::max(worstIterations, it + 1); total += it + 1;
    }
    static double critical(double a, double Is) { return a * std::log(a * 1e-6 / Is); }
};
