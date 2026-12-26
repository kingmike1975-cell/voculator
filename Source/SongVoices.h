#pragma once
// Whole-chain presets for sung and rapped vocals, at the top of the Music shelf. Everything that tunes or harmonizes follows the
// Key and Scale already chosen on the Voice page, and echoes follow the song's tempo. Each group is a function of its own.
#include "PresetKit.h"

namespace voculator
{
namespace song
{
using namespace make;

inline std::vector<Preset> tuning()
{
    const Shelf v { "Tuning" };
    return {
    held (v ("Invisible tuning", 2.7f, "Only the notes that miss are moved, and only most of the way.", { hpf (75) }, both ({ tuned (150, 80), { { "tune_amount", 70 } } })), gentle()),
    held (v ("Slow slide tuning", 1.6f, "Leans into each note like a pedal steel.", { hpf (85) }, tuned (240, 20, 60), { { PlateVerb, { { "Decay", 1.8f } }, 14 } }), gentle()),
    held (v ("Snap with vibrato", 2.8f, "Hard steps between notes, then a machine vibrato on top.", { hpf (90) }, both ({ tuned (0, 0, 0), { { "vib_add", 45 }, { "vib_hz", 5.8f } } }), { { PlateVerb, {}, 12 } }), steady()),
    held (v ("Bright pop snap", 3.6f, "Fast tuning, a little smaller and shinier.", { hpf (120), bell (300, -2.5f, 1), high (9000, 2.5f), when (bell (7000, -6, 1.8f), -14) }, both ({ tuned (8, 8, 30), { { "formant", 1 } }, sparkle (25) }), { { Doubler, { { "Detune", 7 } }, 22 }, { PlateVerb, { { "Decay", 1.3f } }, 12 } }), firm()),
    held (v ("Deep snap", 4.1f, "Hard tuning with a bigger chest. Made for low voices.", { hpf (50), low (130, 2), bell (320, -2, 1) }, both ({ tuned (0, 5, 0), { { "formant", -2 } } }), { { PlateVerb, { { "Decay", 1.4f }, { "Highs", 5000 } }, 12 } }), steady()),
    held (v ("Watery tuning", 1, "Snapped notes under a slow chorus.", { hpf (100) }, tuned (0, 0, 0), { { Chorus, { { "Speed", 0.35f }, { "Depth", 60 } }, 42 }, { HallVerb, { { "Decay", 2.4f } }, 16 } }), steady()),
    held (v ("Steady held notes", 2.7f, "Long notes stand still. Quick ones stay yours.", { hpf (80) }, tuned (90, 5, 0)), gentle()),
    };
}

inline std::vector<Preset> leads()
{
    const Shelf v { "Lead vocals" };
    return {
    held (v ("Dry and up front", 4.1f, "No space at all. Every word at the lips.", { hpf (105, 3), bell (260, -3.5f, 1), bell (2200, 2, 0.9f), bell (4500, 2.5f, 0.8f), high (10000, 2), when (bell (6800, -5, 1.8f), -14) }), firm()),
    held (v ("Baritone lead", 2.3f, "Keeps the chest, clears the mud, finds the words.", { hpf (55), bell (230, -2.5f, 1), bell (1800, 1.5f, 0.9f), bell (4200, 1.5f, 0.9f) }, dense (25), { { PlateVerb, { { "Decay", 1.5f }, { "Highs", 6500 }, { "Lows", 260 } }, 13 } }), steady()),
    held (v ("Big ballad", 3.8f, "A long hall that waits for you to finish.", { hpf (85), bell (280, -2, 1), high (10000, 2) }, {}, { { HallVerb, { { "Decay", 3.6f }, { "Wait", 55 }, { "Lows", 280 }, { "Duck", 7 } }, 30 }, { TempoEcho, { { "Beat", Quarter }, { "Repeats", 22 }, { "Duck", 8 } }, 12 } }), steady()),
    held (v ("Intimate verse", 2.7f, "Breath, lips and hardly any room.", { hpf (70), low (170, 1.5f), high (9000, 1.5f), when (bell (6800, -5, 1.8f), -14) }, dense (65), { { RoomVerb, { { "Decay", 0.4f } }, 9 }, { Doubler, { { "Detune", 3 } }, 10 } }), firm()),
    held (v ("Wide chorus", 1.4f, "The same singer, twice the width.", { hpf (105), bell (300, -2, 1), bell (3400, 1.5f, 0.8f) }, both ({ layer (1, Same, -9, -90, 0.6f, 11, 18), layer (2, Same, -9, 90, -0.6f, -11, 27) }), { { PlateVerb, { { "Decay", 2 }, { "Wait", 30 } }, 17 }, { PingPong, { { "Beat", Eighth }, { "Repeats", 25 }, { "Duck", 6 } }, 10 } }), steady()),
    held (worn (v ("Gritty lead", 3.4f, "Tube heat on the loud words.", { hpf (90), bell (350, -2, 1), bell (2800, 2, 0.9f) }, {}, { { Tube, { { "Drive", 48 }, { "Lean", 60 } } }, { RoomVerb, { { "Decay", 0.6f } }, 12 } }), dirt (15)), firm()),
    held (v ("Slap lead", 2.6f, "One quick echo, tight and dry.", { hpf (90), bell (2600, 2, 0.8f) }, {}, { { Slapback, { { "Time", 118 }, { "Highs", 4200 } }, 24 } }), steady()),
    held (v ("Silk lead", 2.6f, "Smooth on top, soft esses, a bright short plate.", { hpf (85), bell (280, -2, 1), bell (2600, -1, 1), high (11000, 3), when (bell (7200, -7, 1.7f), -15) }, sparkle (18, 7000), { { PlateVerb, { { "Decay", 1.3f }, { "Highs", 12000 } }, 15 } }), steady()),
    held (v ("Falsetto lift", 2.1f, "Body for a light high voice, with air around it.", { hpf (130), bell (420, 2, 0.9f), bell (3000, 1, 0.8f), high (9000, 2) }, both ({ { { "formant", -1 } }, dense (40) }), { { Doubler, { { "Detune", 6 } }, 20 }, { HallVerb, { { "Decay", 2.4f } }, 18 } }), steady()),
    held (v ("Belter under control", 3, "Holds the loud notes back without shrinking them.", { hpf (95), when (bell (2900, -6, 1), -12), when (bell (1100, -3, 1.2f), -10) }, { { "mb_on", 1 }, { "mb_ratio", 3 }, { "mb_up", 8 } }, { { HallVerb, { { "Decay", 1.8f }, { "Wait", 30 } }, 15 } }), firm()),
    held (v ("Bridge, far away", 1.5f, "For the eight bars where everything steps back.", { hpf (220), lpf (6000, 1) }, {}, { { Distance, { { "Distance", 5 }, { "Room", 60 }, { "Decay", 1.8f }, { "Quieter", 0 } } }, { Chorus, { { "Depth", 35 } }, 25 } }), steady()),
    held (v ("Last chorus", 3.9f, "Doubles, octave, echo and hall, all at once.", { hpf (110), bell (300, -2.5f, 1), bell (3400, 2, 0.8f), high (10000, 2) }, both ({ layer (1, Same, -8, -80, 0.8f, 12, 20), layer (2, Same, -8, 80, -0.8f, -12, 30), layer (3, OctaveUp, -17, 0, 1, 5, 12) }), { { TempoEcho, { { "Beat", QuarterDotted }, { "Repeats", 25 }, { "Duck", 8 } }, 13 }, { HallVerb, { { "Decay", 2.8f }, { "Wait", 40 }, { "Duck", 5 } }, 20 } }), firm()),
    };
}

inline std::vector<Preset> harmony()
{
    const Shelf v { "Harmony and stacks" };
    return {
    v ("Third above", -1.6f, "One harmony, close and a little softer.", { hpf (90) }, both ({ tuned (45, 35), layer (1, ThirdUp, -6, 35, 0.6f, 5, 14) }), { { PlateVerb, {}, 13 } }),
    v ("Third below", -1.6f, "The warm one, underneath the tune.", { hpf (75) }, both ({ tuned (45, 35), layer (1, ThirdDown, -5, -35, -0.6f, -5, 16) }), { { PlateVerb, {}, 13 } }),
    v ("Sixth below", -2, "Wide and sweet, an old duet sound.", { hpf (70) }, both ({ tuned (45, 35), layer (1, SixthDown, -5, 40, -1, 6, 18) }), { { PlateVerb, { { "Decay", 2 } }, 14 } }),
    v ("Fifth and octave", -1.7f, "Open and strong, with no third to argue with the chord.", { hpf (75) }, both ({ tuned (35, 25), layer (1, FifthUp, -7, -50, 0.8f, 6, 12), layer (2, OctaveDown, -7, 50, -0.8f, -6, 20) }), { { HallVerb, { { "Decay", 2 } }, 14 } }),
    v ("Four-part close", -3.7f, "Barbershop spacing, everyone round one microphone.", { hpf (90) }, both ({ tuned (30, 25, 60), layer (1, ThirdUp, -5, -30, 0.5f, 4, 9), layer (2, ThirdDown, -5, 30, -0.7f, -4, 14), layer (3, FifthDown, -5, 10, -1.4f, 3, 20) }), { { RoomVerb, { { "Decay", 0.7f } }, 14 } }),
    v ("Gospel stack", -4.7f, "Big, joyful and right behind you.", { hpf (90), bell (2800, 1.5f, 0.9f) }, both ({ tuned (55, 45, 120), layer (1, ThirdUp, -4, -70, 1.2f, 11, 20), layer (2, FifthUp, -5, 70, 1.8f, -11, 30), layer (3, FourthDown, -5, 0, -1.6f, 8, 38) }), { { Doubler, { { "Detune", 12 } }, 30 }, { HallVerb, { { "Decay", 1.9f }, { "Wait", 22 } }, 22 } }),
    v ("Church choir", -3.1f, "Robes, stone and a very high roof.", { hpf (110), high (7000, -1.5f) }, both ({ tuned (70, 50), { { "lead", -5 } }, layer (1, ThirdUp, -4, -65, 1.4f, 10, 32), layer (2, FifthUp, -5, 65, 1.8f, -10, 44), layer (3, OctaveDown, -5, 0, -1.5f, 7, 26) }), { { Doubler, { { "Detune", 14 } }, 38 }, { voculator::Cathedral, { { "Decay", 4.5f } }, 34 } }),
    v ("Tight doubles", -1.6f, "Two more takes of the same line, left and right.", { hpf (95) }, both ({ layer (1, Same, -5, -75, 0.5f, 8, 15), layer (2, Same, -5, 75, -0.5f, -8, 24) })),
    v ("Loose gang", -6.1f, "Four friends who learned it this afternoon.", { hpf (110), bell (1400, 2, 0.8f) }, both ({ layer (1, Same, -2, -80, 1.8f, 24, 38), layer (2, Same, -2, 80, -1.8f, -22, 52), layer (3, OctaveDown, -9, 15, -1, 14, 30) }), { { Tube, { { "Drive", 28 } } }, { RoomVerb, { { "Decay", 0.8f }, { "Size", 80 } }, 24 } }),
    v ("Whispered double", 0.1f, "Breath laid exactly along the tune.", { hpf (90), high (8000, 1.5f) }, both ({ { { "whisper", 22 } }, layer (1, Same, -7, -60, 1, 6, 16), layer (2, Same, -7, 60, 1, -6, 24) }), { { PlateVerb, { { "Decay", 1.4f } }, 11 } }),
    v ("Octave above shimmer", -0.9f, "A faint second voice, high over the first.", { hpf (90) }, both ({ tuned (45, 35), layer (1, OctaveUp, -12, 0, 0.5f, 5, 20) }), { { HallVerb, { { "Decay", 4 }, { "Highs", 10000 } }, 24 } }),
    v ("Fourths, stacked", -3.2f, "Modern and unresolved.", { hpf (90) }, both ({ tuned (25, 15, 50), layer (1, FourthUp, -5, -60, 0.5f, 5, 14), layer (2, FourthDown, -5, 60, -0.8f, -5, 22) }), { { PlateVerb, { { "Decay", 2.4f } }, 18 } }),
    v ("Harmony without the lead", -4.9f, "Only the parts. Put it on a copy of the track.", { hpf (120) }, both ({ tuned (30, 25), { { "lead", -60 } }, layer (1, ThirdUp, 0, -70, 0.8f, 8, 14), layer (2, FifthUp, -1, 70, 1.2f, -8, 22), layer (3, ThirdDown, -1, 0, -0.8f, 5, 28) }), { { PlateVerb, {}, 18 } }),
    v ("Low men's choir", -3.4f, "Deep voices moving together in the dark.", { hpf (45), low (140, 1.5f), high (5000, -3) }, both ({ tuned (70, 45), { { "pitch", -5 } }, layer (1, FifthDown, -3, -50, -1.5f, 9, 28), layer (2, OctaveDown, -4, 50, -1.8f, -9, 40), layer (3, Same, -4, 0, 0.8f, 12, 22) }), { { DarkVerb, { { "Decay", 4 }, { "Size", 125 } }, 30 } }),
    };
}

inline std::vector<Preset> rap()
{
    const Shelf v { "Rap" };
    return {
    held (worn (v ("Dry verse", 7.9f, "Flattened, hard at the front, with a little grit.", { hpf (100, 3), bell (300, -4, 1), bell (1600, 2, 1), bell (3800, 3.5f, 0.8f), when (bell (7000, -6, 1.8f), -14) }, dense (60), { { Tube, { { "Drive", 32 }, { "Lean", 30 } } } }), dirt (15, 30)), crushed()),
    held (v ("Dark melodic", 4.8f, "Tuned, low-lit, and drenched after each line.", { hpf (80), bell (300, -2, 1), high (8000, -2) }, tuned (6, 5, 20), { { TempoEcho, { { "Beat", EighthDotted }, { "Repeats", 35 }, { "Highs", 2800 }, { "Duck", 9 } }, 20 }, { DarkVerb, { { "Decay", 3 }, { "Duck", 6 } }, 26 } }), firm()),
    held (v ("Triplet flow", 4.1f, "Echoes fall on the triplets between your words.", { hpf (95), bell (300, -2.5f, 1), bell (3400, 2, 0.8f) }, tuned (15, 10, 40), { { PingPong, { { "Beat", EighthTriplet }, { "Repeats", 38 }, { "Highs", 4200 }, { "Duck", 8 } }, 20 }, { PlateVerb, { { "Decay", 1.4f } }, 10 } }), firm()),
    held (worn (v ("Boom-bap", 3.6f, "A sampler, a ribbon mic and a dusty record.", { hpf (90), low (160, 1.5f), lpf (11000, 1) }, {}, { { Crusher, { { "Bits", 12 }, { "Rate", 26000 } } }, { RoomVerb, { { "Decay", 0.35f }, { "Highs", 4000 } }, 11 } }), dirt (28, 75)), firm()),
    held (worn (v ("Shouted hook", 1.8f, "Three of you, all of them loud.", { hpf (120), bell (1500, 2, 0.8f), bell (3500, 2.5f, 0.8f) }, both ({ layer (1, Same, -3, -85, 1.2f, 18, 22), layer (2, Same, -3, 85, -1.2f, -18, 34) }), { { Tube, { { "Drive", 38 } } } }), dirt (20)), firm()),
    held (v ("Low double underneath", 3.4f, "Your line, and a much larger man saying it too.", { hpf (55), bell (300, -2, 1), bell (3200, 2, 0.8f) }, shifted (1, -12, -3, 0, -3)), firm()),
    held (v ("Ad-lib, left and right", 2.5f, "Thin, wide and thrown behind the lead.", { hpf (400, 2), lpf (6500, 2), bell (2200, 3, 1) }, tuned (0, 0, 0), { { Doubler, { { "Detune", 12 } }, 60 }, { PingPong, { { "Beat", Eighth }, { "Repeats", 45 } }, 30 } }), firm()),
    held (worn (v ("Drill, distorted", 9.1f, "Clipped until it bites.", { hpf (110), bell (320, -3, 1), bell (2500, 3, 0.9f) }, {}, { { Tube, { { "Drive", 70 }, { "Lean", 25 } } }, { Fuzz, { { "Drive", 25 } }, 18 } }), dirt (30, 30)), crushed()),
    held (v ("Chopped and slowed", 8.5f, "Down four, thick and stumbling.", { hpf (35), low (120, 2), high (7000, -2) }, { { "pitch", -4 }, { "follow", 1 } }, { { Stutter, { { "Beat", Eighth }, { "Times", 0 }, { "Chance", 14 } } }, { Phaser, { { "Speed", 0.1f } }, 24 }, { Tape, { { "Drive", 30 } } } }), firm()),
    held (v ("Pitched-up hook", 2.3f, "The sped-up sample, cut from your own voice.", { hpf (200), lpf (9000, 1) }, { { "pitch", 5 }, { "follow", 1 } }, { { Tape, { { "Drive", 30 }, { "Highs", 8000 }, { "Flutter", 22 } } }, { PlateVerb, { { "Decay", 1.6f } }, 16 } }), steady()),
    held (v ("Hazy cloud verse", 1, "Tuned, half asleep, several rooms away.", { hpf (130), high (7000, -2.5f) }, tuned (20, 15, 60), { { Chorus, { { "Speed", 0.3f }, { "Depth", 50 } }, 34 }, { HallVerb, { { "Decay", 4.5f } }, 34 } }), steady()),
    };
}

inline std::vector<Preset> styles()
{
    const Shelf v { "Song styles" };
    return {
    held (v ("Modern pop", 3.7f, "Bright, tight, tuned and polished.", { hpf (110), bell (280, -3, 1), bell (3200, 2, 0.8f), high (10000, 3), when (bell (7200, -7, 1.7f), -14) }, both ({ tuned (30, 25, 80), sparkle (20, 6000) }), { { Doubler, { { "Detune", 6 } }, 16 }, { TempoEcho, { { "Beat", Eighth }, { "Repeats", 18 }, { "Duck", 9 } }, 10 }, { PlateVerb, { { "Decay", 1.4f }, { "Duck", 4 } }, 14 } }), firm()),
    held (worn (v ("Arena rock", 4.1f, "Sweat, tubes and forty rows of seats.", { hpf (110), bell (350, -2, 1), bell (2600, 3, 0.8f) }, {}, { { Tube, { { "Drive", 35 } } }, { MultiTap, { { "First", 180 }, { "Second", 330 }, { "Third", 480 } }, 14 }, { HallVerb, { { "Decay", 2.4f }, { "Lows", 300 } }, 18 } }), dirt (18)), firm()),
    held (worn (v ("Garage punk", 5.8f, "One microphone, already broken.", { hpf (250, 2), lpf (6000, 2), bell (1700, 4, 0.9f) }, {}, { { Fuzz, { { "Drive", 30 } }, 40 }, { RoomVerb, { { "Decay", 0.5f } }, 20 } }), dirt (45, 40)), crushed()),
    held (worn (v ("Metal growl", 1.9f, "Low, torn and still in time.", { hpf (70), low (130, 2), bell (500, -3, 1), bell (2800, 3, 0.9f) }, both ({ { { "growl", 70 }, { "formant", -3 } }, shifted (1, -12, -8, 0, -2) }), { { Tube, { { "Drive", 55 } } }, { RoomVerb, { { "Decay", 0.7f } }, 10 } }), dirt (20)), firm()),
    held (v ("Metal scream", 6.8f, "High, shredded and pinned in place.", { hpf (180), bell (900, -2, 1), bell (3400, 3, 0.9f), when (bell (5500, -6, 1.4f), -13) }, { { "growl", 85 }, { "formant", 1.5f } }, { { Fuzz, { { "Drive", 35 } }, 35 }, { PlateVerb, { { "Decay", 1.1f } }, 13 } }), crushed()),
    held (v ("Country front porch", 2.5f, "Honest, warm and a touch of slap.", { hpf (75), low (150, 1.5f), bell (2400, 2, 0.9f), high (9000, 1.5f) }, {}, { { Slapback, { { "Time", 135 }, { "Highs", 5000 } }, 13 }, { PlateVerb, { { "Decay", 1.4f } }, 10 } }), steady()),
    held (worn (v ("Folk, one microphone", 0.7f, "A singer, a stool and a wooden room.", { hpf (70), bell (250, -1, 1) }, {}, { { RoomVerb, { { "Decay", 0.6f }, { "Size", 75 }, { "Highs", 6000 } }, 17 } }), dirt (8, 70)), gentle()),
    held (worn (v ("Sixties soul", 3.6f, "Hot into the tape, chamber down the hall.", { hpf (110), bell (900, 1.5f, 0.8f), bell (2600, 2, 0.8f), lpf (10000, 1) }, {}, { { Tape, { { "Drive", 55 }, { "Highs", 9000 } } }, { DarkVerb, { { "Decay", 1.5f }, { "Highs", 3200 }, { "Wait", 35 } }, 20 } }), dirt (22, 70)), firm()),
    held (v ("Late-night soul", 2, "Smooth, close and slowly swaying.", { hpf (65), low (150, 1.5f), bell (320, -2, 1), high (9000, 1.5f) }, both ({ tuned (70, 60, 120), dense (45) }), { { Doubler, { { "Detune", 4 } }, 13 }, { TempoEcho, { { "Beat", QuarterDotted }, { "Repeats", 22 }, { "Highs", 3000 }, { "Duck", 8 } }, 13 }, { PlateVerb, { { "Decay", 1.9f }, { "Highs", 6000 } }, 15 } }), steady()),
    held (v ("Jazz club", 1.4f, "Smoke, brushes and a slow ribbon mic.", { hpf (60), low (150, 1.5f), high (6500, -3) }, {}, { { Tape, { { "Drive", 20 }, { "Flutter", 6 } } }, { RoomVerb, { { "Decay", 0.9f }, { "Size", 85 }, { "Highs", 4000 } }, 16 } }), gentle()),
    held (worn (v ("Crooner, 1945", 2.6f, "Velvet through a big old microphone.", { hpf (110, 2), lpf (6500, 2), bell (450, 1.5f, 0.8f), bell (2200, 1.5f, 0.9f) }, {}, { { DarkVerb, { { "Decay", 1.7f }, { "Highs", 2500 } }, 17 } }), dirt (26, 85)), steady()),
    held (worn (v ("Fifties rocker", 2.7f, "Tape slap, turned up until it wobbles.", { hpf (130), bell (2000, 3, 0.8f), lpf (8500, 1) }, {}, { { Slapback, { { "Time", 128 }, { "Repeats", 18 }, { "Highs", 3500 }, { "Wobble", 22 } }, 36 } }), dirt (32)), firm()),
    held (v ("Disco diva", -0.1f, "Glitter, a plate and strings somewhere behind.", { hpf (120), bell (3000, 2, 0.8f), high (9000, 2.5f) }, {}, { { Chorus, { { "Speed", 0.5f }, { "Depth", 30 } }, 20 }, { TempoEcho, { { "Beat", Sixteenth }, { "Repeats", 12 } }, 12 }, { PlateVerb, { { "Decay", 2.2f }, { "Highs", 12000 } }, 24 } }), steady()),
    held (v ("Eighties power", 2.4f, "Wide chorus and a gated burst behind every word.", { hpf (120), bell (300, -2, 1), bell (3500, 2, 0.8f), high (9000, 2) }, {}, { { Chorus, { { "Depth", 45 } }, 28 }, { GatedVerb, { { "Length", 280 } }, 24 }, { TempoEcho, { { "Beat", Quarter }, { "Repeats", 18 } }, 10 } }), firm()),
    held (v ("Synthwave", 1.6f, "Neon, rain and a dotted echo.", { hpf (120), high (8000, 1.5f) }, tuned (40, 30, 80), { { Chorus, { { "Speed", 0.4f }, { "Depth", 50 } }, 32 }, { PingPong, { { "Beat", EighthDotted }, { "Repeats", 42 }, { "Highs", 5000 } }, 22 }, { HallVerb, { { "Decay", 3.2f } }, 20 } }), steady()),
    held (v ("Reggae toaster", 4.1f, "Dry voice, wet spring, echo on the off-beat.", { hpf (100), low (170, 1.5f), bell (1800, 2, 0.9f) }, {}, { { DubEcho, { { "Beat", EighthDotted }, { "Repeats", 58 }, { "Duck", 6 } }, 22 }, { PlateVerb, { { "Decay", 1.5f }, { "Highs", 3500 }, { "Lows", 500 } }, 13 } }), firm()),
    held (v ("Shoegaze", -3.1f, "One more instrument inside the wall.", { hpf (160), high (6000, -2) }, both ({ layer (1, Same, -3, -80, 0.5f, 15, 25), layer (2, Same, -3, 80, -0.5f, -15, 36) }), { { ReverseVerb, { { "Swell", 600 } }, 32 }, { Chorus, { { "Depth", 60 } }, 38 }, { HallVerb, { { "Decay", 5 } }, 34 } }), firm()),
    held (worn (v ("Bedroom lo-fi", 1.7f, "Rain outside, cassette running, door closed.", { hpf (170, 2), lpf (5500, 1) }, {}, { { Tape, { { "Drive", 40 }, { "Highs", 5500 }, { "Flutter", 42 } } }, { Crusher, { { "Bits", 11 }, { "Rate", 20000 } } }, { RoomVerb, { { "Decay", 0.6f }, { "Highs", 3000 } }, 15 } }), dirt (18, 80)), steady()),
    v ("Opera stage", -0.4f, "No microphone in sight. The house does the work.", { hpf (90), bell (2900, 2, 1) }, { { "formant", -1 } }, { { HallVerb, { { "Decay", 2.3f }, { "Size", 120 }, { "Wait", 28 }, { "Highs", 6500 } }, 28 } }),
    held (v ("Musical theatre", 3.1f, "Every lyric reaches the balcony.", { hpf (100), bell (280, -2, 1), bell (2800, 3, 0.9f) }, {}, { { HallVerb, { { "Decay", 1.4f }, { "Wait", 20 } }, 16 } }), steady()),
    held (worn (v ("Industrial", 10.9f, "Bolted down, scorched and marching.", { hpf (180), lpf (7500, 1), bell (1500, 3, 1) }, {}, { { Fuzz, { { "Drive", 45 } }, 48 }, { Flanger, { { "Speed", 0.15f }, { "Ring", 55 } }, 24 }, { GatedVerb, { { "Length", 180 } }, 20 } }), dirt (30, 25)), crushed()),
    held (v ("Ambient drift", -0.3f, "The tune is a cloud with words in it.", { hpf (150), high (8000, -1.5f) }, {}, { { Grains, { { "Size", 280 }, { "Density", 12 }, { "Reach", 1500 }, { "Pitch", 12 } }, 24 }, { TempoEcho, { { "Beat", Half }, { "Repeats", 45 }, { "Highs", 2500 } }, 20 }, { HallVerb, { { "Decay", 9 }, { "Size", 140 } }, 40 } }), steady()),
    };
}

inline std::vector<Preset> echoes()
{
    const Shelf v { "Echo and space for singing" };
    return {
    v ("Quarter-note echo", 0.2f, "Plain, on the beat, out of the way while you sing.", { hpf (80) }, {}, { { DuckedEcho, { { "Beat", Quarter }, { "Repeats", 32 } }, 32 } }),
    v ("Dotted eighth", -0.9f, "The galloping one.", { hpf (80) }, {}, { { TempoEcho, { { "Beat", EighthDotted }, { "Repeats", 42 }, { "Highs", 6000 }, { "Spread", 40 } }, 30 } }),
    v ("Wide ping-pong", -0.5f, "Eighths, thrown from side to side.", { hpf (90) }, {}, { { PingPong, { { "Beat", Eighth }, { "Repeats", 52 } }, 32 } }),
    v ("Half-note wash", -1.9f, "Slow repeats that dissolve into a hall.", { hpf (100) }, {}, { { TempoEcho, { { "Beat", Half }, { "Repeats", 48 }, { "Highs", 2600 }, { "Wobble", 20 } }, 32 }, { HallVerb, { { "Decay", 3.5f } }, 22 } }),
    v ("Phone-line throw", 0.9f, "Nothing until you turn on Hold in the first effect, then that word repeats away.", { hpf (80) }, {}, { { Throw, { { "Beat", Quarter }, { "Repeats", 60 }, { "Highs", 2500 }, { "Lows", 600 } }, 55 } }),
    v ("Vocal plate", -2.7f, "The standard. Dense, bright and short enough.", { hpf (80) }, {}, { { PlateVerb, { { "Decay", 1.7f }, { "Wait", 22 }, { "Lows", 280 } }, 26 } }),
    v ("Hall that waits", 0.1f, "Quiet while you sing, blooming in every gap.", { hpf (85) }, {}, { { HallVerb, { { "Decay", 4 }, { "Wait", 40 }, { "Duck", 14 } }, 42 } }),
    v ("Gated snare on your voice", -2.6f, "A big burst of room, then silence.", { hpf (110) }, {}, { { GatedVerb, { { "Length", 320 }, { "Slope", 3 } }, 44 } }),
    v ("Swell before the word", -2.1f, "Reverb that breathes in, not out.", { hpf (110) }, {}, { { ReverseVerb, { { "Swell", 1000 } }, 48 } }),
    v ("Octave shimmer", -3.3f, "Each long note grows a halo an octave up.", { hpf (100) }, {}, { { Grains, { { "Size", 240 }, { "Density", 24 }, { "Reach", 800 }, { "Pitch", 12 } }, 26 }, { HallVerb, { { "Decay", 7 }, { "Highs", 9000 } }, 36 } }),
    v ("Shadow chamber", -1, "Depth you feel more than hear.", { hpf (70) }, {}, { { DarkVerb, { { "Decay", 2.4f }, { "Wait", 30 } }, 28 } }),
    v ("Runaway echo", -1.3f, "On the edge of taking over. Mind the Repeats knob.", { hpf (110) }, {}, { { DubEcho, { { "Beat", QuarterTriplet }, { "Repeats", 90 }, { "Wobble", 40 }, { "Drive", 55 } }, 28 } }),
    };
}

inline std::vector<Preset> movement()
{
    const Shelf v { "Movement and colour" };
    return {
    v ("Slow phaser vocal", 2.2f, "A slow turn from one side of the sky to the other.", { hpf (90) }, {}, { { Phaser, { { "Speed", 0.12f }, { "Depth", 85 }, { "Ring", 50 }, { "Spread", 60 } }, 50 }, { PlateVerb, {}, 12 } }),
    v ("Jet flanger", 1.6f, "The whole take goes through an engine.", { hpf (90) }, {}, { { Flanger, { { "Speed", 0.1f }, { "Depth", 95 }, { "Ring", 78 } }, 50 } }),
    v ("Organ cabinet, slow", 2.7f, "The horn turning lazily.", { hpf (90) }, {}, { { Rotary, { { "Speed", 0 }, { "Depth", 75 } } } }),
    v ("Organ cabinet, fast", 2.8f, "The horn at full spin.", { hpf (90) }, {}, { { Rotary, { { "Speed", 1 }, { "Depth", 70 }, { "Drive", 50 } } } }),
    v ("Tremolo in eighths", 1.9f, "The voice breathes with the song.", { hpf (80) }, {}, { { Tremolo, { { "Beat", Eighth }, { "Depth", 70 } } }, { PlateVerb, {}, 14 } }),
    v ("Trance gate", 3, "Sixteenths cut into long notes. Hold a vowel.", { hpf (110) }, {}, { { Tremolo, { { "Beat", Sixteenth }, { "Depth", 97 }, { "Shape", 4 } } }, { PingPong, { { "Beat", EighthDotted }, { "Repeats", 38 } }, 24 } }),
    v ("Wah with your voice", 5.2f, "Sing louder and the filter opens.", { hpf (90) }, {}, { { LowPass, { { "Frequency", 500 }, { "Peak", 55 }, { "Moved by", 2 }, { "Depth", 3 } } } }),
    v ("Slow filter sweep", 2, "Opens and closes, about eight seconds a turn.", { hpf (70) }, {}, { { LowPass, { { "Frequency", 1400 }, { "Peak", 35 }, { "Moved by", 1 }, { "Speed", 0.12f }, { "Depth", 1.8f } } } }),
    v ("Seasick", -0.7f, "A slow, deep bend on everything.", { hpf (80) }, {}, { { Vibrato, { { "Speed", 0.55f }, { "Depth", 70 } } }, { Chorus, {}, 25 } }),
    v ("Twelve-string voice", -2.8f, "A shimmer of detuned copies.", { hpf (110), high (8000, 2) }, layer (1, OctaveUp, -13, 0, 0, 8, 6), { { Chorus, { { "Speed", 0.8f }, { "Depth", 45 }, { "Voices", 2 } }, 52 } }),
    v ("Barber pole", 1.9f, "Always rising, never higher.", { hpf (110) }, {}, { { FreqShift, { { "Shift", 0 }, { "Fine", 0.4f }, { "Spiral", 72 }, { "Time", 8 } }, 50 } }),
    };
}

inline std::vector<Preset> chops()
{
    const Shelf v { "Dance and chops" };
    return {
    held (v ("House diva", 2.8f, "Bright, compressed and four to the floor.", { hpf (150), bell (3000, 2.5f, 0.8f), high (9000, 2) }, {}, { { TempoEcho, { { "Beat", EighthDotted }, { "Repeats", 28 } }, 16 }, { PlateVerb, { { "Decay", 1.8f }, { "Lows", 400 } }, 20 } }), firm()),
    v ("Stutter in sixteenths", -1.3f, "Words split into machine-gun repeats.", { hpf (110) }, {}, { { Stutter, { { "Beat", Sixteenth }, { "Times", 2 }, { "Chance", 45 } } }, { PlateVerb, {}, 12 } }),
    held (v ("Future chop", 5.1f, "High, clean and cut into eighths.", { hpf (240), high (8000, 2.5f) }, both ({ { { "pitch", 7 }, { "formant", 4 } }, tuned (0, 0, 0) }), { { Stutter, { { "Beat", Eighth }, { "Times", 0 }, { "Chance", 32 } } }, { PingPong, { { "Beat", EighthDotted }, { "Repeats", 38 } }, 22 }, { HallVerb, { { "Decay", 2.4f }, { "Lows", 500 } }, 18 } }), firm()),
    held (v ("Deep house whisper", 6.8f, "Low, near and full of smoke.", { hpf (50), low (130, 2), high (7000, -1.5f) }, both ({ body (-4, -2), { { "whisper", 22 } } }), { { TempoEcho, { { "Beat", QuarterDotted }, { "Repeats", 38 }, { "Highs", 2200 } }, 22 }, { DarkVerb, {}, 16 } }), firm()),
    held (worn (v ("Techno command", 4.2f, "One word, one note, one strobe.", { hpf (130), lpf (6500, 1) }, oneNote (40), { { Tube, { { "Drive", 45 } } }, { TempoEcho, { { "Beat", SixteenthDotted }, { "Repeats", 45 }, { "Highs", 3000 } }, 26 }, { GatedVerb, { { "Length", 150 } }, 16 } }), dirt (20)), firm()),
    v ("Bass-music growl", 2.9f, "A mouth-shaped wobble in eighths.", { hpf (50), low (110, 2) }, { { "pitch", -7 }, { "growl", 30 } }, { { Vowel, { { "Focus", 150 }, { "Moved by", 1 }, { "Beat", Eighth }, { "Depth", 3 } }, 85 }, { Tube, { { "Drive", 60 } } } }),
    v ("Drum-and-bass vocal", -1, "Up three, thin, and gone into the echo.", { hpf (260) }, { { "pitch", 3 }, { "follow", 1 } }, { { PingPong, { { "Beat", EighthDotted }, { "Repeats", 55 } }, 28 }, { HallVerb, { { "Decay", 4 }, { "Lows", 500 } }, 26 } }),
    v ("Hyper pop", -1.7f, "Too high, too shiny, on purpose.", { hpf (220), bell (3500, 2.5f, 0.9f), high (9000, 3) }, both ({ { { "pitch", 5 }, { "formant", 4 } }, tuned (0, 0, 0), layer (1, OctaveUp, -13, 0, 2, 6, 8) }), { { Crusher, { { "Bits", 9 }, { "Rate", 24000 } }, 45 }, { Doubler, { { "Detune", 14 } }, 40 } }),
    v ("Festival build", -2.1f, "No lows, while the echo piles up.", { hpf (350, 2) }, {}, { { DubEcho, { { "Beat", Eighth }, { "Repeats", 82 }, { "Highs", 6000 } }, 26 }, { HallVerb, { { "Decay", 6 }, { "Lows", 500 } }, 36 } }),
    v ("Sampled and resampled", 0.9f, "A few trips through an old sampler.", { hpf (130), lpf (8000, 2) }, { { "pitch", -2 }, { "follow", 1 } }, { { Crusher, { { "Bits", 8 }, { "Rate", 12000 }, { "Highs", 6500 } } }, { Tape, { { "Drive", 35 } } } }),
    v ("Granular chorus", -3.6f, "Your line, scattered above itself.", { hpf (130) }, {}, { { Grains, { { "Size", 70 }, { "Density", 45 }, { "Reach", 250 }, { "Pitch", 7 } }, 42 }, { PlateVerb, { { "Decay", 2.4f } }, 20 } }),
    };
}

inline std::vector<Preset> vocoders()
{
    const Shelf v { "Vocoder" };
    return {
    v ("Clear robot", -0.5f, "The most bands and the crispest words.", {}, both ({ vocoder (PlaysMyVoice, SawWave, 32), { { "voc_clear", 85 }, { "voc_smooth", 10 }, { "voc_bright", 2 } } })),
    v ("Eight-band relic", 0, "As few bands as words can survive.", {}, both ({ vocoder (PlaysNote, PulseWave, 8, 40), { { "voc_clear", 45 } } })),
    v ("Funk machine", 1.7f, "Sliding saw, sharp consonants, a little phase.", { bell (900, 2, 1) }, both ({ vocoder (PlaysMyVoice, SawWave, 18), { { "voc_glide", 90 }, { "voc_clear", 80 }, { "voc_smooth", 8 } } }), { { Phaser, { { "Speed", 0.3f } }, 28 }, { Tube, { { "Drive", 22 } } } }),
    v ("Robot choir", -2.4f, "Four notes in your key, in a very large room.", { hpf (90) }, both ({ vocoder (PlaysChord, SawWave, 26, 48), { { "voc_chord", 1 }, { "voc_smooth", 60 } } }), { { Doubler, { { "Detune", 10 } }, 32 }, { voculator::Cathedral, { { "Decay", 4 } }, 28 } }),
    v ("Power-chord robot", -1.2f, "Root and fifth, pushed into a tube.", { hpf (55) }, both ({ vocoder (PlaysChord, SawWave, 20, 40), { { "voc_chord", 2 } } }), { { Tube, { { "Drive", 55 } } }, { RoomVerb, {}, 10 } }),
    v ("Octave robot", -0.9f, "The same note on three floors.", { hpf (45) }, both ({ vocoder (PlaysChord, PulseWave, 22, 36), { { "voc_chord", 3 }, { "voc_width", 35 } } }), { { Chorus, { { "Depth", 25 } }, 20 } }),
    v ("Whispering machine", -1.6f, "No note at all. Shaped noise.", { hpf (110) }, both ({ vocoder (PlaysNote, NoiseWave, 24), { { "voc_smooth", 14 } } }), { { PlateVerb, { { "Decay", 1.6f } }, 14 } }),
    v ("Tiny robot", -0.4f, "High note, small mouth.", { hpf (200) }, both ({ vocoder (PlaysNote, PulseWave, 20, 64), { { "voc_shift", 6 }, { "voc_width", 20 } } })),
    v ("Bass robot", -0.4f, "The bottom two octaves of a synthesizer, talking.", { low (90, 2) }, both ({ vocoder (PlaysNote, SawWave, 24, 28), { { "voc_shift", -3 }, { "voc_clear", 70 } } }), { { Tube, { { "Drive", 35 } } } }),
    v ("Robot in the reeds", -2.6f, "A thin, nasal pulse, almost an oboe.", { hpf (110), bell (1300, 2, 1) }, both ({ vocoder (PlaysMyVoice, PulseWave, 24), { { "voc_width", 8 } } }), { { RoomVerb, {}, 14 } }),
    v ("Robot harmony", 0.9f, "You in front, a synthetic trio behind.", { hpf (80) }, both ({ vocoder (PlaysChord, SawWave, 24, 52), { { "voc_mix", 42 }, { "voc_smooth", 40 } } }), { { Chorus, { { "Depth", 30 } }, 24 }, { PlateVerb, {}, 14 } }),
    v ("Frozen words", 2.1f, "Each vowel hangs until the next one pushes it out.", { hpf (90) }, both ({ vocoder (PlaysChord, SawWave, 28, 45), { { "voc_smooth", 400 }, { "voc_clear", 20 }, { "voc_bright", -3 } } }), { { Phaser, { { "Speed", 0.07f } }, 32 }, { HallVerb, { { "Decay", 7 } }, 36 } }),
    v ("Gliding robot", -0.7f, "Slides between your notes like a slow siren.", {}, both ({ vocoder (PlaysMyVoice, SawWave, 22), { { "voc_glide", 280 } } }), { { TempoEcho, { { "Beat", EighthDotted }, { "Repeats", 30 } }, 18 } }),
    };
}

inline std::vector<Preset> instruments()
{
    const Shelf v { "Voice as an instrument" };
    return {
    v ("Talk box lead", -1.9f, "A saw that follows your tune, shaped by your mouth.", { hpf (90), bell (1600, 2, 0.9f) }, {}, { { TalkBox, { { "Plays", 2 }, { "Clear", 45 } } }, { Tube, { { "Drive", 30 } } } }),
    v ("Talk box, hollow", -0.1f, "The same idea on a pulse, with a slow slide.", { hpf (90) }, {}, { { TalkBox, { { "Plays", 2 }, { "Wave", 1 }, { "Glide", 130 } } }, { Phaser, { { "Speed", 0.2f } }, 24 } }),
    v ("Sing a bass line", -2, "Hum it. It comes out an octave down on a synthesizer.", { low (90, 2), lpf (3500, 2) }, {}, { { TalkBox, { { "Plays", 2 }, { "Move", -12 }, { "Clear", 0 } } }, { Tube, { { "Drive", 40 } } } }),
    v ("Voice into strings", -3.7f, "Hold long notes. The words melt away.", { hpf (130), high (7000, -2) }, both ({ vocoder (PlaysMyVoice, SawWave, 28), { { "voc_smooth", 260 }, { "voc_clear", 0 } } }), { { Chorus, { { "Depth", 55 }, { "Voices", 2 } }, 58 }, { HallVerb, { { "Decay", 3.5f } }, 32 } }),
    v ("Voice into organ", -1.4f, "Three pipes and a spinning speaker.", { hpf (70), lpf (6000, 1) }, both ({ tuned (0, 0, 0), layer (1, OctaveUp, -7), layer (2, OctaveDown, -5, 0, 0, 0, 0), layer (3, FifthUp, -11, 0, 0, 0, 0) }), { { Rotary, { { "Speed", 1 }, { "Depth", 55 } } } }),
    v ("Hummed cello", -0.1f, "Dark wood and slow vibrato. Hum, don't sing.", { hpf (50), bell (250, 3, 1), bell (1200, -3, 1), lpf (3500, 2) }, both ({ tuned (60, 20, 40), { { "pitch", -12 }, { "formant", -2 }, { "vib_add", 22 } } }), { { HallVerb, { { "Decay", 2 }, { "Highs", 3500 } }, 22 } }),
    v ("Theremin", -0.5f, "Ooh and aah, an octave up, shaking slightly.", { hpf (250), lpf (3500, 2) }, { { "pitch", 12 }, { "vib_add", 55 }, { "vib_hz", 6 } }, { { HallVerb, { { "Decay", 2.6f } }, 28 } }),
    v ("Breath pad", -2, "Air tuned to a chord. Leave it running under a verse.", { hpf (180) }, { { "whisper", 100 } }, { { CombFx, { { "Note", 57 }, { "Ring", 93 }, { "Highs", 6000 } }, 72 }, { HallVerb, { { "Decay", 6 } }, 40 } }),
    held (v ("Mouth drums", 4.4f, "Weight for the kick, snap for the snare.", { hpf (35), low (80, 5), bell (400, -5, 1), bell (4500, 4, 0.8f) }, {}, { { Tube, { { "Drive", 35 } } }, { GatedVerb, { { "Length", 130 } }, 14 } }), c (-5, 5, 20, 90, 4, 60, 100, 4)),
    v ("Muted trumpet", -2, "Say wah. Mean it.", { hpf (250), bell (1700, 6, 1.6f), lpf (5000, 2) }, { { "pitch", 7 }, { "formant", 1 } }, { { Tube, { { "Drive", 45 }, { "Lean", 30 } } }, { RoomVerb, { { "Decay", 0.7f } }, 16 } }),
    v ("Frozen vowel drone", 0.3f, "Turn on Hold in the first effect during a vowel, then sing over it.", { hpf (80) }, {}, { { Freeze, { { "Shimmer", 45 }, { "Fade", 4 } }, 55 }, { HallVerb, { { "Decay", 5 } }, 24 } }),
    };
}
}

inline std::vector<Preset> songVoices()
{
    std::vector<Preset> all; for (auto* group : { &song::tuning, &song::leads, &song::harmony, &song::rap, &song::styles, &song::echoes, &song::movement, &song::chops, &song::vocoders, &song::instruments }) { auto v = group(); all.insert (all.end(), v.begin(), v.end()); } return all;
}
}
