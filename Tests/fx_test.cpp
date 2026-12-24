// Measures what each rack effect does: delay times, decay, resonances, pitch, sidebands. No JUCE needed.
// Build: c++ -std=c++20 -O2 -I ../Source fx_test.cpp -o fx_test       Run: fx_test [sample rate]
#include "Rack.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace voculator;

static int bad = 0; static double fs = 48000;
static void check (bool ok, const std::string& what, double got = 0, double want = 0) { if (! ok) ++bad; printf ("%s %-66s %10.3f  (want %.3f)\n", ok ? "ok  " : "FAIL", what.c_str(), got, want); }
using Sound = std::vector<double>; struct Pair { Sound l, r; };
struct Set { int knob; double value; };
static size_t at (double sec) { return (size_t) (sec * fs); }

static SlotSettings slotFor (int type, std::vector<Set> set, double mix = 100)
{
    SlotSettings s; s.type = type; s.mix = (float) mix; auto& t = *fxType (type); for (size_t k = 0; k < t.knobs.size(); ++k) s.knob[k] = knobNorm (t.knobs[k], t.knobs[k].def); for (auto& x : set) s.knob[(size_t) x.knob] = knobNorm (t.knobs[(size_t) x.knob], (float) x.value); return s;
}
static RackSettings only (SlotSettings s) { RackSettings r; for (int i = 0; i < numSlots; ++i) r[(size_t) i].place = i + 1; r[0] = s; return r; }
static Rack& rack() { static auto r = std::make_unique<Rack>(); return *r; }
static Pair play (const RackSettings& s, const Sound& in, Clock c = {}, int block = 0)
{
    auto& R = rack(); R.prepare (fs); Pair o { Sound (in.size()), Sound (in.size()) }; Noise z; const int warm = (int) (0.1 * fs); double q[chunk] {}, p[chunk] {}; for (int i = 0; i < warm; i += chunk) { std::fill (q, q + chunk, 0.0); std::fill (p, p + chunk, 0.0); R.process (q, p, chunk, s, c); }
    for (size_t i = 0; i < in.size();) { const int n = (int) std::min (in.size() - i, (size_t) (block > 0 ? block : 1 + (int) (z.uni() * chunk))); for (int k = 0; k < n; ++k) q[k] = p[k] = in[i + (size_t) k]; R.process (q, p, n, s, c); for (int k = 0; k < n; ++k) { o.l[i + (size_t) k] = q[k]; o.r[i + (size_t) k] = p[k]; } i += (size_t) n; if (c.playing) c.ppq += n * c.bpm / 60 / fs; }
    return o;
}
static Pair play (int type, std::vector<Set> set, const Sound& in, Clock c = {}, double mix = 100) { return play (only (slotFor (type, set, mix)), in, c); }
static Sound impulse (double sec) { Sound x (at (sec)); x[0] = 0.5; return x; }
static Sound tone (double f, double sec, double a = 0.25) { Sound x (at (sec)); for (size_t i = 0; i < x.size(); ++i) x[i] = a * std::sin (2 * pi * f * (double) i / fs); return x; }
static Sound voice (double f0, double sec) { Sound x (at (sec)); for (size_t i = 0; i < x.size(); ++i) { const double t = (double) i / fs; double v = 0; for (int k = 1; k * f0 < std::min (8000.0, fs / 2); ++k) v += std::sin (2 * pi * k * f0 * t) / k; x[i] = 0.12 * v; } return x; }
static double level (const Sound& x, double f, size_t from, size_t n) { double re = 0, im = 0, w0 = 0; for (size_t i = 0; i < n && from + i < x.size(); ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n), p = 2 * pi * f * (double) i / fs; re += w * x[from + i] * std::cos (p); im += w * x[from + i] * std::sin (p); w0 += w; } return toDb (2 * std::sqrt (re * re + im * im) / w0); }
static double rms (const Sound& x, double a, double b) { double s = 0; const size_t i0 = at (a), i1 = std::min (x.size(), at (b)); for (size_t i = i0; i < i1; ++i) s += x[i] * x[i]; return 10 * std::log10 (s / (double) std::max<size_t> (1, i1 - i0) + 1e-20); }
static double peakTime (const Sound& x, double a, double b) { size_t best = at (a); for (size_t i = best; i < std::min (x.size(), at (b)); ++i) if (std::abs (x[i]) > std::abs (x[best])) best = i; return (double) best / fs * 1000; }
static double peakAbs (const Sound& x, double a = 0, double b = 1e9) { double m = 0; for (size_t i = at (std::min (a, 1e4)); i < std::min (x.size(), at (std::min (b, 1e4))); ++i) m = std::max (m, std::abs (x[i])); return m; }
static bool finite (const Pair& p) { for (double v : p.l) if (! std::isfinite (v)) return false; for (double v : p.r) if (! std::isfinite (v)) return false; return true; }
// Frequency over time of a clean tone, from upward zero crossings
static void pitchRange (const Sound& x, double a, double b, double& lo, double& hi) { double last = -1; lo = 1e9; hi = 0; for (size_t i = at (a); i + 1 < std::min (x.size(), at (b)); ++i) if (x[i] <= 0 && x[i + 1] > 0) { const double t = (double) i + x[i] / (x[i] - x[i + 1]); if (last >= 0) { const double f = fs / (t - last); lo = std::min (lo, f); hi = std::max (hi, f); } last = t; } }
static double cents (double a, double b) { return 1200 * std::log2 (a / b); }
static double wobbleRate (const Sound& x, double sec) { double best = -1, f = 0; Sound e; const size_t hop = at (0.002); for (size_t i = 0; i + hop < x.size() && i < at (sec); i += hop) { double s = 0; for (size_t j = 0; j < hop * 4 && i + j < x.size(); ++j) s += std::abs (x[i + j]); e.push_back (s); } double m = 0; for (double v : e) m += v / (double) e.size(); for (double q = 0.3; q < 14; q += 0.02) { double re = 0, im = 0; for (size_t i = 0; i < e.size(); ++i) { const double p = 2 * pi * q * (double) i * 0.002, w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) e.size()); re += w * (e[i] - m) * std::cos (p); im += w * (e[i] - m) * std::sin (p); } const double z = re * re + im * im; if (z > best) { best = z; f = q; } } return f; }
static double peakFreq (const Sound& x, double lo, double hi, double step, size_t from, size_t n) { double best = -999, f = 0; for (double q = lo; q <= hi; q += step) { const double v = level (x, q, from, n); if (v > best) { best = v; f = q; } } return f; }

static void echoes()
{
    const Clock c100 { 100, 0, false };
    { auto o = play (Slapback, {}, impulse (0.6)); const double t = peakTime (o.l, 0.01, 0.6); check (std::abs (t - 110) < 1, "slapback lands at 110 ms", t, 110); check (rms (o.l, 0.18, 0.6) < -100, "and only once", rms (o.l, 0.18, 0.6)); }
    { auto o = play (TempoEcho, { { 0, 5 }, { 2, 50 }, { 5, 0 }, { 3, 20000 }, { 4, 20 } }, impulse (2.2), c100); const double a = peakTime (o.l, 0.3, 0.9), b = peakTime (o.l, 0.9, 1.5), g = level (o.l, 1000, at (1.15), at (0.1)) - level (o.l, 1000, at (0.55), at (0.1)); check (std::abs (a - 600) < 1, "quarter note at 100 bpm is 600 ms", a, 600); check (std::abs (b - 1200) < 1, "second repeat at 1200 ms", b, 1200); check (std::abs (g + 6) < 1.5, "50% repeats lose 6 dB each", g, -6); }
    { auto o = play (TempoEcho, { { 0, 9 }, { 5, 0 } }, impulse (1), c100); check (std::abs (peakTime (o.l, 0.1, 1) - 450) < 1, "dotted eighth at 100 bpm is 450 ms", peakTime (o.l, 0.1, 1), 450); }
    { auto o = play (TempoEcho, { { 0, 0 }, { 1, 300 }, { 2, 60 }, { 5, 0 }, { 3, 3000 } }, impulse (2)); auto bright = [&] (double t) { return level (o.l, 5000, at (t - 0.02), at (0.06)) - level (o.l, 800, at (t - 0.02), at (0.06)); }; check (bright (0.9) < bright (0.3) - 6, "each repeat is darker", bright (0.9) - bright (0.3), -10); }
    { auto o = play (PingPong, { { 0, 0 }, { 1, 300 }, { 2, 60 } }, impulse (1.1)); const double a = peakTime (o.l, 0.05, 0.45), b = peakTime (o.r, 0.05, 0.75); check (std::abs (a - 300) < 1 && std::abs (b - 600) < 1, "ping-pong: left at 300, right at 600 ms", b, 600); check (rms (o.r, 0.25, 0.4) < rms (o.l, 0.25, 0.4) - 40, "and each side stays silent for the other", rms (o.r, 0.25, 0.4) - rms (o.l, 0.25, 0.4)); }
    { auto o = play (MultiTap, { { 3, 0 } }, impulse (1)); const double a = peakTime (o.l, 0.2, 0.3), b = peakTime (o.r, 0.4, 0.5), d = peakTime (o.l, 0.55, 0.7); check (std::abs (a - 250) < 1 && std::abs (b - 430) < 1 && std::abs (d - 610) < 1, "stadium taps at 250, 430 and 610 ms", d, 610); }
    { auto x = voice (110, 0.5); x.resize (at (2)); auto off = play (Throw, { { 0, 0 }, { 1, 500 } }, x), on = play (Throw, { { 0, 0 }, { 1, 500 }, { 7, 1 } }, x); check (rms (off.l, 0, 2) < -100, "throw: silent until Hold is on", rms (off.l, 0, 2)); check (rms (on.l, 0.5, 1) > -40, "throw: echoes while Hold is on", rms (on.l, 0.5, 1)); }
    { auto x = voice (110, 1.6); x.resize (at (2.4)); auto a = play (DuckedEcho, { { 0, 0 }, { 1, 400 }, { 2, 70 }, { 7, 0 } }, x), b = play (DuckedEcho, { { 0, 0 }, { 1, 400 }, { 2, 70 }, { 7, 10 } }, x); const double d = rms (b.l, 1, 1.5) - rms (a.l, 1, 1.5), u = rms (b.l, 2.2, 2.4) - rms (a.l, 2.2, 2.4); check (std::abs (d + 10) < 1.5, "ducked echo drops 10 dB under the voice", d, -10); check (u > -1.5, "and comes back in the gap", u, 0); }
    { // A note that fades in sharply and dies slowly must come back as one that grows
        Sound x (at (2)); for (size_t i = 0; i < at (0.4); ++i) x[i] = 0.4 * std::exp (-(double) i / fs * 12) * std::sin (2 * pi * 300 * (double) i / fs); auto o = play (ReverseEcho, { { 1, 500 }, { 2, 0 }, { 6, 0 } }, x); double hiT = peakTime (o.l, 0.02, 2), before = rms (o.l, hiT / 1000 - 0.15, hiT / 1000 - 0.03), after_ = rms (o.l, hiT / 1000 + 0.03, hiT / 1000 + 0.15); check (before > after_ + 6, "reverse echo swells before the hit, not after", before - after_, 10); }
    { Noise z; Sound x (at (20)); for (size_t i = 0; i < at (3); ++i) x[i] = z.bi() * 0.8; auto o = play (DubEcho, { { 0, 0 }, { 1, 200 }, { 2, 110 }, { 8, 100 } }, x); check (finite (o) && peakAbs (o.l) < 3, "dub spiral at full feedback stays finite and bounded", peakAbs (o.l), 3); check (rms (o.l, 18, 20) > -50, "and keeps going", rms (o.l, 18, 20)); }
    { Noise z; Sound x (at (2)); for (auto& v : x) v = z.bi() * 0.3; auto o = play (MetalTube, { { 0, 5 }, { 1, 90 }, { 2, 20000 }, { 3, 20 }, { 4, 0 } }, x); const double f = peakFreq (o.l, 550, 650, 1, at (0.5), at (1)), dip = level (o.l, f + 100, at (0.5), at (1)); double top = -999, low = -999; for (int k = -8; k <= 8; ++k) { top = std::max (top, level (o.l, 600 + k, at (0.5), at (1))); low = std::max (low, level (o.l, 700 + k, at (0.5), at (1))); } (void) dip; check (std::abs (f - 600) < 12, "a 5 ms tube rings at multiples of 200 Hz", f, 600); check (top - low > 12, "with deep gaps between", top - low, 20); }
}

static void filters()
{
    auto gain = [] (int type, double f, std::vector<Set> s) { auto o = play (type, s, tone (f, 0.5)); return level (o.l, f, at (0.2), at (0.25)) - toDb (0.25); };
    { const double a = gain (LowPass, 200, { { 0, 1000 }, { 1, 0 } }), b = gain (LowPass, 4000, { { 0, 1000 }, { 1, 0 } }), c = gain (LowPass, 4000, { { 0, 1000 }, { 1, 0 }, { 2, 0 } }); check (std::abs (a) < 1 && b < -42, "low-pass: 200 Hz passes, 4 kHz gone (steep)", b, -48); check (c > b + 15, "gentle slope falls half as fast", c, -24); }
    { const double a = gain (HighPass, 4000, { { 0, 1000 }, { 1, 0 } }), b = gain (HighPass, 250, { { 0, 1000 }, { 1, 0 } }); check (std::abs (a) < 1 && b < -42, "high-pass: 4 kHz passes, 250 Hz gone", b, -48); }
    { const double a = gain (BandPassFx, 1000, { { 0, 1000 } }), b = gain (BandPassFx, 200, { { 0, 1000 } }); check (std::abs (a) < 1 && b < -20, "band-pass keeps its centre", a); }
    { const double a = gain (NotchFx, 1000, { { 0, 1000 }, { 2, 0 } }), b = gain (NotchFx, 4000, { { 0, 1000 } }); check (a < -35 && b > -3, "notch removes its centre", a, -60); }
    { const double a = gain (LowPass, 1000, { { 0, 1000 }, { 1, 80 }, { 2, 0 } }), b = gain (LowPass, 200, { { 0, 1000 }, { 1, 80 }, { 2, 0 } }); check (a - b > 12, "peak rings at the cut-off", a - b, 18); }
    { Noise z; Sound x (at (2)); for (auto& v : x) v = z.bi() * 0.3; for (int note : { 45, 57 }) { auto o = play (CombFx, { { 0, (double) note }, { 1, 95 }, { 2, 18000 } }, x); const double want = 440 * std::exp2 ((note - 69) / 12.0) * 4, f = peakFreq (o.l, want * 0.95, want * 1.05, want * 0.0008, at (0.5), at (1.4)); check (std::abs (cents (f, want)) < 12, "comb is in tune at " + valueText (NoteName, (float) note) + ", cents off", cents (f, want)); } }
    { auto x = voice (60, 1.5); const double want[5][2] { { 600, 1040 }, { 400, 1620 }, { 250, 1750 }, { 400, 750 }, { 350, 600 } }; const char* n[] { "A", "E", "I", "O", "U" }; for (int v = 0; v < 5; ++v) { auto o = play (Vowel, { { 0, (double) v }, { 3, 0 }, { 1, 150 } }, x); double best = -999, f = 0; for (int k = 3; k < 25; ++k) { const double g = level (o.l, k * 60, at (0.5), at (0.9)) - level (x, k * 60, at (0.5), at (0.9)); if (g > best) { best = g; f = k * 60; } } check (std::abs (f - want[v][0]) <= 65, std::string ("vowel ") + n[v] + " resonates in the right place", f, want[v][0]); } }
    { auto o = play (LowPass, { { 0, 1000 }, { 3, 2 }, { 6, 2 }, { 2, 0 } }, [] { auto x = tone (3000, 2, 0.02); for (size_t i = at (1); i < x.size(); ++i) x[i] *= 12; return x; }()); check (rms (o.l, 1.3, 1.9) - rms (o.l, 0.5, 0.9) > 19, "voice level opens the filter", rms (o.l, 1.3, 1.9) - rms (o.l, 0.5, 0.9), 21); }
    { auto o = play (LowPass, { { 0, 1000 }, { 3, 1 }, { 4, 0 }, { 5, 2 }, { 6, 2 } }, tone (2000, 4)); const double f = wobbleRate (o.l, 4); check (std::abs (f - 2) < 0.1, "slow wave sweeps at the set speed", f, 2); }
}

static double decay (const Sound& x, double a, double b, double fc)           // seconds to fall 60 dB, from the slope between -5 and -30 dB
{
    Svf f; f.set (fc, 1.4, fs); Sound y (x.size()); for (size_t i = 0; i < x.size(); ++i) y[i] = f.band (x[i]); double all = 0; Sound e (y.size()); for (size_t i = y.size(); i-- > at (a);) { all += y[i] * y[i]; e[i] = all; } (void) b; const double top = e[at (a)]; double t5 = 0, t30 = 0; for (size_t i = at (a); i < e.size(); ++i) { const double d = 10 * std::log10 (e[i] / top + 1e-30); if (t5 == 0 && d < -5) t5 = (double) i / fs; if (t30 == 0 && d < -30) { t30 = (double) i / fs; break; } } return (t30 - t5) * 60 / 25;
}
static void spaces()
{
    for (int t : { (int) RoomVerb, (int) PlateVerb, (int) HallVerb, (int) Cathedral, (int) DarkVerb })
        for (double sec : { fxType (t)->knobs[0].def * 1.0, 1.2 })
        {
            auto o = play (t, { { 0, sec }, { 4, 20 }, { 2, 0 } }, impulse (sec * 1.6 + 0.5)); const double got = decay (o.l, 0.02, 0, 500), hi = decay (o.l, 0.02, 0, 10000); check (std::abs (got / sec - 1) < 0.15, std::string (fxType (t)->name) + ": rings for the time on the knob, s", got, sec); if (sec == 1.2) check (hi < got * 0.85, "  and highs fade sooner", hi, got * 0.4);
        }
    { auto o = play (HallVerb, { { 2, 120 } }, impulse (1)); double t = 0; for (size_t i = 0; i < o.l.size(); ++i) if (std::abs (o.l[i]) > 1e-4) { t = (double) i / fs * 1000; break; } check (t > 119 && t < 160, "wait holds the hall back 120 ms", t, 120); }
    { auto o = play (HallVerb, {}, impulse (2)); double c = 0, a = 0, b = 0; for (size_t i = at (0.1); i < o.l.size(); ++i) { c += o.l[i] * o.r[i]; a += o.l[i] * o.l[i]; b += o.r[i] * o.r[i]; } check (std::abs (c / std::sqrt (a * b)) < 0.25, "left and right are independent: wide", c / std::sqrt (a * b)); }
    { auto o = play (ReverseVerb, { { 0, 800 } }, impulse (1.6)); check (rms (o.l, 0.65, 0.8) > rms (o.l, 0.05, 0.2) + 15, "reverse reverb grows", rms (o.l, 0.65, 0.8) - rms (o.l, 0.05, 0.2), 25); check (rms (o.l, 0.95, 1.6) < rms (o.l, 0.65, 0.8) - 50, "and stops at the end of the swell", rms (o.l, 0.95, 1.6) - rms (o.l, 0.65, 0.8), -80); }
    { auto o = play (GatedVerb, { { 0, 240 } }, impulse (1)); check (rms (o.l, 0.36, 0.9) < rms (o.l, 0.05, 0.22) - 50, "gated reverb is silent after 240 ms", rms (o.l, 0.36, 0.9) - rms (o.l, 0.05, 0.22), -80); check (rms (o.l, 0.15, 0.22) > rms (o.l, 0.05, 0.12) - 9, "and full until then", rms (o.l, 0.15, 0.22) - rms (o.l, 0.05, 0.12), -3); }
    { Noise z; Sound x (at (12)); for (auto& v : x) v = z.bi(); auto o = play (Cathedral, { { 0, 20 }, { 1, 150 } }, x); check (finite (o) && peakAbs (o.l) < 6, "longest tail with full-scale noise stays bounded", peakAbs (o.l), 6); }
}

static void movement()
{
    { auto o = play (Doubler, { { 2, 0 }, { 5, 20000 } }, impulse (0.2)); const double a = peakTime (o.l, 0.005, 0.2), b = peakTime (o.r, 0.005, 0.2); check (std::abs (a - 18) < 0.3 && std::abs (b - 27) < 0.3, "doubler copies at 18 and 27 ms", b, 27); }
    { auto o = play (Doubler, { { 2, 6 }, { 5, 20000 } }, tone (500, 5)); double lo, hi; pitchRange (o.l, 1, 5, lo, hi); check (std::abs (cents (hi, 500) - 6) < 1, "doubler wanders 6 cents up", cents (hi, 500), 6); check (std::abs (cents (lo, 500) + 6) < 1, "and 6 cents down", cents (lo, 500), -6); }
    { auto o = play (Vibrato, { { 1, 5 }, { 2, 50 } }, tone (400, 3)); double lo, hi; pitchRange (o.l, 0.5, 3, lo, hi); check (std::abs (cents (hi, 400) - 50) < 4 && std::abs (cents (lo, 400) + 50) < 4, "vibrato bends 50 cents each way", cents (hi, 400), 50); }
    { auto x = voice (110, 3); auto o = play (Chorus, {}, x); double c = 0, a = 0, b = 0; for (size_t i = at (0.5); i < x.size(); ++i) { c += o.l[i] * o.r[i]; a += o.l[i] * o.l[i]; b += o.r[i] * o.r[i]; } check (c / std::sqrt (a * b) < 0.9, "chorus spreads the voice", c / std::sqrt (a * b), 0.5); }
    for (int t : { (int) Flanger, (int) Phaser }) { auto o = play (t, { { 1, 1 } }, tone (1000, 5), {}, 50); const double f = wobbleRate (o.l, 5); double lo = 99, hi = -99; for (double s = 0.5; s < 4.5; s += 0.02) { const double v = rms (o.l, s, s + 0.02); lo = std::min (lo, v); hi = std::max (hi, v); } check (hi - lo > 9, std::string (fxType (t)->name) + ": notches sweep through a steady note, dB", hi - lo, 15); check (std::abs (f - std::round (f)) < 0.1, "  in time with the set speed", f, std::round (f)); }
    { const Clock c { 120, 0, true }; auto o = play (Tremolo, { { 0, 5 }, { 2, 100 } }, tone (500, 4), c); const double f = wobbleRate (o.l, 4); check (std::abs (f - 2) < 0.05, "tremolo on quarter notes at 120 bpm is 2 Hz", f, 2); double lo = rms (o.l, 1.37, 1.38), hi = rms (o.l, 1.12, 1.13); check (hi > lo + 15, "and its peak sits at the same place in every beat", hi - lo, 30); }
    { auto o = play (AutoPan, { { 1, 1 }, { 2, 100 } }, tone (500, 3)); double most = 0, sum = 0, n = 0; for (double s = 0; s < 2.9; s += 0.05) { const double a = std::pow (10, rms (o.l, s, s + 0.05) / 10), b = std::pow (10, rms (o.r, s, s + 0.05) / 10); most = std::max (most, std::abs (10 * std::log10 (a / b))); sum += a + b; ++n; } check (most > 20, "auto-pan reaches both sides, dB", most, 30); check (std::abs (10 * std::log10 (sum / n) - rms (tone (500, 1), 0, 1) - 0) < 3.2, "at steady total level", 10 * std::log10 (sum / n) - rms (tone (500, 1), 0, 1)); }
    { for (int k : { 0, 1 }) { auto o = play (Rotary, { { 0, (double) k }, { 5, 0 } }, tone (2000, 6)); const double f = wobbleRate (o.l, 6), want = k ? 6.5 : 0.8; check (std::abs (f - want) < 0.15 || std::abs (f - 2 * want) < 0.15, std::string ("rotating speaker turns at ") + (k ? "6.5" : "0.8") + " Hz", f, want); } }
    { auto o = play (RingMod, { { 0, 45 } }, tone (440, 1)); const double a = level (o.l, 395, at (0.2), at (0.7)), b = level (o.l, 485, at (0.2), at (0.7)), c = level (o.l, 440, at (0.2), at (0.7)); check (std::abs (a - b) < 0.5 && c < a - 50, "ring modulator: 440 Hz becomes 395 and 485", c - a, -80); }
    for (double f : { 110.0, 440.0, 3000.0 }) { auto o = play (FreqShift, { { 0, 60 } }, tone (f, 1.5)); const double a = level (o.l, f + 60, at (0.4), at (1)), b = level (o.l, f - 60, at (0.4), at (1)), c = level (o.l, f, at (0.4), at (1)); check (std::abs (a - toDb (0.25)) < 1 && std::max (b, c) < a - 35, "frequency shifter: " + std::to_string ((int) f) + " Hz moves up 60, leftovers dB", std::max (b, c) - a, -50); }
    { Noise z; Sound x (at (10)); for (auto& v : x) v = z.bi(); auto o = play (FreqShift, { { 1, 90 } }, x); check (finite (o) && peakAbs (o.l) < 6, "spiral at maximum stays bounded", peakAbs (o.l), 6); }
}

static void drives()
{
    for (int t : { (int) Tape, (int) Tube, (int) Fuzz })
    {
        auto o = play (t, { { 0, 60 }, { t == Tape ? 3 : 0, t == Tape ? 0.0 : 60.0 } }, tone (200, 2)); const double h1 = level (o.l, 200, at (1), at (0.8)), h2 = level (o.l, 400, at (1), at (0.8)), h3 = level (o.l, 600, at (1), at (0.8)); check (h3 > h1 - 40 && h3 < h1, std::string (fxType (t)->name) + ": adds third harmonic, dB", h3 - h1, -20); if (t == Tube) check (h2 > h1 - 40, "  and even ones", h2 - h1, -20);
        check (std::abs (rms (o.l, 1, 2) - rms (tone (200, 2), 1, 2)) < 3, "  more grit, not more volume, dB", rms (o.l, 1, 2) - rms (tone (200, 2), 1, 2));
        // 9 kHz: its odd harmonics land above the limit and must not fold back as false tones
        auto q = play (t, { { 0, 60 }, { t == Tape ? 1 : 2, 20000 }, { t == Tape ? 3 : 0, t == Tape ? 0.0 : 60.0 } }, tone (9000, 1.5)); double worst = -999; const double h = level (q.l, 9000, at (0.8), at (0.6)); for (double f = 300; f < 8700; f += 20) worst = std::max (worst, level (q.l, f, at (0.8), at (0.6))); check (worst < h - (t == Fuzz ? 45 : 50), "  false tones under a 9 kHz note, dB", worst - h, -60);
        auto s = only (slotFor (t, { { 0, 0 }, { t == Tape ? 1 : 2, 20000 }, { t == Tape ? 3 : 0, 0 } })); if (t != Fuzz) { auto p = play (s, impulse (0.05)); const double lag = peakTime (p.l, 0, 0.05) * fs / 1000; check (std::abs (lag - Rack::latency (s, fs)) < 3, "  delay matches what Cubase is told, samples", lag, Rack::latency (s, fs)); }
    }
    { auto x = tone (437, 2, 0.9); auto o = play (Crusher, { { 0, 8 }, { 1, 48000 } }, x); double e = 0, s = 0; if (fs <= 48000) { for (size_t i = at (0.5); i < x.size(); ++i) { e += (o.l[i] - x[i]) * (o.l[i] - x[i]); s += x[i] * x[i]; } check (std::abs (10 * std::log10 (s / e) - 49) < 2, "crusher at 8 bits has 8-bit noise, dB", 10 * std::log10 (s / e), 49); } auto p = play (Crusher, { { 0, 16 }, { 1, 11025 } }, tone (1000, 1)); const double im = level (p.l, 10025, at (0.3), at (0.6)) - level (p.l, 1000, at (0.3), at (0.6)); check (std::abs (im + 20) < 3, "crusher at 11 kHz mirrors 1 kHz to 10 kHz, dB", im, -20); }
}

static Clock moving (double bpm) { return { bpm, 0, true }; }
static double score (const Sound& a, const Sound& b, size_t from, size_t n, size_t lag) { double x = 0, y = 0, z = 0; for (size_t i = from; i < from + n && i < a.size() && i >= lag; ++i) { x += a[i] * b[i - lag]; y += a[i] * a[i]; z += b[i - lag] * b[i - lag]; } return x / std::sqrt (y * z + 1e-30); }
// A knob turned at a moment, everything else as in play()
static Pair turned (SlotSettings a, int knob, std::vector<std::pair<double, double>> when, const Sound& in, Clock c = {})
{
    auto& R = rack(); R.prepare (fs); Pair o { Sound (in.size()), Sound (in.size()) }; double q[chunk] {}, p[chunk] {}; auto& k = fxType (a.type)->knobs[(size_t) knob]; for (int i = 0; i < (int) (0.1 * fs); i += chunk) { std::fill (q, q + chunk, 0.0); std::fill (p, p + chunk, 0.0); R.process (q, p, chunk, only (a), c); }
    for (size_t i = 0; i < in.size();) { for (auto& [t, v] : when) if (i >= at (t)) a.knob[(size_t) knob] = knobNorm (k, (float) v); const int n = (int) std::min (in.size() - i, (size_t) chunk); for (int j = 0; j < n; ++j) q[j] = p[j] = in[i + (size_t) j]; R.process (q, p, n, only (a), c); for (int j = 0; j < n; ++j) { o.l[i + (size_t) j] = q[j]; o.r[i + (size_t) j] = p[j]; } i += (size_t) n; }
    return o;
}
static double kinks (const Sound& x, double a, double b) { double m = 0; for (size_t i = std::max<size_t> (2, at (a)); i < std::min (x.size(), at (b)); ++i) m = std::max (m, std::abs (x[i] - 2 * x[i - 1] + x[i - 2])); return m; }
// A buzz through three resonances: a voice whose mouth shape is known
static Sound mouth (double f0, std::array<double, 3> F, double sec) { Sound x (at (sec)); std::array<Svf, 3> f; for (size_t j = 0; j < 3; ++j) f[j].set (F[j], F[j] / 90, fs); for (size_t i = 0; i < x.size(); ++i) { const double t = (double) i / fs; double v = 0; for (int k = 1; k * f0 < std::min (7000.0, fs / 2); ++k) v += std::sin (2 * pi * k * f0 * t) / k; x[i] = 0; for (size_t j = 0; j < 3; ++j) x[i] += f[j].band (v) * 0.15 / (1 + (double) j * 0.5); } return x; }
// Strength around f, summed over the harmonics near it
static double area (const Sound& x, double f, double width, size_t from, size_t n) { double e = 0; for (double q = f - width; q <= f + width; q += 10) e += std::pow (10, level (x, q, from, n) / 10); return 10 * std::log10 (e); }

static void machines()
{
    { // Talk box: the note is the synthesizer's, the resonances are the mouth's
        for (auto F : { std::array<double, 3> { 700, 1150, 2600 }, std::array<double, 3> { 300, 2200, 2900 } })
        {
            auto o = play (TalkBox, { { 1, 45 }, { 5, 0 } }, mouth (147, F, 1.5)); const double f = peakFreq (o.l, 100, 160, 0.5, at (0.6), at (0.8)); check (std::abs (cents (f, 110)) < 12, "talk box plays A2 while the voice sings D3, Hz", f, 110);
            const double left = level (o.l, 147 * 5, at (0.6), at (0.8)) - level (o.l, 770, at (0.6), at (0.8)); check (left < -25, "  and the sung note is gone, dB", left, -40);
            const double in1 = area (o.l, F[1], 120, at (0.6), at (0.8)), out1 = area (o.l, F[1] == 1150 ? 2200 : 1150, 120, at (0.6), at (0.8)); check (in1 - out1 > 8, "  its second resonance sits at " + std::to_string ((int) F[1]) + ", dB over the other vowel's", in1 - out1, 12);
            const double lvl = rms (o.l, 0.6, 1.4) - rms (mouth (147, F, 1.5), 0.6, 1.4); check (std::abs (lvl) < 4, "  as loud as the voice, dB", lvl, 0);
        }
        auto o = play (TalkBox, { { 0, 1 } }, mouth (147, { 700, 1150, 2600 }, 1.5)); double f = peakFreq (o.l, 130, 165, 0.5, at (0.8), at (0.6)); check (std::abs (cents (f, 147)) < 15, "  Your tune: follows the sung pitch, Hz", f, 147);
        o = play (TalkBox, { { 0, 2 } }, mouth (151, { 700, 1150, 2600 }, 1.5)); f = peakFreq (o.l, 130, 165, 0.25, at (0.8), at (0.6)); check (std::abs (cents (f, 146.83)) < 12, "  On the notes: 151 Hz is pulled to D3, Hz", f, 146.83);
        o = play (TalkBox, {}, Sound (at (1))); check (rms (o.l, 0.3, 1) < -90, "  silent when you are, dB", rms (o.l, 0.3, 1));
        // A gap in the voice must come out where Cubase is told
        auto x = mouth (147, { 700, 1150, 2600 }, 1.5); for (size_t i = at (0.7); i < at (0.9); ++i) x[i] = 0; o = play (TalkBox, { { 5, 0 } }, x); const double top = rms (o.l, 0.3, 0.6); double t = 0.6; while (t < 1.2 && rms (o.l, t, t + 0.01) > top - 10) t += 0.001; const double lag = (double) Rack::latency (only (slotFor (TalkBox, {})), fs) / fs; check (std::abs (t - 0.7 - lag) < 0.012, "  delay is what Cubase is told, ms", (t - 0.7) * 1000, lag * 1000);
    }
    { // Stutter
        Noise z; Sound x (at (4)); for (auto& v : x) v = z.bi() * 0.3; auto o = play (Stutter, { { 0, 11 }, { 2, 2 }, { 3, 100 } }, x, moving (120)); const size_t L = at (0.125); bool ok = true; double worst = 1;   // 1/16 at 120 = 125 ms, four times = one bar of 500 ms... from the song start, 0.1 s before the sound
        double most = 0; size_t from = 0; for (size_t s = 0; s < L * 4; s += at (0.005)) { const double q = score (o.l, o.l, s + L * 4 + at (0.01), L * 3 - at (0.02), L); if (q > most) { most = q; from = s; } } (void) ok; (void) worst; check (most > 0.999, "stutter: a 1/16 at 120 bpm repeats every 125 ms, likeness", most, 1);
        const double grid = std::fmod ((double) from / fs * 1000, 500); check (std::min (std::abs (grid - 125), std::abs (grid - 125 + 500)) < 11, "  starting on the grid of the song, ms after the beat", grid, 125);
        const double live = score (o.l, x, from + L * 7 + at (0.01), L - at (0.02), 0); check (live > 0.999, "  and one piece in four is the live voice, likeness", live, 1);
        auto t = tone (333, 3); auto p = turned (slotFor (Stutter, { { 1, 90 }, { 3, 0 } }), 5, { { 1, 1 }, { 2, 0 } }, t); check (score (p.l, t, at (0.2), at (0.7), 0) > 0.999999 && score (p.l, t, at (2.1), at (0.8), 0) > 0.999999, "  Hold off: the voice passes untouched", score (p.l, t, at (0.2), at (0.7), 0), 1);
        auto h = turned (slotFor (Stutter, { { 1, 90 }, { 3, 0 } }), 5, { { 1, 1 }, { 2, 0 } }, x); const double c = score (h.l, h.l, at (1.1), at (0.8), at (0.09)), d = score (h.l, x, at (1.01), at (0.07), at (0.09)); check (c > 0.999 && d > 0.98, "  Hold on: goes round what you just said", std::min (c, d), 1);
        const double k = kinks (p.l, 0.9, 2.2), base = kinks (t, 0.2, 0.9); check (k < base * 6, "  no clicks at the joins, times a clean tone", k / base, 1);
        auto f = turned (slotFor (Stutter, { { 1, 100 }, { 3, 0 }, { 4, 6 } }), 5, { { 0.5, 1 } }, x); const double drop = rms (f.l, 0.92, 0.98) - rms (f.l, 0.62, 0.68); check (std::abs (drop + 18) < 1.5, "  Fade 6 dB: three repeats later it is 18 dB down", drop, -18);
    }
    { // Tape stop
        auto t = tone (800, 5); auto o = turned (slotFor (TapeStop, { { 1, 1 }, { 2, 0.5 }, { 3, 1 } }), 0, { { 1, 1 }, { 3, 0 } }, t); double lo, hi; const double block = 0.5 * chunk / fs; pitchRange (o.l, 1.49 + block, 1.51 + block, lo, hi); const double mid = 0.5 * (lo + hi); check (std::abs (mid / 800 - 0.5) < 0.02, "tape stop: half way down it runs at half speed", mid / 800, 0.5);
        check (rms (o.l, 2.05, 2.95) < -90, "  then stands still, dB", rms (o.l, 2.05, 2.95), -120); pitchRange (o.l, 3.24, 3.28, lo, hi); check (std::abs (0.5 * (lo + hi) / 800 - 0.5) < 0.06, "  and is at half speed half way through the start", 0.5 * (lo + hi) / 800, 0.5);
        check (score (o.l, t, at (3.6), at (1.3), 0) > 0.999999 && score (o.l, t, at (0.2), at (0.75), 0) > 0.999999, "  before and after, the voice passes untouched and in time", score (o.l, t, at (3.6), at (1.3), 0), 1); check (kinks (o.l, 0.9, 3.7) < kinks (t, 0.2, 0.9) * 4, "  no clicks, times a clean tone", kinks (o.l, 0.9, 3.7) / kinks (t, 0.2, 0.9), 1);
        auto q = turned (slotFor (TapeStop, { { 1, 1 }, { 2, 0.5 } }), 0, { { 1, 1 }, { 1.3, 0 }, { 1.45, 1 }, { 1.5, 0 } }, t); check (kinks (q.l, 0.9, 2.5) < kinks (t, 0.2, 0.9) * 4 && finite (q), "  nor when flicked on and off", kinks (q.l, 0.9, 2.5) / kinks (t, 0.2, 0.9), 1);
    }
    { // Freeze
        auto x = voice (110, 1.2); x.resize (at (7)); auto o = turned (slotFor (Freeze, { { 1, 0 }, { 2, 1 }, { 3, 20000 }, { 4, 20 } }), 0, { { 0.8, 1 }, { 5, 0 } }, x); const double was = rms (x, 0.4, 0.8), a = rms (o.l, 1.4, 2), b = rms (o.l, 4.2, 4.9); check (rms (o.l, 0.1, 0.78) < -90, "freeze: silent until Hold is on", rms (o.l, 0.1, 0.78)); check (std::abs (a - was) < 2 && std::abs (b - a) < 0.7, "  holds its level for four seconds, dB against the voice", b - was, 0);
        const double f = peakFreq (o.l, 320, 340, 0.1, at (3), at (1.5)); check (std::abs (cents (f, 330)) < 5, "  on the same pitch, third overtone in Hz", f, 330); double worst = 0; for (int k = 1; k < 10; ++k) worst = std::max (worst, std::abs (level (o.l, 110 * k, at (3), at (1.5)) - level (x, 110 * k, at (0.3), at (0.5)))); check (worst < 2.5, "  with the same tone colour, worst overtone dB", worst, 0);
        double lo = 99, hi = -99; for (double s = 2; s < 4.8; s += 0.05) { const double v = rms (o.l, s, s + 0.05); lo = std::min (lo, v); hi = std::max (hi, v); } check (hi - lo < 3, "  and steady, wobble in dB", hi - lo, 0); const double fall = rms (o.l, 5.45, 5.55) - rms (o.l, 4.8, 4.95); check (std::abs (fall + 30) < 4, "  Fade 1 s: half a second after letting go it is 30 dB down", fall, -30);
    }
    { // Grains
        auto x = tone (400, 4); auto o = play (Grains, { { 0, 100 }, { 1, 40 }, { 3, 12 } }, x); const double f = peakFreq (o.l, 700, 900, 1, at (1), at (2)); check (std::abs (f - 800) < 8, "grain cloud: an octave up doubles the pitch, Hz", f, 800); auto y = voice (110, 1); y.resize (at (3)); auto p = play (Grains, { { 2, 800 } }, y); check (rms (p.l, 1.2, 1.7) > rms (y, 0.2, 0.9) - 20 && rms (p.l, 2.2, 3) < -90, "  crumbs reach back 800 ms and no further, dB", rms (p.l, 1.2, 1.7), -15);
        Sound c (at (12)); for (auto& v : c) v = 0.25; auto g = play (Grains, { { 0, 20 }, { 1, 6 }, { 6, 0 }, { 7, 20000 } }, c); int count = 0; bool up = false; for (double v : g.l) { if (! up && v > 0.05) { up = true; ++count; } if (v < 0.02) up = false; } check (std::abs (count / 12.0 - 6) < 1.3, "  Density 6 gives six crumbs a second", count / 12.0, 6);
        auto w = voice (110, 6); double near = rms (play (Grains, { { 1, 5 } }, w).l, 1, 6), many = rms (play (Grains, { { 1, 80 }, { 0, 400 } }, w).l, 1, 6); check (std::abs (many - near) < 6, "  thick clouds are not much louder than thin ones, dB", many - near, 0);
    }
    { // Dropouts
        auto x = tone (1000, 30); auto o = play (Dropouts, { { 0, 3 }, { 1, 40 }, { 2, 80 } }, x); int count = 0; double run = 0, lo = 1e9, hi = 0; for (size_t i = 0; i + at (0.001) < x.size(); i += at (0.001)) { double p = 0; for (size_t j = 0; j < at (0.001); ++j) p = std::max (p, std::abs (o.l[i + j])); if (p < 0.02) run += (double) at (0.001) / fs * 1000; else { if (run > 5) { ++count; lo = std::min (lo, run); hi = std::max (hi, run); } run = 0; } }
        check (std::abs (count / 30.0 - 3) < 0.8, "dropouts: Gaps 3 gives three a second", count / 30.0, 3); check (lo > 34 && hi < 82, "  between 40 and 80 ms long, longest", hi, 80); check (kinks (o.l, 0, 30) < 0.25 * std::pow (2 * pi * 1000 / fs, 2) * 8, "  with soft edges, times a clean tone", kinks (o.l, 0, 30) / (0.25 * std::pow (2 * pi * 1000 / fs, 2)), 1);
        auto s = play (Dropouts, { { 0, 3 }, { 1, 40 }, { 2, 80 }, { 4, 1 } }, x); double least = 0; for (double t = 0.5; t < 29; t += 0.01) least = std::min (least, rms (s.l, t, t + 0.01) - rms (x, 1, 2)); check (least > -9, "  A stuck sound: the gaps are filled, quietest moment dB", least, 0);
    }
}

static void places()
{
    auto o = [] (double d, double room, double q, double f) { auto p = play (Distance, { { 0, d }, { 1, room }, { 3, q } }, tone (f, 1.2)); return rms (p.l, 0.6, 1.2) - rms (tone (f, 1.2), 0.6, 1.2); };
    { const double a = o (2, 0, 100, 1000), b = o (8, 0, 100, 1000); check (std::abs (a - b - 12) < 2.5, "near to far: 2 to 8 metres in the open is 12 dB quieter", a - b, 12); check (std::abs (o (8, 0, 0, 1000) - o (2, 0, 0, 1000)) < 2.5, "  Quieter at 0 keeps the level", o (8, 0, 0, 1000) - o (2, 0, 0, 1000), 0); }
    { Noise z; Pole q; q.set (500, fs); Sound x (at (3)); for (auto& s : x) s = 0.5 * q.low (z.bi()); double worst = 0; for (double d : { 0.3, 1.0, 5.0, 30.0 }) for (double room : { 10.0, 50.0, 100.0 }) { const double v = rms (play (Distance, { { 0, d }, { 1, room }, { 3, 0 } }, x).l, 1, 3) - rms (x, 1, 3); if (std::abs (v) > std::abs (worst)) worst = v; } check (std::abs (worst) < 4, "  and with a room too, near and far, worst dB", worst, 0); }
    { const double a = o (30, 0, 0, 8000) - o (30, 0, 0, 500), b = o (1, 0, 0, 8000) - o (1, 0, 0, 500); check (b > -1.5 && a < -9, "  highs fade: 8 kHz against 500 Hz at 30 m, dB", a, -15); const double c = o (0.2, 0, 0, 80) - o (0.2, 0, 0, 1000); check (c > 3 && c < 8, "  very close brings up the lows, dB", c, 5); }
    { auto ratio = [] (double d) { auto x = voice (110, 1); x.resize (at (2)); auto p = play (Distance, { { 0, d }, { 2, 1.5 } }, x); return rms (p.l, 1.05, 1.3) - rms (p.l, 0.5, 0.95); }; const double a = ratio (0.5), b = ratio (20); check (b - a > 15, "  the room grows against the voice, half a metre to 20, dB", b - a, 25); }
    auto ears = [] (double az, double el, double f) { auto p = play (AroundHead, { { 0, az }, { 1, el } }, tone (f, 0.6)); return std::pair { rms (p.l, 0.3, 0.6), rms (p.r, 0.3, 0.6) }; };
    { auto p = play (AroundHead, { { 0, 90 } }, impulse (0.05)); auto edge = [&] (const Sound& x) { const double m = peakAbs (x); size_t i = 0; while (std::abs (x[i]) < 0.35 * m) ++i; return (double) i / fs * 1e6; }; const double d = edge (p.l) - edge (p.r); check (std::abs (d - 656) < 60, "around the head: from the right, the left ear hears later, microseconds", d, 656); }
    { auto [l, r] = ears (90, 0, 5000); check (r - l > 10, "  and duller, 5 kHz in dB", r - l, 15); auto [a, b] = ears (90, 0, 200); check (b - a < 4, "  but the lows go round the head, 200 Hz in dB", b - a, 2); auto [c, d] = ears (-90, 0, 5000); check (std::abs (c - r) < 0.2 && std::abs (d - l) < 0.2, "  left mirrors right", c - r); auto [e, f] = ears (0, 0, 2000); check (std::abs (e - f) < 0.05, "  straight ahead is the same in both ears", e - f); }
    { auto [f, x] = ears (0, 0, 12000); auto [b, y] = ears (180, 0, 12000); check (f - b > 3, "  behind is darker than in front, 12 kHz in dB", f - b, 5); auto dip = [&] (double el) { double lo = 99, at_ = 0; for (double q = 5000; q <= 12000; q += 500) if (const double v = ears (0, el, q).first; v < lo) { lo = v; at_ = q; } return at_; }; const double a = dip (-40), c = dip (60); check (c > a + 2000, "  the notch climbs with height, Hz from low to high", c - a, 5000); }
    { auto p = play (AroundHead, { { 0, 0 }, { 2, 1 }, { 4, 1 } }, tone (3000, 4)); const double f = wobbleRate (p.l, 4); check (std::abs (f - 1) < 0.1, "  circling goes round at the set speed, Hz", f, 1); double lo = 99, hi = -99; for (double s = 0.5; s < 4; s += 0.02) { const double v = rms (p.l, s, s + 0.02) - rms (p.r, s, s + 0.02); lo = std::min (lo, v); hi = std::max (hi, v); } check (hi > 8 && lo < -8, "  and reaches both sides, dB", hi - lo, 25); check (kinks (p.l, 0.3, 4) < kinks (tone (3000, 1), 0.3, 0.9) * 2.5, "  without clicks", kinks (p.l, 0.3, 4) / kinks (tone (3000, 1), 0.3, 0.9), 1); }
    { auto p = play (AroundHead, { { 0, 120 }, { 5, 0 } }, tone (3000, 0.5)); check (std::abs (rms (p.l, 0.2, 0.5) - rms (tone (3000, 0.5), 0.2, 0.5)) < 0.1 && std::abs (rms (p.r, 0.2, 0.5) - rms (p.l, 0.2, 0.5)) < 0.05, "  Strength 0 changes nothing, dB", rms (p.l, 0.2, 0.5) - rms (tone (3000, 0.5), 0.2, 0.5)); }
}

static void safety()
{
    // Every effect with every knob at both ends, fed loud noise: always finite, never louder than a safe bound
    double most = 0; std::string who; bool fin = true; Noise z; Sound x (at (1.2)); for (auto& v : x) v = z.bi() * 0.9;
    for (auto& t : fxTypes()) if (t.id != FileVerb) for (int c = 0; c < 6; ++c) { SlotSettings s; s.type = t.id; for (size_t k = 0; k < t.knobs.size(); ++k) { const bool up = c == 0 ? false : c == 1 ? true : z.uni() > 0.5; s.knob[k] = t.knobs[k].kind == Pick ? knobNorm (t.knobs[k], up ? t.knobs[k].hi : 0) : up ? 1.0f : 0.0f; } auto o = play (only (s), x); if (! finite (o)) { fin = false; printf ("   not finite: %s\n", t.name); } const double p = std::max (peakAbs (o.l), peakAbs (o.r)); if (p > most) { most = p; who = t.name; } }
    check (fin, "every effect stays finite with knobs at their ends"); check (most < 16, "loudest result with full noise, from " + who, most, 16);
    // Clicks: a pure tone while types, order, switches and mixes change
    auto& R = rack(); R.prepare (fs); RackSettings s; for (int i = 0; i < numSlots; ++i) { s[(size_t) i] = slotFor (i % 3 == 0 ? RoomVerb : i % 3 == 1 ? TempoEcho : LowPass, {}, 30); s[(size_t) i].place = i + 1; } double ph = 0, last = 0, ld = 0, kink = 0; Noise q; const int types[] { 0, Slapback, PingPong, HallVerb, LowPass, Doubler, Tape, GatedVerb, Tremolo, Vowel, AutoPan, Chorus, TalkBox, Stutter, TapeStop, Freeze, Grains, Dropouts, Distance, AroundHead };
    for (int b = 0; b < (int) (12 * fs / chunk); ++b)
    {
        double l[chunk], r[chunk]; for (int i = 0; i < chunk; ++i) l[i] = r[i] = 0.2 * std::sin (ph += 2 * pi * 200 / fs); const int every = (int) (0.15 * fs / chunk);
        if (b > every && b % every == 0) { const auto k = (size_t) (q.uni() * 7.99); switch ((b / every) % 4) { case 0: { const int t = types[(size_t) (q.uni() * 19.99)]; s[k] = t ? slotFor (t, {}, 40) : SlotSettings {}; s[k].place = (int) k + 1; break; } case 1: std::swap (s[k].place, s[(k + 3) % 8].place); break; case 2: s[k].on = ! s[k].on; break; default: s[k].mix = (float) (q.uni() * 100); if (s[k].type == LowPass) s[k].knob[2] = q.uni() > 0.5 ? 1 / 127.0f : 0; } }
        R.process (l, r, chunk, s, {}); for (int i = 0; i < chunk; ++i) { const double d = l[i] - last; if (b > 20 && std::abs (d - ld) > kink) { kink = std::abs (d - ld); if (kink > 0.01) { printf ("   bump %.3f at block %d of %d, action %d:", kink, b, every, (b / every) % 4); for (int k : Rack::sorted (s)) printf (" %s%s", fxType (s[(size_t) k].type) ? fxType (s[(size_t) k].type)->name : "-", s[(size_t) k].on ? "" : "(off)"); printf (" out %.2f\n", l[i]); } } ld = d; last = l[i]; }
    }
    check (Line::shortOfMemory() == 0, "no effect ran out of memory", Line::shortOfMemory()); check (kink < 0.01, "no clicks while changing effects, order, switches and mix", kink, 0);
}

int main (int argc, char** argv)
{
    if (argc > 1) fs = std::atof (argv[1]); printf ("--- %.0f Hz\n", fs); echoes(); filters(); spaces(); movement(); drives(); machines(); places(); safety(); printf ("%d problems\n", bad); return bad;
}
