#pragma once
// The Voice section: follows the note, tunes it, shifts pitch and body size, adds layers, growl, whisper and the vocoder.
// Plain C++, no JUCE.
#include "Shift.h"
#include "Vocoder.h"
#include "Breath.h"
#include <bit>

namespace voculator
{
// Quality and Live both work vibration by vibration (Cycles in Shift.h); Quality looks further ahead and mixes neighbours.
// Stretch works on 150 ms blocks (Signalsmith Stretch). Measured side by side in Tests/voice_bench.cpp.
enum { QualityEngine, LiveEngine, StretchEngine };
constexpr int numLayers = 3;
inline constexpr const char* keyNames = "C|C#|D|D#|E|F|F#|G|G#|A|A#|B";
inline constexpr const char* scaleNames = "Every note|Major|Minor|Harmonic minor|Major pentatonic|Minor pentatonic|Blues|Dorian|Mixolydian|My notes|One note";
enum { EveryNote, MajorScale, MinorScale, HarmonicMinor, MajorPent, MinorPent, BluesScale, Dorian, Mixolydian, MyNotes, OneNote };
inline constexpr const char* stepNames = "Semitones|Octave down|6th down|5th down|4th down|3rd down|Same note|3rd up|4th up|5th up|6th up|Octave up";
inline constexpr const char* chordNames = "3 notes|4 notes|5th|Octaves";

inline int scaleMask (int scale, int key, int mine)             // which of the 12 notes are allowed, C first
{
    static constexpr int shape[] { 0b111111111111, 0b101010110101, 0b010110101101, 0b100110101101, 0b001010010101, 0b010010101001, 0b010011101001, 0b011010101101, 0b011010110101 };
    if (scale >= MyNotes) return scale == MyNotes ? mine & 4095 : 4095; const int s = shape[std::clamp (scale, 0, 8)]; return ((s << key) | (s >> (12 - key))) & 4095;
}
inline double nearestNote (double n, int mask, double held = -1)       // held: stays there until clearly past the halfway point
{
    if ((mask & 4095) == 0) return n; double best = 1e9, at = n; const int c = (int) std::lround (n); for (int k = c - 12; k <= c + 12; ++k) if (mask >> (((k % 12) + 12) % 12) & 1) { double d = std::abs (n - k); if (k == held) d -= 0.3; if (d < best) { best = d; at = k; } } return at;
}
// The note so many steps along the scale from this one
inline int along (int note, int steps, int mask) { int n = note; const int by = steps < 0 ? -1 : 1; for (int guard = 0; steps != 0 && guard < 60; ++guard) { n += by; if (mask >> (((n % 12) + 12) % 12) & 1) steps -= by; } return n; }

struct LayerSettings { bool on = false; int step = 1; double semis = -12, formant = 0, level = -6, pan = 0, detune = 0, late = 0; };
struct VoiceSettings
{
    bool live = false, blocks = false, tune = false, follow = false; int engine() const { return live ? LiveEngine : blocks ? StretchEngine : QualityEngine; }
    double pitch = 0, formant = 0, sweep = 0, sweepHz = 0.3, lead = 0, growl = 0, whisper = 0;
    int key = 0, scale = 0, mine = 4095; double oneNote = 45, speed = 80, amount = 1, human = 0.5, a4 = 440;
    double vibKeep = 1, vibAdd = 0, vibHz = 5.5;
    std::array<LayerSettings, numLayers> layer; VocoderSettings voc;
};

// The scale the harmonies walk along: the chosen one, or major when every note is allowed
inline int harmonyMask (const VoiceSettings& s) { return s.scale == EveryNote || s.scale == OneNote || (s.scale == MyNotes && std::popcount ((unsigned) s.mine & 4095) < 5) || s.scale == MajorPent ? scaleMask (MajorScale, s.key, 0) : s.scale == MinorPent || s.scale == BluesScale ? scaleMask (MinorScale, s.key, 0) : scaleMask (s.scale, s.key, s.mine); }

class VoiceSection
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate; quick.prepare (fs, 70, 16, 1); careful.prepare (fs, 60, 20, 8); cycles.prepare (fs); lead.prepare (fs, 2, blockMs, hopMs); for (auto& s : extra) s.prepare (fs, 1, blockMs, hopMs);
        const int longest = (int) (0.3 * fs); dry.prepare (fs, longest); mem.allocate ((size_t) (0.25 * fs) * 3 + 4096); voc.prepare (fs); hush.prepare (fs); track.assign (trackSize, {}); gateLine.assign (32768 * 2, 0.0f); mode = 0; restart();
    }
    static int tuneDelay (int engine, double fs) { return (int) std::ceil ((engine == LiveEngine ? 0.0245 : 0.062) * fs); }
    int latency (int engine) const { return tuneDelay (engine, fs) + (engine == StretchEngine ? lead.latency() : 0); }
    int engine() const { return mode; }
    void use (int engine) { mode = engine; restart(); }        // call only while silent
    void restart()
    {
        quick.reset(); careful.reset(); cycles.prepare (fs); player.reset(); for (auto& p : more) p.reset(); lead.reset(); for (auto& s : extra) s.reset(); mem.rewind(); for (auto& l : lateLine) l.take (mem, 0.066 * fs); dry.prepare (fs, (int) (0.3 * fs)); voc.reset(); hush.reset();
        frames = 0; for (auto& t : track) t = {}; std::fill (gateLine.begin(), gateLine.end(), 0.0f); gatePos = 0; gate = 0; shiftOn = 0; warm = 0; for (auto& g : layerOn) g = 0; for (auto& w : layerWarm) w = 0; for (auto& g : layerGain) g = 0; center = center2 = 0; held = -1; corr = 0; sure = 0; was = false; vib = 0; sweepAt = 0; growlAt = 0; leadGain = -1; grow = whisp = vocMix = 0; rough = 0; pitchNow = formNow = 0; first = true;
    }
    // Readings for the screen, one per 4 ms: sung note, note aimed for, note coming out (0 = no note)
    struct Shown { float sung = 0, target = 0, out = 0; };
    template <typename F> void process (double* l, double* r, int n, const VoiceSettings& s, F&& show)
    {
        harmony = harmonyMask (s); const bool live = mode == LiveEngine; auto& tr = live ? quick : careful; const double ref = 12 * std::log2 (s.a4 / 440); const int D = tuneDelay (mode, fs); player.smooth = live ? 2 : 3; for (auto& p : more) p.smooth = player.smooth;
        for (int i = 0; i < n; ++i) { cycles.write (l[i], r[i]); if (tr.push (0.5 * (l[i] + r[i]))) { control (tr.latest(), s, ref); const auto& t = track[(size_t) ((frames - 1) % trackSize)]; show (Shown { t.voiced ? (float) t.sung : 0, t.voiced ? (float) t.target : 0, t.voiced ? (float) (t.sung + t.shift + s.pitch) : 0 }); } }
        const double base = tr.centre() - tr.hopSize(), per = 1.0 / tr.hopSize(); auto idx = [&] (double t) { return (t + base) * per; };
        cycles.find ([&] (double t) { const auto& c = look (std::lround (idx (t))); return PitchFrame { c.sung, 1, c.voiced }; }, live ? 1e18 : (double) (frames - 1) / per - base);
        const double from = (double) cycles.written() - n - D; auto plainShift = [&] (double t) { const double x = idx (t), f = std::floor (x); return lerp (look ((long) f).shift, look ((long) f + 1).shift, x - f); };
        // The tracker averages over a few cycles; each cycle's own length is sharper in time. When tuning is firm, correct from that.
        auto shiftAt = [&] (double t, double cycle) { const double sh = plainShift (t); if (cycle <= 0) return sh; const double x = idx (t), f = std::floor (x); const auto &a = look ((long) f), &b = look ((long) f + 1); if (! a.voiced || ! b.voiced || a.firm <= 0) return sh; const double off = noteOf (fs / cycle) - lerp (a.sung, b.sung, x - f); return std::abs (off) > 2.5 ? sh : sh - off * a.firm; };

        // Slow movement of the settings, so turning a knob glides
        const double k = 1 - std::exp (-n / (0.02 * fs)); if (first) { pitchNow = s.pitch; formNow = s.formant; leadGain = toGain (s.lead) * (s.lead > -59.5); } pitchNow += (s.pitch - pitchNow) * k; if (std::abs (s.pitch - pitchNow) < 1e-3) pitchNow = s.pitch; formNow += (s.formant - formNow) * k; if (std::abs (s.formant - formNow) < 1e-3) formNow = s.formant; first = false;
        sweepAt += s.sweepHz * n / fs; sweepAt -= std::floor (sweepAt); const double form = formNow + s.sweep * std::sin (2 * pi * sweepAt);
        double tl[chunk], tr_[chunk], gv[chunk]; const bool moved = std::abs (pitchNow) > 1e-6 || std::abs (form) > 1e-6 || s.sweep > 0;
        { const bool v = look (std::lround (idx (from + n / 2))).voiced; const double g = 1 / (0.005 * fs); for (int i = 0; i < n; ++i) gv[i] = gate = v ? std::min (1.0, gate + g) : std::max (0.0, gate - g); }

        double mixL[chunk] {}, mixR[chunk] {}; const double gl = glideFor (12, fs); const double leadTo = s.lead > -59.5 ? toGain (s.lead) : 0;
        if (mode != StretchEngine)
        {
            const double bodyWithPitch = s.follow ? pitchNow : 0; player.process (cycles, from, n, [&] (double t, double c) { return shiftAt (t, c) + pitchNow; }, [&] (double) { return form + bodyWithPitch; }, tl, tr_);
            for (int i = 0; i < n; ++i) { leadGain += (leadTo - leadGain) * gl; if (std::abs (leadTo - leadGain) < 1e-7) leadGain = leadTo; mixL[i] = leadGain * tl[i]; mixR[i] = leadGain * tr_[i]; }
            for (size_t j = 0; j < numLayers; ++j) layer (j, s.layer[j], from, n, mixL, mixR, gv, [&] (double* a, double* b) { more[j].process (cycles, from, n, [&] (double t, double c) { return shiftAt (t, c) + pitchNow + layerShift (j, idx (t), s.layer[j]); }, [&] (double) { return form + s.layer[j].formant; }, a, b); }, [&] { more[j].reset(); }, 0);
        }
        else
        {
            player.process (cycles, from, n, shiftAt, [] (double) { return 0.0; }, tl, tr_);        // tuning: exact and quick to land
            const int L = lead.latency(); const double heard = from - lead.before(); const auto& c = look (std::lround (idx (heard + 0.0))); const double hz = c.voiced ? hzOf (c.sung + c.shift) : 0;
            // The untouched path waits as long as the stretcher takes; unvoiced sounds use it whenever the body size is unchanged
            double wl[chunk], wr[chunk], sl[chunk] {}, sr[chunk] {}, gd[chunk]; dry.process (tl, tr_, wl, wr, n, L); for (int i = 0; i < n; ++i) { gateLine[(size_t) (gatePos & 65535)] = (float) gv[i]; gd[i] = gateLine[(size_t) ((gatePos - (uint32_t) L) & 65535)]; ++gatePos; }
            if (moved || shiftOn > 0) { if (warm == 0) lead.reset(); lead.set (c.voiced ? pitchNow : 0, form, s.follow, hz); lead.process (tl, tr_, sl, sr, n); warm = std::min (1 << 28, warm + n); } else warm = 0;
            const double to = moved && warm > L ? 1 : 0, st = 1 / (0.012 * fs); const bool body = std::abs (form) > 0.05 || s.sweep > 0;
            for (int i = 0; i < n; ++i) { if (shiftOn != to) shiftOn = to > shiftOn ? std::min (to, shiftOn + st) : std::max (to, shiftOn - st); bodyMix += ((body ? 1.0 : 0.0) - bodyMix) * gl; const double w = shiftOn * std::max (gd[i], bodyMix), a = lerp (wl[i], sl[i], w), b = lerp (wr[i], sr[i], w); leadGain += (leadTo - leadGain) * gl; if (std::abs (leadTo - leadGain) < 1e-7) leadGain = leadTo; mixL[i] = leadGain * a; mixR[i] = leadGain * b; }
            for (size_t j = 0; j < numLayers; ++j) layer (j, s.layer[j], from, n, mixL, mixR, gd, [&] (double* a, double* b) { const auto& q = look (std::lround (idx (heard))); extra[j].set (q.voiced ? pitchNow + layerShift (j, idx (heard), s.layer[j]) : 0, form + s.layer[j].formant, false, q.voiced ? hzOf (q.sung + q.shift) : 0); extra[j].process (tl, tr_, a, b, n); }, [&] { extra[j].reset(); }, extra[j].latency());
        }
        for (int i = 0; i < n; ++i) { l[i] = mixL[i]; r[i] = mixR[i]; }

        // From here on, the note that belongs to the sound now leaving
        const auto& now = look (std::lround (idx (from + n / 2 - (mode == StretchEngine ? lead.latency() : 0)))); outNote = now.voiced ? now.sung + now.shift + pitchNow : 0; const double outHz = now.voiced ? hzOf (outNote) : 0;
        if (s.growl > 0 || grow > 1e-4)
            for (int i = 0; i < n; ++i)
            {   // every second vibration weaker, unevenly, as in a real growl
                grow += (s.growl * (now.voiced ? 1 : 0) - grow) * glideFor (15, fs); growlAt += (outHz > 0 ? outHz : 60) * 0.5 / fs; if (growlAt >= 1) { growlAt -= 1; roughTo = 0.6 + 0.4 * rnd.uni(); } rough += (roughTo - rough) * glideFor (3, fs);
                const double c = 0.5 + 0.5 * std::cos (2 * pi * growlAt), m = 1 - 0.9 * grow * rough * c * std::sqrt (c), up = 1 + 0.45 * grow; l[i] = bend (l[i] * m * up, grow); r[i] = bend (r[i] * m * up, grow);
            }
        if (s.whisper > 0 || whisp > 1e-4)
        {
            if (whisp <= 1e-4) hush.reset(); double m[chunk], a[chunk], b[chunk]; for (int i = 0; i < n; ++i) m[i] = 0.5 * (l[i] + r[i]); hush.process (m, a, b, n);
            for (int i = 0; i < n; ++i) { whisp += (s.whisper - whisp) * gl; l[i] = lerp (l[i], a[i], whisp); r[i] = lerp (r[i], b[i], whisp); }
        }
        if (s.voc.on || vocMix > 1e-4)
        {
            if (vocMix <= 1e-4) voc.reset(); double m[chunk], a[chunk], b[chunk]; for (int i = 0; i < n; ++i) m[i] = 0.5 * (l[i] + r[i]); auto v = s.voc; chordFor (v, s); const double mx = v.mix; v.mix = 1; voc.process (m, a, b, n, v, outNote, now.voiced ? 1 : 0);
            const double to = s.voc.on ? mx : 0; for (int i = 0; i < n; ++i) { vocMix += (to - vocMix) * gl; if (std::abs (to - vocMix) < 1e-6) vocMix = to; l[i] = lerp (l[i], a[i], vocMix); r[i] = lerp (r[i], b[i], vocMix); }
        }
        else vocMix = 0;
    }
    double note() const { return outNote; }
    static constexpr double blockMs = 150, hopMs = 30;          // chosen by measurement for voices down to 65 Hz: see Tests/voice_test.cpp
    static void chordFor (VocoderSettings& v, const VoiceSettings& s)
    {
        v.count = 1; v.notes[0] = v.note; if (v.mode != 1) return; const int root = (int) std::lround (v.note), mask = harmonyMask (s);
        const int at = (int) nearestNote (root, mask); v.notes[0] = at; if (v.chord == 3) { v.notes = { (double) at, at + 12.0, at + 24.0, 0 }; v.count = 3; return; } if (v.chord == 2) { v.notes = { (double) at, (double) along (at, 4, mask), at + 12.0, 0 }; v.count = 3; return; }
        v.notes = { (double) at, (double) along (at, 2, mask), (double) along (at, 4, mask), (double) along (at, 6, mask) }; v.count = v.chord == 1 ? 4 : 3;
    }
private:
    struct Ctl { double sung = 57, shift = 0, target = 57, firm = 0; bool voiced = false; };
    static constexpr int trackSize = 512;
    const Ctl& look (long f) const { const auto last = (long) frames - 1; f = std::clamp (f, std::max (0L, last - trackSize + 2), std::max (0L, last)); return track[(size_t) (f % trackSize)]; }
    static double bend (double x, double a) { return a <= 0 ? x : lerp (x, std::tanh (x * (1 + 3 * a)) / (1 + 2 * a), a); }

    // Once per frame: where the sung note is, where it should be, and how far to move it now
    void control (const PitchFrame& p, const VoiceSettings& s, double ref)
    {
        Ctl c; const double hop = 0.004; c.voiced = p.voiced; const int mask = scaleMask (s.scale, s.key, s.mine);
        if (! p.voiced) { was = false; sure = 0; const auto& b = look ((long) frames - 1); c.sung = b.sung; c.target = b.target; c.shift = 0; }
        else
        {
            const double n = p.note; if (! was) { center = center2 = n; drift = 0; corr = 0; held = -1; sure = 0; vib = 0; age = 0; } was = true; ++age;
            const double a = 1 - std::exp (-hop / 0.075); center += (n - center) * a; center2 += (center - center2) * a; drift += (center - center2 - drift) * a;
            sure = age > 38 && std::abs (n - center2) < 0.9 && std::abs (drift) < 0.14 ? std::min (1.0, sure + hop / 0.22) : std::max (0.0, sure - hop / 0.03); const double calm = clamp01 (sure * 2 - 1);      // 1 on a held note
            const double seen = lerp (n, center2, s.human * calm); held = s.scale == OneNote ? s.oneNote : nearestNote (seen - ref, mask, held); const double T = held + ref; c.sung = n; c.target = T;
            const double e = s.tune ? T - seen : 0, kr = s.speed < 1 || ! s.tune ? 1 : 1 - std::exp (-hop * 1000 * 2.3 / s.speed); corr += (e - corr) * kr;
            vib += s.vibHz * hop; vib -= std::floor (vib); c.shift = (s.tune ? s.amount : 0) * corr + (s.vibKeep - 1) * (n - center2) * calm + s.vibAdd * std::sin (2 * pi * vib) * calm;
            c.shift = std::clamp (c.shift, -36.0, 36.0); c.firm = s.tune ? s.amount * kr * (1 - s.human * calm) : 0;
        }
        track[(size_t) (frames % trackSize)] = c; ++frames;
    }
    double layerShift (size_t, double frame, const LayerSettings& s) const
    {
        const double fine = s.detune * 0.01; if (s.step == 0) return s.semis + fine; if (s.step == 1) return fine - 12; if (s.step == 6) return fine; if (s.step == 11) return fine + 12; static constexpr int steps[] { 0, 0, -5, -4, -3, -2, 0, 2, 3, 4, 5, 0 };
        auto at = [&] (long f) { const int t = (int) std::lround (look (f).target); return (double) (along (t, steps[s.step], harmony) - t); }; const double f = std::floor (frame); return lerp (at ((long) f), at ((long) f + 1), frame - f) + fine;
    }
    template <typename P, typename R> void layer (size_t j, const LayerSettings& s, double, int n, double* ml, double* mr, const double* g, P&& play, R&& clear, int delay)
    {
        if (! s.on && layerOn[j] <= 0) { layerWarm[j] = 0; return; } if (layerWarm[j] == 0) { clear(); layerGain[j] = toGain (s.level); } double a[chunk], b[chunk]; play (a, b); layerWarm[j] = std::min (1 << 28, layerWarm[j] + n);
        const double to = s.on && layerWarm[j] > delay ? 1 : 0, st = 1 / (0.015 * fs), lv = toGain (s.level), k = glideFor (12, fs), pl = std::sqrt (0.5 * (1 - s.pan)) * 1.41421356, pr = std::sqrt (0.5 * (1 + s.pan)) * 1.41421356, d = 1 + s.late * 0.001 * fs;
        for (int i = 0; i < n; ++i) { if (layerOn[j] != to) layerOn[j] = to > layerOn[j] ? std::min (to, layerOn[j] + st) : std::max (to, layerOn[j] - st); layerGain[j] += (lv - layerGain[j]) * k; panL[j] += (pl - panL[j]) * k; panR[j] += (pr - panR[j]) * k; lateBy[j] += (d - lateBy[j]) * glideFor (60, fs); lateLine[j].write (0.5 * (a[i] + b[i])); const double x = lateLine[j].read (lateBy[j]) * layerOn[j] * layerGain[j] * (0.35 + 0.65 * g[i]); ml[i] += x * panL[j]; mr[i] += x * panR[j]; }
    }
    int harmony = 4095;                                         // notes the layers may use
    double fs = 48000; int mode = 0, age = 0; bool was = false, first = true; PitchTracker quick, careful; Cycles cycles; CyclePlayer player; std::array<CyclePlayer, numLayers> more; Stretch lead; std::array<Stretch, numLayers> extra; Aligned dry; Arena mem; std::array<Line, numLayers> lateLine; Vocoder voc; Breath hush; Noise rnd;
    std::vector<Ctl> track; int64_t frames = 0; std::vector<float> gateLine; uint32_t gatePos = 0; int warm = 0; std::array<int, numLayers> layerWarm {}; std::array<double, numLayers> layerOn {}, layerGain {}, panL { 1, 1, 1 }, panR { 1, 1, 1 }, lateBy { 1, 1, 1 };
    double gate = 0, shiftOn = 0, bodyMix = 0, center = 0, center2 = 0, drift = 0, held = -1, corr = 0, sure = 0, vib = 0, sweepAt = 0, growlAt = 0, leadGain = 1, grow = 0, whisp = 0, vocMix = 0, rough = 0, roughTo = 1, pitchNow = 0, formNow = 0, outNote = 0;
};
}
