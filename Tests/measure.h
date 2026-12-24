#pragma once
// Measuring tools shared by the voice tests. None of them use the plug-in's own readings, except track(), which has its own tests.
#include "../Source/Voice.h"
#include "singer.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
using namespace voculator;
static int bad = 0;
static void check (bool ok, const std::string& name, double got = 0, double want = 0) { if (! ok) ++bad; printf ("%s %-70s %10.3f  (want %.3f)\n", ok ? "ok  " : "FAIL", name.c_str(), got, want); }

struct Track { std::vector<PitchFrame> f; double hop, delay, centre; double time (size_t k) const { return (double) k * hop + hop - centre; } };
static Track track (const std::vector<double>& x, double fs, bool quick)
{
    PitchTracker t; if (quick) t.prepare (fs, 70, 16, 1); else t.prepare (fs, 60, 20, 8); Track r { {}, (double) t.hopSize(), t.delay(), t.centre() }; for (double v : x) if (t.push (v)) r.f.push_back (t.latest()); return r;
}
// The pitch of a steady stretch, from the strongest repeat across many cycles. Independent of the tracker.
static double pitchOf (const std::vector<double>& x, double fs, double from, double length, double near_, double reach = 1.6)
{
    const auto a = (size_t) (from * fs), n = (size_t) (length * fs); auto match = [&] (int lag) { double ab = 0, e = 1e-12; for (size_t i = 0; i < n; ++i) { const double p = x[a + i], q = x[a + i + (size_t) lag]; ab += p * q; e += p * p + q * q; } return 2 * ab / e; };
    const double T = fs / near_; int best = (int) T; double top = -9; for (int lag = (int) (T / reach); lag <= (int) (T * reach); ++lag) if (const double v = match (lag) - 0.0001 * std::abs (lag - T) / T; v > top) { top = v; best = lag; }
    if (reach > 2) for (int lag = (int) (T / reach) + 1; lag < best - 2; ++lag) if (const double v = match (lag); v > top - 0.03 && v >= match (lag - 1) && v >= match (lag + 1)) { best = lag; break; }      // a steady note also repeats every second cycle: the shortest repeat is the pitch
    double fine = best; for (int k = 1; k <= 8; k *= 2) { const int c = (int) std::lround (fine * k); if (a + n + (size_t) c + 2 >= x.size()) break; int b = c; double t2 = -9; for (int d = -3; d <= 3; ++d) if (const double v = match (c + d); v > t2) { t2 = v; b = c + d; } const double y0 = match (b - 1), y1 = match (b), y2 = match (b + 1), den = y0 - 2 * y1 + y2; fine = (b + (den < 0 ? 0.5 * (y0 - y2) / den : 0)) / k; } return fs / fine;
}
static double toneAt (const std::vector<double>& x, double fs, double from, double length, double f) { double re = 0, im = 0; const auto a = (size_t) (from * fs), n = (size_t) (length * fs); for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n); re += w * x[a + i] * std::cos (2 * pi * f * (double) i / fs); im += w * x[a + i] * std::sin (2 * pi * f * (double) i / fs); } return 2 * std::sqrt (re * re + im * im) / (double) n * 2; }
// How much energy lies between the harmonics, dB: roughness, warble, false notes
static double dirt (const std::vector<double>& x, double fs, double from, double length, double f0) { double on = 0, off = 0; for (int k = 1; k * f0 < 4000; ++k) { on += std::pow (toneAt (x, fs, from, length, k * f0), 2); for (double d : { 0.35, 0.5, 0.65 }) off += std::pow (toneAt (x, fs, from, length, (k + d - 1) * f0), 2) / 3; } return 10 * std::log10 (off / on + 1e-15); }
// Where a resonance sits: centre of energy of the harmonic peaks between two frequencies, on a level curve
static double formantAt (const std::vector<double>& x, double fs, double from, double length, double f0, double lo, double hi) { double s = 0, e = 0; for (int k = (int) std::ceil (lo / f0); k * f0 < hi; ++k) { const double p = std::pow (toneAt (x, fs, from, length, k * f0), 2); s += p; e += p * k * f0; } return e / s; }
static double rmsOf (const std::vector<double>& x, double fs, double a, double b) { double s = 0; for (auto i = (size_t) (a * fs); i < (size_t) (b * fs); ++i) s += x[i] * x[i]; return std::sqrt (s / ((b - a) * fs)); }

static double spectrumAt (const std::vector<double>& x, double fs, double a, double len, double lo, double hi) { double s = 0; int n = 0; for (double f = lo; f < hi; f *= 1.012) { s += std::pow (toneAt (x, fs, a, len, f), 2); ++n; } return 10 * std::log10 (s / n + 1e-20); }
// Every single cycle of a sound: when, how long, and how much it looks like the next one. Straight from the sound.
struct OneCycle { double at, length, alike; };
static std::vector<OneCycle> everyCycle (const std::vector<double>& y, double fs, const std::function<double (double)>& hz, double from, double to)
{
    Svf lo; lo.set (1500, 0.6, fs); std::vector<double> z (y.size()); for (size_t i = 0; i < y.size(); ++i) z[i] = lo.low (y[i]); double t = from * fs, top = -1, where = t; for (double d = 0; d < fs / hz (from); ++d) { double e = 0; for (int i = -8; i < 8; ++i) e += std::pow (z[(size_t) (t + d + i)], 2); if (e > top) { top = e; where = t + d; } } t = where; std::vector<OneCycle> out;
    while (t < to * fs) { const double T = fs / hz (t / fs); const int H = (int) (T * 0.35); double best = -9, len = T; auto score = [&] (double L) { double ab = 0, aa = 1e-12, bb = 1e-12; for (int i = -H / 4; i < H; ++i) { const double p = z[(size_t) (t + i)], u = t + L + i; const auto k = (size_t) u; const double q = z[k] + (u - (double) k) * (z[k + 1] - z[k]); ab += p * q; aa += p * p; bb += q * q; } return ab / std::sqrt (aa * bb); }; auto look = [&] (double a, double b, double by) { for (double L = a; L <= b; L += by) if (const double v = score (L); v > best) { best = v; len = L; } }; look (T * 0.85, T * 1.17, 1); const double c = len; look (c - 1, c + 1, 0.05); out.push_back ({ t / fs, len, best }); t += len; } return out;
}
struct Out { std::vector<double> l, r; std::vector<VoiceSection::Shown> seen; int delay = 0; double seconds = 0; };
static Out voice (const std::vector<double>& x, double fs, const VoiceSettings& s, const std::function<void (double, VoiceSettings&)>& change = {})
{
    static VoiceSection v; v.prepare (fs); v.use (s.engine()); Out o; o.delay = v.latency (s.engine()); VoiceSettings now = s; Noise rnd; const auto t0 = std::clock();
    for (size_t i = 0; i < x.size();) { const int n = std::min ({ (int) chunk, 1 + (int) (rnd.uni() * chunk), (int) (x.size() - i) }); double l[chunk], r[chunk]; for (int j = 0; j < n; ++j) l[j] = r[j] = x[i + (size_t) j]; if (change) change ((double) i / fs, now); v.process (l, r, n, now, [&] (VoiceSection::Shown q) { o.seen.push_back (q); }); o.l.insert (o.l.end(), l, l + n); o.r.insert (o.r.end(), r, r + n); i += (size_t) n; }
    o.seconds = (double) (std::clock() - t0) / CLOCKS_PER_SEC; return o;
}
