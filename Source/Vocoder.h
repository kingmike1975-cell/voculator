#pragma once
// A vocoder that needs nothing but the voice: its own oscillators play the note, the voice shapes them.
// One oscillator, one note, sawtooth: that is the default. The second oscillator is there when wanted. Plain C++, no JUCE.
#include "Pitch.h"

namespace voculator
{
enum Wave { SawWave, PulseWave, NoiseWave };

// Sawtooth or pulse without false tones: every jump is replaced by a smooth, band-limited one.
class Osc
{
public:
    static constexpr int half = 12, fine = 64, room = 32;
    void reset (double phase = 0) { p = phase; std::fill (fix.begin(), fix.end(), 0.0); std::fill (late.begin(), late.end(), 0.0); at = 0; }
    double run (double hz, double fs, int wave, double width)       // about -1 to 1, delayed by 12 samples
    {
        if (wave == NoiseWave) return 0.6 * noise.bi(); const double d = std::min (hz / fs, 0.45), was = p; p += d; double v;
        if (wave == PulseWave) { if (was < width && p >= width) jump ((p - width) / d, -2); if (p >= 1) { p -= 1; jump (p / d, 2); if (p >= width) jump ((p - width) / d, -2); } v = (p < width ? 1.0 : -1.0) - (2 * width - 1); }
        else { if (p >= 1) { p -= 1; jump (p / d, -2); } v = 2 * p - 1; }
        late[(size_t) at] = v; const double y = late[(size_t) ((at - half) & (room - 1))] + fix[(size_t) at]; fix[(size_t) at] = 0; at = (at + 1) & (room - 1); return y;
    }
private:
    static const std::vector<double>& table()                   // difference between a smooth step and a hard one
    {
        static const std::vector<double> t = [] { const int n = half * 2 * fine; std::vector<double> s ((size_t) n + 2), o ((size_t) n + 2); double sum = 0; for (int i = 0; i <= n; ++i) { const double x = (i - half * fine) / (double) fine, u = (double) i / n, w = 0.42 - 0.5 * std::cos (2 * pi * u) + 0.08 * std::cos (4 * pi * u); sum += (std::abs (x) < 1e-9 ? 1 : std::sin (pi * x * 0.92) / (pi * x * 0.92)) * w; s[(size_t) i] = sum; } for (int i = 0; i <= n; ++i) o[(size_t) i] = s[(size_t) i] / sum - (i >= half * fine ? 1 : 0); return o; }(); return t;
    }
    void jump (double ago, double size) { const auto& t = table(); ago = std::clamp (ago, 0.0, 1.0); for (int k = 0; k < half * 2; ++k) { const double x = (k + ago) * fine; const int i = (int) x; const double a = t[(size_t) i], b = t[(size_t) std::min (i + 1, half * 2 * fine)] + (i + 1 == half * fine ? 1 : 0); fix[(size_t) ((at + k) & (room - 1))] += size * lerp (a, b, x - i); } }
    double p = 0; std::array<double, room> fix {}, late {}; int at = 0; Noise noise;
public:
    void seed (uint32_t s) { noise.s = s; table(); }
};

struct VocoderSettings
{
    bool on = false, osc2 = false; int mode = 0, chord = 0, wave = SawWave, wave2 = PulseWave, bands = 20;       // mode: 0 one note, 1 chord, 2 follow the voice
    double note = 45, width = 0.5, semi2 = 0, fine2 = 0, level2 = 0.7, shift = 0, bright = 0, clear = 0.5, smooth = 25, glide = 0, mix = 1, noise = 0;
    std::array<double, 4> notes { 45, 0, 0, 0 }; int count = 1; // filled in by the owner for chords
};

class Vocoder
{
public:
    static constexpr int most = 32;
    void prepare (double sampleRate) { fs = sampleRate; uint32_t s = 77; for (auto& v : voice) { v.a.seed (s += 911); v.b.seed (s += 911); } reset(); }
    void reset() { for (auto& b : band) b = {}; for (size_t i = 0; i < voice.size(); ++i) { voice[i].a.reset (0.13 * (double) i); voice[i].b.reset (0.31 + 0.17 * (double) i); voice[i].note = -1; voice[i].gain = i == 0 ? 1 : 0; } made = 0; ein = eout = 1e-9; gain = 1; soft_ = 0; n1.s = 991; n2.s = 5511; second = 0; }
    // x in, y out. sung = note of the voice, or below 0 when there is none. voiced = 0 to 1.
    void process (const double* x, double* yl, double* yr, int n, const VocoderSettings& s, double sung, double voiced)
    {
        if (made != s.bands || shifted != s.shift) design (s); const double up = glideFor (3, fs), down = glideFor (std::max (4.0, s.smooth), fs), gl = s.glide < 1 ? 1 : 1 - std::exp (-n * 1000.0 / (s.glide * 0.4 * fs));
        for (int i = 0; i < 4; ++i) { auto& v = voice[(size_t) i]; const bool use = i < s.count; double to = s.mode == 2 ? (sung > 0 ? sung : v.note) : s.notes[(size_t) i]; if (to <= 0) to = s.note; if (use) v.note = v.note < 0 ? to : v.note + (to - v.note) * (s.mode == 2 ? std::max (gl, 0.0) : gl); v.want = use ? 1 : 0; v.hz = hzOf (std::max (0.0, v.note)); v.hz2 = hzOf (std::max (0.0, v.note) + s.semi2 + s.fine2 * 0.01); }
        const double slow = glideFor (60, fs), k = glideFor (8, fs), buzz = clamp01 (voiced);
        for (int i = 0; i < n; ++i)
        {
            const double in = x[i]; double c = 0, z = 0, on = 0; second += ((s.osc2 ? s.level2 : 0) - second) * k; if (! s.osc2 && second < 1e-5) second = 0;
            for (auto& v : voice) { v.gain += (v.want - v.gain) * k; if (v.want == 0 && v.gain < 1e-4) { v.gain = 0; continue; } const double o = v.a.run (v.hz, fs, s.wave, s.width); (s.wave == NoiseWave ? z : c) += v.gain * o; if (second > 0) { const double w = v.b.run (v.hz2, fs, s.wave2, s.width); (s.wave2 == NoiseWave ? z : c) += v.gain * second * w; } on += v.gain; }
            const double share = 1 / std::sqrt (std::max (1.0, on)); c *= share; z *= share; if (s.noise > 0) { c *= 1 - s.noise; z = lerp (z, n1.bi() * 0.8, s.noise); }
            // Consonants: when the voice has no note, the upper bands listen to noise instead of the oscillators
            soft_ += ((1 - buzz) - soft_) * k; const double hissNow = n2.bi() * 0.8; double y = 0;
            for (int b = 0; b < made; ++b)
            {
                auto& q = band[(size_t) b]; const double a = q.in2.band (q.in1.band (in)); const double p = a * a; q.env += (p - q.env) * (p > q.env ? up : down); const double e = std::sqrt (q.env + 1e-20), mixn = s.clear * q.air * (0.25 + 0.75 * soft_);
                y += e * q.tilt * q.out2.band (q.out1.band ((c * q.even + z * q.hiss) * (1 - mixn) + hissNow * mixn * q.hiss));
            }
            ein += (in * in - ein) * slow; eout += (y * y - eout) * slow; const double g = ein > 1e-9 ? std::min (40.0, std::sqrt (ein / (eout + 1e-10))) : gain; gain += (g - gain) * slow; const double w = y * gain; yl[i] = lerp (x[i], w, s.mix); yr[i] = yl[i];
        }
        tiltTo (s.bright);
    }
private:
    struct Band { Svf in1, in2, out1, out2; double env = 0, tilt = 1, air = 0, even = 1, hiss = 1, f = 100; };
    struct Voice { Osc a, b; double note = -1, gain = 0, want = 0, hz = 110, hz2 = 110; };
    void design (const VocoderSettings& s)
    {
        const bool fresh = made != s.bands; made = std::clamp (s.bands, 8, (int) most); shifted = s.shift; const double lo = 110, hi = std::min (9500.0, fs * 0.42), ratio = std::pow (hi / lo, 1.0 / (made - 1)), q = 1 / (ratio - 1 / ratio) * 1.25;
        for (int b = 0; b < made; ++b) { auto& v = band[(size_t) b]; if (fresh) { v.in1.clear(); v.in2.clear(); v.env = 0; } v.f = lo * std::pow (ratio, b); v.in1.set (v.f * 0.97, q, fs); v.in2.set (v.f * 1.03, q, fs); const double o = std::min (v.f * std::exp2 (s.shift / 12), fs * 0.45); v.out1.set (o * 0.97, q, fs); v.out2.set (o * 1.03, q, fs); v.air = clamp01 ((std::log2 (v.f / 2200)) / 1.0); v.even = std::sqrt (v.f / 400); v.hiss = 2.2 * std::sqrt (2200 / v.f); }       // evens out a sawtooth, which gets quieter as it goes up, and noise, which gets louder
        last = 99;
    }
    void tiltTo (double db) { if (db == last) return; last = db; for (int b = 0; b < made; ++b) band[(size_t) b].tilt = toGain (db * std::log2 (band[(size_t) b].f / 1000) * 0.5); }
    double fs = 48000, shifted = 0, ein = 0, eout = 0, gain = 1, soft_ = 0, second = 0, last = 99; int made = 0; std::array<Band, most> band; std::array<Voice, 4> voice; Noise n1, n2;
};
}
