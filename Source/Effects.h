#pragma once
// The effects themselves. Each takes memory from the slot's arena in start() and replaces l and r with the
// processed sound in process(). v holds knob values in real units, in the order of FxTypes.h. No JUCE.
#include "FxTypes.h"

namespace voculator
{
struct FxInput                                                  // what every effect may look at
{
    double fs = 48000; Clock clock; std::array<double, chunk> level {};        // level: the voice before the rack, 0 to 1
    double voiceHz = 0;                                         // sung pitch, 0 when there is none
};

struct Fx
{
    virtual ~Fx() = default;
    virtual void prepare (double) {}                            // once per sample rate, away from the audio thread: may allocate
    virtual void start (Arena&, double fs, int type) = 0;
    virtual void process (double* l, double* r, int n, const float* v, const FxInput&) = 0;
    virtual int latency (int) const { return 0; }
};

// A value that slides from where it was to where it is going, a little each sample.
struct Glide { double v = 0; bool set = false; double to (double target, double k) { if (! set) { set = true; v = target; } return v += (target - v) * k; } void clear() { set = false; } };

// ================================================================== echoes
class EchoFx : public Fx
{
public:
    void start (Arena& a, double sampleRate, int t) override
    {
        fs = sampleRate; type = t; const double most = type == MetalTube ? 0.03 * fs : type == ReverseEcho ? 4.2 * fs : 4.1 * fs; for (auto& x : line) x.take (a, most);
        for (auto* f : { &lp[0], &lp[1], &lp2[0], &lp2[1], &hp[0], &hp[1] }) f->clear(); time.clear(); lfo.start(); fbk = hold = 0; grain = 0; for (auto& g : tapT) g.clear();
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        if (type == MultiTap) return taps (l, r, n, v, in); if (type == MetalTube) return tube (l, r, n, v);
        const double T = std::min (noteSeconds ((int) v[0], v[1] * 0.001, in.clock) * fs, line[0].longest() * (type == ReverseEcho ? 0.48 : 0.98)), fb = v[2] * 0.01, wob = v[5] * 0.01 * 0.0022 * fs, spread = v[6] * 0.01;
        const double duck = type == Throw ? 0 : v[7], q = type == DubEcho ? 0.9 : 0.71, dr = type == DubEcho ? 1 + v[8] * 0.03 : 1, kt = glideFor (90, fs), ks = glideFor (20, fs);
        for (int c = 0; c < 2; ++c) { lp[c].set (v[3], q, fs); hp[c].set (v[4], 0.71, fs); }
        for (int i = 0; i < n; ++i)
        {
            const double t = time.to (T, kt), m = wob * lfo.run (0.55, fs, 0); fbk += (fb - fbk) * ks; hold += ((type != Throw || v[7] > 0.5f ? 1.0 : 0.0) - hold) * glideFor (4, fs);
            double a = l[i] * hold, b = r[i] * hold, wl, wr;
            if (type == ReverseEcho)
            {
                // Two backwards readers, half a piece apart, each fading in and out
                grain += 1 / t; if (grain >= 1) grain -= 1; const double g2 = grain >= 0.5 ? grain - 0.5 : grain + 0.5, w1 = 0.5 - 0.5 * std::cos (2 * pi * grain), w2 = 1 - w1, d1 = 2 * t * grain + 2, d2 = 2 * t * g2 + 2;
                wl = w1 * line[0].read (d1) + w2 * line[0].read (d2); wr = w1 * line[1].read (d1 + spread * 0.012 * fs) + w2 * line[1].read (d2 + spread * 0.012 * fs);
            }
            else if (type == PingPong) { wl = line[0].read (t + m); wr = line[1].read (t - m); }
            else { wl = line[0].read (t + m + 3); wr = line[1].read (t - m + 3 + spread * 0.018 * fs); }
            wl = hp[0].high (lp[0].low (wl)); wr = hp[1].high (lp[1].low (wr));
            if (type == PingPong) { line[0].write (0.5 * (a + b) + soft (fbk * wr)); line[1].write (soft ((fbk > 0.02 ? std::max (0.35, fbk) : 0.35) * wl)); const double mid = 0.5 * (wl + wr); wl = lerp (mid, wl, spread); wr = lerp (mid, wr, spread); }
            else if (type == DubEcho) { line[0].write (std::tanh (dr * (a + fbk * wl)) / dr); line[1].write (std::tanh (dr * (b + fbk * wr)) / dr); }
            else { line[0].write (a + soft (fbk * wl)); line[1].write (b + soft (fbk * wr)); }
            const double g = duck > 0 ? toGain (-duck * in.level[(size_t) i]) : 1; l[i] = wl * g; r[i] = wr * g;
        }
    }
private:
    void taps (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        const double k = glideFor (90, fs), w = 0.5 * v[6] * 0.01; for (int c = 0; c < 2; ++c) { lp[c].set (v[4], 0.71, fs); hp[c].set (v[5], 0.71, fs); }
        for (int i = 0; i < n; ++i)
        {
            fbk += (v[3] * 0.01 - fbk) * glideFor (20, fs); double t[3]; for (size_t j = 0; j < 3; ++j) t[j] = line[0].read (tapT[j].to (v[j] * 0.001 * fs, k));
            line[0].write (0.5 * (l[i] + r[i]) + soft (fbk * t[2])); const double g = v[7] > 0 ? toGain (-v[7] * in.level[(size_t) i]) : 1;
            l[i] = g * hp[0].high (lp[0].low ((0.5 + w) * t[0] + (0.5 - w) * 0.8 * t[1] + 0.5 * 0.64 * t[2])); r[i] = g * hp[1].high (lp[1].low ((0.5 - w) * t[0] + (0.5 + w) * 0.8 * t[1] + 0.5 * 0.64 * t[2]));
        }
    }
    void tube (double* l, double* r, int n, const float* v)
    {
        const double k = glideFor (60, fs); for (int c = 0; c < 2; ++c) { lp[c].set (v[2], 0.6, fs); hp[c].set (v[3], 0.71, fs); }
        for (int i = 0; i < n; ++i)
        {
            fbk += (v[1] * 0.01 - fbk) * glideFor (20, fs); const double t = time.to (v[0] * 0.001 * fs, k), g = std::sqrt (1 - fbk * fbk), a = line[0].read (t), b = line[1].read (t * (1 + 0.12 * v[4] * 0.01));
            const double x = l[i] + fbk * hp[0].high (lp[0].low (a)), y = r[i] + fbk * hp[1].high (lp[1].low (b)); line[0].write (soft (x)); line[1].write (soft (y)); l[i] = g * x; r[i] = g * y;
        }
    }
    double fs = 48000, fbk = 0, hold = 0, grain = 0; int type = 0; std::array<Line, 2> line; std::array<Svf, 2> lp, lp2, hp; Glide time; std::array<Glide, 3> tapT; Lfo lfo;
};

// ================================================================== filters
class FilterFx : public Fx
{
public:
    void start (Arena& a, double sampleRate, int t) override { fs = sampleRate; type = t; for (auto& c : f) for (auto& s : c) s.clear(); lfo.start(); where.clear(); if (type == CombFx) for (auto& x : line) x.take (a, 0.05 * fs); for (auto& p : damp) p.z = 0; sm = 0; ring = 0; }
    static void vowel (double at, double shift, double* hz, double* gain, double* width)
    {
        // Typical low male voice: five resonances for A E I O U
        static const double F[5][5] { { 600, 1040, 2250, 2450, 2750 }, { 400, 1620, 2400, 2800, 3100 }, { 250, 1750, 2600, 3050, 3340 }, { 400, 750, 2400, 2600, 2900 }, { 350, 600, 2400, 2675, 2950 } };
        static const double A[5][5] { { 0, -7, -9, -9, -20 }, { 0, -12, -9, -12, -18 }, { 0, -20, -16, -22, -28 }, { 0, -11, -21, -20, -30 }, { 0, -14, -26, -24, -30 } }; static const double W[5] { 70, 90, 120, 130, 140 };
        at = std::clamp (at, 0.0, 4.0); const int i = std::min (3, (int) at); const double t = at - i;
        for (int k = 0; k < 5; ++k) { hz[k] = F[i][k] * std::pow (F[i + 1][k] / F[i][k], t) * shift; gain[k] = toGain (lerp (A[i][k], A[i + 1][k], t)); width[k] = W[k]; }
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        const int note = (int) v[4]; if (v[3] == 1) lfo.lock (note, in.clock); const double hz = Lfo::rate (note, v[5], in.clock);
        for (int i = 0; i < n; ++i)
        {
            const double wave = v[3] == 1 ? lfo.run (hz, fs, (int) v[7]) : v[3] == 2 ? in.level[(size_t) i] : 0; sm += (wave - sm) * glideFor (v[3] == 2 ? 12 : 1, fs);
            if (type == CombFx) { comb (l[i], r[i], v, sm); continue; }
            if (type == Vowel) { mouth (l[i], r[i], v, sm, i); continue; }
            const double fc = where.to (std::log2 (v[0]), glideFor (15, fs)) + v[6] * sm, q = 0.6 * std::pow (30.0, v[1] * 0.01); const bool steep = v[2] > 0.5f; double* x[] { l + i, r + i };
            for (size_t c = 0; c < 2; ++c) { auto& a = f[c][0]; auto& b = f[c][1]; if (c == 0) { a.set (std::clamp (std::exp2 (fc), 20.0, 20000.0), steep ? std::max (0.54, q) : q, fs); b.set (std::clamp (std::exp2 (fc), 20.0, 20000.0), 0.8, fs); } else { a.g = f[0][0].g; a.k = f[0][0].k; b.g = f[0][1].g; b.k = f[0][1].k; }
                double y = *x[c]; const double trim = 1 / std::sqrt (std::max (1.0, q));       // a ringing filter must not shout
                if (type == LowPass) { y = a.low (y); if (steep) y = b.low (y); y *= trim; } else if (type == HighPass) { y = a.high (y); if (steep) y = b.high (y); y *= trim; }
                else if (type == BandPassFx) { y = a.band (y); if (steep) y = b.band (y); } else { y -= a.band (y); if (steep) y -= b.band (y); } *x[c] = y; }
        }
    }
private:
    void comb (double& l, double& r, const float* v, double w)
    {
        const double note = where.to (v[0], glideFor (15, fs)) + 12 * v[6] * 0.5 * w, d = std::clamp (fs / (440 * std::exp2 ((note - 69) / 12)), 8.0, line[0].longest()); ring += (v[1] * 0.01 - ring) * glideFor (20, fs); const double g = std::sqrt (1 - ring * ring); double* x[] { &l, &r };
        for (size_t c = 0; c < 2; ++c) { damp[c].set (v[2], fs); const double lag = (1 - damp[c].a) / damp[c].a, y = *x[c] + ring * damp[c].low (line[c].read (std::max (4.0, d - lag - 0))); line[c].write (soft (y)); *x[c] = g * y; }
    }
    void mouth (double& l, double& r, const float* v, double w, int i)
    {
        if ((i & 7) == 0) { double hz[5], bw[5]; vowel (v[0] + v[6] * w, std::exp2 (v[2] / 12), hz, gain, bw); for (int k = 0; k < 5; ++k) for (int c = 0; c < 2; ++c) f[c][k].set (hz[k], hz[k] / (bw[k] * 100 / v[1]), fs); }
        double* x[] { &l, &r }; for (size_t c = 0; c < 2; ++c) { double y = 0; for (size_t k = 0; k < 5; ++k) y += gain[k] * f[c][k].band (*x[c]) * (k & 1 ? -1 : 1); *x[c] = 2.4 * y; }
    }
    double fs = 48000, sm = 0, ring = 0, gain[5] {}; int type = 0; std::array<std::array<Svf, 5>, 2> f; Lfo lfo; Glide where; std::array<Line, 2> line; std::array<Pole, 2> damp;
};

// ================================================================== spaces
// Sixteen cross-fed delays behind a smearing stage. Decay is exact in the mids; highs fade sooner above Highs.
class VerbFx : public Fx
{
public:
    void start (Arena& a, double sampleRate, int t) override
    {
        fs = sampleRate; type = t; const double lo = type == RoomVerb ? 9 : type == PlateVerb ? 14 : type == Cathedral ? 43 : 29, hi = type == RoomVerb ? 31 : type == PlateVerb ? 47 : type == Cathedral ? 127 : 89;
        for (size_t i = 0; i < 16; ++i) { base[i] = lo * std::pow (hi / lo, (i + 0.37 * std::sin (i * 2.4)) / 15.4) * 0.001 * fs; line[i].take (a, base[i] * 1.5 + 80); low[i] = Filter1(); ph[i] = i / 16.0; }
        for (auto& p : pre) p.take (a, 0.26 * fs + 0.12 * fs); const double ap[] { 1.9, 2.7, 4.1, 6.3 }; const double big = type == PlateVerb ? 1.6 : type == RoomVerb ? 1 : 2; for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < 4; ++i) { smear[c][i].len = std::floor ((ap[i] + 0.23 * (double) c) * big * 0.001 * fs); smear[c][i].m.take (a, smear[c][i].len + 4); }
        for (auto& h : hp) h.clear(); key[0] = -1; size.clear(); wait.clear();
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        const double sz = size.to (v[1] * 0.01, 1 - std::exp (-n / (0.15 * fs)));
        if (key[0] != v[0] || key[1] != v[3] || key[2] != sz)
        {
            key[0] = v[0]; key[1] = v[3]; key[2] = sz; const double K = design::warp (std::min ((double) v[3], fs * 0.45), fs);
            for (size_t i = 0; i < 16; ++i) { len[i] = base[i] * sz; const double g = std::pow (10.0, -3 * len[i] / (fs * v[0])), h = std::pow (10.0, -3 * len[i] / (fs * v[0] * 0.25)) / g; low[i].c.n = 1; auto b = design::first (h, 1, 1, 1, K); b.b0 *= g; b.b1 *= g; low[i].c.s[0] = b; }
            level = 0.42 * std::sqrt (1 / std::min (6.0f, std::max (0.25f, v[0])));       // long tails pile up, so they start lower
        }
        for (auto& h : hp) h.set (v[4], 0.71, fs); const double depth = v[7] * 0.01 * 0.00035 * fs, k = glideFor (90, fs), early = type == PlateVerb ? 0 : type == RoomVerb ? 0.55 : 0.22; double mv[16], ms[16];
        for (size_t i = 0; i < 16; ++i) { mv[i] = depth * std::sin (2 * pi * ph[i]); ph[i] += n * (0.31 + 0.057 * (double) i) / fs; ph[i] -= std::floor (ph[i]); ms[i] = (depth * std::sin (2 * pi * ph[i]) - mv[i]) / n; }
        static const double et[6] { 0.0043, 0.0117, 0.0191, 0.0283, 0.0391, 0.0531 }, eg[6] { 0.8, -0.66, 0.55, 0.47, -0.4, 0.33 };
        for (int i = 0; i < n; ++i)
        {
            const double w = wait.to (v[2] * 0.001 * fs, k) + 1; pre[0].write (hp[0].high (l[i])); pre[1].write (hp[1].high (r[i])); double x[2] { pre[0].read (w), pre[1].read (w) }, e[2] { 0, 0 };
            if (early > 0) for (int j = 0; j < 6; ++j) { e[0] += eg[j] * pre[j & 1].read (w + et[j] * sz * fs * 1.0); e[1] += eg[j] * pre[1 - (j & 1)].read (w + et[j] * sz * fs * 1.13); }
            for (size_t c = 0; c < 2; ++c) for (auto& s : smear[c]) x[c] = s.run (x[c], 0.62);
            double y[16], ol = 0, orr = 0; for (size_t j = 0; j < 16; ++j) { y[j] = low[j].run (line[j].read (len[j] + depth + mv[j])); mv[j] += ms[j]; if (j & 1) orr += (j & 2 ? -y[j] : y[j]); else ol += (j & 2 ? -y[j] : y[j]); }
            for (int h = 1; h < 16; h *= 2) for (int a = 0; a < 16; a += 2 * h) for (int b = a; b < a + h; ++b) { const double p = y[b], q = y[b + h]; y[b] = p + q; y[b + h] = p - q; }
            for (size_t j = 0; j < 16; ++j) line[j].write (0.25 * y[j] + x[j & 1] * (j & 4 ? -1 : 1));
            ol = level * ol + early * 0.5 * e[0]; orr = level * orr + early * 0.5 * e[1]; const double m = 0.5 * (ol + orr), g = v[6] > 0 ? toGain (-v[6] * in.level[(size_t) i]) : 1, s = v[5] * 0.01; l[i] = g * lerp (m, ol, s); r[i] = g * lerp (m, orr, s);
        }
    }
private:
    double fs = 48000, level = 0.3, key[3] {}; int type = 0; std::array<Line, 16> line; std::array<double, 16> base {}, len {}, ph {}; std::array<Filter1, 16> low; std::array<Line, 2> pre; std::array<std::array<AllPass, 4>, 2> smear; std::array<Svf, 2> hp; Glide size, wait;
};

// Reverse and gated: a cloud of echoes whose loudness is drawn, not left to decay, so it stops exactly on time.
class CloudFx : public Fx
{
public:
    static constexpr int count = 320;
    void start (Arena& a, double sampleRate, int t) override
    {
        fs = sampleRate; type = t; Noise z; const double ap[] { 3.1, 5.3, 8.9 }; for (size_t c = 0; c < 2; ++c) { line[c].take (a, 2.05 * fs); lp[c].clear(); hp[c].clear(); for (size_t i = 0; i < 3; ++i) { smear[c][i].len = std::floor ((ap[i] + 0.31 * (double) c) * 0.001 * fs); smear[c][i].m.take (a, smear[c][i].len + 4); } for (int i = 0; i < count; ++i) { at[c][(size_t) i] = (float) ((i + z.uni()) / count); sign[c][(size_t) i] = z.uni() > 0.5 ? 1.0f : -1.0f; } }
        have[0] = -1; f = 1; now = 0;
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        if (have[0] < 0) { build (now, v); have[0] = v[0]; have[1] = v[1]; }
        else if ((v[0] != have[0] || v[1] != have[1]) && f >= 1) { build (1 - now, v); now = 1 - now; have[0] = v[0]; have[1] = v[1]; f = 0; }
        for (size_t c = 0; c < 2; ++c) { lp[c].set (v[2], 0.71, fs); hp[c].set (v[3], 0.71, fs); }
        for (int i = 0; i < n; ++i)
        {
            double x[2] { l[i], r[i] }, y[2]; for (size_t c = 0; c < 2; ++c) { x[c] = hp[c].high (x[c]); for (auto& s : smear[c]) x[c] = s.run (x[c], 0.55); line[c].write (x[c]); y[c] = sum ((size_t) now, c); if (f < 1) y[c] = lerp (sum ((size_t) (1 - now), c), y[c], f); y[c] = lp[c].low (y[c]); }
            f = std::min (1.0, f + 1 / (0.03 * fs)); const double m = 0.5 * (y[0] + y[1]), s = v[4] * 0.01, g = v[5] > 0 ? toGain (-v[5] * in.level[(size_t) i]) : 1; l[i] = g * lerp (m, y[0], s); r[i] = g * lerp (m, y[1], s);
        }
    }
private:
    void build (int which, const float* v)
    {
        double e = 0; auto& t = tap[(size_t) which]; for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < count; ++i) { const double u = at[c][i], d = type == ReverseVerb ? -v[1] * (1 - u) : -v[1] * u, g = toGain (d) * (type == ReverseVerb ? std::min (1.0, (1 - u) * 60) : 1); t[c][i] = { (uint32_t) std::max (0.0, u * v[0] * 0.001 * fs), (float) (g * sign[c][i]) }; e += g * g; }
        const float k = (float) (1.1 / std::sqrt (e / 2)); for (auto& c : t) for (auto& x : c) x.g *= k;
    }
    double sum (size_t w, size_t c) const { double s = 0; for (auto& x : tap[w][c]) s += x.g * line[c].at (x.d); return s; }
    struct T { uint32_t d; float g; }; std::array<std::array<std::array<T, count>, 2>, 2> tap {}; std::array<std::array<float, count>, 2> at {}, sign {};
    double fs = 48000, f = 1; float have[2] {}; int type = 0, now = 0; std::array<Line, 2> line; std::array<std::array<AllPass, 3>, 2> smear; std::array<Svf, 2> lp, hp;
};

// ================================================================== movement
class MoveFx : public Fx
{
public:
    void start (Arena& a, double sampleRate, int t) override
    {
        fs = sampleRate; type = t; for (auto& x : line) x.take (a, 0.6 * fs); for (auto& x : lfo) x.start(); for (auto& p : pole) p.z = 0; for (auto& s : svf) s.clear(); for (auto& c : stage) c.fill (0); fb[0] = fb[1] = 0; turn[0] = turn[1] = 0; spin = 0; osc = osc2 = 0; for (auto& c : hz) for (auto& s : c) s = {}; keep = { 0, 0 }; for (auto& g : gl) g.clear(); for (auto& u : up) u = {}; first = true;
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        switch (type) { case Doubler: return doubler (l, r, n, v); case Chorus: return chorus (l, r, n, v); case Flanger: return flanger (l, r, n, v, in); case Phaser: return phaser (l, r, n, v, in); case Tremolo: case AutoPan: return volume (l, r, n, v, in); case Rotary: return rotary (l, r, n, v); case RingMod: return ring (l, r, n, v, in); case FreqShift: return shift (l, r, n, v); case Vibrato: return vibrato (l, r, n, v, in); default: return; }
    }
private:
    // A delay swinging by a * sin (2 pi f t) bends the pitch by 2 pi f a, so this turns cents into seconds.
    static double swing (double cents, double hz_) { return (std::exp2 (cents / 1200) - 1) / (2 * pi * std::max (0.05, hz_)); }
    void doubler (double* l, double* r, int n, const float* v)
    {
        const double k = glideFor (60, fs), d = std::min (0.004, swing (v[2], v[3])) * fs, w = 0.5 + 0.5 * v[4] * 0.01; pole[0].set (v[5], fs); pole[1].set (v[5], fs);
        for (int i = 0; i < n; ++i) { const double x = 0.5 * (l[i] + r[i]); line[0].write (x); const double dd = gl[2].to (d, k), a = pole[0].low (line[0].read (gl[0].to (v[0] * 0.001 * fs, k) + dd * lfo[0].run (v[3], fs, 0))), b = pole[1].low (line[0].read (gl[1].to (v[1] * 0.001 * fs, k) + dd * lfo[1].run (v[3] * 1.17, fs, 0, 0.4))); l[i] = w * a + (1 - w) * b; r[i] = (1 - w) * a + w * b; }
    }
    void chorus (double* l, double* r, int n, const float* v)
    {
        const int m = 2 * ((int) v[2] + 1); const double w = v[3] * 0.01, norm = 1 / std::sqrt (m / 2.0), k = glideFor (60, fs); pole[0].set (v[4], fs); pole[1].set (v[4], fs);
        for (int i = 0; i < n; ++i) { line[0].write (l[i]); line[1].write (r[i]); double y[2] {}; const double d = gl[0].to (v[1] * 0.01 * 0.0035 * fs, k); for (int j = 0; j < m; ++j) { const double t = (0.009 + 0.0031 * j) * fs, s = lfo[(size_t) j].run (v[0] * (1 + 0.13 * j), fs, 0, j / (double) m); y[j & 1] += line[(size_t) (j & 1)].read (t + d * s); } for (size_t c = 0; c < 2; ++c) y[c] = norm * pole[c].low (y[c]); const double mid = 0.5 * (y[0] + y[1]); l[i] = lerp (mid, y[0], w); r[i] = lerp (mid, y[1], w); }
    }
    void flanger (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        lfo[0].lock ((int) v[0], in.clock); lfo[1].lock ((int) v[0], in.clock); const double hzz = Lfo::rate ((int) v[0], v[1], in.clock), k = glideFor (40, fs); double* x[] { l, r };
        for (int i = 0; i < n; ++i) { const double dep = gl[0].to (v[2] * 0.01 * 0.006 * fs, k), base = gl[1].to (v[4] * 0.001 * fs, k), ring_ = gl[2].to (v[3] * 0.01, k); for (size_t c = 0; c < 2; ++c) { const double s = 0.5 - 0.5 * lfo[c].run (hzz, fs, 0, c ? 0.25 * v[5] * 0.01 : 0), y = line[c].read (std::max (2.0, base + dep * s * s)); line[c].write (soft (x[c][i] + ring_ * y)); x[c][i] = y; } }
    }
    void phaser (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        static const int counts[] { 4, 6, 8, 12 }; const int m = counts[std::clamp ((int) v[5], 0, 3)]; lfo[0].lock ((int) v[0], in.clock); lfo[1].lock ((int) v[0], in.clock); const double hzz = Lfo::rate ((int) v[0], v[1], in.clock), k = glideFor (40, fs); double* x[] { l, r };
        for (int i = 0; i < n; ++i) { const double dep = gl[0].to (v[2] * 0.02, k), mid = gl[1].to (std::log2 (v[4]), k), g = gl[2].to (v[3] * 0.01, k); for (size_t c = 0; c < 2; ++c) { const double f = std::exp2 (mid + dep * lfo[c].run (hzz, fs, 0, c ? 0.25 * v[6] * 0.01 : 0)), t = std::tan (pi * std::min (f, fs * 0.45) / fs), a = (t - 1) / (t + 1); double y = x[c][i] + soft (g * fb[c]); for (int j = 0; j < m; ++j) { auto& z = stage[c][(size_t) j]; const double o = a * y + z; z = y - a * o; y = o; } fb[c] = y; x[c][i] = y; } }
    }
    void volume (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        lfo[0].lock ((int) v[0], in.clock); const double hzz = Lfo::rate ((int) v[0], v[1], in.clock);
        for (int i = 0; i < n; ++i) { const double s = lfo[0].run (hzz, fs, (int) v[3]), d = gl[0].to (v[2] * 0.01, glideFor (20, fs)); if (type == Tremolo) { const double g = 1 - d * (0.5 - 0.5 * s); l[i] *= g; r[i] *= g; } else { const double a = pi / 4 * (1 + d * s), m = 0.5 * (l[i] + r[i]) * d; l[i] = l[i] * (1 - d) + 1.414213562 * m * std::cos (a); r[i] = r[i] * (1 - d) + 1.414213562 * m * std::sin (a); } }
    }
    void rotary (double* l, double* r, int n, const float* v)
    {
        const double want = v[0] == 0 ? v[2] : v[0] == 1 ? v[1] : 0; if (first) { spin = want; first = false; }
        for (auto& s : svf) s.set (800, 0.5, fs); const double d = v[3] * 0.01, w = v[4] * 0.01, dr = 1 + v[5] * 0.04; static const double ear[2] { 0.0, 0.25 };
        for (int i = 0; i < n; ++i)
        {
            spin += (want - spin) * glideFor (want > spin ? 900 : 1500, fs); turn[0] += spin / fs; turn[1] += spin * 0.83 / fs; for (auto& t : turn) t -= std::floor (t);
            const double x = std::tanh (dr * 0.5 * (l[i] + r[i])) / dr; svf[0].run (x); const double lo = svf[0].lo, hi = svf[0].hi; line[0].write (hi); line[1].write (lo); double y[2];     // hi + lo with Q 0.5 adds back flat apart from phase
            for (int c = 0; c < 2; ++c) { const double e = ear[c] * w, h = std::sin (2 * pi * (turn[0] + e)), b = std::sin (2 * pi * (turn[1] + e)); y[c] = line[0].read (0.0011 * fs + 4 + d * 0.0009 * fs * h) * (1 - d * 0.55 * (0.5 + 0.5 * h)) - line[1].read (0.0011 * fs + 4 + d * 0.0003 * fs * b) * (1 - d * 0.3 * (0.5 + 0.5 * b)); }
            l[i] = 1.15 * y[0]; r[i] = 1.15 * y[1];
        }
    }
    void ring (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        lfo[0].lock ((int) v[2], in.clock); const double hzz = Lfo::rate ((int) v[2], v[3], in.clock);
        for (int i = 0; i < n; ++i) { const double f = std::exp2 (gl[0].to (std::log2 (v[0]), glideFor (20, fs)) + v[4] / 12 * lfo[0].run (hzz, fs, 0)); osc += f / fs; osc -= std::floor (osc); const double s = std::sin (2 * pi * osc), g = v[1] > 0.5f ? std::tanh (s * std::min (12.0, 0.08 * fs / f)) : 1.25 * s; l[i] *= g; r[i] *= g; }
    }
    struct H { double x1 = 0, x2 = 0, y1 = 0, y2 = 0; double run (double x, double a) { const double y = a * (x + y2) - x2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; } };
    void shift (double* l, double* r, int n, const float* v)
    {
        // Two all-pass chains 90 degrees apart (the well-known Niemitalo coefficients), then one-sided modulation
        static const double A[4] { 0.4794008655888399, 0.8762184935393101, 0.9765975895081993, 0.9974992559355491 }, B[4] { 0.1617584983677011, 0.7330289323414904, 0.9453497003291133, 0.9905991566845292 }; double* x[] { l, r };
        for (int i = 0; i < n; ++i)
        {
            osc += gl[0].to (v[0] + v[3], glideFor (20, fs)) / fs; osc -= std::floor (osc); const double co = std::cos (2 * pi * osc), si = std::sin (2 * pi * osc), g = gl[1].to (v[1] * 0.01, glideFor (20, fs)), t = gl[2].to (v[2] * 0.001 * fs, glideFor (60, fs));
            for (size_t c = 0; c < 2; ++c) { double a = x[c][i] + (g > 0 ? soft (g * line[c].read (t)) : 0), b = keep[c]; keep[c] = a; for (size_t j = 0; j < 4; ++j) { b = hz[c][j].run (b, A[j]); a = hz[c][j + 4].run (a, B[j]); } const double y = b * co + a * si; line[c].write (y); x[c][i] = y; }
        }
    }
    void vibrato (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        lfo[0].lock ((int) v[0], in.clock); const double hzz = Lfo::rate ((int) v[0], v[1], in.clock), d = std::min (0.02, swing (v[2], hzz)) * fs;
        for (int i = 0; i < n; ++i) { line[0].write (l[i]); line[1].write (r[i]); const double dd = gl[0].to (d, glideFor (60, fs)), t = 3 + 0.021 * fs + dd * lfo[0].run (hzz, fs, (int) v[3]); l[i] = line[0].read (t); r[i] = line[1].read (t); }
    }
    double fs = 48000, spin = 0, osc = 0, osc2 = 0, fb[2] {}, turn[2] {}; bool first = true; int type = 0; std::array<Line, 2> line; std::array<Lfo, 6> lfo; std::array<Pole, 2> pole; std::array<Svf, 2> svf; std::array<std::array<double, 12>, 2> stage {}; std::array<std::array<H, 8>, 2> hz; std::array<double, 2> keep {}; std::array<Glide, 4> gl; std::array<Up4<97>, 1> up;
};

// ================================================================== drive
// Four times oversampled where the bend would otherwise fold back as harsh tones.
class DriveFx : public Fx
{
public:
    static constexpr int taps = 129;
    static int delay (int t, double fs) { return t == Crusher ? 0 : t == Tape ? 32 + flutterRoom (fs) : 32; }
    static int flutterRoom (double fs) { return (int) (0.00026 * fs) + 3; }          // samples the wobble needs to move in
    int latency (int t) const override { return delay (t, fs); }
    void start (Arena& a, double sampleRate, int t) override { fs = sampleRate; type = t; for (auto& u : up) u = {}; for (auto& d : down) d = {}; for (auto& x : lp) x.clear(); for (auto& x : hp) x.clear(); bump = {}; key = -1; dcX = dcY = { 0, 0 }; env = 0; gate = 0; held = { 0, 0 }; clock = 1; was = { 0.3, 0.3 }; area[0] = area[1] = 0.3 + std::log1p (std::exp (-0.6)); for (auto& w : lfo) w.start(); for (auto& x : line) if (type == Tape) x.take (a, 0.02 * fs); for (auto& g : gl) g.clear(); mean[0] = mean[1] = 0; }
    void process (double* l, double* r, int n, const float* v, const FxInput&) override
    {
        double* x[] { l, r }; const double k = glideFor (20, fs);
        if (type == Crusher) return crush (l, r, n, v);
        const double top = type == Tape ? v[1] : v[2], lows = type == Tape ? 25 : v[3]; for (size_t c = 0; c < 2; ++c) { lp[c].set (top, 0.71, fs); hp[c].set (lows, 0.71, fs); }
        if (type == Tape && key != v[2]) { key = v[2]; Band b; b.type = Bell; b.freq = 90; b.gain = v[2]; b.q = 0.7f; for (auto& f : bump) f.c = design::make (b, 1, fs); }
        for (int i = 0; i < n; ++i)
        {
            const double d = gl[0].to (v[0] * 0.01, k), lean = type == Tube ? gl[1].to (v[1] * 0.01, k) : 0; double in = 0, out = 0;
            if (type == Fuzz) { const double p = std::max (std::abs (l[i]), std::abs (r[i])); env += (p - env) * glideFor (p > env ? 1 : 60, fs); gate += ((toDb (env) > v[1] ? 1.0 : 0.0) - gate) * glideFor (toDb (env) > v[1] ? 2 : 25, fs); }
            const double pre = type == Fuzz ? 6 + 90 * d * d : type == Tube ? 1 + 14 * d * d : 1 + 7 * d * d, bias = lean * 0.7, tb = std::tanh (bias), slope = 1 - tb * tb;
            for (size_t c = 0; c < 2; ++c)
            {
                double o[4], y = x[c][i]; in += y * y; if (type == Fuzz) y = hp[c].high (y); up[c].process (y, o);
                for (double& s : o) { const double z = pre * s; if (type == Tape) { const double q = z / (1 + 0.3 * std::abs (z)); s = std::tanh (q) ; } else if (type == Tube) s = (std::tanh (z + bias) - tb) / slope; else { const double q = z + 0.3, F = std::abs (q) + std::log1p (std::exp (-2 * std::abs (q))), dq = q - was[c]; s = 0.9 * (std::abs (dq) > 1e-5 ? (F - area[c]) / dq : std::tanh (0.5 * (q + was[c]))) - 0.9 * 0.2913126; was[c] = q; area[c] = F; } /* the exact average between samples: far fewer false tones */ }
                y = down[c].process (o); const double z = y - dcX[c] + (1 - 2 * pi * 8 / fs) * dcY[c]; dcX[c] = y; dcY[c] = z; y = lp[c].low (z); if (type != Fuzz) y = type == Tube ? hp[c].high (y) : y; else y *= gate;
                if (type == Tape) { y = bump[c].run (y); line[c].write (y); }
                x[c][i] = y; out += y * y;
            }
            // Loudness going in equals loudness coming out, so more drive means more grit and not more volume
            const double kk = glideFor (400, fs); if (in > 1e-8) { mean[0] += (in - mean[0]) * kk; mean[1] += (out - mean[1]) * kk; } const double fix = mean[1] > 1e-10 ? std::clamp (std::sqrt (mean[0] / mean[1]), 0.02, 4.0) : 1 / pre, g = gl[2].to (fix, k); l[i] *= g; r[i] *= g;
            if (type == Tape) { const double w = v[3] * 0.01 * fs * (0.00022 * lfo[0].run (0.9, fs, 0) + 0.00002 * lfo[1].run (7.3, fs, 0)), t = flutterRoom (fs); l[i] = line[0].read (t + w) * g; r[i] = line[1].read (t + w) * g; }
        }
    }
private:
    void crush (double* l, double* r, int n, const float* v)
    {
        const double step = std::min (1.0, v[1] / fs), q = std::exp2 (v[0] - 1); double* x[] { l, r }; for (auto& f : lp) f.set (v[3], 0.71, fs);
        for (int i = 0; i < n; ++i) { clock += step * (1 + v[2] * 0.006 * noise.bi()); const bool tick = clock >= 1; if (tick) clock -= std::floor (clock); for (size_t c = 0; c < 2; ++c) { if (tick) held[c] = v[0] >= 15.95f ? x[c][i] : std::round (std::clamp (x[c][i], -1.0, 1.0) * q) / q; x[c][i] = v[3] > 19500 ? held[c] : lp[c].low (held[c]); } }
    }
    double fs = 48000, env = 0, gate = 0, clock = 1, mean[2] {}; float key = -1; int type = 0; std::array<Up4<taps>, 2> up; std::array<Down4<taps>, 2> down; std::array<Svf, 2> lp, hp; std::array<Filter1, 2> bump; std::array<double, 2> dcX {}, dcY {}, held {}, was {}, area {}; std::array<Lfo, 2> lfo; std::array<Line, 2> line; std::array<Glide, 3> gl; Noise noise;
};
}
