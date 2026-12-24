#pragma once
// Finds the note being sung: one voice, 60 to 540 Hz. Written for this project. Plain C++, no JUCE.
//
// Each frame compares a stretch of voice with itself a cycle earlier. That gives a few possible notes, and the
// cheapest path through them over time wins, so a single odd frame cannot jump an octave.
// Kept apart from everything else so that writing MIDI from singing can use it later.
#include "Blocks.h"

namespace voculator
{
inline double noteOf (double hz) { return 69 + 12 * std::log2 (hz / 440); }
inline double hzOf (double note) { return 440 * std::exp2 ((note - 69) / 12); }

struct PitchFrame { double note = 0, clarity = 0; bool voiced = false; };

class PitchTracker
{
public:
    static constexpr int most = 7;                              // possible notes per frame
    // low = lowest note in Hz. window = how much voice each frame looks at. look = frames it waits before deciding.
    void prepare (double sampleRate, double lowHz, double windowMs, int lookFrames)
    {
        fs = sampleRate; step = std::max (1, (int) std::lround (fs / 12000)); hop = (int) std::lround (fs * 0.004); look = std::min (lookFrames, depth - 2);
        longest = (int) std::ceil (fs / lowHz / step) + 2; shortest = std::max (3, (int) std::floor (fs / 540 / step)); win = (int) (windowMs * 0.001 * fs / step);
        size_t n = 1024; while (n < (size_t) ((win + 2 * longest + 16) * step + hop)) n *= 2; buf.assign (n, 0.0f); mask = n - 1; small.assign ((size_t) (win + 2 * longest + 8), 0.0f); curve.assign ((size_t) longest + 3, 0.0f);
        for (auto& f : lp) f.set (2400, 0.6, fs); reset();
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); for (auto& f : lp) f.clear(); at = 0; count = 0; frames = 0; for (auto& s : path) s = {}; floor_ = -90; last = {}; }
    int hopSize() const { return hop; }
    double centre() const { return 0.5 * (win + longest) * step + 0.27e-3 * fs; }
    double timeOf (int64_t frame) const { return (double) (frame * hop + hop) - centre(); }      // which sample frame number k (from 0) describes
    double delay() const { return centre() + look * hop; }      // how long after it was sung a note is known
    int64_t made() const { return frames - look; }              // how many finished frames there have been
    const PitchFrame& latest() const { return last; }

    bool push (double x)                                        // true when a new frame is ready in latest()
    {
        buf[at & mask] = (float) lp[1].low (lp[0].low (x)); ++at; if (++count < hop) return false; count = 0; analyse(); ++frames; if (frames <= look) return false; decide(); return true;
    }
private:
    struct Cand { double note = 0, clear = 0, cost = 0; int from = 0; };
    struct Step { std::array<Cand, most + 1> c {}; int n = 1; };      // c[0] is "no note"
    static constexpr int depth = 24;

    // How alike two stretches are, the window centred between them: 1 = identical
    double alike (int lag) const
    {
        const int W = win * step, mid = (longest + win) * step / 2, a0 = mid + (W + lag) / 2, b0 = a0 - lag; double ab = 0, e = 1e-9; const size_t A = (size_t) (at - a0) & mask, B = (size_t) (at - b0) & mask;
        for (size_t i = 0; i < (size_t) W; i += 2) { const double p = buf[(A + i) & mask], q = buf[(B + i) & mask]; ab += p * q; e += p * p + q * q; } return 2 * ab / e;
    }
    void analyse()
    {
        auto& s = path[(size_t) (frames % depth)]; s.n = 1; const int total = win + longest + 1; double energy = 0; for (int i = 0; i < total; ++i) { const float v = buf[(size_t) (at - (total - i) * step) & mask]; small[(size_t) i] = v; energy += v * v; }
        const double level = 10 * std::log10 (energy / total + 1e-12); floor_ = level > floor_ ? std::min (level, floor_ + 0.0) : level; peak = std::max (level, peak - 0.02);
        const bool quiet = level < -62 || level < peak - 42;
        if (! quiet)
        {
            double best = 0;
            for (int lag = shortest - 1; lag <= longest; ++lag)
            {
                const int a = (longest - lag) / 2; const float *p = small.data() + a, *q = p + lag; float ab = 0, e = 1e-9f; for (int i = 0; i < win; ++i) { ab += p[i] * q[i]; e += p[i] * p[i] + q[i] * q[i]; } curve[(size_t) lag] = 2 * ab / e; best = std::max (best, (double) curve[(size_t) lag]);
            }
            for (int lag = shortest; lag < longest && s.n <= most; ++lag)
            {
                const double y0 = curve[(size_t) lag - 1], y1 = curve[(size_t) lag], y2 = curve[(size_t) lag + 1]; if (y1 < 0.3 || y1 < y0 || y1 <= y2 || y1 < best - 0.35) continue;
                double fine = (lag + 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2)) * step, top = y1;
                // Measure again at the full rate, across as many cycles as fit: a small error is shared between them
                const int cycles = std::clamp ((int) ((longest - 1) * step / fine), 1, 4); double use = fine; for (int k = 1; k <= cycles; k = k == cycles ? k + 1 : cycles) { const int c = (int) std::lround (use * k); const double a = alike (c - 1), b = alike (c), d = alike (c + 1), den = a - 2 * b + d; if (den < -1e-12 && b > top - 0.12) { const double off = 0.5 * (a - d) / den; if (std::abs (off) < 1.5) use = (c + off) / k; } }
                if (std::abs (use - fine) < step) fine = use; const double hz = fs / fine; if (hz < 58 || hz > 560) continue;
                auto& c = s.c[(size_t) s.n++]; c.note = noteOf (hz); c.clear = top;
            }
        }
        // Cost of each choice: unclear notes cost, long cycles cost a little (every multiple of a cycle matches too), jumps cost
        const Step* before = frames > 0 ? &path[(size_t) ((frames - 1) % depth)] : nullptr; double least = 1e9;
        for (int i = 0; i < s.n; ++i)
        {
            auto& c = s.c[(size_t) i]; const double own = i == 0 ? 0.42 : (1 - c.clear) + 0.0018 * (81 - c.note); double b = before == nullptr ? 0 : 1e9; c.from = 0;
            if (before != nullptr) for (int j = 0; j < before->n; ++j) { const auto& p = before->c[(size_t) j]; const double jump = i == 0 && j == 0 ? 0 : i == 0 || j == 0 ? 0.12 : std::min (0.45, 0.09 * std::abs (c.note - p.note)); if (p.cost + jump < b) { b = p.cost + jump; c.from = j; } }
            c.cost = b + own; least = std::min (least, c.cost);
        }
        for (int i = 0; i < s.n; ++i) s.c[(size_t) i].cost -= least;
    }
    void decide()
    {
        const int64_t newest = frames - 1; int k = 0; const auto& s = path[(size_t) (newest % depth)]; for (int i = 1; i < s.n; ++i) if (s.c[(size_t) i].cost < s.c[(size_t) k].cost) k = i;
        for (int b = 0; b < look; ++b) k = path[(size_t) ((newest - b) % depth)].c[(size_t) k].from;
        const auto& c = path[(size_t) ((newest - look) % depth)].c[(size_t) k]; last = { c.note, c.clear, k > 0 };
    }
    double fs = 48000, floor_ = -90, peak = -60; int step = 4, hop = 192, look = 5, longest = 200, shortest = 20, win = 300, count = 0; int64_t frames = 0; uint64_t at = 0;
    std::vector<float> buf, small, curve; size_t mask = 0; std::array<Svf, 2> lp; std::array<Step, depth> path; PitchFrame last;
};
}
