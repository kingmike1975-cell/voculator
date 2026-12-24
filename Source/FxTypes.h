#pragma once
// The rack's catalogue: every effect, its knobs and its starting values. Plain C++, no JUCE.
// Type numbers and knob positions are saved in projects: never change them. Add new types with new numbers,
// new knobs after the last one (up to 10), and new choices at the end of a list.
#include "Blocks.h"
#include "Params.h"

namespace voculator
{
constexpr int numSlots = 8, numFxKnobs = 10;

enum FxId
{
    FxNone = 0, Slapback = 1, TempoEcho, PingPong, MultiTap, Throw, DuckedEcho, ReverseEcho, DubEcho, MetalTube,
    LowPass = 20, HighPass, BandPassFx, NotchFx, CombFx, Vowel,
    RoomVerb = 40, PlateVerb, HallVerb, Cathedral, DarkVerb, ReverseVerb, GatedVerb, FileVerb,
    Doubler = 60, Chorus, Flanger, Phaser, Tremolo, AutoPan, Rotary, RingMod, FreqShift, Vibrato,
    Tape = 80, Tube, Fuzz, Crusher,
    TalkBox = 100, Stutter, TapeStop, Freeze, Grains, Dropouts,
    Distance = 120, AroundHead
};

struct FxKnob { const char* name; Kind kind; float lo, hi, def; Fmt fmt; const char* tip; const char* choices = nullptr; };
struct FxType
{
    int id; const char *family, *name, *note; bool adds; float mix;                 // adds: the dry voice stays whole and the effect joins it
    std::vector<FxKnob> knobs;
};

// Knobs are saved as 0 to 1. Lists use steps of 1/127, so a longer list later does not move old choices.
inline float knobValue (const FxKnob& k, float n)
{
    if (k.kind == Pick) return std::min (k.hi, std::round (n * 127)); if (k.kind == Flag) return n > 0.5f ? 1.0f : 0.0f;
    return k.kind == Log ? k.lo * std::pow (k.hi / k.lo, n) : k.lo + (k.hi - k.lo) * n;
}
inline float knobNorm (const FxKnob& k, float v)
{
    if (k.kind == Pick) return v / 127; if (k.kind == Flag) return v; v = std::clamp (v, k.lo, k.hi);
    return k.kind == Log ? std::log (v / k.lo) / std::log (k.hi / k.lo) : (v - k.lo) / (k.hi - k.lo);
}

inline const std::vector<FxType>& fxTypes()
{
    static const std::vector<FxType> all = []
    {
        auto pick = [] (const char* n, const char* list, int def, const char* tip) { int c = 0; for (auto* s = list; *s; ++s) c += *s == '|'; return FxKnob { n, Pick, 0, (float) c, (float) def, Plain, tip, list }; };
        auto note = [&] (int def) { return pick ("Beat", noteNames, def, "Follows the tempo in Cubase. Free uses the time knob."); };
        auto time = [] (float lo, float hi, float d) { return FxKnob { "Time", Log, lo, hi, d, Msec, "Gap before the repeat. Used when Beat is on Free." }; };
        auto fb = [] (float d, float hi = 95) { return FxKnob { "Repeats", Lin, 0, hi, d, Pct, "How much of each repeat feeds the next." }; };
        auto top = [] (float d) { return FxKnob { "Highs", Log, 500, 20000, d, Hertz, "Repeats lose everything above this." }; };
        auto bot = [] (float d) { return FxKnob { "Lows", Log, 20, 2000, d, Hertz, "Repeats lose everything below this." }; };
        auto wob = [] (float d) { return FxKnob { "Wobble", Lin, 0, 100, d, Pct, "Slow pitch drift, like worn tape." }; };
        auto spread = [] (float d) { return FxKnob { "Spread", Lin, 0, 100, d, Pct, "Width between left and right." }; };
        auto duck = [] (float d) { return FxKnob { "Duck", Lin, 0, 30, d, Db, "How far the effect drops while you speak. It rises in the gaps." }; };
        const FxKnob freq { "Frequency", Log, 40, 18000, 1200, Hertz, "Where the filter sits." }, res { "Peak", Lin, 0, 100, 25, Pct, "How sharply it rings at that point." };
        auto by = [&] (int d) { return pick ("Moved by", "Hand|Slow wave|Voice level", d, "What sweeps it: only you, a repeating wave, or how loud you speak."); };
        auto rate = [] (float d, float hi = 12) { return FxKnob { "Speed", Log, 0.05f, hi, d, Rate, "Used when Beat is on Free." }; };
        const FxKnob depthO { "Depth", Lin, -5, 5, 2, Octaves, "How far it moves. Negative moves down." }; const auto shape = pick ("Shape", shapeNames, 0, "The path of the wave.");
        auto filt = [&] (float f, float r) { auto a = freq; a.def = f; auto b = res; b.def = r; return std::vector<FxKnob> { a, b, pick ("Slope", "Gentle|Steep", 1, "How fast the sound falls away."), by (0), note (0), rate (0.4f), depthO, shape }; };
        auto verb = [&] (float dec, float size, float pre, float hi, float lo, float width, float move) { return std::vector<FxKnob> {
            { "Decay", Log, 0.1f, 20, dec, Secs, "How long it rings." }, { "Size", Lin, 30, 150, size, Pct, "How big the space is." }, { "Wait", Lin, 0, 250, pre, Msec, "Gap before the room answers. Keeps words clear." },
            { "Highs", Log, 500, 20000, hi, Hertz, "Above this, the ring fades much sooner." }, { "Lows", Log, 20, 1000, lo, Hertz, "Keeps lows out of the space." }, spread (width), duck (0), { "Movement", Lin, 0, 100, move, Pct, "Slow drift inside the ring. Hides metallic tones." } }; };
        const FxKnob drive { "Drive", Lin, 0, 100, 40, Pct, "How hard it is pushed." };
        return std::vector<FxType> {
        // ---- echoes
        { Slapback,   "Echo", "Slapback", "One quick repeat, close behind the voice.", true, 25, { note (0), time (40, 300, 110), fb (0), top (5000), bot (120), wob (0), spread (0), duck (0) } },
        { TempoEcho,  "Echo", "Tempo echo", "Repeats on the beat. Each one is a little darker.", true, 30, { note (9), time (20, 4000, 375), fb (30), top (4500), bot (150), wob (8), spread (20), duck (0) } },
        { PingPong,   "Echo", "Ping-pong", "Repeats bounce left and right.", true, 30, { note (8), time (20, 4000, 300), fb (45), top (6000), bot (150), wob (0), spread (100), duck (0) } },
        { MultiTap,   "Echo", "Stadium taps", "Three slaps off far walls.", true, 40, { { "First", Log, 20, 2000, 250, Msec, "First repeat." }, { "Second", Log, 20, 2000, 430, Msec, "Second repeat." }, { "Third", Log, 20, 2000, 610, Msec, "Third repeat." }, fb (15), top (4000), bot (300), spread (70), duck (0) } },
        { Throw,      "Echo", "Last-word throw", "Echoes only what you say while Hold is on.", true, 50, { note (5), time (20, 4000, 500), fb (55), top (4000), bot (250), wob (5), spread (40), { "Hold", Flag, 0, 1, 0, Plain, "Turn on for the word you want to throw, then off. Automate it." } } },
        { DuckedEcho, "Echo", "Ducked echo", "Steps back while you talk, fills the gaps.", true, 40, { note (5), time (20, 4000, 420), fb (40), top (5000), bot (180), wob (5), spread (40), duck (10) } },
        { ReverseEcho,"Echo", "Reverse echo", "Pieces of the voice played backwards underneath.", true, 45, { note (0), time (100, 2000, 500), fb (20), top (6000), bot (150), wob (0), spread (50), duck (0) } },
        { DubEcho,    "Echo", "Dub spiral", "Repeats that build and melt into each other.", true, 45, { note (9), time (20, 4000, 375), fb (80, 110), top (2500), bot (200), wob (25), spread (30), duck (0), drive } },
        { MetalTube,  "Echo", "Metal tube", "Talking through a pipe.", false, 55, { { "Length", Log, 1, 25, 5, Msec, "Longer pipes ring lower." }, { "Ring", Lin, 0, 97, 75, Pct, "How long the pipe rings." }, top (9000), bot (60), spread (20) } },
        // ---- filters
        { LowPass,    "Filter", "Low-pass", "Closes down the highs.", false, 100, filt (1200, 25) },
        { HighPass,   "Filter", "High-pass", "Thins out the lows.", false, 100, filt (500, 20) },
        { BandPassFx, "Filter", "Band-pass", "Leaves one slice of the voice.", false, 100, filt (1100, 35) },
        { NotchFx,    "Filter", "Notch", "Scoops out one slice.", false, 100, filt (900, 20) },
        { CombFx,     "Filter", "Comb", "A row of ringing teeth tuned to a note.", false, 60, { { "Note", Lin, 28, 84, 45, NoteName, "The note the teeth ring at." }, { "Ring", Lin, -97, 97, 80, Pct, "How long it rings. Below zero is hollow." }, top (9000), by (0), note (0), rate (0.2f), depthO, shape } },
        { Vowel,      "Filter", "Vowel", "Bends every sound towards A, E, I, O or U.", false, 85, { { "Vowel", Lin, 0, 4, 0, Two, "0 A, 1 E, 2 I, 3 O, 4 U, and everything between." }, { "Focus", Lin, 20, 200, 100, Pct, "How strongly the vowel shows." }, { "Mouth", Lin, -12, 12, 0, Semis, "Smaller or bigger mouth." }, by (1), note (0), rate (0.5f), { "Depth", Lin, -4, 4, 2, Two, "How many vowels it travels." }, shape } },
        // ---- spaces
        { RoomVerb,   "Space", "Room", "A real room around the voice.", true, 20, verb (0.5f, 60, 4, 7000, 150, 80, 10) },
        { PlateVerb,  "Space", "Plate", "Dense and bright. A classic on vocals.", true, 25, verb (1.8f, 80, 15, 9000, 200, 100, 20) },
        { HallVerb,   "Space", "Hall", "Wide and smooth.", true, 25, verb (2.6f, 100, 25, 6000, 180, 100, 30) },
        { Cathedral,  "Space", "Cathedral", "Stone, height and a very long tail.", true, 30, verb (5, 130, 40, 5000, 150, 100, 25) },
        { DarkVerb,   "Space", "Dark space", "A soft shadow behind the words.", true, 25, verb (2, 90, 20, 1600, 220, 100, 40) },
        { ReverseVerb,"Space", "Reverse reverb", "Swells up instead of dying away.", true, 45, { { "Swell", Log, 100, 2000, 700, Msec, "How long it takes to rise." }, { "Curve", Lin, 10, 60, 36, Db, "How quiet it starts." }, top (6000), bot (200), spread (100), duck (0) } },
        { GatedVerb,  "Space", "Gated reverb", "A big burst that stops dead.", true, 40, { { "Length", Log, 40, 1000, 240, Msec, "Where it stops." }, { "Slope", Lin, 0, 40, 6, Db, "How much it falls before it stops." }, top (8000), bot (200), spread (100), duck (0) } },
        { FileVerb,   "Space", "Your own space", "Loads an impulse response: a recording of a real place or object.", true, 30, { { "Wait", Lin, 0, 250, 0, Msec, "Gap before the space answers." }, top (20000), bot (80), spread (100), duck (0) } },
        // ---- movement
        { Doubler,    "Movement", "Doubler", "Two extra takes of you, one each side.", true, 40, { { "Left time", Lin, 5, 60, 18, Msec, "Delay of the left copy." }, { "Right time", Lin, 5, 60, 27, Msec, "Delay of the right copy." }, { "Detune", Lin, 0, 30, 6, Cents, "How far the pitch wanders." }, rate (0.7f), spread (100), top (12000) } },
        { Chorus,     "Movement", "Chorus", "Thick and shimmering.", true, 45, { rate (0.6f), { "Depth", Lin, 0, 100, 40, Pct, "How far it moves." }, pick ("Voices", "Two|Four|Six", 1, "How many copies."), spread (100), top (12000) } },
        { Flanger,    "Movement", "Flanger", "A jet passing over.", false, 50, { note (0), rate (0.2f), { "Depth", Lin, 0, 100, 70, Pct, "How far it sweeps." }, { "Ring", Lin, -95, 95, 60, Pct, "Metallic feedback. Below zero is hollow." }, { "Time", Lin, 0.3f, 10, 1, Msec, "Shortest delay." }, spread (40) } },
        { Phaser,     "Movement", "Phaser", "Slow swirling notches.", false, 50, { note (0), rate (0.3f), { "Depth", Lin, 0, 100, 80, Pct, "How far it sweeps." }, { "Ring", Lin, 0, 90, 45, Pct, "How sharp the notches are." }, { "Centre", Log, 200, 4000, 800, Hertz, "Middle of the sweep." }, pick ("Stages", "4|6|8|12", 1, "More stages, more notches."), spread (30) } },
        { Tremolo,    "Movement", "Tremolo", "Volume pulses.", false, 100, { note (0), rate (5, 40), { "Depth", Lin, 0, 100, 60, Pct, "How far it dips." }, shape } },
        { AutoPan,    "Movement", "Auto-pan", "Walks from side to side.", false, 100, { note (0), rate (0.5f), { "Depth", Lin, 0, 100, 80, Pct, "How far it travels." }, shape } },
        { Rotary,     "Movement", "Rotating speaker", "A spinning horn and drum.", false, 100, { pick ("Speed", "Slow|Fast|Stop", 0, "It takes a moment to speed up, like the real thing."), { "Fast", Log, 3, 12, 6.5f, Rate, "Turns per second when fast." }, { "Slow", Log, 0.2f, 2, 0.8f, Rate, "Turns per second when slow." }, { "Depth", Lin, 0, 100, 60, Pct, "Pitch and volume wobble." }, spread (80), drive } },
        { RingMod,    "Movement", "Ring modulator", "The classic metal robot.", false, 70, { { "Pitch", Log, 1, 4000, 45, Hertz, "30 to 60 Hz is a robot. Higher is a bell." }, pick ("Wave", "Sine|Square", 0, "Square is harsher."), note (0), rate (0.3f), { "Drift", Lin, 0, 24, 0, Semis, "Moves the pitch slowly." } } },
        { FreqShift,  "Movement", "Frequency shifter", "Slides every tone by the same amount. Unsettling.", false, 100, { { "Shift", Lin, -1000, 1000, 60, Hertz, "Up or down. A few Hz swirls, 100 and more is alien." }, { "Spiral", Lin, 0, 90, 0, Pct, "Feeds the result back in: endless climbing." }, { "Time", Log, 1, 500, 40, Msec, "Gap between turns of the spiral." }, { "Fine", Lin, -10, 10, 0, Rate, "Small steps for slow swirls." } } },
        { Vibrato,    "Movement", "Vibrato", "Pitch wavers up and down.", false, 100, { note (0), rate (5.5f), { "Depth", Lin, 0, 200, 35, Cents, "How far the pitch moves." }, shape } },
        // ---- drive
        { Tape,       "Drive", "Tape", "Round, thick and slightly unsteady.", false, 100, { drive, { "Highs", Log, 2000, 20000, 11000, Hertz, "Where the tape stops." }, { "Bump", Lin, 0, 8, 2, Db, "Low lift around 90 Hz." }, { "Flutter", Lin, 0, 100, 15, Pct, "Speed wobble." } } },
        { Tube,       "Drive", "Tube", "Warm crunch.", false, 100, { drive, { "Lean", Lin, 0, 100, 50, Pct, "Even harmonics: fuller, less edgy." }, top (12000), bot (60) } },
        { Fuzz,       "Drive", "Fuzz", "Torn and furious.", false, 80, { { "Drive", Lin, 0, 100, 60, Pct, "How hard it is pushed." }, { "Gate", Lin, -70, -20, -50, Db, "Cuts the fizz between words." }, top (6000), bot (120) } },
        { Crusher,    "Drive", "Crusher", "Old sampler, broken phone, dying battery.", false, 100, { { "Bits", Lin, 1, 16, 8, Plain, "Fewer bits, more grit." }, { "Rate", Log, 500, 48000, 11025, Hertz, "Lower rates ring and squeal." }, { "Jitter", Lin, 0, 100, 0, Pct, "Unsteady clock." }, top (20000) } },
        // ---- machines
        { TalkBox,    "Machine", "Talk box", "A synthesizer note that your mouth shapes into words.", false, 100, { pick ("Plays", "One note|Your tune|Your tune, on the notes", 0, "One steady note, or the pitch you sing."), { "Note", Lin, 28, 84, 45, NoteName, "Used by One note, and before you start to sing." }, { "Move", Lin, -24, 24, 0, Semis, "Moves the synthesizer up or down." }, { "Glide", Lin, 0, 400, 30, Msec, "How long it slides from note to note." }, pick ("Wave", "Saw|Pulse", 0, "Saw is full and buzzy. Pulse is hollow."), { "Clear", Lin, 0, 100, 40, Pct, "How much s, t and k come through." } } },
        { Stutter,    "Machine", "Stutter", "Catches a piece of a word and repeats it.", false, 100, { note (0), { "Time", Log, 15, 500, 90, Msec, "Length of the piece. Used when Beat is on Free." }, pick ("Times", "2|3|4|6|8", 2, "How often each piece is heard."), { "Chance", Lin, 0, 100, 35, Pct, "How often it happens by itself. At 0 only Hold starts it." }, { "Fade", Lin, 0, 12, 0, Db, "Each repeat is this much quieter." }, { "Hold", Flag, 0, 1, 0, Plain, "Repeats what you just said for as long as it is on. Automate it." } } },
        { TapeStop,   "Machine", "Tape stop", "Slows down to nothing, then starts up again.", false, 100, { { "Stop", Flag, 0, 1, 0, Plain, "On: the tape slows down and stops. Off: it starts again. Automate it." }, { "Slow down", Log, 0.05f, 4, 0.8f, Secs, "Time until it stands still." }, { "Start up", Log, 0.02f, 2, 0.25f, Secs, "Time until it is back at full speed." }, { "Curve", Lin, 0.5f, 3, 1, Two, "Low hangs on and then drops. High drops at once." } } },
        { Freeze,     "Machine", "Freeze", "Holds one moment of your voice for as long as you like.", true, 50, { { "Hold", Flag, 0, 1, 0, Plain, "Turn it on during a vowel. That moment keeps sounding until you turn it off." }, { "Shimmer", Lin, 0, 100, 15, Pct, "0 is perfectly still. More turns it into a choir." }, { "Fade", Log, 0.05f, 10, 1, Secs, "How long it takes to die away after Hold goes off." }, top (12000), bot (100), spread (60), duck (0) } },
        { Grains,     "Machine", "Grain cloud", "Crumbs of your voice floating around you.", true, 40, { { "Size", Log, 10, 400, 90, Msec, "Length of each crumb." }, { "Density", Log, 1, 80, 18, Rate, "Crumbs per second." }, { "Reach", Log, 10, 3000, 400, Msec, "How far back it picks them from." }, { "Pitch", Lin, -24, 24, 0, Semis, "Moves every crumb." }, { "Scatter", Lin, 0, 12, 0, Semis, "Each crumb gets its own pitch, up to this far away." }, { "Backwards", Lin, 0, 100, 0, Pct, "How many play in reverse." }, spread (90), top (12000), duck (0), { "Hold", Flag, 0, 1, 0, Plain, "Stops listening and keeps playing with what it has." } } },
        { Dropouts,   "Machine", "Dropouts", "A call that keeps breaking up.", false, 100, { { "Gaps", Log, 0.2f, 15, 4, Rate, "How many each second." }, { "Shortest", Log, 5, 500, 20, Msec, "Shortest gap." }, { "Longest", Log, 5, 500, 80, Msec, "Longest gap." }, { "Depth", Lin, 0, 60, 60, Down, "How far the voice falls away." }, pick ("Filled by", "Nothing|A stuck sound|Hiss", 0, "What you hear in the gap.") } },
        // ---- placement
        { Distance,   "Place", "Near to far", "From right in your ear to across the field.", false, 100, { { "Distance", Log, 0.2f, 60, 4, Metres, "How far away the speaker stands." }, { "Room", Lin, 0, 100, 50, Pct, "How much the place answers. 0 is an open field." }, { "Decay", Log, 0.1f, 8, 0.9f, Secs, "How long the place rings." }, { "Quieter", Lin, 0, 100, 40, Pct, "How much the level falls with distance. 100 is real life." }, { "Air", Lin, 0, 100, 100, Pct, "How much the highs fade with distance." } } },
        { AroundHead, "Place", "Around the head", "Puts the voice anywhere around you. Made for headphones.", false, 100, { { "Angle", Lin, -180, 180, 60, Degrees, "0 is in front, 90 is right, -90 is left, 180 is behind." }, { "Height", Lin, -45, 90, 0, Degrees, "Below, level or above your ears." }, pick ("Moved by", "Hand|Circling|Side to side", 0, "Circling walks around you. Side to side swings in front."), note (0), rate (0.15f), { "Strength", Lin, 0, 100, 100, Pct, "How strong the effect is. Lower it for loudspeakers." } } },
        };
    }();
    return all;
}
inline const FxType* fxType (int id) { for (auto& t : fxTypes()) if (t.id == id) return &t; return nullptr; }
}
