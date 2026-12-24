#pragma once
// A made-up singer for the tests: glottal pulses through vowel resonances, with drift, vibrato, breath and consonants.
#include "../Source/Blocks.h"
#include <functional>
#include <vector>
namespace voculator
{
struct Singer
{
    double fs; Noise rnd; double phase = 0, jitter = 0; Svf form[4]; double breath = 0.01, open = 0.6, tilt = 0;
    double hz[4] { 600, 1040, 2400, 3100 }, gain[4] { 1, 0.5, 0.25, 0.15 }, q[4] { 7, 9, 14, 14 };       // a dark "ah", as a baritone would
    explicit Singer (double rate) : fs (rate) {}
    void vowel (double a, double b, double c) { hz[0] = a; hz[1] = b; hz[2] = c; }
    double run (double f0)                                      // f0 = 0: an "s"
    {
        for (int i = 0; i < 4; ++i) form[i].set (hz[i], q[i], fs);
        if (f0 <= 0) { const double n = rnd.bi(); last = n - 0.9 * last; return 0.05 * last; }
        phase += f0 / fs; if (phase >= 1) phase -= 1; const double p = phase / open, e = p < 1 ? 27.0 / 4 * p * p * (1 - p) : 0, flow = e; double x = (flow - was) * fs / 2400; was = flow; x += breath * rnd.bi();
        double y = 0; for (int i = 0; i < 4; ++i) { form[i].run (x); y += (i & 1 ? -1 : 1) * gain[i] * form[i].bp; } return 0.16 * y;
    }
private:
    double was = 0, last = 0;
public:
    double last2 = 0;
};
inline std::vector<double> sing (double fs, double seconds, const std::function<double (double)>& f0, double breath = 0.01)
{
    Singer s (fs); s.breath = breath; std::vector<double> x ((size_t) (seconds * fs)); for (size_t i = 0; i < x.size(); ++i) x[i] = s.run (f0 ((double) i / fs)); return x;
}
}
