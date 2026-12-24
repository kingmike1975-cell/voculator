#pragma once
// Eight slots in any order. A slot keeps its number when it moves, so automation and tails follow the effect. No JUCE.
#include "EffectsMore.h"
#include <string_view>

namespace voculator
{
struct SlotSettings { int type = 0, place = 1; bool on = true; float mix = 100, level = 0; std::array<float, numFxKnobs> knob {}; };
using RackSettings = std::array<SlotSettings, numSlots>;

class Rack
{
public:
    // Memory per slot: two delay lines of 4.2 s, rounded up to a power of two as Line does, and a little more
    static size_t memory (double fs) { size_t n = 16; while ((double) n < 4.2 * fs + 8) n *= 2; return n * 2 + 8192; }
    std::array<Fx*, numSlots> file {};                          // the impulse loader lives outside, as it needs JUCE

    void prepare (double sampleRate)
    {
        fs = sampleRate; in.fs = fs; for (auto& s : slot) { s.mem.allocate (memory (fs)); s.blend.prepare (fs, 256 + TalkFx::delay (fs)); for (Fx* f : { (Fx*) &s.freeze }) f->prepare (fs); s.now = {}; s.cur = 0; s.fx = nullptr; s.started = false; }
        voice.prepare (fs); voice.speed (6, 60); order = {}; fade = 1; first = true; dry.prepare (fs, (256 + TalkFx::delay (fs)) * numSlots); ear.prepare (fs, 60, 20, 2); sung = 0; ears = false; Osc().seed (1);
    }
    static int latencyOf (const SlotSettings& s, double fs) { return ! s.on ? 0 : s.type >= Tape && s.type <= Fuzz ? DriveFx::delay (s.type, fs) : s.type == TalkBox ? TalkFx::delay (fs) : 0; }
    static int latency (const RackSettings& r, double fs) { int n = 0; for (auto& s : r) n += latencyOf (s, fs); return n; }
    static std::array<int, numSlots> sorted (const RackSettings& r) { std::array<int, numSlots> o; for (int i = 0; i < numSlots; ++i) o[(size_t) i] = i; std::stable_sort (o.begin(), o.end(), [&] (int a, int b) { return r[(size_t) a].place < r[(size_t) b].place; }); return o; }

    void process (double* l, double* r, int n, const RackSettings& set, const Clock& clock)
    {
        in.clock = clock; in.voiceHz = listen (l, r, n, set); for (int i = 0; i < n; ++i) in.level[(size_t) i] = voice.run (0.5 * (l[i] + r[i]));
        double xl[chunk], xr[chunk]; dry.process (l, r, xl, xr, n, latency (set, fs));
        const auto want = sorted (set); if (first) { order = want; first = false; }
        // A new order dips to the plain voice for a moment, changes, and comes back. What feeds each slot dips too,
        // so no echo or reverb records the jump and plays it back later.
        const bool differ = want != order, busy = differ || fade < 1; const double step = 1 / (0.010 * fs); double f[chunk]; if (busy) for (int i = 0; i < n; ++i) f[i] = fade = differ ? std::max (0.0, fade - step) : std::min (1.0, fade + step);
        for (int k : order) { if (busy) for (int i = 0; i < n; ++i) { l[i] *= f[i]; r[i] *= f[i]; } run (slot[(size_t) k], set[(size_t) k], file[(size_t) k], l, r, n); }
        if (busy) for (int i = 0; i < n; ++i) { l[i] = lerp (xl[i], l[i], f[i]); r[i] = lerp (xr[i], r[i], f[i]); }
        if (differ && fade <= 0) order = want;
    }
    void restart() { for (auto& s : slot) { s.started = false; s.blend.jump (false); } }        // after a pause: no old tails
    double level() const { return in.level[0]; }
private:
    struct Slot { Arena mem; Blend blend; SlotSettings now; int cur = 0; Fx* fx = nullptr; bool started = false; double open = 0; std::array<float, numFxKnobs> smooth {}; EchoFx echo; FilterFx filter; VerbFx verb; CloudFx cloud; MoveFx move; DriveFx drive; TalkFx talk; GlitchFx glitch; FreezeFx freeze; PlaceFx place; };
    static Fx* pick (Slot& s, int t, Fx* f) { return t == FileVerb ? f : t >= Slapback && t <= MetalTube ? (Fx*) &s.echo : t >= LowPass && t <= Vowel ? (Fx*) &s.filter : t == ReverseVerb || t == GatedVerb ? (Fx*) &s.cloud : t >= RoomVerb && t <= DarkVerb ? (Fx*) &s.verb : t >= Doubler && t <= Vibrato ? (Fx*) &s.move : t >= Tape && t <= Crusher ? (Fx*) &s.drive : t == TalkBox ? (Fx*) &s.talk : t == Freeze ? (Fx*) &s.freeze : t >= Stutter && t <= Dropouts ? (Fx*) &s.glitch : t == Distance || t == AroundHead ? (Fx*) &s.place : nullptr; }
    // The pitch you sing, for the talk box. Only worked out while one of them asks for it.
    double listen (const double* l, const double* r, int n, const RackSettings& set)
    {
        bool need = false; for (auto& s : set) need = need || (s.on && s.type == TalkBox && s.knob[0] > 0.5f / 127); if (! need) { ears = false; return 0; } if (! ears) { ears = true; ear.reset(); sung = 0; }
        for (int i = 0; i < n; ++i) if (ear.push (0.5 * (l[i] + r[i]))) { const auto& f = ear.latest(); sung = f.voiced ? hzOf (f.note) : 0; } return sung;
    }
    // Some lists rebuild the sound from scratch (how many copies, how steep). Those fade out, change and fade in, like a new effect.
    static bool rebuilds (const FxKnob& k) { const std::string_view n (k.name); return n == "Slope" && k.kind == Pick ? true : n == "Stages" || n == "Voices" || n == "Wave"; }
    static bool sameBuild (const SlotSettings& a, const SlotSettings& b) { if (a.type != b.type) return false; if (auto* t = fxType (a.type)) for (size_t i = 0; i < t->knobs.size(); ++i) if (rebuilds (t->knobs[i]) && a.knob[i] != b.knob[i]) return false; return true; }
    void run (Slot& s, const SlotSettings& set, Fx* f, double* l, double* r, int n)
    {
        if (! sameBuild (s.now, set) && s.blend.asleep()) { s.now = set; s.cur = set.type; s.fx = pick (s, s.cur, f); s.started = false; }
        if (sameBuild (s.now, set)) { s.now = set; run2 (s, set, l, r, n, set.on && s.fx != nullptr); } else run2 (s, s.now, l, r, n, false);      // still fading out: keep the old knobs
    }
    void run2 (Slot& s, const SlotSettings& set, double* l, double* r, int n, bool want)
    {
        double wl[chunk] {}, wr[chunk] {}; const auto* t = fxType (s.cur); const int lag = s.fx != nullptr ? s.fx->latency (s.cur) : 0;
        if (want || ! s.blend.asleep())
        {
            if (! s.started) { s.mem.rewind(); s.fx->start (s.mem, fs, s.cur); s.started = true; s.smooth = set.knob; s.open = 0; }
            float v[numFxKnobs] {}; const float k = (float) (1 - std::exp (-n / (0.015 * fs)));
            for (size_t i = 0; i < t->knobs.size(); ++i) { const auto kind = t->knobs[i].kind; if (kind == Pick || kind == Flag) s.smooth[i] = set.knob[i]; else { s.smooth[i] += (set.knob[i] - s.smooth[i]) * k; if (std::abs (set.knob[i] - s.smooth[i]) < 1e-4f) s.smooth[i] = set.knob[i]; } v[i] = knobValue (t->knobs[i], s.smooth[i]); }
            std::copy (l, l + n, wl); std::copy (r, r + n, wr); for (int i = 0; i < n && s.open < 1; ++i) { s.open = std::min (1.0, s.open + 1 / (0.012 * fs)); wl[i] *= s.open; wr[i] *= s.open; }      // so a delay does not record a hard edge
            s.fx->process (wl, wr, n, v, in);
            for (int i = 0; i < n; ++i) if (! std::isfinite (wl[i]) || ! std::isfinite (wr[i])) { std::fill (wl, wl + n, 0.0); std::fill (wr, wr + n, 0.0); s.started = false; break; }
        }
        else s.started = false;
        const double m = set.mix * 0.01, g = toGain (set.level); double dg = 1 - m, wg = m; if (t != nullptr && t->adds) { dg = std::min (1.0, 2 - 2 * m); wg = std::min (1.0, 2 * m); }
        s.blend.process (l, r, wl, wr, n, lag, want, dg * g, wg * g); std::copy (wl, wl + n, l); std::copy (wr, wr + n, r);
    }
    double fs = 48000, fade = 1; bool first = true; std::array<Slot, numSlots> slot; std::array<int, numSlots> order {}; FxInput in; Follower voice; Aligned dry; PitchTracker ear; double sung = 0; bool ears = false;
};
}
