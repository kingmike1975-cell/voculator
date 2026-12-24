#pragma once
// More tools for the Tone section: close-mic bass control, density (parallel compression on one knob), three-band
// compression and an exciter. Each one is exactly the original sound until it has something to do. Plain C++, no JUCE.
#include "Blocks.h"

namespace voculator
{
enum MoreTool { CloseBass, Density, Bands3, Excite, numMoreTools };
struct MoreSettings
{
    std::array<bool, numMoreTools> on {};
    double bassMost = 9, bassHz = 180, bassAllow = 3;           // dB, Hz, dB the lows may stand above the body of the voice
    double density = 0.4, densFrom = -38;
    std::array<double, 3> thr { -28, -28, -34 }; double ratio = 2.5, speed = 1, lo = 200, hi = 3500, up = 0;
    double excite = 0.3, excHz = 3500, excColour = 0.4;
};

// A shelf whose gain may change all the time. At 0 dB it is a wire.
struct LiveShelf
{
    Svf l, r; double m0 = 1, m1 = 0, m2 = 0; void clear() { l.clear(); r.clear(); m0 = 1; m1 = m2 = 0; }
    void set (bool high, double hz, double db, double fs)
    {
        const double A = std::pow (10.0, db / 40), t = std::tan (pi * std::min (hz, fs * 0.45) / fs), k = 1 / 0.7; for (auto* s : { &l, &r }) { s->g = high ? t * std::sqrt (A) : t / std::sqrt (A); s->k = k; }
        if (high) { m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; } else { m0 = 1; m1 = k * (A - 1); m2 = A * A - 1; }
    }
    void run (double& x, double& y) { l.run (x); r.run (y); x = m0 * x + m1 * l.bp + m2 * l.lo; y = m0 * y + m1 * r.bp + m2 * r.lo; }
};

class CloseBassFix                                              // lows that swell when you lean in, held back only while they swell
{
public:
    void prepare (double rate) { fs = rate; shelf.clear(); for (auto& f : lows) f.clear(); for (auto& f : bodyA) f.clear(); for (auto& f : bodyB) f.clear(); el = eb = 0; cut = 0; n = 0; }
    void process (double& l, double& r, const MoreSettings& s)
    {
        if (n % 16 == 0) { for (auto& f : lows) f.set (s.bassHz, 0.7, fs); for (auto& f : bodyA) f.set (std::max (300.0, s.bassHz * 1.5), 0.7, fs); for (auto& f : bodyB) f.set (3000, 0.7, fs); shelf.set (false, s.bassHz, -cut, fs); } ++n;
        const double a = lows[0].low (l), b = lows[1].low (r), c = bodyB[0].low (bodyA[0].high (l)), d = bodyB[1].low (bodyA[1].high (r)); el += (a * a + b * b - el) * glideFor (40, fs); eb += (c * c + d * d - eb) * glideFor (120, fs);
        const double L = 10 * std::log10 (el + 1e-12), B = 10 * std::log10 (eb + 1e-12), want = L < -60 ? 0 : std::clamp (L - B - s.bassAllow, 0.0, s.bassMost); cut += (want - cut) * glideFor (want > cut ? 40 : 160, fs); shelf.run (l, r);
    }
    double cut = 0;
private:
    double fs = 48000, el = 0, eb = 0; unsigned n = 0; LiveShelf shelf; std::array<Svf, 2> lows, bodyA, bodyB;
};

class DensityFix                                                // a squashed copy underneath: quiet detail comes up, loud words stay as they are
{
public:
    void prepare (double rate) { fs = rate; e = 0; g = 1; }
    void process (double& l, double& r, const MoreSettings& s)
    {
        const double p = std::max (l * l, r * r); e += (p - e) * glideFor (p > e ? 1.5 : 70, fs); const double L = 10 * std::log10 (2 * e + 1e-12), floor = clamp01 ((L + 72) / 12);      // near silence nothing is lifted
        const double to = 1 + 3 * s.density * floor * std::min (1.0, std::pow (10.0, (s.densFrom - L) / 20)); g += (to - g) * glideFor (4, fs); l *= g; r *= g;
    }
    double g = 1;
private:
    double fs = 48000, e = 0;
};

class ThreeBands                                                // one compressor each for lows, middle and highs
{
public:
    void prepare (double rate) { fs = rate; low.clear(); high.clear(); for (auto* a : { &lo, &hi, &ma, &mb }) for (auto& f : *a) f.clear(); e = {}; red = {}; up = 0; n = 0; }
    void process (double& l, double& r, const MoreSettings& s)
    {
        const double top = std::max (s.hi, s.lo * 1.5);
        if (n % 8 == 0) { for (size_t c = 0; c < 2; ++c) { lo[c].set (s.lo, 0.7, fs); hi[c].set (top, 0.7, fs); ma[c].set (s.lo, 0.7, fs); mb[c].set (top, 0.7, fs); } low.set (false, s.lo, red[1] - red[0], fs); high.set (true, top, red[1] - red[2], fs); } ++n;
        const double x[2] { l, r }; std::array<double, 3> p {}; for (size_t c = 0; c < 2; ++c) { const double a = lo[c].low (x[c]), b = mb[c].low (ma[c].high (x[c])), d = hi[c].high (x[c]); p[0] = std::max (p[0], a * a); p[1] = std::max (p[1], b * b); p[2] = std::max (p[2], d * d); }
        static constexpr double att[] { 20, 10, 4 }, rel[] { 220, 140, 90 }, smooth_[] { 12, 6, 3 };
        for (size_t b = 0; b < 3; ++b)
        {
            e[b] += (2 * p[b] - e[b]) * glideFor (smooth_[b], fs); const double over = 10 * std::log10 (e[b] + 1e-12) - s.thr[b], k = 6, slope = 1 - 1 / std::max (1.0, s.ratio); const double want = over <= -k / 2 ? 0 : over >= k / 2 ? over * slope : slope * (over + k / 2) * (over + k / 2) / (2 * k);
            red[b] += (want - red[b]) * glideFor ((want > red[b] ? att[b] : rel[b]) * s.speed, fs);
        }
        up += (s.up - up) * glideFor (15, fs); low.run (l, r); high.run (l, r); const double g = toGain (up - red[1]); l *= g; r *= g;
    }
    std::array<double, 3> red {};
private:
    double fs = 48000, up = 0; unsigned n = 0; std::array<double, 3> e {}; LiveShelf low, high; std::array<Svf, 2> lo, hi, ma, mb;
};

class Exciter                                                   // new overtones made from the top of the voice, added to the untouched original
{
public:
    static constexpr int taps = 129, delay = 32;
    void prepare (double rate) { fs = rate; up.fill ({}); down.fill ({}); for (auto* a : { &pre, &post, &post2 }) for (auto& f : *a) f.clear(); for (auto& p : plain) p.fill (0); at = 0; e = was = {}; amt = 0; }
    void process (double& l, double& r, const MoreSettings& s)
    {
        amt += (s.excite - amt) * glideFor (15, fs); double* ch[] { &l, &r }; double h[2]; for (size_t c = 0; c < 2; ++c) { pre[c].set (s.excHz, 0.7, fs); post[c].set (s.excHz * 1.3, 0.7, fs); post2[c].set (s.excHz * 1.3, 0.7, fs); h[c] = pre[c].high (*ch[c]); }
        for (size_t c = 0; c < 2; ++c)
        {
            const double p = 2 * h[c] * h[c]; e[c] += (p - e[c]) * glideFor (p > e[c] ? 1 : 25, fs); const double env = std::sqrt (e[c]), step = (env - was[c]) / 4;       // works the same on quiet and loud voices, and leaves hiss alone
            double o[4]; up[c].process (h[c], o); for (double& v : o) { was[c] += step; const double u = std::clamp (v / (was[c] + 0.001), -2.5, 2.5); v = was[c] * ((1 - s.excColour) * 1.6 * (std::tanh (2 * u) - 1.1 * u) + s.excColour * 1.2 * u * u); } was[c] = env;      // scaled and scaled back at the same moment, so a sudden shout does not throw it
            const double made = post2[c].high (post[c].high (down[c].process (o))), held = plain[c][at]; plain[c][at] = *ch[c]; *ch[c] = held + amt * made;
        }
        at = (at + 1) % delay;
    }
    double level() const { return std::sqrt (std::max (e[0], e[1])) * amt; }
private:
    double fs = 48000, amt = 0; std::array<double, 2> e {}, was {}; std::array<Up4<taps>, 2> up; std::array<Down4<taps>, 2> down; std::array<Svf, 2> pre, post, post2; std::array<std::array<double, delay>, 2> plain {}; size_t at = 0;
};
}
