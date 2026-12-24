#pragma once
// Small parts every effect is built from: memory, delay lines, filters, slow oscillators, followers and
// the time-aligned dry/wet blend. Plain C++, no JUCE. Nothing here allocates after prepare().
#include "Master.h"
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>

namespace voculator
{
constexpr int chunk = 32;                                       // samples handled at a time by every section

inline double glideFor (double ms, double fs) { return 1.0 - std::exp (-1000.0 / (std::max (0.01, ms) * fs)); }
inline double lerp (double a, double b, double t) { return a + (b - a) * t; }
inline double clamp01 (double v) { return std::clamp (v, 0.0, 1.0); }
// Straight up to 0.8, then bends and never passes 1.6. Keeps feedback loops finite without colouring normal levels.
inline double soft (double x) { const double a = std::abs (x); if (a <= 0.8) return x; const double y = 0.8 + 0.8 * std::tanh ((a - 0.8) / 0.8); return x < 0 ? -y : y; }

struct Noise                                                    // small, repeatable random numbers
{
    uint32_t s = 0x12345678; double uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; } double bi() { return uni() * 2 - 1; }
};

// One block of memory per rack slot. Effects take what they need from it when they start.
class Arena
{
public:
    void allocate (size_t floats) { data.assign (floats, 0.0f); used = 0; }
    void rewind() { used = 0; }
    float* take (size_t n) { if (used + n > data.size()) return nullptr; auto* p = data.data() + used; used += n; std::memset (p, 0, n * sizeof (float)); return p; }
    size_t left() const { return data.size() - used; }
private:
    std::vector<float> data; size_t used = 0;
};

// Delay line. read (d) is the sample written d samples ago; read (0) is the newest.
class Line
{
public:
    bool take (Arena& a, double maxSamples) { size_t n = 16; while ((double) n < maxSamples + 8) n *= 2; d = a.take (n); if (d == nullptr) { ++shortOfMemory(); static float none[16]; d = none; n = 16; } mask = (uint32_t) n - 1; w = 0; return n > 16; }
    void write (double x) { w = (w + 1) & mask; d[w] = (float) x; }
    double at (uint32_t ago) const { return d[(w - ago) & mask]; }
    double read (double ago) const                              // four-point curve through the samples
    {
        ago = std::clamp (ago, 1.0, (double) mask - 3); const auto i = (uint32_t) ago; const double f = ago - i, y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const double c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1;
    }
    static int& shortOfMemory() { static int n = 0; return n; }     // must stay 0: checked by the tests
    double longest() const { return (double) mask - 4; }
private:
    float* d = nullptr; uint32_t mask = 0, w = 0;
};

struct Pole                                                     // gentle 6 dB per octave filter
{
    double z = 0, a = 1; void set (double f, double fs) { a = 1 - std::exp (-2 * pi * std::min (f, fs * 0.45) / fs); }
    double low (double x) { return z += a * (x - z); } double high (double x) { return x - low (x); }
};

struct Svf                                                      // 12 dB per octave, safe to sweep every sample
{
    double s1 = 0, s2 = 0, g = 0.1, k = 1.4, lo = 0, bp = 0, hi = 0;
    void set (double f, double q, double fs) { g = std::tan (pi * std::clamp (f, 5.0, fs * 0.47) / fs); k = 1 / std::max (0.05, q); }
    void run (double x)
    {
        const double a = 1 / (1 + g * (g + k)); hi = a * (x - (g + k) * s1 - s2); const double v1 = g * hi; bp = v1 + s1; s1 = bp + v1; const double v2 = g * bp; lo = v2 + s2; s2 = lo + v2;
    }
    double low (double x) { run (x); return lo; } double high (double x) { run (x); return hi; } double band (double x) { run (x); return bp * k; }
    void clear() { s1 = s2 = lo = bp = hi = 0; }
};

struct AllPass { Line m; double len = 10; double run (double x, double g) { const double d = m.at ((uint32_t) len - 1), v = x - g * d; m.write (v); return d + g * v; } };

// ---------------------------------------------------------------- time
struct Clock { double bpm = 120, ppq = 0; bool playing = false; };       // ppq = beats since the start of the song

inline constexpr const char* noteNames = "Free|1/1|1/2|1/2 dotted|1/2 triplet|1/4|1/4 dotted|1/4 triplet|1/8|1/8 dotted|1/8 triplet|1/16|1/16 dotted|1/16 triplet|1/32";
inline double noteBeats (int i) { static constexpr double b[] { 0, 4, 2, 3, 4.0 / 3, 1, 1.5, 2.0 / 3, 0.5, 0.75, 1.0 / 3, 0.25, 0.375, 1.0 / 6, 0.125 }; return b[std::clamp (i, 0, 14)]; }
inline double noteSeconds (int i, double freeSeconds, const Clock& c) { return i <= 0 ? freeSeconds : noteBeats (i) * 60 / std::max (20.0, c.bpm); }

inline constexpr const char* shapeNames = "Sine|Triangle|Rise|Fall|Square|Random";
class Lfo                                                       // -1 to 1
{
public:
    void start (double phase = 0) { p = phase; held = next = 0; slew = 0; }
    // Follows the song position while it plays, so the movement lands on the beat every time.
    void lock (int note, const Clock& c) { if (note > 0 && c.playing) { const double t = c.ppq / noteBeats (note); p = t - std::floor (t); } }
    static double rate (int note, double hz, const Clock& c) { return note > 0 ? std::max (20.0, c.bpm) / 60 / noteBeats (note) : hz; }
    double run (double hz, double fs, int shape, double offset = 0)
    {
        p += hz / fs; if (p >= 1) { p -= std::floor (p); held = noise.bi(); }
        double t = p + offset; t -= std::floor (t); double v = 0;
        switch (shape) { case 1: v = t < 0.25 ? 4 * t : t < 0.75 ? 2 - 4 * t : 4 * t - 4; break; case 2: v = 2 * t - 1; break; case 3: v = 1 - 2 * t; break; case 4: v = t < 0.5 ? 1 : -1; break; case 5: v = held; break; default: return std::sin (2 * pi * t); }
        return slew += (v - slew) * glideFor (shape == 1 ? 0.1 : 2.5, fs);       // corners rounded, so jumps do not click
    }
    double p = 0;
private:
    double held = 0, next = 0, slew = 0; Noise noise;
};

// How loud the voice is, 0 to 1, next to its own recent level. So it works on quiet and loud takes alike.
class Follower
{
public:
    void prepare (double sampleRate) { fs = sampleRate; e = 0; ref = -50; v = 0; }
    double run (double x) { const double p = x * x; e += (p - e) * (p > e ? up : down); if (++n >= 8) { n = 0; const double L = 10 * std::log10 (e + 1e-12); level = L; ref = L > ref ? L : std::max (-50.0, ref - 8 * 2.0 / fs); v = L < -65 ? 0 : clamp01 (1 + (L - ref + 3) / 27); } return v; }
    double level = -120;
private:
    double fs = 48000, e = 0, ref = -50, v = 0, up = 0.004, down = 0.0004; int n = 0;
public:
    void speed (double attackMs, double releaseMs) { up = glideFor (attackMs, fs); down = glideFor (releaseMs, fs); }
};

// ---------------------------------------------------------------- lining up and blending
// Stereo delay of a whole number of samples. A new length cross-fades in, so it never clicks.
class Aligned
{
public:
    void prepare (double fs, int longest) { size_t n = 64; while ((int) n < longest + chunk + 8) n *= 2; for (auto& b : buf) b.assign (n, 0.0f); mask = n - 1; at = 0; now = next = -1; f = 1; step = 1 / (0.012 * fs); }
    void process (const double* l, const double* r, double* ol, double* orr, int n, int lag)
    {
        lag = std::clamp (lag, 0, (int) mask - chunk); if (now < 0) now = next = lag; if (lag != next && f >= 1) { now = next; next = lag; f = 0; }
        for (int i = 0; i < n; ++i)
        {
            buf[0][at] = l[i]; buf[1][at] = r[i]; const size_t a = (at - (size_t) next) & mask; double x = buf[0][a], y = buf[1][a];
            if (f < 1) { const size_t b = (at - (size_t) now) & mask; x = lerp (buf[0][b], x, f); y = lerp (buf[1][b], y, f); f = std::min (1.0, f + step); }
            ol[i] = x; orr[i] = y; at = (at + 1) & mask;
        }
    }
private:
    std::array<std::vector<double>, 2> buf; size_t mask = 0, at = 0; int now = -1, next = -1; double f = 1, step = 0.01;
};

// On/off and wet/dry for a section or a rack slot. The dry sound waits for the processed one, so they never comb.
class Blend
{
public:
    void prepare (double fs, int longest) { dry.prepare (fs, longest); on = 0; ran = 0; dg = wg = -1; step = 1 / (0.012 * fs); k = glideFor (12, fs); }
    bool asleep() const { return on <= 0; }
    void jump (bool isOn) { on = isOn ? 1 : 0; ran = isOn ? 1 << 30 : 0; }
    // x = what came in. w = processed, replaced by the result.
    void process (const double* xl, const double* xr, double* wl, double* wr, int n, int lag, bool want, double dryGain, double wetGain)
    {
        double dl[chunk], dr[chunk]; dry.process (xl, xr, dl, dr, n, lag); if (! want) ran = 0; else if (ran < (1 << 30)) ran += n;
        if (dg < 0) { dg = dryGain; wg = wetGain; } const double to = want && ran - n >= lag ? 1 : 0;      // a section that delays fills up completely first, then fades in
        for (int i = 0; i < n; ++i)
        {
            dg += (dryGain - dg) * k; wg += (wetGain - wg) * k; if (std::abs (dryGain - dg) < 1e-9) dg = dryGain; if (std::abs (wetGain - wg) < 1e-9) wg = wetGain;
            if (on != to) on = to > on ? std::min (to, on + step) : std::max (to, on - step);
            if (on <= 0) { wl[i] = xl[i]; wr[i] = xr[i]; continue; }
            const double a = dg * dl[i] + wg * wl[i], b = dg * dr[i] + wg * wr[i], f = on * on * (3 - 2 * on); wl[i] = on >= 1 ? a : xl[i] + f * (a - xl[i]); wr[i] = on >= 1 ? b : xr[i] + f * (b - xr[i]);      // rounded at both ends, so there is no corner to hear
        }
    }
private:
    Aligned dry; double on = 0, dg = -1, wg = -1, step = 0.01, k = 0.01; int ran = 0;
};

struct Fourier                                                  // a plain fast Fourier transform, power-of-two sizes
{
    int n = 0; std::vector<double> c, s; std::vector<int> rev;
    void prepare (int size) { n = size; c.resize ((size_t) n / 2); s.resize ((size_t) n / 2); rev.resize ((size_t) n); for (int i = 0; i < n / 2; ++i) { c[(size_t) i] = std::cos (2 * pi * i / n); s[(size_t) i] = -std::sin (2 * pi * i / n); } int bits = 0; while ((1 << bits) < n) ++bits; for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < bits; ++b) if (i >> b & 1) r |= 1 << (bits - 1 - b); rev[(size_t) i] = r; } }
    void run (double* re, double* im) const
    {
        for (int i = 0; i < n; ++i) if (const int j = rev[(size_t) i]; j > i) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
        for (int len = 2; len <= n; len *= 2) { const int h = len / 2, st = n / len; for (int a = 0; a < n; a += len) for (int k = 0; k < h; ++k) { const double wr = c[(size_t) (k * st)], wi = s[(size_t) (k * st)], xr = re[a + k + h] * wr - im[a + k + h] * wi, xi = re[a + k + h] * wi + im[a + k + h] * wr; re[a + k + h] = re[a + k] - xr; im[a + k + h] = im[a + k] - xi; re[a + k] += xr; im[a + k] += xi; } }
    }
};
}
