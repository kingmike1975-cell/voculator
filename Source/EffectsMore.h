#pragma once
// Rack effects, second half: talk box, stutter, tape stop, freeze, grain cloud, dropouts, distance and placement
// around the head. Everything here was written for this project. Same rules as Effects.h. No JUCE.
#include "Effects.h"
#include "Vocoder.h"

namespace voculator
{
// ================================================================== talk box
// Measures the shape of the mouth 200 times a second (linear prediction) and plays an oscillator through it.
class TalkFx : public Fx
{
public:
    static constexpr int order = 16;
    static int every (double fs) { return std::max (1, (int) std::lround (fs / 15500)); }                    // it works on a slower copy of the voice, up to about 6.5 kHz
    static int winOf (double fs) { return (int) (0.030 * fs / every (fs)); } static int hopOf (double fs) { return (int) (0.005 * fs / every (fs)); }
    static int delay (double fs) { return (winOf (fs) / 2 + hopOf (fs)) * every (fs) + (int) (0.0006 * fs); }
    int latency (int) const override { return delay (fs); }
    void start (Arena& a, double sampleRate, int) override
    {
        fs = sampleRate; D = every (fs); low = fs / D; win = winOf (fs); hop = hopOf (fs); past.take (a, win + 8); high.take (a, delay (fs) + 8); shape = a.take ((size_t) win); if (shape != nullptr) for (int i = 0; i < win; ++i) shape[i] = (float) (0.5 - 0.5 * std::cos (2 * pi * (i + 0.5) / win));
        const double q[] { 0.5098, 0.6013, 0.9, 2.5629 }; for (size_t i = 0; i < 4; ++i) { down[i].clear(); up[i].clear(); down[i].set (std::min (6400.0, low * 0.42), q[i], fs); up[i].set (std::min (6400.0, low * 0.42), q[i], fs); } for (auto& h : hp) { h.clear(); h.set (5200, 0.71, fs); }
        k = kTo = kStep = b = {}; g = gTo = gStep = v = vStep = x1 = e1 = y1 = 0; tick = count = 0; note = -1; osc.reset();
    }
    void process (double* l, double* r, int n, const float* p, const FxInput& in) override
    {
        const int plays = (int) p[0], wave = (int) p[4] == 1 ? PulseWave : SawWave; const double clear = p[5] * 0.01;
        if (plays == 0) want = p[1]; else { if (note < 0) want = p[1]; if (in.voiceHz > 0) { const double s = noteOf (in.voiceHz); if (plays == 1) want = s; else if (std::abs (s - want) > 0.6 || want != std::round (want)) want = std::round (s); } }
        const double glide = p[3] < 1 ? 1 : glideFor (p[3] * 0.4, low); const int late = delay (fs);
        for (int i = 0; i < n; ++i)
        {
            const double x = 0.5 * (l[i] + r[i]); high.write (hp[1].high (hp[0].high (x))); double d = x; for (auto& f : down) d = f.low (d); double y = 0;
            if (++tick >= D)
            {
                tick = 0; past.write (d - 0.95 * x1); x1 = d; if (++count >= hop) { count = 0; measure(); }
                note = note < 0 ? want : note + (want - note) * glide; const double hz = std::clamp (hzOf (note + p[2]), 20.0, 2000.0), o = osc.run (hz, low, wave, 0.5); double e = (o - 0.95 * e1) / std::sqrt ((wave == PulseWave ? 8 : 4) * hz / low * 0.9); e1 = o;
                v += vStep; g += gStep; const double breath = (1 - v) * std::min (1.0, clear * 1.6); e = (e * std::sqrt (std::max (0.0, v)) + 1.73 * noise.bi() * breath) * g;
                for (size_t j = order; j-- > 0;) { k[j] += kStep[j]; e -= k[j] * b[j]; if (j + 1 < order) b[j + 1] = k[j] * e + b[j]; } b[0] = e;
                y1 = e + 0.95 * y1; y = y1 * D;
            }
            for (auto& f : up) y = f.low (y); y = soft (y + clear * high.at ((uint32_t) late)); l[i] = r[i] = y;
        }
    }
private:
    void measure()
    {
        double c[order + 1]; for (int lag = 0; lag <= order; ++lag) { double s = 0; for (int i = lag; i < win; ++i) s += (double) shape[i] * past.at ((uint32_t) i) * shape[i - lag] * past.at ((uint32_t) (i - lag)); const double w = 2 * pi * 45 * lag / low; c[lag] = s * std::exp (-0.5 * w * w); }
        const double first = c[1] / (c[0] + 1e-12); c[0] = c[0] * 1.00005 + 1e-9; double a[order + 1] { 1 }, e = c[0]; std::array<double, order> to {};
        for (int i = 1; i <= order; ++i) { double s = c[i]; for (int j = 1; j < i; ++j) s += a[j] * c[i - j]; const double q = std::clamp (-s / e, -0.998, 0.998); double t[order + 1]; for (int j = 1; j < i; ++j) t[j] = a[j] + q * a[i - j]; for (int j = 1; j < i; ++j) a[j] = t[j]; a[i] = q; e *= 1 - q * q; to[(size_t) i - 1] = q; }
        gTo = std::sqrt (std::max (0.0, e - 1e-9) / (0.375 * win)); const double h = 1.0 / hop, voiced = clamp01 ((first + 0.35) / 0.35); for (size_t j = 0; j < order; ++j) kStep[j] = (to[j] - k[j]) * h; gStep = (gTo - g) * h; vStep = (voiced - v) * h;
    }
    double fs = 48000, low = 16000, g = 0, gTo = 0, gStep = 0, v = 0, vStep = 0, x1 = 0, e1 = 0, y1 = 0, note = -1, want = 45; int D = 3, win = 480, hop = 80, tick = 0, count = 0; float* shape = nullptr; Line past, high; std::array<Svf, 4> down, up; std::array<Svf, 2> hp; std::array<double, order> k {}, kTo {}, kStep {}, b {}; Osc osc; Noise noise;
};

// ================================================================== stutter, tape stop, grain cloud, dropouts
class GlitchFx : public Fx
{
public:
    static constexpr int most = 48;
    void start (Arena& a, double sampleRate, int t) override
    {
        fs = sampleRate; type = t; for (auto& x : line) x.take (a, type == Dropouts ? 0.05 * fs : 4.1 * fs); g = 0; left = 0; len = 0; step = -1; held = false; until = 0; mode = Live; place = 0; u = 0; join = 0; next = 0; for (auto& q : grain) q.on = false; for (auto& f : lp) f.clear(); level = 1; hear = 1; env = 0; loud.clear();
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override { switch (type) { case Stutter: stutter (l, r, n, v, in); break; case TapeStop: tape (l, r, n, v); break; case Grains: grains (l, r, n, v, in); break; default: drop (l, r, n, v); } }
private:
    // The line records what is heard, so a caught piece goes round by itself and every seam after the first is perfect.
    void stutter (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        static constexpr int times[] { 2, 3, 4, 6, 8 }; const int count = times[std::clamp ((int) v[2], 0, 4)], beat = (int) v[0]; const double T = std::clamp (noteSeconds (beat, v[1] * 0.001, in.clock) * fs, 0.005 * fs, line[0].longest() * 0.95), dip = toGain (-v[4]), edge = 1 / (0.003 * fs), perBeat = in.clock.bpm / (60 * fs), slot = beat > 0 ? noteBeats (beat) * count : 0; const bool now = v[5] > 0.5f, song = beat > 0 && in.clock.playing;
        for (int i = 0; i < n; ++i)
        {
            if (now && ! held) { len = (int) T; left = 1; } held = now;                  // Hold: the piece that just went by
            bool fresh = false; if (song) { const double s = std::floor ((in.clock.ppq + i * perBeat) / slot + 1e-9); fresh = s != step; step = s; } else if (--next <= 0) { next = T * count; fresh = true; }
            if (fresh && ! held && left <= 0 && noise.uni() * 100 < v[3]) { len = (int) T; wait = len; left = len * count; }
            const bool loop = held || (left > 0 && wait <= 0); if (left > 0) { --left; if (wait > 0) --wait; }
            g = loop ? std::min (1.0, g + edge) : std::max (0.0, g - edge); const double f = g * g * (3 - 2 * g); const auto ago = (uint32_t) std::max (0, len - 1); double* x[] { l, r };
            for (size_t c = 0; c < 2; ++c) { const double y = g > 0 ? lerp (x[c][i], dip * line[c].at (ago), f) : x[c][i]; line[c].write (y); x[c][i] = y; }
        }
    }
    enum { Live, Slowing, Leaving, Starting, Joining };
    void tape (double* l, double* r, int n, const float* v)
    {
        const bool stop = v[0] > 0.5f; const double quick = 1 / (0.010 * fs), blend = 1 / (0.020 * fs);
        for (int i = 0; i < n; ++i)
        {
            line[0].write (l[i]); line[1].write (r[i]);
            // Each change of mind waits until the last cross-fade is done, then fades out, so flicking the switch never clicks
            if (stop && mode == Live) { mode = Slowing; u = 0; place = 0; fresh_ = 0; from = 1; }
            if ((! stop && mode == Slowing && fresh_ >= 1) || (stop && mode == Starting)) { mode = Leaving; hear = 1; }
            if (mode == Live) continue; double s = 1, a = 1;
            if (mode == Slowing) { u = std::min (1.0, u + 1 / (v[1] * fs)); s = std::pow (1 - u, v[3]); a = std::min (1.0, s / 0.12); fresh_ = std::min (1.0, fresh_ + quick); hear = 1; speed = s; }
            else if (mode == Leaving) { s = speed; a = std::min (1.0, s / 0.12); hear -= quick; if (hear <= 0) { hear = 0; if (stop) { mode = Slowing; u = 0; place = 0; fresh_ = 0; from = 0; } else { mode = Starting; u = 0; place = 0; } } }
            else if (mode == Starting) { u = std::min (1.0, u + 1 / (v[2] * fs)); s = speed = u; a = std::min (1.0, s / 0.12); hear = 1; if (u >= 1) { mode = Joining; join = 0; } }
            else if (mode == Joining) { join += blend; if (join >= 1) { mode = Live; continue; } }
            place = std::min (line[0].longest(), place + 1 - s); a = a * a * (3 - 2 * a) * hear * hear * (3 - 2 * hear); const double fr = fresh_ * fresh_ * (3 - 2 * fresh_), jo = join * join * (3 - 2 * join); double* x[] { l, r };
            for (size_t c = 0; c < 2; ++c) { const double y = a > 0 ? a * line[c].read (place + 1) : 0; x[c][i] = mode == Joining ? lerp (y, x[c][i], jo) : mode == Slowing && fresh_ < 1 ? lerp (from * x[c][i], y, fr) : y; }
        }
    }
    struct Grain { bool on = false; double at = 0, rate = 1, phase = 0, step = 0, gl = 0, gr = 0; };
    void grains (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        const double size = v[0] * 0.001 * fs, most_ = line[0].longest(), k = glideFor (30, fs), spread = v[6] * 0.01; const bool hold = v[9] > 0.5f; for (auto& f : lp) f.set (v[7], 0.71, fs);
        const double want = 1.25 / std::sqrt (std::max (1.0, v[0] * 0.001 * v[1] * 0.375 * 2));       // many at once are each quieter
        for (int i = 0; i < n; ++i)
        {
            if (! hold) { line[0].write (l[i]); line[1].write (r[i]); } const double f = loud.to (want, k);
            if (--next <= 0)
            {
                next = fs / v[1] * (0.4 + 1.2 * noise.uni()); for (auto& q : grain) if (! q.on)
                {
                    q.on = true; const bool back = noise.uni() * 100 < v[5]; const double p = std::exp2 ((v[3] + v[4] * noise.bi()) / 12); q.rate = back ? -p : p; q.phase = 0; q.step = 1 / size;
                    const double drift = (hold ? 0 : 1) - q.rate, need = 3 + std::max (0.0, -drift * size); q.at = need + noise.uni() * v[2] * 0.001 * fs; q.at = std::clamp (q.at, need, std::max (need, most_ - 4 - std::max (0.0, drift * size))); const double pan = noise.bi() * spread; q.gl = std::sqrt (0.5 * (1 - pan)) * 1.414; q.gr = std::sqrt (0.5 * (1 + pan)) * 1.414; break;
                }
            }
            double a = 0, b = 0; for (auto& q : grain) if (q.on) { const double w = q.phase * (1 - q.phase) * 4, e = w * w, x = e * line[0].read (q.at), y = e * line[1].read (q.at); a += q.gl * x; b += q.gr * y; q.at += (hold ? 0 : 1) - q.rate; q.phase += q.step; if (q.phase >= 1) q.on = false; }
            const double d = v[8] > 0 ? toGain (-v[8] * in.level[(size_t) i]) : 1; l[i] = d * lp[0].low (soft (a * f)); r[i] = d * lp[1].low (soft (b * f));
        }
    }
    void drop (double* l, double* r, int n, const float* v)
    {
        const double lo = std::min (v[1], v[2]), hi = std::max (v[1], v[2]), edge = 1 / (0.0015 * fs), low = v[3] >= 59.9f ? 0 : toGain (-v[3]), slow = glideFor (200, fs); const int fill = (int) v[4], loop = (int) (0.012 * fs); double* x[] { l, r };
        for (int i = 0; i < n; ++i)
        {
            if (until > 0) { if (--until <= 0) next = std::max (0.004 * fs, -std::log (1 - 0.999 * noise.uni()) * std::max (0.0, fs / v[0] - 0.0005 * (lo + hi) * fs)); } else if (--next <= 0) until = (lo + (hi - lo) * noise.uni()) * 0.001 * fs;
            g = until > 0 ? std::min (1.0, g + edge) : std::max (0.0, g - edge); const double p = 0.5 * (l[i] * l[i] + r[i] * r[i]); if (until <= 0) env += (p - env) * slow; const double hiss = fill == 2 ? 0.5 * std::sqrt (env) * noise.bi() : 0;
            for (size_t c = 0; c < 2; ++c) { const double y = fill == 1 ? line[c].at ((uint32_t) loop - 1) : 0, heard = lerp (x[c][i], y, g); line[c].write (heard); x[c][i] = lerp (x[c][i], low * x[c][i] + (1 - low) * (fill == 1 ? heard : hiss), g); }
        }
    }
    double fs = 48000, g = 0, step = -1, next = 0, place = 0, u = 0, join = 0, hear = 1, fresh_ = 1, from = 1, speed = 1, level = 1, env = 0, until = 0; int type = 0, left = 0, len = 0, wait = 0, mode = Live; bool held = false; std::array<Line, 2> line; std::array<Grain, most> grain; std::array<Svf, 2> lp; Glide loud; Noise noise;
};

// ================================================================== freeze
// Takes two looks at the voice a moment apart. How strong each frequency is and how fast it turns is all it needs to
// go on for ever, without a loop.
class FreezeFx : public Fx
{
public:
    void prepare (double rate) override { N = 1024; while (N < 0.085 * rate) N *= 2; hop = N / 4; if (fft.n != N) { fft.prepare (N); for (auto* q : { &re, &im, &win }) q->assign ((size_t) N, 0.0); for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos (2 * pi * i / N); } }
    void start (Arena& a, double sampleRate, int) override
    {
        fs = sampleRate; for (size_t c = 0; c < 2; ++c) { past[c].take (a, N + hop + 8); out[c] = a.take ((size_t) N); mag[c] = a.take ((size_t) N / 2 + 1); turn[c] = a.take ((size_t) N / 2 + 1); ph[c] = a.take ((size_t) N / 2 + 1); lp[c].clear(); hp[c].clear(); }
        held = has = false; count = 0; at = 0; e = 0; seen = 0;
    }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        const bool hold = v[0] > 0.5f; const double fall = std::exp (-6.9 / (v[2] * fs)), rise = glideFor (15, fs), s = v[5] * 0.01; for (size_t c = 0; c < 2; ++c) { lp[c].set (v[3], 0.71, fs); hp[c].set (v[4], 0.71, fs); }
        for (int i = 0; i < n; ++i)
        {
            past[0].write (l[i]); past[1].write (r[i]); if (seen < N + hop) ++seen; if (hold && ! held && seen >= N + hop) { grab(); has = true; if (e < 1e-4) count = 0; held = true; } if (! hold) held = false;
            if (has && --count <= 0) { count = hop; if (e > 1e-5 || held) spin (v[1] * 0.01); }
            e = held ? e + (1 - e) * rise : e * fall; double y[2]; for (size_t c = 0; c < 2; ++c) { y[c] = e * hp[c].high (lp[c].low (out[c][at])); out[c][at] = 0; } at = (at + 1) & (N - 1);
            const double m = 0.5 * (y[0] + y[1]), d = v[6] > 0 ? toGain (-v[6] * in.level[(size_t) i]) : 1; l[i] = d * lerp (m, y[0], s); r[i] = d * lerp (m, y[1], s);
        }
    }
private:
    void look (int ago) { for (int i = 0; i < N; ++i) { const auto k = (uint32_t) (ago + N - 1 - i); re[(size_t) i] = win[(size_t) i] * past[0].at (k); im[(size_t) i] = win[(size_t) i] * past[1].at (k); } fft.run (re.data(), im.data()); }
    void split (int k, double* a, double* b) const { const auto p = (size_t) k, q = (size_t) ((N - k) & (N - 1)); a[0] = 0.5 * (re[p] + re[q]); a[1] = 0.5 * (im[p] - im[q]); b[0] = 0.5 * (im[p] + im[q]); b[1] = 0.5 * (re[q] - re[p]); }
    void grab()
    {
        look (hop); for (int k = 0; k <= N / 2; ++k) { double a[2], b[2]; split (k, a, b); turn[0][k] = (float) std::atan2 (a[1], a[0]); turn[1][k] = (float) std::atan2 (b[1], b[0]); }
        look (0); for (int k = 0; k <= N / 2; ++k) { double q[2][2]; split (k, q[0], q[1]); for (size_t c = 0; c < 2; ++c) { const double p = std::atan2 (q[c][1], q[c][0]); mag[c][k] = (float) std::hypot (q[c][0], q[c][1]); turn[c][k] = (float) (p - turn[c][k]); ph[c][k] = (float) p; } }
    }
    void spin (double shimmer)
    {
        // Left and right are two real sounds, so one transform makes both: left + i * right
        std::fill (re.begin(), re.end(), 0.0); std::fill (im.begin(), im.end(), 0.0);
        for (int k = 1; k < N / 2; ++k)
        {
            double q[2][2]; for (size_t c = 0; c < 2; ++c) { double p = ph[c][k] + turn[c][k] + shimmer * 1.6 * noise.bi(); p -= 2 * pi * std::floor (p / (2 * pi)); ph[c][k] = (float) p; q[c][0] = mag[c][k] * std::cos (p); q[c][1] = mag[c][k] * std::sin (p); }
            const auto a = (size_t) k, b = (size_t) (N - k); re[a] = q[0][0] - q[1][1]; im[a] = q[0][1] + q[1][0]; re[b] = q[0][0] + q[1][1]; im[b] = q[1][0] - q[0][1];
        }
        for (int i = 0; i < N; ++i) im[(size_t) i] = -im[(size_t) i]; fft.run (re.data(), im.data()); const double g = (1 + 0.35 * shimmer) / (1.5 * N); for (int i = 0; i < N; ++i) { const auto k = (size_t) ((at + i) & (N - 1)); out[0][k] += (float) (g * win[(size_t) i] * re[(size_t) i]); out[1][k] -= (float) (g * win[(size_t) i] * im[(size_t) i]); }
    }
    double fs = 48000, e = 0; int N = 4096, hop = 1024, count = 0, at = 0, seen = 0; bool held = false, has = false; Fourier fft; std::vector<double> re, im, win; std::array<Line, 2> past; float *out[2] {}, *mag[2] {}, *turn[2] {}, *ph[2] {}; std::array<Svf, 2> lp, hp; Noise noise;
};

// ================================================================== distance and direction
class PlaceFx : public Fx
{
public:
    void start (Arena& a, double sampleRate, int t) override { fs = sampleRate; type = t; if (type == Distance) room.start (a, fs, RoomVerb); else mono.take (a, 0.01 * fs); for (auto& f : lp) f.clear(); for (auto& f : near_) f = {}; for (auto& e : ear) e = {}; for (auto* g : { &gd, &gr, &gb }) g->clear(); lfo.start(); dc = 0; }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override { if (type == Distance) distance (l, r, n, v, in); else around (l, r, n, v, in); }
    static double topOf (double metres, double air) { return 20000 / (1 + air * 0.14 * std::max (0.0, metres - 1)); }
private:
    void distance (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        // What reaches you directly halves with every doubling. What the room sends back hardly changes: at Room 50% the two
        // are equal about 3 metres away. 0.42 undoes the measured gain of the room.
        const double d = v[0], real = 1 / std::max (0.35, d), back = 0.6 * v[1] * 0.01, all = std::sqrt (real * real + back * back), lift = std::pow (std::max (1.0, 1 / all), 1 - v[3] * 0.01), k = glideFor (30, fs), body = d < 1 ? 5 * std::log2 (1 / d) / 2.3 : 0, down = d < 1 ? std::pow (std::min (1.0, 1 / all), 1 - v[3] * 0.01) : 1;
        for (auto& f : lp) f.set (std::min (topOf (d, v[4] * 0.01), fs * 0.45), 0.6, fs); for (auto& p : near_) p.set (160, fs); double wl[chunk], wr[chunk];
        for (int i = 0; i < n; ++i) { l[i] = lp[0].low (l[i]); r[i] = lp[1].low (r[i]); wl[i] = wr[i] = 0.5 * (l[i] + r[i]); }
        const float set[] { v[2], (float) std::min (150.0, 45 + 12 * std::sqrt (d)), (float) std::max (0.0, 14 - 2 * d), 7000, 120, 100, 0, 15 }; room.process (wl, wr, n, set, in);
        for (int i = 0; i < n; ++i) { const double a = gd.to (real * lift * down, k), b = gr.to (back * lift * down * 0.42, k), h = gb.to (toGain (body) - 1, k); l[i] = a * (l[i] + h * near_[0].low (l[i])) + b * wl[i]; r[i] = a * (r[i] + h * near_[1].low (r[i])) + b * wr[i]; }
    }
    // A head as a ball 17.5 cm wide: the far ear hears later and duller. Sounds from behind and above lose what the outer ear adds in front.
    struct Ear { Pole shade, back; Svf dent; double wait = -1, a = 1, b = 0, c = 0; };
    void around (double* l, double* r, int n, const float* v, const FxInput& in)
    {
        const int by = (int) v[2], beat = (int) v[3]; const double hz = Lfo::rate (beat, v[4], in.clock), S = v[5] * 0.01; if (by == 0) lfo.start(); else lfo.lock (beat, in.clock); lfo.p += hz * n / fs; lfo.p -= std::floor (lfo.p);
        const double turn = by == 1 ? 360 * lfo.p : by == 2 ? 80 * std::sin (2 * pi * lfo.p) : 0, az = (v[0] + turn) * pi / 180, el = v[1] * pi / 180, side = std::sin (az) * std::cos (el), front = std::cos (az) * std::cos (el), k = glideFor (8, fs), R = 0.0875 / 343;
        double wait[2], a[2]; const double behind = S * clamp01 (-front) * 0.55, up = S * std::max (0.0, std::sin (el)), dent = S * 0.75 * clamp01 (1 - 0.5 * std::abs (side)) * (0.35 + 0.65 * clamp01 (0.6 + front)), at_ = 7200 + 3600 * std::sin (el);
        for (int c = 0; c < 2; ++c) { const double t = std::acos (std::clamp (c ? side : -side, -1.0, 1.0)); wait[c] = S * R * (t < pi / 2 ? 1 - std::cos (t) : 1 + t - pi / 2) * fs + 2; a[c] = lerp (1, 1.05 + 0.95 * std::cos (std::min (t / 2.618, 1.0) * pi), S); }
        for (int c = 0; c < 2; ++c) { auto& e = ear[(size_t) c]; e.shade.set (343 / (2 * pi * 0.0875) * 2, fs); e.back.set (3000, fs); e.dent.set (at_, 2.2, fs); if (e.wait < 0) { e.wait = wait[c]; e.a = a[c]; e.b = behind; e.c = dent; } }
        for (int i = 0; i < n; ++i)
        {
            mono.write (0.5 * (l[i] + r[i])); double* x[] { l, r };
            for (size_t c = 0; c < 2; ++c) { auto& e = ear[c]; e.wait += (wait[c] - e.wait) * k; e.a += (a[c] - e.a) * k; e.b += (behind * (1 - 0.4 * up) - e.b) * k; e.c += (dent - e.c) * k; double y = mono.read (e.wait); y += (e.a - 1) * e.shade.high (y); y -= e.b * e.back.high (y); y -= e.c * e.dent.band (y); x[c][i] = y; }
        }
    }
    double fs = 48000, dc = 0; int type = 0; VerbFx room; Line mono; std::array<Svf, 2> lp; std::array<Pole, 2> near_; std::array<Ear, 2> ear; Glide gd, gr, gb; Lfo lfo;
};
}
