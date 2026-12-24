#pragma once
// The Clean section: repairs clipped peaks, mouth clicks, hum, pops, noise, room echo, breaths, harsh s sounds and gaps,
// then rides the level. Every tool is off until switched on. Plain C++, no JUCE.
// The noise remover for changing noise is RNNoise (BSD licence, in ThirdParty/rnnoise). The rest was written for this project.
#include "Pitch.h"
#include <atomic>
#include <mutex>
extern "C" {
#define rnnoise_create voc_rn_rnnoise_create
#define rnnoise_destroy voc_rn_rnnoise_destroy
#define rnnoise_process_frame voc_rn_rnnoise_process_frame
#define rnnoise_init voc_rn_rnnoise_init
#define rnnoise_get_size voc_rn_rnnoise_get_size
#include "rnnoise/rnnoise.h"
}

namespace voculator
{
enum CleanTool { Unclip, Unclick, Hum, Pops, Voices, Spectral, Breaths, Ess, Gate, Ride, numCleanTools };
struct CleanSettings
{
    bool clip = false, click = false, hum = false, pop = false, ai = false, print = false, room = false, breath = false, ess = false, gate = false, ride = false;
    double clipAmt = 1, clickAmt = 0.5, humHz = 60, humDepth = 1, popAmt = 0.6, aiAmt = 0.8, printDb = 12, roomAmt = 0.5, roomLen = 0.5, breathDb = -12, essDb = 6, essHz = 5500, essThr = -14;
    double gateThr = -45, gateRange = 10, gateHold = 120, gateRel = 180, rideTo = -20, rideRange = 6, rideSpeed = 1.5;
    bool on (int t) const { switch (t) { case Unclip: return clip; case Unclick: return click; case Hum: return hum; case Pops: return pop; case Voices: return ai; case Spectral: return print || room; case Breaths: return breath; case Ess: return ess; case Gate: return gate; case Ride: return ride; default: return false; } }
};

struct Ring                                                     // stereo memory, counted from the first sample
{
    std::vector<double> l, r; size_t mask = 0; int64_t n = 0;
    void prepare (double samples) { size_t s = 64; while ((double) s < samples + chunk + 8) s *= 2; l.assign (s, 0.0); r.assign (s, 0.0); mask = s - 1; n = 0; }
    void clear() { std::fill (l.begin(), l.end(), 0.0); std::fill (r.begin(), r.end(), 0.0); n = 0; }
    void write (double x, double y) { l[(size_t) n & mask] = x; r[(size_t) n & mask] = y; ++n; }
    double& at (int c, int64_t i) { return (c ? r : l)[(size_t) i & mask]; }       // i before 0 reads silence until it wraps
};
inline double dbOfPower (double p) { return 10 * std::log10 (p + 1e-12); }

// ---------------------------------------------------------------- clipped peaks
// A flat top that is entered or left steeply was cut off. Redraws the missing curve from the slopes on both sides.
class ClipFix
{
public:
    void prepare (double rate) { fs = rate; longest = (int) (0.005 * fs); lag = longest + 8; mem.prepare (lag * 2); restart(); }
    void restart() { mem.clear(); run[0] = run[1] = 0; shelf = {}; wait = {}; std::memset (tallest, 0, sizeof tallest); fade = std::exp (-1 / (2 * fs)); fixed = 0; }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double amount)
    {
        for (int i = 0; i < n; ++i)
        {
            mem.write (l[i], r[i]); for (int c = 0; c < 2; ++c) look (c, amount); l[i] = mem.at (0, mem.n - 1 - lag); r[i] = mem.at (1, mem.n - 1 - lag);
        }
    }
    int fixed = 0;
private:
    void look (int c, double amount)
    {
        const int64_t i = mem.n - 1; if (i < 8) return; auto x = [&] (int64_t k) { return mem.at (c, k); }; auto& len = run[(size_t) c]; auto& most = tallest[(size_t) c][x (i) > 0]; most = std::max (std::abs (x (i)), most * fade);
        // len counts samples up to i-1 that sit within half a percent of each other
        if (len > 0 && std::abs (x (i) - top[c]) <= 0.0015 * std::abs (top[c])) { ++len; return; }
        if (len >= 3 && len <= longest && std::abs (top[c]) > 0.03 && std::abs (top[c]) > 0.97 * tallest[(size_t) c][top[c] > 0])
        {
            const int64_t b = i, a = i - len - 1; const double T = std::abs (top[c]), in = (x (a) - x (a - 1)) * (top[c] > 0 ? 1 : -1), out = (x (b) - x (b - 1)) * (top[c] > 0 ? 1 : -1);
            if (std::max (in, std::abs (x (a + 1)) - std::abs (x (a))) > 0.01 * T || -out > 0.01 * T) { auto& known = shelf[(size_t) c]; for (double k : known) if (std::abs (T - k) < 0.03 * T) { wait[(size_t) c] = { a, b }; break; } known = { T, known[0], known[1] }; }       // cut-off peaks all stop at the same height; a natural flat spot does not
        }
        // two more samples are needed for the slope on the way out
        auto& w = wait[(size_t) c]; if (w.b > 0 && i >= w.b + 2)
        {
            const double p0 = x (w.a), p1 = x (w.b), h = (double) (w.b - w.a), m0 = h * (3 * p0 - 4 * x (w.a - 1) + x (w.a - 2)) / 2, m1 = -h * (3 * p1 - 4 * x (w.b + 1) + x (w.b + 2)) / 2;
            for (int64_t k = w.a + 1; k < w.b; ++k) { const double t = (double) (k - w.a) / h, t2 = t * t, t3 = t2 * t; double y = (2 * t3 - 3 * t2 + 1) * p0 + (t3 - 2 * t2 + t) * m0 + (3 * t2 - 2 * t3) * p1 + (t3 - t2) * m1; const double was = x (k); y = std::clamp (y, -3 * std::abs (was), 3 * std::abs (was)); if (std::abs (y) > std::abs (was) && y * was > 0) mem.at (c, k) = lerp (was, y, amount); } ++fixed; w = {};
        }
        top[c] = x (i); len = 1;
    }
    struct Gap { int64_t a = 0, b = 0; };
    double fs = 48000, top[2] {}; int longest = 240, lag = 248; std::array<int, 2> run {}; std::array<Gap, 2> wait {}; std::array<std::array<double, 3>, 2> shelf {}; double tallest[2][2] {}, fade = 1; Ring mem;
};

// ---------------------------------------------------------------- mouth clicks underneath words
// Predicts each sample from the ones before it; what is left over is a row of short pulses, one per cycle of the voice. A spike that
// the cycles before and after do not have is a click. Only those few milliseconds are redrawn, from the sound on both sides.
// It acts only where the voice repeats clearly, so t, k and p and the uneven pulses of a creaky voice are left alone.
class WordClickFix
{
public:
    void prepare (double rate)
    {
        fs = rate; step = std::max (4, (int) std::lround (0.00025 * fs)); hop = 16 * step; half = (int) (0.012 * fs); order = std::clamp ((int) (fs / 1500) + 2, 24, most); lag = half + 2 * hop + (int) (0.0175 * fs); win.resize ((size_t) (2 * half)); for (int i = 0; i < 2 * half; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos (pi * (i + 0.5) / half);
        thin = std::max (1, (int) std::lround (fs / 12000)); longest = (int) (0.0164 * fs); part.assign ((size_t) (2 * half), 0.0); widest = (int) (0.0052 * fs) + 2; band.assign ((size_t) (widest * (most + 1)), 0.0); want.assign ((size_t) widest, 0.0); edge = std::max (most + 1, (int) (0.0016 * fs)); guess.assign ((size_t) (widest + 2 * edge), 0.0); { const int B = (int) (0.0003 * fs); bell.assign ((size_t) (2 * B + 1), 0.0); double sum = 0; for (int i = 0; i <= 2 * B; ++i) sum += bell[(size_t) i] = 0.5 - 0.5 * std::cos (2 * pi * (i + 1) / (2 * B + 2)); for (auto& b : bell) b /= sum; fixH.assign ((size_t) (widest + 2 * B + 2), 0.0); } few.assign ((size_t) ((longest * 2 + (int) (0.02 * fs)) / thin + 4), 0.0); restart();
    }
    void restart() { spikes.fill (0); tops.fill (0); topAt = 0; topSum = 0; hp.set (2500, 0.7, fs); hp.clear(); done = 0; count = 0; last = 0; fixed = 0; }
    int latency() const { return lag; }
    // Call after each sample is written. repaired (from, to) is told about each repair.
    template <typename F> void look (Ring& m, double amount, F&& repaired) { { const int64_t k = (m.n - 1) / step; if (k != topAt) { tops[(size_t) (topAt & 1023)] = topSum / step + 1e-14; topAt = k; topSum = 0; } const double y = hp.high (mono (m, m.n - 1)); topSum += y * y; } if (++count < hop) return; count = 0; pulses (m); search (m, amount, repaired); }
    int fixed = 0;
private:
    Svf hp; std::array<double, 1024> tops {}; int64_t topAt = 0; double topSum = 0;       // the plain highs, for the tail of a click
    // What prediction cannot explain, as energy per quarter of a millisecond
    void pulses (Ring& m)
    {
        const int64_t mid = m.n - half, from = mid - half; if (from < 0) return; for (int i = 0; i < 2 * half; ++i) part[(size_t) i] = win[(size_t) i] * mono (m, from + i); predict();
        const int64_t a = mid - hop / 2, first = a / step; if (done == 0) done = first; for (int64_t s = done; s < (mid + hop / 2) / step; ++s) { double e = 0; for (int i = 0; i < step; ++i) { const int64_t k = s * step + i; double y = mono (m, k); for (int q = 1; q <= order; ++q) y += lpc[(size_t) q] * mono (m, k - q); e += y * y; } spikes[(size_t) (s & 1023)] = e / step + 1e-14; } done = std::max (done, (mid + hop / 2) / step);
    }
    void predict()
    {
        double c[most + 1]; for (int q = 0; q <= order; ++q) { double s = 0; for (int i = q; i < 2 * half; ++i) s += part[(size_t) i] * part[(size_t) (i - q)]; c[q] = s; } double e = c[0] * 1.00001 + 1e-9; lpc.fill (0); lpc[0] = 1;
        for (int q = 1; q <= order; ++q) { double k = c[q]; for (int i = 1; i < q; ++i) k += lpc[(size_t) i] * c[q - i]; k = -k / e; auto old = lpc; for (int i = 1; i < q; ++i) lpc[(size_t) i] = old[(size_t) i] + k * old[(size_t) (q - i)]; lpc[(size_t) q] = k; e *= 1 - k * k; if (e <= 0) break; }
    }
    template <typename F> void search (Ring& m, double amount, F& repaired)
    {
        const double limit = std::pow (10.0, lerp (1.2, 0.7, amount)); const int per = (int) std::lround (0.001 * fs / step), ahead = longest / step + 4; auto e = [&] (int64_t s) { return spikes[(size_t) (s & 1023)]; }; const int64_t end = done - ahead;
        for (int64_t s = std::max (last, end - 16); s < end; ++s)
        {
            if (s < 3 * ahead) continue; last = s + 1; const double here = e (s); if (here < e (s - 1) || here < e (s + 1)) continue;
            double before = 0, after = 0; for (int d = 2 * per; d <= 4 * per; ++d) { before = std::max (before, e (s - d)); after = std::max (after, e (s + d)); } if (here < limit * 0.6 * std::min (before, after) || here < 1e-11) continue;
            double T = 0; if (cycle (m, s * step + step / 2, T) < 0.6 || ! goingOn (m, s * step + step / 2)) continue; const double t = T / step; auto around = [&] (double c) { double p = 0; for (auto k = (int64_t) std::floor ((double) s + c - 1.6); k <= (int64_t) std::ceil ((double) s + c + 1.6); ++k) p = std::max (p, e (k)); return p; };
            const double usual = std::max ({ around (-t), around (t), around (-2 * t) }); if (here < limit * usual) continue;
            auto odd = [&] (int64_t k) { return (e (k) > 2.5 * quiet (k, t) && e (k) > here * 0.0005) || ringing (k, t) > 1.4; }; int64_t a = s, b = s; for (int d = 1; d <= per; ++d) if (odd (s - d)) a = s - d; for (int d = 1; d <= 4 * per; ++d) if (odd (s + d)) b = s + d; else if (d - (b - s) > 1) break; if (b - s > 4 * per - 1) continue;      // it goes on: not a click
            const int64_t from = a * step - step, to = (b + 2) * step; parts = 0; for (int64_t k = a - 1; k <= b + 1 && parts < (int) worth.size(); ++k) worth[(size_t) parts++] = k < a || k > b ? 0.5 : std::clamp (std::log10 (std::max (e (k) / quiet (k, t), ringing (k, t))) / 0.4, 0.0, 1.0);      // the voice's own pulses inside the stretch stay as they are
            for (int c = 0; c < 2; ++c) redraw (m, c, from, (int) (to - from), T); ++fixed; repaired (from, to); for (int64_t k = a - 1; k <= b + 1; ++k) spikes[(size_t) (k & 1023)] = std::min (e (k), quiet (k, t)); last = b + 2; s = b + 1;
        }
    }
    double ringing (int64_t k, double t) const { auto e = [&] (double c) { const auto q = (int64_t) std::lround ((double) k + c); return std::max ({ tops[(size_t) ((q - 1) & 1023)], tops[(size_t) (q & 1023)], tops[(size_t) ((q + 1) & 1023)] }); }; return tops[(size_t) (k & 1023)] / std::max (e (-t), e (t)); }
    double quiet (int64_t k, double t) const { auto e = [&] (double c) { const auto q = (int64_t) std::lround ((double) k + c); return std::max ({ spikes[(size_t) ((q - 1) & 1023)], spikes[(size_t) (q & 1023)], spikes[(size_t) ((q + 1) & 1023)] }); }; return std::max (e (-t), e (t)); }
    // The voice carries on both before and after: the last pulse of a phrase also stands alone, with only its resonance after it
    bool goingOn (Ring& m, int64_t at) const { const int skip = (int) (0.003 * fs), w = (int) (0.010 * fs); double a = 1e-12, b = 1e-12; for (int i = skip; i < skip + w; ++i) { const double x = mono (m, at - i), y = mono (m, at + i); a += x * x; b += y * y; } return std::max (a, b) < 16 * std::min (a, b); }
    // The length of the voice's cycle around a moment, and how well it repeats, 0 to 1
    double cycle (Ring& m, int64_t at, double& T)
    {
        const int w = (int) (0.018 * fs) / thin, lo = (int) (0.0019 * fs) / thin, hi = longest / thin, total = std::min ((int) few.size(), w + hi); const int64_t from = at - (int64_t) total * thin / 2 - thin / 2; double low = 0; for (int i = 0; i < total; ++i) { double s = 0; for (int k = 0; k < thin; ++k) s += mono (m, from + (int64_t) i * thin + k); low += (s / thin - low) * 0.6; few[(size_t) i] = low; }
        double best = 0; int L = 0; double c0 = 0, c1 = 0; auto alike = [&] (int g) { double ab = 0, aa = 1e-12, bb = 1e-12; const int off = (hi - g) / 2; for (int i = 0; i < w; ++i) { const double x = few[(size_t) (off + i)], y = few[(size_t) (off + i + g)]; ab += x * y; aa += x * x; bb += y * y; } return ab / std::sqrt (aa * bb); }; bool up = false;
        for (int g = lo; g < hi; ++g) { const double c = alike (g); if (up && c1 > c && c1 > best + 0.04 && c1 > 0.4) { best = c1; const double den = c0 - 2 * c1 + c; L = g - 1; T = (L + (std::abs (den) > 1e-12 ? 0.5 * (c0 - c) / den : 0)) * thin; } up = c > c1; c0 = c1; c1 = c; } return best;
    }
    // The missing stretch: the same moment in the cycles before and after, plus the difference that fits best on both sides (least squares, Janssen's method)
    void redraw (Ring& m, int c, int64_t from, int n, double T)
    {
        n = std::min (n, widest); const int L = (int) (0.004 * fs); int shift[2] {}; double share[2] {};
        for (int side = 0; side < 2; ++side)
        {
            const int dir = side ? 1 : -1; double top_ = 0.3, gain = 0; auto match = [&] (int g, int skip, double& use) { double ab = 0, aa = 1e-15, bb = 1e-15; for (int i = -L; i < n + L; i += skip) { if (i >= 0 && i < n) continue; const double x = m.at (c, from + i), y = m.at (c, from + i + dir * g); ab += x * y; aa += x * x; bb += y * y; } use = ab / bb; return ab / std::sqrt (aa * bb); };
            const int wide = (int) (0.05 * T) + 2; for (int g = (int) T - wide; g <= (int) T + wide + 1; ++g) { double u; if (const double q = match (g, 3, u); q > top_) { top_ = q; gain = u; shift[side] = dir * g; } } share[side] = shift[side] == 0 ? 0 : std::pow (top_, 8) * std::clamp (gain, 0.0, 1.3); if (shift[side] != 0) weight[side] = std::pow (top_, 8); else weight[side] = 0;
        }
        const double all = weight[0] + weight[1]; auto model = [&] (int64_t k) { double y = 0; if (all > 0) for (int side = 0; side < 2; ++side) if (shift[side] != 0) y += share[side] / all * m.at (c, k + shift[side]); return y; }; for (int i = -edge; i < n + edge; ++i) guess[(size_t) (i + edge)] = model (from + i); auto off = [&] (int64_t k) { return m.at (c, k) - guess[(size_t) (k - from + edge)]; };
        const int64_t mid = from + n / 2, a = mid - half; for (int i = 0; i < 2 * half; ++i) { const int64_t k = a + i; double v = m.at (c, k); if (k >= from && k < from + n) v = lerp (m.at (c, from - 1), m.at (c, from + n), (double) (k - from + 1) / (n + 1)); part[(size_t) i] = win[(size_t) i] * v; } predict();
        double b[most + 1]; for (int d = 0; d <= order; ++d) { b[d] = 0; for (int q = 0; q + d <= order; ++q) b[d] += lpc[(size_t) q] * lpc[(size_t) (q + d)]; } b[0] *= 1 + 1e-9; const int P = order, W = P + 1;
        for (int i = 0; i < n; ++i) { double s = 0; for (int d = -P; d <= P; ++d) { const int k = i + d; if (k < 0 || k >= n) s -= b[std::abs (d)] * off (from + k); } want[(size_t) i] = s; }
        for (int i = 0; i < n; ++i) for (int j = std::max (0, i - P); j <= i; ++j) { double s = b[i - j]; for (int k = std::max ({ 0, i - P, j - P }); k < j; ++k) s -= band[(size_t) (i * W + i - k)] * band[(size_t) (j * W + j - k)]; band[(size_t) (i * W + i - j)] = i == j ? std::sqrt (std::max (s, 1e-12)) : s / band[(size_t) (j * W)]; }
        for (int i = 0; i < n; ++i) { double s = want[(size_t) i]; for (int k = std::max (0, i - P); k < i; ++k) s -= band[(size_t) (i * W + i - k)] * want[(size_t) k]; want[(size_t) i] = s / band[(size_t) (i * W)]; }
        for (int i = n - 1; i >= 0; --i) { double s = want[(size_t) i]; for (int k = i + 1; k <= std::min (n - 1, i + P); ++k) s -= band[(size_t) (k * W + k - i)] * want[(size_t) k]; want[(size_t) i] = s / band[(size_t) (i * W)]; }
        // How far the guess was from the sound just outside the gap says how far to trust it inside: moment by moment.
        // A click has little in the lows and the voice has most of itself there, so only the highs are corrected.
        const int B = (int) bell.size() / 2; for (int i = 0; i < n; ++i) want[(size_t) i] += guess[(size_t) (i + edge)] - m.at (c, from + i); double eH = 0; int out = 0;
        for (int i = -edge + B; i < n + edge - B; i += 2) { if (i >= -B && i < n + B) continue; double low = 0; for (int k = -B; k <= B; ++k) low += bell[(size_t) (k + B)] * off (from + i + k); const double high = off (from + i) - low; eH += high * high; ++out; }
        for (int i = -B; i < n + B; ++i) { double low = 0; for (int k = std::max (0, i - B); k <= std::min (n - 1, i + B); ++k) low += bell[(size_t) (k - i + B)] * want[(size_t) k]; const double all_ = i >= 0 && i < n ? want[(size_t) i] : 0; fixH[(size_t) (i + B)] = all_ - low; }
        const double expected = 0.7 * eH / std::max (1, out); const int R = std::max (1, step / 2); for (int i = -B; i < n + B; ++i) { double e = 0; for (int k = std::max (-B, i - R); k <= std::min (n + B - 1, i + R); ++k) e += fixH[(size_t) (k + B)] * fixH[(size_t) (k + B)]; e /= 2 * R + 1; m.at (c, from + i) += fixH[(size_t) (i + B)] * std::max (0.0, 1 - expected / (e + 1e-18)) * [&] { const double q = std::clamp ((i + 0.5) / step - 0.5, 0.0, parts - 1.0); const auto z = (size_t) q; return lerp (worth[z], worth[std::min (z + 1, (size_t) parts - 1)], q - (double) z); }(); }
    }
    static double mono (Ring& m, int64_t k) { return k < 0 ? 0 : 0.5 * (m.at (0, k) + m.at (1, k)); }
    static constexpr int most = 48; double fs = 48000; int step = 12, hop = 192, half = 576, order = 34, lag = 1800, thin = 4, longest = 787, widest = 156, edge = 76, count = 0; int64_t done = 0, last = 0; std::array<double, 1024> spikes {}; std::array<double, most + 1> lpc {}; std::vector<double> win, part, band, want, few, guess, bell, fixH; double weight[2] {}; std::array<double, 64> worth {}; int parts = 1;
};

// ---------------------------------------------------------------- mouth clicks
// A spike in the highs that is louder than everything 2.5 to 25 ms on BOTH sides, and quieter than the voice's own consonants.
// The vocal cords' own spikes repeat within 16 ms, so they always have a neighbour as loud and are left alone.
class ClickFix
{
public:
    void prepare (double rate) { fs = rate; step = std::max (8, (int) (0.0005 * fs)); words.prepare (fs); lag = std::max (words.latency(), step * (reach + 2) + (int) (0.0006 * fs)); mem.prepare (lag + 8); high.prepare (lag + 8); half = (int) (0.0006 * fs); bell.assign ((size_t) (2 * half + 1), 0.0); double t = 0; for (int i = 0; i <= 2 * half; ++i) t += bell[(size_t) i] = 0.5 - 0.5 * std::cos (2 * pi * (i + 1) / (2 * half + 2)); for (auto& b : bell) b /= t; restart(); }
    void restart() { mem.clear(); high.clear(); env.fill (0); lows.fill (0); lowSum = 0; gain.fill (1); sum = 0; count = 0; frame = 0; ref = 0; fixed = 0; words.restart(); }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double amount)
    {
        const double limit = std::pow (10.0, lerp (1.4, 0.35, amount));          // power: 14 dB above its surroundings down to 3.5
        for (int i = 0; i < n; ++i)
        {
            mem.write (l[i], r[i]); double a = 0, b = 0; if (mem.n > 2 * half) { a = mem.at (0, mem.n - 1 - half); b = mem.at (1, mem.n - 1 - half); for (int k = 0; k <= 2 * half; ++k) { a -= bell[(size_t) k] * mem.at (0, mem.n - 1 - k); b -= bell[(size_t) k] * mem.at (1, mem.n - 1 - k); } } high.write (a, b); sum += a * a + b * b; if (mem.n > half) { const double u = mem.at (0, mem.n - 1 - half) - a, v = mem.at (1, mem.n - 1 - half) - b; lowSum += u * u + v * v; }      // highs with no shift in time but a fixed wait
            if (++count == step)
            {
                count = 0; env[(size_t) (frame & 255)] = sum / step; lows[(size_t) (frame & 255)] = lowSum / step; sum = lowSum = 0; ref = std::max (env[(size_t) (frame & 255)], ref * std::exp (-step / (1.0 * fs))); const int64_t k = frame - reach; double before = 1e-11, after = 1e-11; auto e = [&] (int64_t q) { return q < 0 ? 0.0 : env[(size_t) (q & 255)]; };
                for (int d = near; d <= reach; ++d) { before = std::max (before, e (k - d)); after = std::max (after, e (k + d)); }
                const double around = std::max (before, after), here = e (k); bool click = here > around * limit && here < ref * 0.4; if (click) { double rings = 0, still = 1e9; for (int d = 3; d < 9; ++d) rings += lows[(size_t) ((k + d) & 255)] / 6; for (int d = 3; d <= reach && k - d >= 0; ++d) still = std::min (still, lows[(size_t) ((k - d) & 255)]); click = rings - 3 * still < 0.05 * here; }       // a single pulse of a creaky voice rings in the lows, a click does not
                gain[(size_t) (k & 255)] = click ? std::sqrt (around / here) : 1; if (click) ++fixed; ++frame;
            }
            words.look (mem, amount, [&] (int64_t from, int64_t to) { ++fixed; for (int64_t q = (from + half) / step - 1; q <= (to + half) / step + 1; ++q) gain[(size_t) (q & 255)] = 1; });      // already redrawn, so not turned down as well
            // Gain for the sample leaving now, sliding between frames; a click also covers the frame on each side of it
            const int64_t at = mem.n - 1 - lag; if (at < 0) { l[i] = r[i] = 0; continue; } const double p = (double) (at + half) / step - 0.5, fl = std::floor (p); const auto k = (int64_t) fl; auto g = [&] (int64_t q) { return q < 1 ? 1.0 : std::min ({ gain[(size_t) ((q - 1) & 255)], gain[(size_t) (q & 255)], gain[(size_t) ((q + 1) & 255)] }); };
            const double cut = 1 - lerp (g (k), g (k + 1), p - fl); l[i] = mem.at (0, at) - cut * high.at (0, at + half); r[i] = mem.at (1, at) - cut * high.at (1, at + half);
        }
    }
    int fixed = 0;
private:
    std::vector<double> bell; int half = 28;
    static constexpr int near = 6, reach = 50; double fs = 48000, sum = 0, ref = 0; int step = 24, lag = 1200, count = 0; int64_t frame = 0; std::array<double, 256> env {}, gain {}, lows {}; double lowSum = 0; Ring mem, high; WordClickFix words;
};

// ---------------------------------------------------------------- mains hum: narrow notches at 50 or 60 Hz and its overtones
class HumFix
{
public:
    void prepare (double rate) { fs = rate; hz = 0; } void restart() { hz = 0; }
    void process (double* l, double* r, int n, double base, double depth)
    {
        if (base != hz) { hz = base; for (int h = 0; h < tones; ++h) for (auto& c : f[(size_t) h]) { c.clear(); c.set (base * (h + 1), 12.0 * (h + 1), fs); } }        // 4 to 5 Hz wide each
        for (int i = 0; i < n; ++i) for (int h = 0; h < tones; ++h) { l[i] -= depth * f[(size_t) h][0].band (l[i]); r[i] -= depth * f[(size_t) h][1].band (r[i]); }
    }
private:
    static constexpr int tones = 10; double fs = 48000, hz = 0; std::array<std::array<Svf, 2>, tones> f;
};

// ---------------------------------------------------------------- pops: p and b sounds that hit the microphone
class PopFix
{
public:
    void prepare (double rate) { fs = rate; lag = (int) (0.008 * fs); mem.prepare (lag + 8); thin.prepare (lag + 8); restart(); }
    void restart() { mem.clear(); thin.clear(); for (auto& b : f) { b.set (130, 0.7, fs); b.clear(); } e = mid = 0; usual = -60; g = 1; down = 0; }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double amount)
    {
        for (int i = 0; i < n; ++i)
        {
            f[0].run (l[i]); f[1].run (r[i]); const double a = f[0].lo, b = f[1].lo; mem.write (l[i], r[i]); thin.write (f[0].hi, f[1].hi); const double p = std::max (a * a, b * b); e += (p - e) * glideFor (p > e ? 4 : 25, fs); const double mx = std::max (std::abs (f[0].hi), std::abs (f[1].hi)), q = mx * mx; mid += (q - mid) * glideFor (q > mid ? 4 : 25, fs); const double d = dbOfPower (e), over = std::min (d - usual - lerp (10.0, 3.0, amount), d - dbOfPower (mid) - lerp (6.0, 0.0, amount));      // unusually deep, and deeper than the voice above it
            if (d > -60 && over <= 0) { if (d > usual) usual += (d - usual) * glideFor (60, fs); else usual -= 2 / fs; } const double to = over > 0 && usual > -59 ? toGain (-std::min (over * 3, 30.0)) : 1; g += (to - g) * glideFor (to < g ? 2.5 : 40, fs); down = g;
            const int64_t at = mem.n - 1 - lag; l[i] = lerp (thin.at (0, at), mem.at (0, at), g); r[i] = lerp (thin.at (1, at), mem.at (1, at), g);
        }
    }
    double down = 1;
private:
    double fs = 48000, e = 0, mid = 0, usual = -60, g = 1; int lag = 384; std::array<Svf, 2> f; Ring mem, thin;
};

// A second look at what RNNoise did, using its own opinion on whether someone is speaking. In a pause it takes down what
// slipped through; where the voice stands well clear of the noise it puts the original back, so consonants and air are not dulled.
class VoiceGuard
{
public:
    void prepare (double rate)
    {
        fs = rate; N = 512; while (N < 0.0205 * fs) N *= 2; hop = N / 4; bins = N / 2 + 1; fft.prepare (N); dry.prepare (N * 2); wet.prepare (N * 2); out.prepare (N * 2); win.resize ((size_t) N); for (int i = 0; i < N; ++i) win[(size_t) i] = std::sqrt (0.5 - 0.5 * std::cos (2 * pi * i / N)); scale = 0.5 / N;
        for (auto* v : { &dr, &di, &wr, &wi }) v->assign ((size_t) N, 0.0); for (auto* v : { &nd, &nw, &back, &cut }) v->assign ((size_t) bins, 0.0); sumD.assign ((size_t) bins + 1, 0.0); sumW = sumD; restart();
    }
    void restart() { dry.clear(); wet.clear(); out.clear(); for (auto* v : { &nd, &nw, &back }) std::fill (v->begin(), v->end(), 0.0); std::fill (cut.begin(), cut.end(), 1.0); count = known = lasts = 0; loud = hush = 0; }
    int latency() const { return N; }
    // voice (from, to): how sure it is of speech between two samples, counted from the first one given
    template <typename V> void push (double x, double y, double& a, double& b, V&& voice)
    {
        dry.write (x, y); wet.write (a, b); if (++count == hop) { count = 0; frame (voice (dry.n - N * 5 / 8, dry.n - N * 3 / 8)); }
        const int64_t at = dry.n - 1 - N; if (at < 0) { a = b = 0; return; } a = out.at (0, at); b = out.at (1, at); out.at (0, at) = out.at (1, at) = 0;
    }
private:
    void frame (double v)
    {
        const int64_t from = dry.n - N; for (int i = 0; i < N; ++i) { const double w = from + i < 0 ? 0 : win[(size_t) i]; const auto k = (size_t) i; dr[k] = w * dry.at (0, from + i); di[k] = w * dry.at (1, from + i); wr[k] = w * wet.at (0, from + i); wi[k] = w * wet.at (1, from + i); } fft.run (dr.data(), di.data()); fft.run (wr.data(), wi.data());
        for (int k = 0; k < bins; ++k) { const auto a = (size_t) k, m = (size_t) ((N - k) & (N - 1)); sumD[a + 1] = sumD[a] + dr[a] * dr[a] + di[a] * di[a] + dr[m] * dr[m] + di[m] * di[m]; sumW[a + 1] = sumW[a] + wr[a] * wr[a] + wi[a] * wi[a] + wr[m] * wr[m] + wi[m] * wi[m]; }
        // A sudden lift of the highs against the noise is a consonant, which RNNoise does not count as speech. One that goes on is noise after all.
        auto risen = [&] (double lo, double hi) { double s = 0; int m = 0; const int a = std::max (1, (int) (lo * N / fs)), b = std::min (bins, (int) (hi * N / fs)), step = std::max (1, (b - a) / 24); for (int k = a; k + step <= b; k += step) { s += 10 * std::log10 (((sumD[(size_t) (k + step)] - sumD[(size_t) k]) / step + 1e-18) / std::max (nd[(size_t) (k + step / 2)], 1e-18)); ++m; } return s / std::max (1, m); };
        const double lift = known > 6 ? risen (3000, 14000) : 0, under = known > 6 ? risen (150, 1800) : 0;      // when the lows swell just as much, it is the noise getting louder
        const double hiss = smooth ((lift - 4) / 5) * smooth ((lift - under + 5) / 4); lasts = hiss > 0.3 && v < 0.15 ? lasts + 1 : 0; const double soft = lasts * hop > 0.35 * fs ? 0 : hiss; const bool quiet = v < 0.15; if (quiet) ++known; auto rate = [&] (double seconds) { return 1 - std::exp (-hop / (seconds * fs)); };
        // In a recording that is nearly clean the pauses need no more than RNNoise gave them, and fading words would suffer
        const double all = sumD[(size_t) bins]; if (v > 0.6) loud += (all - loud) * (loud <= 0 ? 1 : rate (0.8)); if (quiet && soft < 0.3) hush += (all - hush) * (hush <= 0 ? 1 : all < hush ? rate (0.1) : rate (3)); const double apart = loud > 0 && hush > 0 ? 10 * std::log10 (loud / hush) : 20, dirty = smooth ((38 - apart) / 12), floor = lerp (1, deepest, dirty);
        const double up = rate (lerp (1, 0.15, dirty)), doubt = rate (lerp (1, 0.5, dirty)), down = rate (0.6), said = smooth ((v - 0.1) / 0.4);
        for (int k = 0; k < bins; ++k)
        {
            const double high = soft * smooth ((k * fs / N - 1800) / 1500), sure = std::max (said, high); const bool pause = quiet && high < 0.3;      // consonants live up high, and only that part is spared
            const auto q = (size_t) k; const int w = std::max (2, k / 12), a = std::max (0, k - w), b = std::min (bins - 1, k + w); const double D = (sumD[(size_t) b + 1] - sumD[(size_t) a]) / (b - a + 1) + 1e-18, W = (sumW[(size_t) b + 1] - sumW[(size_t) a]) / (b - a + 1) + 1e-18;
            auto follow = [&] (double& n, double p) { if (n <= 0) { if (pause) n = p; return; } if (pause) n += (p - n) * (p < n ? down : p > 10 * n ? doubt : up); else if (p < n) n += (p - n) * down; };
            const double overD = nd[q] > 0 ? 10 * std::log10 (D / nd[q]) : 0, overW = nw[q] > 0 ? 10 * std::log10 (W / nw[q]) : 0; follow (nd[q], D); follow (nw[q], W);
            const double keep = known > 6 ? smooth ((overD - 6 - 8 * dirty * (1 - sure)) / 6) : 0, low = lerp (lerp (floor, 1, smooth ((overW - 7) / 6)), 1, sure); back[q] += (keep - back[q]) * (keep > back[q] ? 0.6 : 0.4); cut[q] += (low - cut[q]) * (low > cut[q] ? 0.6 : 0.35);
        }
        for (int k = 0; k < N; ++k) { const auto q = (size_t) k, m = (size_t) std::min (k, N - k); const double r = back[m], c = cut[m] * (1 - r); wr[q] = c * wr[q] + r * dr[q]; wi[q] = -(c * wi[q] + r * di[q]); } fft.run (wr.data(), wi.data());
        for (int i = 0; i < N; ++i) { if (from + i < 0) continue; const double w = win[(size_t) i] * scale; out.at (0, from + i) += w * wr[(size_t) i]; out.at (1, from + i) -= w * wi[(size_t) i]; }
    }
    static double smooth (double x) { x = std::clamp (x, 0.0, 1.0); return x * x * (3 - 2 * x); }
    static constexpr double deepest = 0.25; double fs = 48000, scale = 1, loud = 0, hush = 0; int N = 1024, hop = 256, bins = 513, count = 0, known = 0, lasts = 0; Fourier fft; Ring dry, wet, out; std::vector<double> win, dr, di, wr, wi, nd, nw, back, cut, sumD, sumW;
};

// ---------------------------------------------------------------- traffic, crowds, keyboards: RNNoise
// It only understands 48 kHz, so other rates are converted there and back; what it hands back is lined up with the original.
struct Resampler                                                     // windowed sinc for converting between rates
{
    static constexpr int half = 24, fine = 512; std::vector<double> t; Resampler() : t ((size_t) (half * fine + 2)) { for (int i = 0; i <= half * fine; ++i) { const double x = (double) i / fine, w = 0.5 + 0.5 * std::cos (pi * x / half); t[(size_t) i] = w * (i == 0 ? 1 : std::sin (pi * x) / (pi * x)); } t[(size_t) half * fine + 1] = 0; }
    static const Resampler& get() { static const Resampler b; return b; }
    double h (double x) const { x = std::abs (x) * fine; if (x >= half * fine) return 0; const auto i = (size_t) x; return t[i] + (x - (double) i) * (t[i + 1] - t[i]); }
    // cut: below 1 removes what the slower rate cannot hold
    template <typename F> double read (F&& at, double pos, double cut) const { const double w = half / cut; double s = 0; for (auto k = (int64_t) std::ceil (pos - w); k <= (int64_t) std::floor (pos + w); ++k) s += at (k) * h ((pos - (double) k) * cut); return s * cut; }
};
class VoiceKeeper
{
public:
    ~VoiceKeeper() { for (auto* s : st) if (s != nullptr) rnnoise_destroy (s); }
    void prepare (double rate)
    {
        fs = rate; same = std::abs (fs - 48000) < 1; ratio = fs / 48000; for (auto*& s : st) if (s == nullptr) s = rnnoise_create();
        static std::once_flag once; std::call_once (once, [] { auto* s = rnnoise_create(); float x[480] {}; for (int i = 0; i < 480; ++i) x[i] = 100.0f * (float) std::sin (i * 0.1); rnnoise_process_frame (s, x, x); rnnoise_destroy (s); }); Resampler::get();      // it builds its tables on first use: do that here
        reachIn = same ? 0 : (int) std::ceil (Resampler::half * std::max (1.0, ratio / 0.97) + 2); lag = same ? 960 : (int) std::ceil (ratio * (960 + Resampler::half * std::max (1.0, 1 / (0.97 * ratio)) + 2)) + reachIn + 2; early = lag; guard.prepare (fs); lag += guard.latency(); mem.prepare (lag + 2 * reachIn + 8); wet.prepare (960 * 4 + 400); restart();
    }
    void restart() { mem.clear(); wet.clear(); for (auto* s : st) if (s != nullptr) rnnoise_init (s); made = 0; fill = 0; speech = 0; guard.restart(); talk.fill (0); }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double amount)
    {
        for (int i = 0; i < n; ++i)
        {
            mem.write (l[i], r[i]);
            if (same) feed (l[i], r[i]);
            else while ((double) made * ratio + reachIn < (double) mem.n) { const double p = (double) made * ratio, cut = std::min (1.0, 0.97 / ratio); double v[2]; for (int c = 0; c < 2; ++c) v[c] = Resampler::get().read ([&] (int64_t k) { return k < 0 ? 0.0 : mem.at (c, k); }, p, cut); feed (v[0], v[1]); }
            const int64_t at = mem.n - 1 - early; if (at < 0) { l[i] = r[i] = 0; continue; } double a, b;
            // sample k handed to RNNoise comes back 480 later in the line
            if (same) { a = wet.at (0, at + 480); b = wet.at (1, at + 480); } else { const double p = (double) at / ratio + 480, cut = std::min (1.0, 0.97 * ratio); a = Resampler::get().read ([&] (int64_t k) { return k < 0 ? 0.0 : wet.at (0, k); }, p, cut); b = Resampler::get().read ([&] (int64_t k) { return k < 0 ? 0.0 : wet.at (1, k); }, p, cut); }
            guard.push (mem.at (0, at), mem.at (1, at), a, b, [&] (int64_t p, int64_t q) { double most = 0; for (auto k = (int64_t) std::floor ((double) p / ratio / 480); k <= (int64_t) std::floor ((double) q / ratio / 480) + 1; ++k) if (k >= 0 && k < made / 480) most = std::max (most, (double) talk[(size_t) (k & 63)]); return most; });
            const int64_t then = at - guard.latency(); if (then < 0) { l[i] = r[i] = 0; continue; } l[i] = lerp (mem.at (0, then), a, amount); r[i] = lerp (mem.at (1, then), b, amount);
        }
    }
    double speech = 0;                                          // how sure it is that someone is talking, 0 to 1
private:
    void feed (double a, double b)
    {
        in[0][fill] = (float) (a * 32768); in[1][fill] = (float) (b * 32768); ++made; if (++fill < 480) return; fill = 0; float out[2][480]; const bool mono = std::memcmp (in[0], in[1], sizeof in[0]) == 0;
        speech = rnnoise_process_frame (st[0], out[0], in[0]); talk[(size_t) ((made / 480 - 1) & 63)] = (float) speech; if (mono) { std::memcpy (out[1], out[0], sizeof out[0]); std::memcpy ((void*) st[1], (const void*) st[0], (size_t) rnnoise_get_size()); } else rnnoise_process_frame (st[1], out[1], in[1]);
        for (int i = 0; i < 480; ++i) wet.write (out[0][i] / 32768.0, out[1][i] / 32768.0);
    }
    double fs = 48000, ratio = 1; bool same = true; int lag = 960, early = 960, reachIn = 0, fill = 0; VoiceGuard guard; std::array<float, 64> talk {}; int64_t made = 0; DenoiseState* st[2] {}; float in[2][480] {}; Ring mem, wet;
};

// ---------------------------------------------------------------- steady noise and room echo, by frequency
// What the learned noise looks like: level every 23.4 Hz up to 24 kHz, whatever rate the project runs at.
// The audio thread writes it while learning, the plug-in saves it with the project.
struct NoisePrint
{
    static constexpr int points = 1025; std::array<std::atomic<float>, points> db {}; std::atomic<bool> known { false }, learning { false }; std::atomic<int> version { 0 }; std::atomic<float> heard { 0 };      // heard: seconds learned so far
    NoisePrint() { for (auto& d : db) d = -160; }
    static double spacing() { return 24000.0 / (points - 1); }
};
class SpectralFix
{
public:
    static constexpr int shown = 96;                            // points for the picture, from 50 Hz to 20 kHz
    static double shownHz (int i) { return 50 * std::pow (400.0, i / (double) (shown - 1)); }
    std::array<std::atomic<float>, shown> seenIn {}, seenOut {}, seenNoise {};
    void prepare (double rate)
    {
        fs = rate; N = 1024; while (N < 0.036 * fs) N *= 2; hop = N / 4; bins = N / 2 + 1; fft.prepare (N); mem.prepare (N * 2); out.prepare (N * 2); win.resize ((size_t) N); double e = 0; for (int i = 0; i < N; ++i) { win[(size_t) i] = std::sqrt (0.5 - 0.5 * std::cos (2 * pi * i / N)); e += win[(size_t) i] * win[(size_t) i]; } unit = 1 / (e * fs);
        for (auto* v : { &re, &im }) v->assign ((size_t) N, 0.0); for (auto* v : { &noise, &gain, &clean, &raw, &soft_, &slow, &low1, &low2, &sum, &roomG }) v->assign ((size_t) bins, 0.0); past.assign ((size_t) (bins * depth), 0.0); restart(); for (auto* a : { &seenIn, &seenOut, &seenNoise }) for (auto& x : *a) x = -160;
    }
    void restart() { mem.clear(); out.clear(); std::fill (gain.begin(), gain.end(), 1.0); std::fill (roomG.begin(), roomG.end(), 1.0); for (auto* v : { &clean, &slow, &sum }) std::fill (v->begin(), v->end(), 0.0); for (auto* v : { &low1, &low2 }) std::fill (v->begin(), v->end(), 1e9); std::fill (past.begin(), past.end(), 0.0); frames = 0; count = 0; learned = 0; wasLearning = false; printSeen = -1; printMix = roomMix = 0; }
    int latency() const { return N; }
    void process (double* l, double* r, int n, const CleanSettings& s, NoisePrint& print)
    {
        for (int i = 0; i < n; ++i)
        {
            mem.write (l[i], r[i]); if (++count == hop) { count = 0; frame (s, print); } const int64_t at = mem.n - 1 - N;
            // `out` holds finished sound up to the start of the newest frame
            if (at < 0) { l[i] = r[i] = 0; continue; } l[i] = out.at (0, at); r[i] = out.at (1, at); out.at (0, at) = 0; out.at (1, at) = 0;
        }
    }
private:
    void frame (const CleanSettings& s, NoisePrint& print)
    {
        const int64_t from = mem.n - N; for (int i = 0; i < N; ++i) { const double w = win[(size_t) i]; re[(size_t) i] = from + i < 0 ? 0 : w * mem.at (0, from + i); im[(size_t) i] = from + i < 0 ? 0 : w * mem.at (1, from + i); } fft.run (re.data(), im.data());      // left and right in one go
        auto power = [&] (int k) { const int m = (N - k) & (N - 1); const double a = re[(size_t) k], b = im[(size_t) k], c = re[(size_t) m], d = im[(size_t) m]; return 0.25 * unit * ((a + c) * (a + c) + (b - d) * (b - d) + (b + d) * (b + d) + (c - a) * (c - a)); };        // average of both channels
        for (int k = 0; k < bins; ++k) raw[(size_t) k] = power (k);        // both channels averaged, positive and negative frequencies added
        learn (s, print); const bool usePrint = print.known.load (std::memory_order_acquire); if (usePrint && printSeen != print.version) { printSeen = print.version; for (int k = 0; k < bins; ++k) { const double p = std::min ((double) NoisePrint::points - 1.001, k * fs / N / NoisePrint::spacing()); const auto i = (size_t) p; noise[(size_t) k] = std::pow (10.0, 0.1 * lerp ((double) print.db[i].load(), (double) print.db[i + 1].load(), p - (double) i)); } }
        // Until a print is learned: the quietest level each pitch has had in the last 2 to 4 seconds
        const int turn = (int) (2.0 * fs / hop); for (int k = 0; k < bins; ++k) { auto& q = slow[(size_t) k]; q += (raw[(size_t) k] - q) * (frames < 4 ? 0.5 : 0.25); low1[(size_t) k] = std::min (low1[(size_t) k], q); if (! usePrint) noise[(size_t) k] = 3.2 * std::min (low1[(size_t) k], low2[(size_t) k]); } if (frames % turn == turn - 1) { std::swap (low1, low2); std::fill (low1.begin(), low1.end(), 1e9); }
        const double glide = 1 - std::exp (-hop / (0.03 * fs)); printMix += ((s.print ? 1 : 0) - printMix) * glide; roomMix += ((s.room ? s.roomAmt : 0) - roomMix) * glide; const double floor = toGain (-s.printDb), wait = 0.045, fall = std::pow (10.0, -6 * wait / std::max (0.1, s.roomLen)), tailFloor = toGain (-24 * roomMix); const double back = std::min ((double) depth - 2, wait * fs / hop); const int b0 = (int) back; const double bf = back - b0;
        for (int k = 0; k < bins; ++k)
        {
            const double P = raw[(size_t) k] + 1e-20, Nn = 1.05 * noise[(size_t) k] + 1e-20, post = P / Nn, prior = 0.96 * clean[(size_t) k] / Nn + 0.04 * std::max (0.0, post - 1); double g = prior / (1 + prior); { const double again = g * g * post; g = again / (1 + again) * 0.5 + 0.5 * std::max (g, again / (1 + again)); }       // a second look, so the start of a word is not dulled
            clean[(size_t) k] = g * g * P; soft_[(size_t) k] = std::max (g, floor);
            // Echo now = what was heard 45 ms ago, faded as fast as the room fades
            auto old = [&] (int b) { return past[(size_t) (((frames - b + depth * 4) % depth) * bins + k)]; }; const double tail = fall * lerp (old (b0), old (b0 + 1), bf); auto& h = past[(size_t) ((frames % depth) * bins + k)]; h = frames > 0 ? lerp (past[(size_t) (((frames - 1) % depth) * bins + k)] , P, 0.7) : P;
            const double want = std::max (tailFloor, 1 - 1.3 * tail / P * std::min (1.0, roomMix * 2)); auto& rg = roomG[(size_t) k]; rg += (want - rg) * (want < rg ? 0.6 : 0.8);
        }
        for (int k = 0; k < bins; ++k) { const double a = soft_[(size_t) std::max (0, k - 1)], b = soft_[(size_t) k], c = soft_[(size_t) std::min (bins - 1, k + 1)]; gain[(size_t) k] = lerp (1, 0.25 * a + 0.5 * b + 0.25 * c, printMix) * roomG[(size_t) k]; }
        for (int i = 0; i < shown; ++i) { const double p = shownHz (i) * N / fs, w = std::max (1.0, p * 0.03); double e = 0, o = 0, z = 0; int m = 0; for (int k = std::max (1, (int) (p - w)); k <= std::min (bins - 1, (int) (p + w)); ++k) { e += raw[(size_t) k]; o += raw[(size_t) k] * gain[(size_t) k] * gain[(size_t) k]; z += noise[(size_t) k]; ++m; } if (m == 0) continue; seenIn[(size_t) i] = (float) dbOfPower (e / m * 24000); seenOut[(size_t) i] = (float) dbOfPower (o / m * 24000); seenNoise[(size_t) i] = (float) dbOfPower (z / m * 24000); }
        for (int k = 0; k < N; ++k) { const double g = gain[(size_t) std::min (k, N - k)]; re[(size_t) k] *= g; im[(size_t) k] *= -g; } fft.run (re.data(), im.data()); const double scale = 0.5 / N; for (int i = 0; i < N; ++i) { if (from + i < 0) continue; const double w = win[(size_t) i] * scale; out.at (0, from + i) += w * re[(size_t) i]; out.at (1, from + i) -= w * im[(size_t) i]; } ++frames;
    }
    void learn (const CleanSettings&, NoisePrint& print)
    {
        const bool on = print.learning; if (on) { if (! wasLearning) { std::fill (sum.begin(), sum.end(), 0.0); learned = 0; settle = 5; } if (settle > 0) --settle; else { for (int k = 0; k < bins; ++k) sum[(size_t) k] += raw[(size_t) k]; ++learned; print.heard = (float) (learned * hop / fs); } }
        else if (wasLearning && learned > 8)
        {
            for (int i = 0; i < NoisePrint::points; ++i) { const double p = i * NoisePrint::spacing() * N / fs; const auto k = (size_t) std::min (p, bins - 1.001); print.db[(size_t) i] = p > bins - 1 ? -160.0f : (float) (10 * std::log10 (lerp (sum[k], sum[std::min ((size_t) bins - 1, k + 1)], p - (double) k) / learned + 1e-16)); } ++print.version; print.known.store (true, std::memory_order_release);
        }
        wasLearning = on;
    }
    static constexpr int depth = 16; double fs = 48000, unit = 1, printMix = 0, roomMix = 0; int N = 2048, hop = 512, bins = 1025, count = 0, learned = 0, settle = 0, printSeen = -1; int64_t frames = 0; bool wasLearning = false; Fourier fft; Ring mem, out; std::vector<double> win, re, im, noise, gain, clean, raw, soft_, slow, low1, low2, sum, roomG, past;
};

// ---------------------------------------------------------------- breaths: airy, no note, quieter than the words, longer than a consonant
class BreathFix
{
public:
    void prepare (double rate) { fs = rate; track.prepare (fs, 70, 16, 1); lag = (int) (track.delay() + 0.045 * fs); mem.prepare (lag + 8); restart(); }
    void restart() { mem.clear(); track.reset(); for (auto& f : top) { f.set (6500, 0.7, fs); f.clear(); } low.set (400, 0.7, fs); low.clear(); all = hi = lo = 0; loud = -30; since = 0; g = 1; frame = 0; flag.fill (0); down = 1; }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double db)
    {
        const double quiet = toGain (db), k = glideFor (12, fs);
        for (int i = 0; i < n; ++i)
        {
            const double m = 0.5 * (l[i] + r[i]), h = top[0].high (m), w = low.low (m); mem.write (l[i], r[i]); all += (m * m - all) * k; hi += (h * h - hi) * k; lo += (w * w - lo) * k;
            // The level is read when it is as old as the note reading that arrives with it
            if (track.push (m)) { const double L = dbOfPower (all); const auto p = track.latest(); if (p.voiced) loud += (std::max (L, loud - 12) - loud) * 0.02; const double S = dbOfPower (hi) - L, B = dbOfPower (lo) - L, under = loud - L; const bool airy = ! p.voiced && under > 9 && under < 42 && L > -75 && S < -3.5 && B < -4; since = airy ? since + 1 : 0; ++frame; flag[(size_t) (frame & 63)] = 0; if (since * track.hopSize() > 0.045 * fs) for (int b = 0; b < std::min (since - 4, 40); ++b) flag[(size_t) ((frame - b) & 63)] = 1; }
            // The frame describing the sample that leaves now
            const int back = std::clamp ((int) ((lag - 0.018 * fs) / track.hopSize()), 0, 62); const double to = flag[(size_t) ((frame - back) & 63)] ? quiet : 1; g += (to - g) * glideFor (to < g ? 12 : 9, fs); down = g; const int64_t at = mem.n - 1 - lag; l[i] = g * mem.at (0, at); r[i] = g * mem.at (1, at);
        }
    }
    double down = 1;
private:
    double fs = 48000, all = 0, hi = 0, lo = 0, loud = -30, g = 1; int lag = 3000, since = 0, frame = 0; std::array<char, 64> flag {}; std::array<Svf, 1> top; Svf low; PitchTracker track; Ring mem;
};

// ---------------------------------------------------------------- harsh s and sh: turns down only the highs, only while they stick out
class EssFix
{
public:
    void prepare (double rate) { fs = rate; lag = (int) (0.0015 * fs); mem.prepare (lag + 8); high.prepare (lag + 8); restart(); }
    void restart() { mem.clear(); high.clear(); for (auto& f : hp) f.clear(); e = a = 0; g = 1; down = 1; }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, double most, double hz, double thr)
    {
        for (auto& f : hp) f.set (hz, 0.7, fs);
        for (int i = 0; i < n; ++i)
        {
            const double x = hp[0].high (l[i]), y = hp[1].high (r[i]), h = std::max (x * x, y * y), w = std::max (l[i] * l[i], r[i] * r[i]); mem.write (l[i], r[i]); high.write (x, y); e += (h - e) * glideFor (h > e ? 1 : 12, fs); a += (w - a) * glideFor (w > a ? 2 : 40, fs);
            const double over = dbOfPower (e) - std::max (-60.0, dbOfPower (std::max (a, e))) - thr, to = toGain (-std::clamp (over * 0.8, 0.0, most)); g += (to - g) * glideFor (to < g ? 0.7 : 20, fs); down = g; const int64_t at = mem.n - 1 - lag; l[i] = mem.at (0, at) - (1 - g) * high.at (0, at); r[i] = mem.at (1, at) - (1 - g) * high.at (1, at);
        }
    }
    double down = 1;
private:
    double fs = 48000, e = 0, a = 0, g = 1; int lag = 72; std::array<Svf, 2> hp; Ring mem, high;
};

// ---------------------------------------------------------------- gate: turns the gaps down by a set amount rather than off
class GateFix
{
public:
    void prepare (double rate) { fs = rate; lag = (int) (0.005 * fs); mem.prepare (lag + 8); restart(); }
    void restart() { mem.clear(); for (auto& f : hp) { f.set (90, 0.7, fs); f.clear(); } e = 0; g = 1; hold = 0; open = false; down = 1; }
    int latency() const { return lag; }
    void process (double* l, double* r, int n, const CleanSettings& s)
    {
        const double shut = toGain (-s.gateRange);
        for (int i = 0; i < n; ++i)
        {
            const double x = hp[0].high (l[i]), y = hp[1].high (r[i]), p = std::max (x * x, y * y); mem.write (l[i], r[i]); e += (p - e) * glideFor (p > e ? 5 : 25, fs); level = dbOfPower (e);
            if (level > s.gateThr) { open = true; hold = (int) (s.gateHold * 0.001 * fs); } else if (level < s.gateThr - 4 || ! open) { if (hold > 0) --hold; else open = false; }
            const double to = open ? 1 : shut; if (to > g) g += (to - g) * glideFor (1.6, fs); else { const double step = std::pow (10.0, -s.gateRange / 20 / std::max (1.0, s.gateRel * 0.001 * fs)); g = std::max (to, g * step); } down = g;
            const int64_t at = mem.n - 1 - lag; l[i] = g * mem.at (0, at); r[i] = g * mem.at (1, at);
        }
    }
    double down = 1, level = -120;
private:
    double fs = 48000, e = 0, g = 1; int lag = 240, hold = 0; bool open = false; std::array<Svf, 2> hp; Ring mem;
};

// ---------------------------------------------------------------- level riding: a hand on the fader. Waits through silence.
class RideFix
{
public:
    void prepare (double rate) { fs = rate; restart(); }
    void restart() { for (auto& f : hp) { f.set (90, 0.7, fs); f.clear(); } e = 0; fast = 0; db = 0; peak = -60; now = 0; }
    void process (double* l, double* r, int n, const CleanSettings& s)
    {
        for (int i = 0; i < n; ++i)
        {
            const double x = hp[0].high (l[i]), y = hp[1].high (r[i]), p = 0.5 * (x * x + y * y); fast += (p - fast) * glideFor (30, fs); const double F = dbOfPower (fast); peak = std::max (F, peak - 6 / fs); const bool talking = F > peak - 24 && F > -60;
            if (talking) { e += (p - e) * glideFor (e <= 0 ? 1 : 300, fs); const double want = std::clamp (s.rideTo - dbOfPower (e), -s.rideRange, s.rideRange); db += (want - db) * glideFor (s.rideSpeed * 1000 / 2.3, fs); } now += (db - now) * glideFor (40, fs); const double g = toGain (now); l[i] *= g; r[i] *= g;
        }
    }
    double now = 0;
private:
    double fs = 48000, e = 0, fast = 0, db = 0, peak = -60; std::array<Svf, 2> hp;
};

// ---------------------------------------------------------------- all of them, in order
class CleanSection
{
public:
    NoisePrint print; std::array<std::atomic<float>, numCleanTools> doing {};       // for the lamps: gain in dB, or repairs so far
    std::atomic<float> level { -120 }; SpectralFix& picture() { return spec; }
    void prepare (double rate) { fs = rate; clip.prepare (fs); click.prepare (fs); hum.prepare (fs); pop.prepare (fs); ai.prepare (fs); spec.prepare (fs); breath.prepare (fs); ess.prepare (fs); gate.prepare (fs); ride.prepare (fs); for (int t = 0; t < numCleanTools; ++t) blend[(size_t) t].prepare (fs, lagOf (t) + 8); int most = 0; for (int t = 0; t < numCleanTools; ++t) most += lagOf (t); dry.prepare (fs, most); fresh = true; hearMix = 0; awake = {}; }
    void restart() { for (auto& b : blend) b.jump (false); awake = {}; fresh = true; }
    int lagOf (int t) const { switch (t) { case Unclip: return clip.latency(); case Unclick: return click.latency(); case Pops: return pop.latency(); case Voices: return ai.latency(); case Spectral: return spec.latency(); case Breaths: return breath.latency(); case Ess: return ess.latency(); case Gate: return gate.latency(); default: return 0; } }
    int latency (const CleanSettings& s) const { int n = 0; for (int t = 0; t < numCleanTools; ++t) if (s.on (t)) n += lagOf (t); return n; }
    // hear: play only what is being taken away
    void process (double* l, double* r, int n, const CleanSettings& s, bool hear)
    {
        double xl[chunk], xr[chunk]; dry.process (l, r, xl, xr, n, latency (s)); if (fresh) { for (int t = 0; t < numCleanTools; ++t) if (s.on (t)) { start (t); awake[(size_t) t] = true; blend[(size_t) t].jump (true); } fresh = false; }
        for (int t = 0; t < numCleanTools; ++t)
        {
            auto& b = blend[(size_t) t]; const bool want = s.on (t) && ! (t == Ride && hear);
            if (t == Ride && (hear || hearMix > 0)) { for (int i = 0; i < n; ++i) { const double step = 1 / (0.012 * fs); hearMix = hear ? std::min (1.0, hearMix + step) : std::max (0.0, hearMix - step); const double h = hearMix * hearMix * (3 - 2 * hearMix); l[i] = lerp (l[i], xl[i] - l[i], h); r[i] = lerp (r[i], xr[i] - r[i], h); } }
            if (want && ! awake[(size_t) t]) { start (t); awake[(size_t) t] = true; } if (! want && b.asleep()) { awake[(size_t) t] = false; if (t != Voices) doing[(size_t) t] = 0; b.process (l, r, l, r, n, lagOf (t), false, 0, 1); continue; }
            double a[chunk], c[chunk]; std::copy (l, l + n, a); std::copy (r, r + n, c);
            switch (t)
            {
                case Unclip: clip.process (a, c, n, s.clipAmt); doing[Unclip] = (float) clip.fixed; break; case Unclick: click.process (a, c, n, s.clickAmt); doing[Unclick] = (float) click.fixed; break; case Hum: hum.process (a, c, n, s.humHz, s.humDepth); break;
                case Pops: pop.process (a, c, n, s.popAmt); doing[Pops] = (float) toDb (pop.down); break; case Voices: ai.process (a, c, n, s.aiAmt); doing[Voices] = (float) ai.speech; break; case Spectral: spec.process (a, c, n, s, print); break;
                case Breaths: breath.process (a, c, n, s.breathDb); doing[Breaths] = (float) toDb (breath.down); break; case Ess: ess.process (a, c, n, s.essDb, s.essHz, s.essThr); doing[Ess] = (float) toDb (ess.down); break; case Gate: gate.process (a, c, n, s); doing[Gate] = (float) toDb (gate.down); level = (float) gate.level; break;
                case Ride: ride.process (a, c, n, s); doing[Ride] = (float) ride.now; break; default: break;
            }
            b.process (l, r, a, c, n, lagOf (t), want, 0, 1); std::copy (a, a + n, l); std::copy (c, c + n, r);
        }
    }
private:
    void start (int t) { switch (t) { case Unclip: clip.restart(); break; case Unclick: click.restart(); break; case Hum: hum.restart(); break; case Pops: pop.restart(); break; case Voices: ai.restart(); break; case Spectral: spec.restart(); break; case Breaths: breath.restart(); break; case Ess: ess.restart(); break; case Gate: gate.restart(); break; case Ride: ride.restart(); break; default: break; } }
    double fs = 48000, hearMix = 0; bool fresh = true; std::array<bool, numCleanTools> awake {}; std::array<Blend, numCleanTools> blend; Aligned dry;
    ClipFix clip; ClickFix click; HumFix hum; PopFix pop; VoiceKeeper ai; SpectralFix spec; BreathFix breath; EssFix ess; GateFix gate; RideFix ride;
};
}
