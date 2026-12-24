#pragma once
// Whisper (own work): finds the resonances of the mouth every 5 ms (linear prediction) and blows noise through them instead of the note.
// Whispers have less bass than a voice, so it comes back about 5 dB airier.
#include "Blocks.h"
namespace voculator
{
class Breath
{
public:
    void prepare (double rate)
    {
        fs = rate; pre = std::exp (-2 * pi * 805 / fs); post = std::exp (-2 * pi * 1705 / fs); hop = (int) (0.005 * fs); size = (int) (0.024 * fs); order = std::clamp ((int) (fs / 1000) + 4, 20, most); const int fall = (int) (0.006 * fs); win.resize ((size_t) size);
        for (int i = 0; i < size; ++i) win[(size_t) i] = i < size - fall ? 0.5 - 0.5 * std::cos (pi * (i + 0.5) / (size - fall)) : 0.5 + 0.5 * std::cos (pi * (i + 0.5 - (size - fall)) / fall);       // leans on the newest sound, so words are not late
        double e = 0; for (double w : win) e += w * w; norm = 1 / e; past.assign ((size_t) size, 0.0); part.assign ((size_t) size, 0.0); reset();
    }
    void reset() { std::fill (past.begin(), past.end(), 0.0); at = count = 0; last = 0; gain = to = 0; k.fill (0); aim.fill (0); for (auto& s : side) s = {}; }
    void process (const double* x, double* l, double* r, int n)
    {
        const double glide = 1.0 / hop;
        for (int i = 0; i < n; ++i)
        {
            past[(size_t) at] = x[i] - pre * last; last = x[i]; at = at + 1 == size ? 0 : at + 1; if (++count == hop) { count = 0; frame(); for (int q = 0; q < order; ++q) step[(size_t) q] = (aim[(size_t) q] - k[(size_t) q]) * glide; rise = (to - gain) * glide; }
            for (int q = 0; q < order; ++q) k[(size_t) q] += step[(size_t) q]; gain += rise; l[i] = blow (side[0]); r[i] = blow (side[1]);
        }
    }
private:
    static constexpr int most = 100; struct Side { std::array<double, most + 1> b {}; double y = 0; };
    double blow (Side& s) { double f = gain * 3.26 * rnd.bi(); for (int q = order - 1; q >= 0; --q) { const double c = k[(size_t) q]; f -= c * s.b[(size_t) q]; s.b[(size_t) q + 1] = s.b[(size_t) q] + c * f; } s.b[0] = f; return s.y = f + post * s.y; }        // a lattice stays stable while it moves
    void frame()
    {
        for (int i = 0; i < size; ++i) { int j = at + i; if (j >= size) j -= size; part[(size_t) i] = win[(size_t) i] * past[(size_t) j]; }
        double c[most + 1], a[most + 1] { 1 }; for (int q = 0; q <= order; ++q) { double s = 0; for (int i = q; i < size; ++i) s += part[(size_t) i] * part[(size_t) (i - q)]; c[q] = s * std::exp (-0.5 * std::pow (2 * pi * 40.0 * q / fs, 2)); } double e = c[0] * 1.0001 + 1e-12;
        for (int q = 1; q <= order; ++q) { double s = c[q]; for (int i = 1; i < q; ++i) s += a[i] * c[q - i]; const double v = std::clamp (-s / e, -0.9995, 0.9995); aim[(size_t) q - 1] = v; double old[most + 1]; std::copy (a, a + q, old); for (int i = 1; i < q; ++i) a[i] = old[i] + v * old[q - i]; a[q] = v; e *= 1 - v * v; }
        to = std::sqrt (e * norm);
    }
    double fs = 48000, pre = 0.9, post = 0.8, last = 0, gain = 0, to = 0, rise = 0, norm = 1; int hop = 240, size = 1152, order = 52, at = 0, count = 0; std::vector<double> win, past, part; std::array<double, most> k {}, aim {}, step {}; std::array<Side, 2> side; Noise rnd;
};
}
