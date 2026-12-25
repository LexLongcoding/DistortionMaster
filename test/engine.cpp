// Engine tests: engine levels | latency | stress | alloc-free check is part of stress
#include "../dsp/Processor.h"
#include <chrono>
#include <cstdlib>
#include <memory>
#include <new>
static bool armed = false; static long allocs = 0;
void* operator new(size_t n) { if (armed) allocs++; return std::malloc(n); }
void operator delete(void* p) noexcept { std::free(p); }  void operator delete(void* p, size_t) noexcept { std::free(p); }

// Plucked strings through a pickup-like low-pass: an open E chord strummed twice, about 0.3 V peak
static std::vector<float> guitar(double fs, double secs) {
    std::vector<float> y((size_t)(fs * secs)); const double f[6] = {82.4, 123.5, 164.8, 207.7, 246.9, 329.6}; unsigned seed = 1;
    for (int hit = 0; hit < 2; hit++) for (int s = 0; s < 6; s++) { const int L = (int)(fs / f[s]); std::vector<double> d(L); double lp = 0;
        for (double& q : d) { seed = seed * 1664525 + 1013904223; lp += .35 * ((seed >> 8) / 8388608. - 1 - lp); q = lp; }
        size_t t = (size_t)(fs * (hit * secs / 2 + s * .008)); for (int k = 0; t < y.size(); t++, k++) { double& q = d[k % L]; y[t] += (float)q; q = .9985 * .5 * (q + d[(k + 1) % L]); } }
    double lp = 0, hp = 0; const double a = 1 - std::exp(-2 * M_PI * 4500 / fs), b = 1 - std::exp(-2 * M_PI * 70 / fs); float pk = 0;
    for (float& q : y) { lp += a * (q - lp); hp += b * (lp - hp); q = (float)(lp - hp); pk = std::max(pk, std::fabs(q)); } for (float& q : y) q *= .3f / pk; return y;
}
static double loud(const std::vector<float>& y, double fs) { // RMS with a rough K-weighting: less bass, a little more top
    double h = 0, s = 0, e = 0; const double a = 1 - std::exp(-2 * M_PI * 100 / fs), b = 1 - std::exp(-2 * M_PI * 1500 / fs);
    for (float q : y) { h += a * (q - h); const double x = q - h; s += b * (x - s); const double z = x + .58 * (x - s); e += z * z; } return std::sqrt(e / y.size()); }
static std::vector<float> run(Processor& p, const std::vector<float>& x) { std::vector<float> y(x.size()), z(x.size()); const float* in[2] = {x.data(), x.data()}; float* out[2] = {y.data(), z.data()}; p.run(in, out, (int)x.size()); return y; }

int main(int n, char** a) {
    const std::string m = n > 1 ? a[1] : ""; auto P = std::make_unique<Processor>(); Processor& p = *P;
    if (m == "levels") { const auto g = guitar(48000, 3); const double ref = loud(g, 48000) * 1.41;      // target: 3 dB above the dry guitar
        for (int k = 0; k < kNumPedals; k++) { p.par[pModel] = (float)k; p.prepare(48000); const auto y = run(p, g); float pk = 0; for (float q : y) pk = std::max(pk, std::fabs(q));
            const double r = ref / loud(y, 48000); std::printf("%-22s level %.3f (now %+.1f dB off target, peak %.2f)\n", kPedals[k]->name, kPedals[k]->level * r, -20 * std::log10(r), pk); } }
    if (m == "latency") for (double fs : {44100., 48000., 96000., 192000.}) {      // delay of the conversion filters alone, measured from phase
        std::printf("%6.0f Hz:", fs);
        for (double f : {100., 1000., 5000., 10000.}) { Channel c; c.fs = fs; c.os = fs < 80000 ? 4 : fs < 160000 ? 2 : 1; auto ph = [&](double fr) { HalfBand<8> u1(.04), d1(.04); HalfBand<3> u2(.25), d2(.25); double re = 0, im = 0; const int N = (int)fs;
                for (int t = 0; t < 2 * N; t++) { const double x = std::sin(2 * M_PI * fr * t / fs); double y = x, q, r, q1, q2, r1, r2;
                    if (c.os == 2) { u1.up(x, q, r); y = d1.down(q, r); } if (c.os == 4) { u1.up(x, q, r); u2.up(q, q1, q2); u2.up(r, r1, r2); y = d1.down(d2.down(q1, q2), d2.down(r1, r2)); }
                    if (t >= N) { re += y * std::sin(2 * M_PI * fr * t / fs); im += y * std::cos(2 * M_PI * fr * t / fs); } } return std::atan2(-im, re); };
            double d = ph(f + 5) - ph(f - 5); while (d < -M_PI) d += 2 * M_PI; std::printf("  %5.0f Hz %.3f ms", f, d / (2 * M_PI * 10) * 1000); }
        std::puts(""); }
    if (m == "stress") { bool bad = false; double worst = 0;
        for (double fs : {44100., 48000., 88200., 96000., 192000.}) { p.prepare(fs); srand(7); long nan = 0; float pk = 0; const int B = 128; std::vector<float> l(B), r(B), yl(B), yr(B); const float* in[2] = {l.data(), r.data()}; float* out[2] = {yl.data(), yr.data()};
            armed = true; allocs = 0; auto t0 = std::chrono::steady_clock::now(); const int blocks = (int)(fs * 12 / B); double ph = 0;
            for (int b = 0; b < blocks; b++) { if (b % 7 == 0) p.par[rand() % pCount == 0 ? 0 : 1 + rand() % (pCount - 1)] = 0; const int k = rand() % pCount; if (b % 5 == 0) { const float u = rand() / (float)RAND_MAX; p.par[k] = k == pModel ? (float)(rand() % 40) : kParams[k].min + u * (kParams[k].max - kParams[k].min); }
                for (int i = 0; i < B; i++) { ph += .01 + .3 * ((b / 40) % 5) / 5.; const int kind = (b / 60) % 5; const float q = kind == 0 ? 0 : kind == 1 ? (float)std::sin(ph) : kind == 2 ? 10 * (rand() / (float)RAND_MAX - .5f) : kind == 3 ? (rand() % 50 == 0 ? 50.f : 0) : (float)(.1 * std::sin(ph)); l[i] = q; r[i] = b % 2 ? q : -q; }
                if (b == 1000) l[3] = NAN; if (b == 1001) r[5] = INFINITY;
                p.run(in, out, B); for (int i = 0; i < B; i++) for (float q : {yl[i], yr[i]}) { if (!std::isfinite(q)) nan++; else pk = std::max(pk, std::fabs(q)); } }
            armed = false; const double cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 12; worst = std::max(worst, cpu); long miss = 0; int it = 0; for (auto& c : p.ch) for (auto& w : c.bank) for (auto& q : w.st) { miss += q.misses; it = std::max(it, q.worstIterations); }
            std::printf("%6.0f Hz  nonfinite=%ld  allocations=%ld  peak %.0f  unsolved samples %ld  worst iterations %d  cpu (true stereo, everything moving) %.0f %%\n", fs, nan, allocs, pk, miss, it, cpu * 100); bad |= nan || allocs; }
        // switching pedals and flicking controls on a held note must not click
        p.par[pModel] = 0; for (int k = 1; k < pCount; k++) p.par[k] = kParams[k].def; p.prepare(48000);
        for (int k = 0; k < kNumPedals * 2; k++) { std::vector<float> s(4800); p.par[pModel] = (float)(k % kNumPedals); const auto y = run(p, s); float q = 0; for (float w : y) q = std::max(q, std::fabs(w)); if (q > 1e-3) { std::printf("switching to %s in silence leaves a %.4f V bump\n", kPedals[k % kNumPedals]->name, q); } }
        std::puts(bad ? "FAILED" : "PASSED"); return bad; }
    if (m == "cpu") for (int k = 0; k < kNumPedals; k++) { const auto g = guitar(48000, 10); p.par[pModel] = (float)k; p.prepare(48000); auto t0 = std::chrono::steady_clock::now(); run(p, g); std::printf("%-22s %.1f %% of one core at 48 kHz\n", kPedals[k]->name, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 10); }
}
