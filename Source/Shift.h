#pragma once
// The two ways of changing a voice's pitch. Plain C++, no JUCE.
//
// Cycles + CyclePlayer: cuts the voice at each vibration of the vocal cords and lays the pieces out closer together or
// further apart (the method known as PSOLA). Short delay, formants stay where they were, and exact: with no change
// asked for, the output is the input. Used for tuning everywhere, and for everything in Live.
// Stretch: Signalsmith Stretch (MIT licence), which works on long blocks. Better for large shifts. Used in Quality.
#include "Pitch.h"
#include "signalsmith-stretch/signalsmith-stretch.h"

namespace voculator
{
// Reads between samples with a 16-point windowed sinc
struct Sinc
{
    static constexpr int half = 8, fine = 256; std::vector<float> t;
    Sinc() : t ((size_t) (fine + 1) * half * 2) { for (int f = 0; f <= fine; ++f) for (int i = 0; i < half * 2; ++i) { const double x = i - half + 1 - (double) f / fine, w = std::abs (x) >= half ? 0 : 0.5 + 0.5 * std::cos (pi * x / half); t[(size_t) (f * half * 2 + i)] = (float) (w * (std::abs (x) < 1e-9 ? 1 : std::sin (pi * x) / (pi * x))); } }
    static const Sinc& get() { static const Sinc s; return s; }
};

class Cycles                                                    // remembers the voice and marks where each vibration sits
{
public:
    struct Mark { double at = 0, back = 1; bool voiced = false; };       // back = distance to the mark before
    void prepare (double sampleRate)
    {
        fs = sampleRate; size_t n = 4096; while ((double) n < 0.4 * fs) n *= 2; for (auto* b : { &l, &r, &g, &e }) b->assign (n, 0.0f); mask = n - 1; now = 0; marks.assign (1024, {}); made = 0; low.set (1200, 0.6, fs); low.clear(); env = 0; Sinc::get();
    }
    void write (double x, double y) { const double m = 0.5 * (x + y); const auto i = (size_t) now & mask; l[i] = (float) x; r[i] = (float) y; g[i] = (float) low.low (m); env += (m * m - env) * glideFor (0.7, fs); e[i] = (float) env; ++now; }
    int64_t written() const { return now; }
    const Mark& mark (int64_t k) const { return marks[(size_t) k & 1023]; }
    int64_t last() const { return made - 1; }
    // pitchAt (sample) gives a PitchFrame, sure up to the sample `known`. Marks everything that can be known by now.
    template <typename F> void find (F&& pitchAt, double known)
    {
        const double rest = 0.005 * fs; if (made == 0) { marks[0] = { 0, rest, false }; made = 1; }
        for (;;)
        {
            const auto prev = mark (made - 1); if (prev.at > known) return; const auto p = pitchAt (prev.at); Mark m; const double T = p.voiced ? fs / hzOf (p.note) : rest;
            if (p.voiced)
            {
                const double guess = prev.at + T; const int R = std::max (2, (int) (T * (prev.voiced ? 0.12 : 0.5))), H = (int) (T * 0.5); if (guess + R + H + 2 > (double) now) return;
                double best = -9, where = guess; if (! prev.voiced)          // the first vibration of a word: start at its strongest point
                { for (int d = -R; d <= R; ++d) { const double v = e[(size_t) std::llround (guess + d) & mask]; if (v > best) { best = v; where = guess + d; } } }
                else
                {
                    const auto a = (int64_t) std::llround (prev.at), b = (int64_t) std::llround (guess); const int hop = std::max (1, (int) (fs / 16000)); double top = 1e-12; for (int d = -R; d <= R; ++d) top = std::max (top, (double) e[(size_t) (b + d) & mask]);
                    auto score = [&] (int d, int by) { double ab = 0, aa = 1e-9, bb = 1e-9; for (int i = -H; i < H; i += by) { const double p_ = g[(size_t) (a + i) & mask], q = g[(size_t) (b + d + i) & mask]; ab += p_ * q; aa += p_ * p_; bb += q * q; } return ab / std::sqrt (aa * bb); };
                    int at = 0; for (int d = -R; d <= R; d += hop) { const double v = score (d, hop) + 0.04 * e[(size_t) (b + d) & mask] / top - 0.02 * std::abs (d) / R; if (v > best) { best = v; at = d; } }
                    double top2 = -9; int at2 = at; for (int d = at - hop; d <= at + hop; ++d) if (const double v = score (d, hop); v > top2) { top2 = v; at2 = d; }
                    const double y0 = score (at2 - 1, hop), y1 = score (at2, hop), y2 = score (at2 + 1, hop), den = y0 - 2 * y1 + y2; where = (double) (b + at2) + (den < -1e-12 ? std::clamp (0.5 * (y0 - y2) / den, -0.5, 0.5) : 0) + (prev.at - (double) a);
                }
                m = { where, where - prev.at, true };
            }
            else { if (prev.at + rest + 2 > (double) now) return; m = { prev.at + rest, rest, false }; }
            marks[(size_t) made & 1023] = m; ++made;
        }
    }
    void read (double t, double& x, double& y) const
    {
        const auto& s = Sinc::get(); t = std::clamp (t, (double) now - (double) mask + 16, (double) now - 1); const double f = std::floor (t); const auto i = (int64_t) f; const double p = (t - f) * Sinc::fine; const int k = (int) p; const float u = (float) (p - k); const float *a = s.t.data() + (size_t) k * 16, *b = k < Sinc::fine ? a + 16 : a; float sx = 0, sy = 0;
        for (int j = 0; j < 16; ++j) { const int64_t q = i - Sinc::half + 1 + j; if (q >= now) break; const float w = a[j] + u * (b[j] - a[j]); sx += w * l[(size_t) q & mask]; sy += w * r[(size_t) q & mask]; } x = sx; y = sy;
    }
private:
    double fs = 48000, env = 0; int64_t now = 0, made = 0; size_t mask = 0; std::vector<float> l, r, g, e; std::vector<Mark> marks; Svf low;
};

class CyclePlayer
{
public:
    void reset() { count = 0; going = false; }
    // smooth: with enough voice in hand, a piece is mixed from the two nearest vibrations instead of repeating one,
    // and the spacing glides from one vibration to the next. Off in Live, which cannot see far enough ahead.
    int smooth = 0;
    // Fills n samples starting at input time `from`. shift (t, cycle) and formant (t) are in semitones;
    // cycle is the length of the vibration there, in samples, or 0 when it does not matter.
    template <typename S, typename F> void process (const Cycles& c, double from, int n, S&& shift, F&& formant, double* ol, double* orr)
    {
        std::fill (ol, ol + n, 0.0); std::fill (orr, orr + n, 0.0); const double to = from + n; if (c.last() < 2) return;
        if (! going) { int64_t k = c.last(); while (k > 1 && c.last() - k < 900 && c.mark (k).at > from) --k; Grain a; a.o = a.m = c.mark (k).at; a.voiced = c.mark (k).voiced; a.k = k; a.left = c.mark (k).back; a.right = ahead (c, k); count = 0; g[(size_t) count++] = a; going = true; }
        for (;;)
        {
            Grain& p = g[(size_t) count - 1]; Grain q; const double step = smooth & 2 ? spacing (c, p.o, p.k) : ahead (c, p.k); bool plain = ! p.voiced; const double r = std::exp2 (shift (p.o + 0.5 * step, step) / 12);
            if (p.voiced)
            {
                q.o = p.o + step / r; q.k = nearest (c, q.o, p.k); if (! c.mark (q.k).voiced) plain = true;
            }
            if (plain) { q.k = p.k; while (q.k < c.last() && c.mark (q.k).at <= p.o + 0.25 * step) ++q.k; while (q.k > 1 && c.mark (q.k - 1).at > p.o + 0.25 * step) --q.k; q.o = std::max (c.mark (q.k).at, p.o + 8); }
            const auto& m = c.mark (q.k); q.m = m.at; if ((smooth & 1) && ! plain && m.voiced) { const bool after = q.o > m.at; const int64_t o = after ? q.k + 1 : q.k - 1; if (o > 0 && o <= c.last() && c.mark (o).voiced && c.mark (std::max (o, q.k)).back > 0) { q.m2 = c.mark (o).at; q.w = std::clamp (std::abs (q.o - m.at) / std::max (1.0, std::abs (q.m2 - m.at)), 0.0, 0.5); } } q.voiced = m.voiced; q.f = std::exp2 (formant (q.o) / 12);
            if (plain) { p.right = q.left = q.o - p.o; } else { p.right = step / std::max (1.0, p.f); q.left = m.back / std::max (1.0, q.f); }
            q.right = q.left; q.gain = q.voiced ? std::sqrt (q.f / std::exp2 (shift (q.o, 0.0) / 12)) : 1;
            if (std::min (p.o, q.o - q.left) > to) break;
            q.left = std::min (q.left, std::max (8.0, q.o - from)); if (count >= (int) g.size()) { for (int i = 1; i < count; ++i) g[(size_t) i - 1] = g[(size_t) i]; --count; } g[(size_t) count++] = q;
        }
        int keep = 0; for (int i = 0; i < count; ++i)
        {
            const auto& a = g[(size_t) i]; const int s = std::max (0, (int) std::ceil (a.o - a.left - from)), e = std::min (n, (int) std::ceil (a.o + a.right - from));
            for (int j = s; j < e; ++j) { const double d = from + j - a.o, w = a.gain * (0.5 + 0.5 * std::cos (pi * d / (d < 0 ? a.left : a.right))); double x, y; c.read (a.m + d * a.f, x, y); if (a.w > 1e-6) { double u, v; c.read (a.m2 + d * a.f, u, v); x += a.w * (u - x); y += a.w * (v - y); } ol[j] += w * x; orr[j] += w * y; }
            if (a.o + a.right > to || i == count - 1) g[(size_t) keep++] = a;
        }
        count = keep;
    }
private:
    struct Grain { double o = 0, m = 0, left = 1, right = 1, f = 1, gain = 1, m2 = 0, w = 0; int64_t k = 0; bool voiced = false; };
    static double ahead (const Cycles& c, int64_t k) { return k < c.last() ? c.mark (k + 1).back : c.mark (k).back; }
    // The vibration's length at any moment, gliding between marks. Exactly the next one's length when standing on a mark.
    static double spacing (const Cycles& c, double t, int64_t k)
    {
        while (k > 1 && c.mark (k).at > t + 1e-6) --k; while (k < c.last() && c.mark (k + 1).at <= t + 1e-6) ++k; const double a = ahead (c, k); if (k + 2 > c.last() || ! c.mark (k).voiced || ! c.mark (k + 1).voiced || ! c.mark (k + 2).voiced) return a;
        return a + (c.mark (k + 2).back - a) * std::clamp ((t - c.mark (k).at) / a, 0.0, 1.0);
    }
    static int64_t nearest (const Cycles& c, double t, int64_t k) { while (k < c.last() && std::abs (c.mark (k + 1).at - t) <= std::abs (c.mark (k).at - t)) ++k; while (k > 1 && std::abs (c.mark (k - 1).at - t) < std::abs (c.mark (k).at - t)) --k; return k; }
    std::array<Grain, 24> g; int count = 0; bool going = false;
};

class Stretch
{
public:
    void prepare (double sampleRate, int channels, double blockMs, double hopMs) { fs = sampleRate; ch = channels; st.configure (ch, (int) (blockMs * 0.001 * fs), (int) (hopMs * 0.001 * fs), true); }
    void reset() { st.reset(); }
    int latency() const { return st.inputLatency() + st.outputLatency(); }
    int before() const { return st.outputLatency(); }           // a setting given now is heard this much later
    void set (double semis, double formant, bool formantFollows, double hz) { st.setTransposeSemitones ((float) semis, (float) (8000 / fs)); st.setFormantSemitones ((float) formant, ! formantFollows); st.setFormantBase ((float) (hz > 0 ? hz / fs : 0)); }
    void process (const double* l, const double* r, double* ol, double* orr, int n)
    {
        float a[2][chunk], b[2][chunk]; float *in[] { a[0], a[1] }, *out[] { b[0], b[1] }; for (int i = 0; i < n; ++i) { a[0][i] = (float) (ch == 1 ? 0.5 * (l[i] + r[i]) : l[i]); a[1][i] = (float) r[i]; } st.process (in, n, out, n); for (int i = 0; i < n; ++i) { ol[i] = b[0][i]; orr[i] = b[ch - 1][i]; }
    }
private:
    signalsmith::stretch::SignalsmithStretch<float> st { 7 }; double fs = 48000; int ch = 2;
};
}
