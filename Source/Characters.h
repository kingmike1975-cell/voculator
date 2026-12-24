#pragma once
// Characters: whole-chain presets, the front door of the plug-in. Loading one sets Tone, Voice, Effects and Finish and
// leaves Clean, the song's key and the delivery settings as they are. Everything it sets stays open to change.
// Values are starting points from common practice. Loudness was matched by measurement, nothing was judged by ear.
// Named for the sound, never for a film character or a product.
#include "Presets.h"
#include "FxTypes.h"
#include "Voice.h"

namespace voculator
{
inline const std::vector<Preset>& characters()
{
    using namespace make; using Set = std::vector<std::pair<const char*, float>>; using Fxs = std::vector<FxSet>;
    // Group, name, note, EQ, parameters, effects in order, level correction in dB
    auto who = [] (const char* gr, const char* n, const char* note, std::vector<Band> eq, Set set, Fxs fx, float trim) { Preset p { gr, n, note, std::move (eq), CharacterBank }; p.set = std::move (set); p.fx = std::move (fx); p.trim = trim; return p; };
    auto held = [] (Preset p, CompSettings s) { p.useComp = true; p.comp = s; return p; };
    auto worn = [] (Preset p, GlueSettings s) { p.useGlue = true; p.glue = s; return p; };
    const CompSettings gentle = c (-3, 2.0f, 10, 0, 8, 100, 100, 2), steady = c (-4, 3, 5, 0, 8, 90, 100, 3.5f), firm = c (-6, 4, 3, 0, 6, 110, 100, 5);
    const float saw = 0, pulse = 1, oneNote = 0, chord = 1, myVoice = 2;

    static const std::vector<Preset> list {
    // ---- close to the real voice
    held (who ("Natural", "Voice booth", "Dry and close, in a small treated room.", { hpf (60), low (150, -2) }, {}, { { RoomVerb, { { "Decay", 0.25f }, { "Wait", 2 } }, 5 } }, 2.2f), gentle),
    held (who ("Natural", "Big and near", "Late-night radio: deep, dense, right at your ear.", { hpf (45), low (130, 2.5f), bell (320, -2.5f, 1), bell (3500, 1.5f, 0.8f) }, { { "dens_on", 1 }, { "dens", 45 } }, {}, 3.1f), firm),
    held (who ("Natural", "Inner thoughts", "A voice inside your head.", { hpf (70), low (150, 1.5f) }, {}, { { Doubler, { { "Detune", 4 } }, 22 }, { DarkVerb, { { "Decay", 2 } }, 20 } }, 0.7f), gentle),

    // ---- size
    held (who ("Size", "Trailer giant", "Deep chest, slow weight, a big dark hall behind.", { hpf (40), low (110, 3), bell (350, -3, 1), bell (2800, 2, 0.9f) }, { { "pitch", -3 }, { "formant", -3 }, { "dens_on", 1 }, { "dens", 40 } }, { { HallVerb, { { "Decay", 2.2f }, { "Highs", 3500 } }, 10 } }, 4.5f), firm),
    who ("Size", "Bigger body", "Same note, larger person.", {}, { { "formant", -3 } }, {}, 1.3f),
    who ("Size", "Smaller body", "Same note, smaller person.", {}, { { "formant", 3 } }, {}, 0.6f),
    who ("Size", "Cartoon child", "Higher and smaller.", { hpf (140) }, { { "pitch", 5 }, { "formant", 3 } }, {}, 1.3f),
    who ("Size", "Chipmunk", "The sped-up tape sound, at normal speed.", { hpf (180) }, { { "pitch", 9 }, { "follow", 1 } }, {}, 0.3f),
    who ("Size", "Disguised witness", "Lower and narrower. A disguise can be undone, so do not rely on it to hide someone.", { hpf (160, 3), lpf (3800, 3) }, { { "pitch", -4 }, { "formant", -2 } }, {}, 1.8f),

    // ---- creatures
    who ("Creatures", "Demon", "Two deeper voices under yours, burning a little.", { low (120, 2) }, { { "lay1_on", 1 }, { "lay1_step", 0 }, { "lay1_semi", -7 }, { "lay1_form", -4 }, { "lay1_lev", -3 }, { "lay2_on", 1 }, { "lay2_step", 0 }, { "lay2_semi", -12 }, { "lay2_form", -6 }, { "lay2_lev", -2 }, { "lay2_pan", 0 }, { "lead", -4 } }, { { Tube, { { "Drive", 40 } } }, { DarkVerb, { { "Decay", 1.6f } }, 14 } }, -1.6f),
    who ("Creatures", "Growling beast", "Huge, rough and close.", { low (110, 3), bell (2500, 2, 0.9f) }, { { "pitch", -4 }, { "formant", -5 }, { "growl", 60 } }, { { Tube, { { "Drive", 30 } } } }, 0.7f),
    who ("Creatures", "Shifting creature", "Its body keeps growing and shrinking.", {}, { { "sweep", 4 }, { "sweep_hz", 0.3f }, { "pitch", -2 } }, { { Chorus, {}, 20 } }, 0.2f),
    who ("Creatures", "Alien duet", "One throat, three pitches.", { hpf (100) }, { { "lay1_on", 1 }, { "lay1_step", 0 }, { "lay1_semi", 7 }, { "lay1_lev", -5 }, { "lay1_pan", -40 }, { "lay2_on", 1 }, { "lay2_step", 0 }, { "lay2_semi", -5 }, { "lay2_lev", -4 }, { "lay2_pan", 40 } }, { { RingMod, { { "Pitch", 60 } }, 15 }, { PlateVerb, {}, 12 } }, -1.5f),
    who ("Creatures", "Ghost whisper", "All breath, with words that arrive before they are said.", { hpf (150), high (7000, -2) }, { { "whisper", 100 } }, { { ReverseVerb, {}, 35 }, { DarkVerb, { { "Decay", 3.5f } }, 28 } }, -3.5f),
    who ("Creatures", "Voices in the walls", "Crumbs of what you said, turning around you.", { hpf (120), lpf (7000, 1) }, { { "whisper", 35 } }, { { Grains, { { "Size", 160 }, { "Density", 14 }, { "Reach", 1600 }, { "Pitch", -3 }, { "Scatter", 3 }, { "Backwards", 50 } }, 50 }, { DarkVerb, { { "Decay", 3 } }, 25 } }, -0.6f),

    // ---- machines
    who ("Machines", "Classic robot", "The metal buzz of old television.", { hpf (120) }, {}, { { RingMod, { { "Pitch", 45 } }, 80 } }, 3.2f),
    who ("Machines", "Monotone android", "One note, no feelings.", { hpf (80) }, { { "tune_on", 1 }, { "tune_scale", (float) OneNote }, { "tune_note", 45 }, { "tune_speed", 0 }, { "tune_human", 0 }, { "vib_keep", 0 } }, {}, 0.7f),
    who ("Machines", "Broken android", "Sticks, repeats and runs out of bits.", { hpf (120) }, { { "tune_on", 1 }, { "tune_scale", (float) OneNote }, { "tune_note", 45 }, { "tune_speed", 0 }, { "tune_human", 0 }, { "vib_keep", 0 } }, { { Stutter, { { "Time", 40 }, { "Times", 2 }, { "Chance", 22 } } }, { Crusher, { { "Bits", 8 }, { "Rate", 11025 } } } }, 1.0f),
    who ("Machines", "Ship computer", "Calm, clean and slightly metallic.", { hpf (130), high (8000, 2) }, {}, { { MetalTube, { { "Length", 6 }, { "Ring", 60 } }, 20 }, { Chorus, { { "Depth", 25 } }, 30 }, { RoomVerb, { { "Decay", 0.4f }, { "Highs", 11000 } }, 12 } }, -2.2f),
    who ("Machines", "Helmet or mask", "Boxed in behind a visor.", { hpf (180), bell (400, 5, 1.6f), bell (900, 5, 1.8f), lpf (5500, 2) }, {}, { { MetalTube, { { "Length", 4 }, { "Ring", 45 } }, 30 }, { Tube, { { "Drive", 20 } } } }, -2.6f),
    who ("Machines", "Talking synthesizer", "A synthesizer tuned to A2 that speaks your words.", {}, {}, { { TalkBox, { { "Note", 45 } } } }, -0.9f),

    // ---- radios and phones
    held (worn (who ("Radios and phones", "Telephone", "Narrow, with a little overload.", { hpf (320, 4), lpf (3300, 4), bell (1600, 4, 1) }, {}, {}, 4.5f), g (45, 60, 0, 100, 0)), firm),
    held (worn (who ("Radios and phones", "Walkie-talkie", "Squashed and barking.", { hpf (480, 4), lpf (2800, 4), bell (1900, 7, 1.4f) }, {}, {}, 8.6f), g (85, 70, 0, 100, 0)), c (-10, 10, 1, 60, 3, 100, 100, 6)),
    held (worn (who ("Radios and phones", "Old wireless", "A warm wooden set from the 1930s.", { hpf (180, 3), lpf (4500, 3), bell (850, 3, 0.8f), bell (250, 2, 1) }, {}, {}, 2.9f), g (35, 80, 0, 100, 0)), steady),
    held (worn (who ("Radios and phones", "Bullhorn", "Honking and overdriven, with a slap off the buildings.", { hpf (550, 4), lpf (4200, 3), bell (1300, 8, 2), bell (2600, 4, 2) }, {}, { { Slapback, { { "Time", 180 }, { "Highs", 2500 } }, 12 } }, 5.8f), g (95, 40, 0, 100, 0)), firm),
    held (who ("Radios and phones", "Dropped call", "The signal keeps going.", { hpf (300, 3), lpf (3400, 3) }, {}, { { Crusher, { { "Bits", 9 }, { "Rate", 8000 } } }, { Dropouts, { { "Gaps", 3 }, { "Shortest", 20 }, { "Longest", 80 } } } }, 5.3f), firm),

    // ---- places
    who ("Places", "Behind the wall", "Muffled, from the next room.", { hpf (90), lpf (420, 3), bell (160, 3, 1) }, {}, { { RoomVerb, { { "Decay", 0.6f }, { "Highs", 1200 } }, 25 } }, -1.9f),
    who ("Places", "Cathedral", "Stone, height and five seconds of echo.", { hpf (90) }, {}, { { voculator::Cathedral, { { "Decay", 5 }, { "Wait", 40 }, { "Highs", 5000 } }, 32 } }, -0.6f),
    held (who ("Places", "Stadium announcer", "Your words come back from three stands.", { hpf (250, 3), lpf (5500, 2), bell (1500, 3, 0.9f) }, {}, { { MultiTap, {}, 38 }, { HallVerb, { { "Decay", 3.5f }, { "Lows", 300 } }, 22 } }, 2.2f), firm),
    who ("Places", "Across the field", "Thirty metres away in the open.", {}, {}, { { Distance, { { "Distance", 30 }, { "Room", 5 }, { "Decay", 1.4f }, { "Quieter", 20 } } } }, 6.5f),
    who ("Places", "Circling voice", "Walks slowly around your head. Use headphones.", {}, {}, { { AroundHead, { { "Angle", 0 }, { "Moved by", 1 }, { "Speed", 0.12f } } }, { RoomVerb, { { "Decay", 0.5f } }, 10 } }, -0.4f),
    who ("Places", "Spinning speaker", "Sung or spoken through an old organ cabinet.", { hpf (90) }, {}, { { Tube, { { "Drive", 25 } } }, { Rotary, {} } }, 2.3f),
    who ("Places", "Dub spiral", "Every line melts into the next.", { hpf (110) }, {}, { { DubEcho, {}, 32 }, { PlateVerb, {}, 12 } }, -2.0f),

    // ---- singing: tuning. All of them use the Key and Scale on the Voice page, which stay as you set them.
    held (who ("Tuning", "Gentle tuning", "Eases each note into place and keeps your vibrato. Set your key on the Voice page.", {}, { { "tune_on", 1 }, { "tune_speed", 80 }, { "tune_human", 50 }, { "vib_keep", 100 } }, {}, 2.4f), gentle),
    held (who ("Tuning", "Close tuning", "Firmly in tune, still a person. A soft double and a bright plate.", { hpf (90), low (160, -2) }, { { "tune_on", 1 }, { "tune_speed", 25 }, { "tune_human", 25 }, { "vib_keep", 80 } }, { { Doubler, { { "Detune", 5 } }, 20 }, { PlateVerb, { { "Decay", 1.5f } }, 14 } }, 1.4f), steady),
    held (who ("Tuning", "Hard tuning", "Snaps from note to note. Strongest with a scale chosen on the Voice page.", { hpf (90) }, { { "tune_on", 1 }, { "tune_speed", 0 }, { "tune_human", 0 }, { "vib_keep", 0 } }, {}, 3.2f), steady),
    held (who ("Tuning", "Hard tuning, wide", "The same snap with width, echo and shine.", { hpf (110), low (180, -2) }, { { "tune_on", 1 }, { "tune_speed", 0 }, { "tune_human", 0 }, { "vib_keep", 0 } }, { { Doubler, { { "Detune", 9 } }, 32 }, { PingPong, { { "Repeats", 30 } }, 14 }, { PlateVerb, {}, 14 } }, 0.7f), steady),
    who ("Tuning", "Three-part harmony", "You, with a third and a fifth above, in your key.", { hpf (90) }, { { "tune_on", 1 }, { "tune_speed", 40 }, { "tune_human", 30 }, { "lay1_on", 1 }, { "lay1_step", 7 }, { "lay1_lev", -7 }, { "lay1_pan", -45 }, { "lay1_det", 5 }, { "lay1_late", 10 }, { "lay2_on", 1 }, { "lay2_step", 9 }, { "lay2_lev", -8 }, { "lay2_pan", 45 }, { "lay2_det", -5 }, { "lay2_late", 16 } }, { { PlateVerb, {}, 15 } }, -1.8f),
    who ("Tuning", "Low octave double", "A second you, an octave down.", { hpf (60) }, { { "tune_on", 1 }, { "tune_speed", 40 }, { "tune_human", 30 }, { "lay1_on", 1 }, { "lay1_step", 1 }, { "lay1_lev", -6 } }, {}, -1.1f),

    // ---- vocoder. One oscillator, except the last two.
    who ("Vocoder", "Singing robot", "One sawtooth that follows the tune you sing.", {}, { { "voc_on", 1 }, { "voc_mode", myVoice }, { "voc_wave", saw }, { "voc_bands", 20 } }, {}, -0.5f),
    who ("Vocoder", "Robot chord", "You speak, it sings three notes in your key.", {}, { { "voc_on", 1 }, { "voc_mode", chord }, { "voc_note", 45 }, { "voc_wave", saw }, { "voc_bands", 24 } }, { { Chorus, { { "Depth", 25 } }, 25 } }, -2.1f),
    who ("Vocoder", "One-note robot", "The plain one: a single low sawtooth on A2.", {}, { { "voc_on", 1 }, { "voc_mode", oneNote }, { "voc_note", 45 }, { "voc_wave", saw }, { "voc_bands", 20 } }, {}, -0.3f),
    who ("Vocoder", "Early machine", "Ten bands, coarse and dark, like the first ones.", {}, { { "voc_on", 1 }, { "voc_mode", oneNote }, { "voc_note", 43 }, { "voc_wave", saw }, { "voc_bands", 10 }, { "voc_bright", -3 }, { "voc_clear", 35 } }, { { Tape, { { "Drive", 35 } } } }, 0.3f),
    who ("Vocoder", "Hollow robot", "A pulse wave, thin and woody.", {}, { { "voc_on", 1 }, { "voc_mode", myVoice }, { "voc_wave", pulse }, { "voc_width", 25 }, { "voc_bands", 18 } }, {}, -0.6f),
    who ("Vocoder", "Word pad", "Speech smeared into a slow, wide chord.", {}, { { "voc_on", 1 }, { "voc_mode", chord }, { "voc_note", 48 }, { "voc_chord", 1 }, { "voc_wave", saw }, { "voc_smooth", 220 }, { "voc_bright", -2 }, { "voc_clear", 30 } }, { { Chorus, {}, 45 }, { HallVerb, { { "Decay", 4 } }, 32 } }, -4.4f),
    who ("Vocoder", "Detuned pair", "Two sawtooths a hair apart: thicker, slowly beating.", {}, { { "voc_on", 1 }, { "voc_mode", myVoice }, { "voc_wave", saw }, { "voc_bands", 22 }, { "voc2_on", 1 }, { "voc2_wave", saw }, { "voc2_semi", 0 }, { "voc2_fine", 9 }, { "voc2_level", 80 } }, {}, -0.6f),
    who ("Vocoder", "Robot giant", "A second oscillator an octave down gives it a floor.", {}, { { "voc_on", 1 }, { "voc_mode", oneNote }, { "voc_note", 40 }, { "voc_shift", -2 }, { "voc_wave", saw }, { "voc_bands", 20 }, { "voc2_on", 1 }, { "voc2_wave", pulse }, { "voc2_semi", -12 }, { "voc2_fine", 0 }, { "voc2_level", 75 } }, { { Tube, { { "Drive", 25 } } } }, -0.6f),
    };
    return list;
}
}
