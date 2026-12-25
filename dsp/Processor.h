// Processor.h - the audio path: 4x oversampling, the selected circuit, click-free switching.
// 1.0 at the plugin input is 1 volt at the guitar jack.
#pragma once
#include "Oversample.h"
#include "Params.h"
#include <atomic>

struct Channel {
    std::vector<Board> bank;                                // every pedal, built in advance so switching never allocates
    int cur = 0, old = -1; double fade = 1;
    HalfBand<8> u1{.04}, d1{.04}; HalfBand<3> u2{.25}, d2{.25};
    double fs = 48000, x[NumSlots] = {}, wet = 1; int os = 4, count = 0; bool asleep = false;

    Channel() { bank.resize(kNumPedals); for (int k = 0; k < kNumPedals; k++) { buildPedal(k, bank[k]); bank[k].finish(); } }

    static double target(const float* p, int s) { return s < NumKnobs ? p[pKnob + s] / 10 : (p[pSwitch1 + s - Switch1] > .5f ? 1 : 0); }

    void prepare(double rate, const float* p) {
        fs = std::min(768000., std::max(8000., rate)); os = fs < 80000 ? 4 : fs < 160000 ? 2 : 1; count = 0;
        u1 = HalfBand<8>(.04); d1 = u1; u2 = HalfBand<3>(.25); d2 = u2;
        for (int s = 0; s < NumSlots; s++) x[s] = target(p, s);
        wet = p[pBypass] > .5f ? 0 : 1;
        cur = pedalIndex(p[pModel]); old = -1; fade = 1; bank[cur].reset(fs * os, x);
    }
    void follow(const Channel& o) {
        cur = o.cur; old = o.old; fade = o.fade; u1 = o.u1; d1 = o.d1; u2 = o.u2; d2 = o.d2; fs = o.fs; std::memcpy(x, o.x, sizeof x); wet = o.wet; asleep = o.asleep; os = o.os; count = o.count;
        bank[cur].copyRunning(o.bank[cur]); if (old >= 0) bank[old].copyRunning(o.bank[old]);
    }
    inline double pedal(double v) {
        double y = bank[cur].process(v) * kPedals[cur]->level;
        if (old >= 0) { const double z = bank[old].process(v) * kPedals[old]->level; fade += 1 / (fs * os * .02);
            if (fade >= 1) { fade = 1; old = -1; } else { const double w = .5 - .5 * std::cos(M_PI * fade); y = z + (y - z) * w; } }
        return y;
    }
    void run(const float* in, float* out, int n, const float* p) {
        if (p[pBypass] > .5f && wet == 0) { for (int i = 0; i < n; i++) out[i] = std::fabs(in[i]) < 100 ? in[i] : 0; asleep = true; return; }     // bypassed: nothing to simulate
        if (asleep) { prepare(fs, p); wet = 0; asleep = false; }        // switched back on: start settled, then fade in
        const int want = pedalIndex(p[pModel]);
        if (want != cur && old < 0) { old = cur; cur = want; fade = 0; bank[cur].reset(fs * os, x); }
        const double tWet = p[pBypass] > .5f ? 0 : 1;
        const double a = 1 - std::exp(-16 / (fs * .010)), b = 1 - std::exp(-1 / (fs * .004));
        for (int i = 0; i < n; i++) {
            if ((count++ & 15) == 0) {                      // pots glide, and the circuit is re-derived only while they move
                for (int s = 0; s < NumSlots; s++) { const double t = target(p, s); x[s] = s >= NumKnobs || std::fabs(t - x[s]) < 1e-4 ? t : x[s] + a * (t - x[s]); }
                bank[cur].setControls(x); if (old >= 0) bank[old].setControls(x);
            }
            wet += b * (tWet - wet); if (std::fabs(tWet - wet) < 1e-5) wet = tWet;
            double dry = in[i]; if (!(std::fabs(dry) < 100)) dry = 0;
            const double v = dry; double y;
            if (os == 1) y = pedal(v);
            else if (os == 2) { double q, r; u1.up(v, q, r); q = pedal(q); r = pedal(r); y = d1.down(q, r); }
            else { double q, r, q1, q2, r1, r2; u1.up(v, q, r); u2.up(q, q1, q2); u2.up(r, r1, r2);
                   q1 = pedal(q1); q2 = pedal(q2); r1 = pedal(r1); r2 = pedal(r2); q = d2.down(q1, q2); r = d2.down(r1, r2); y = d1.down(q, r); }
            if (!(std::fabs(y) < 1000)) { prepare(fs, p); y = 0; }     // never let a failed solve reach the speakers
            out[i] = (float)(dry + (y - dry) * wet);
        }
    }
};

struct Processor {
    Channel ch[2]; bool linked = true; std::atomic<float> par[pCount];
    Processor() { for (int k = 0; k < pCount; k++) par[k] = kParams[k].def; }
    void snapshot(float* p) const { for (int k = 0; k < pCount; k++) p[k] = par[k].load(std::memory_order_relaxed); }
    void prepare(double rate) { float p[pCount]; snapshot(p); ch[0].prepare(rate, p); ch[1].prepare(rate, p); linked = true; }
    void run(const float* const* in, float** out, int n) {
        NoDenormals nd; float p[pCount]; snapshot(p);
        for (int o = 0; o < n; o += 64) {                   // short blocks, so in-place host buffers are safe
            const int m = std::min(64, n - o); float l[64], r[64];
            std::memcpy(l, in[0] + o, m * sizeof(float)); std::memcpy(r, in[1] + o, m * sizeof(float));
            if (linked && std::memcmp(l, r, m * sizeof(float))) { ch[1].follow(ch[0]); linked = false; }
            ch[0].run(l, out[0] + o, m, p);                 // a mono guitar on a stereo track costs one pedal, not two
            if (linked) std::memcpy(out[1] + o, out[0] + o, m * sizeof(float)); else ch[1].run(r, out[1] + o, m, p);
        }
    }
};
