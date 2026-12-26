#pragma once
// Short words for writing whole-chain presets, shared by MoreCharacters.h and SongVoices.h. Plain C++, no JUCE.
#include "Presets.h"
#include "FxTypes.h"
#include "Voice.h"

namespace voculator
{
namespace make
{
    using Set = std::vector<std::pair<const char*, float>>; using Fxs = std::vector<FxSet>;

    struct Shelf        // one group: name, level correction in dB, note, EQ, parameters, effects in order
    {
        const char* group;
        Preset operator() (const char* n, float trim, const char* note, std::vector<Band> eq, Set set = {}, Fxs fx = {}) const
        {
            Preset p { group, n, note, std::move (eq), CharacterBank }; p.set = std::move (set); p.fx = std::move (fx); p.trim = trim; return p;
        }
    };
    inline Preset held (Preset p, CompSettings s) { p.useComp = true; p.comp = s; return p; }
    inline Preset worn (Preset p, GlueSettings s) { p.useGlue = true; p.glue = s; return p; }
    inline CompSettings gentle() { return c (-3, 2.0f, 10, 0, 8, 100, 100, 2); }
    inline CompSettings steady() { return c (-4, 3, 5, 0, 8, 90, 100, 3.5f); }
    inline CompSettings firm()   { return c (-6, 4, 3, 0, 6, 110, 100, 5); }
    inline CompSettings crushed() { return c (-10, 10, 1, 60, 3, 100, 100, 6); }
    inline GlueSettings dirt (float drive, float colour = 60) { return g (drive, colour, 0, 100, 0); }

    inline Set both (std::initializer_list<Set> parts) { Set all; for (auto& p : parts) all.insert (all.end(), p.begin(), p.end()); return all; }
    inline Set body (float pitch, float formant) { return { { "pitch", pitch }, { "formant", formant } }; }
    inline Set dense (float amount) { return { { "dens_on", 1 }, { "dens", amount } }; }
    inline Set sparkle (float amount, float from = 4000) { return { { "exc_on", 1 }, { "exc", amount }, { "exc_hz", from } }; }

    // Autotune in the key and scale already chosen, and a voice held on one note
    inline Set tuned (float speed, float human, float vibrato = 100) { return { { "tune_on", 1 }, { "tune_speed", speed }, { "tune_human", human }, { "vib_keep", vibrato } }; }
    inline Set oneNote (float note) { return { { "tune_on", 1 }, { "tune_scale", (float) OneNote }, { "tune_note", note }, { "tune_speed", 0 }, { "tune_human", 0 }, { "vib_keep", 0 } }; }

    // An extra voice: which of the three, interval, level, side, body, detune, late
    enum Interval { InSemitones, OctaveDown, SixthDown, FifthDown, FourthDown, ThirdDown, Same, ThirdUp, FourthUp, FifthUp, SixthUp, OctaveUp };
    inline Set layer (int n, int interval, float level, float side = 0, float size = 0, float detune = 0, float late = 0, float semitones = -12)
    {
        static const char* const id[3][8] {
            { "lay1_on", "lay1_step", "lay1_lev", "lay1_pan", "lay1_form", "lay1_det", "lay1_late", "lay1_semi" },
            { "lay2_on", "lay2_step", "lay2_lev", "lay2_pan", "lay2_form", "lay2_det", "lay2_late", "lay2_semi" },
            { "lay3_on", "lay3_step", "lay3_lev", "lay3_pan", "lay3_form", "lay3_det", "lay3_late", "lay3_semi" } };
        const auto& i = id[n - 1]; return { { i[0], 1 }, { i[1], (float) interval }, { i[2], level }, { i[3], side }, { i[4], size }, { i[5], detune }, { i[6], late }, { i[7], semitones } };
    }
    inline Set shifted (int n, float semitones, float level, float side = 0, float size = 0, float late = 0) { return layer (n, InSemitones, level, side, size, 0, late, semitones); }

    // The vocoder: one oscillator, the way these sound best
    enum Plays { PlaysNote, PlaysChord, PlaysMyVoice };     // waves: SawWave, PulseWave, NoiseWave
    inline Set vocoder (int plays, int wave, float bands, float note = 45) { return { { "voc_on", 1 }, { "voc_mode", (float) plays }, { "voc_wave", (float) wave }, { "voc_bands", bands }, { "voc_note", note } }; }

    // Places on the Beat list
    enum Beat { FreeTime, Bar, Half, HalfDotted, HalfTriplet, Quarter, QuarterDotted, QuarterTriplet, Eighth, EighthDotted, EighthTriplet, Sixteenth, SixteenthDotted, SixteenthTriplet, ThirtySecond };
}
}
