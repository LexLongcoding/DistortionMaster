// Developer tool: runs one pedal and prints samples, or prints its ngspice deck, loudness match, or cost.
#include "../dsp/Pedals.h"
#include <chrono>
#include <cstdlib>
static Board make(int k) { Board c; buildPedal(k, c); if (!c.finish()) std::exit(1); return c; }
int main(int n, char** a) {
    const std::string m = n > 1 ? a[1] : "";
    if (m == "run" || m == "spice") {            // run|spice pedal fs amp freq seconds x0..x7
        const int k = atoi(a[2]); const double fs = atof(a[3]), A = atof(a[4]), f = atof(a[5]), T = atof(a[6]); double x[8]; for (int j = 0; j < 8; j++) x[j] = 7 + j < n ? atof(a[7 + j]) : .5;
        Board c = make(k); c.reset(fs, x); if (m == "spice") { std::fputs(c.spice().c_str(), stdout); return 0; }
        const long N = (long)(T * fs); for (long t = 0; t < N; t++) std::printf("%.9g\n", c.process(A * std::sin(2 * M_PI * f * t / fs)));
        for (auto& q : c.st) std::fprintf(stderr, "worst iterations %d, misses %ld\n", q.worstIterations, q.misses); return 0;
    }
    if (m == "cost") for (int k = 0; k < kNumPedals; k++) {
        Board c = make(k); double x[8] = {.9, .5, .5, .5, .5, .5, 1, 1}; c.reset(192e3, x); double y = 0;
        auto t0 = std::chrono::steady_clock::now(); for (int t = 0; t < 384000; t++) y += c.process(.3 * std::sin(t * .0036) + .2 * std::sin(t * .0091)); const double run = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 2;
        t0 = std::chrono::steady_clock::now(); for (int t = 0; t < 500; t++) { x[0] = .5 + t * .001; c.setControls(x); } const double b = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 500;
        std::printf("%-20s %4.1f %% of one core at 192 kHz, rebuild %3.0f us %s ", kPedals[k]->name, run * 100, b * 1e6, y == y ? "" : "NAN");
        for (auto& q : c.st) std::printf(" [%d nodes %d caps %d ports, %d iterations, %ld missed]", q.numUnknowns(), q.numStates(), q.numPorts(), q.worstIterations, q.misses); std::puts("");
    }
}
