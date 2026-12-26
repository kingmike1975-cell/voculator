#pragma once
// More characters. Each group is a function of its own, which keeps the stack small on Windows. Same rules as Characters.h.
#include "PresetKit.h"

namespace voculator
{
namespace more
{
using namespace make;

inline std::vector<Preset> natural()
{
    const Shelf v { "Natural" };
    return {
    held (v ("Morning voice", 3.7f, "Low, warm and not quite awake.", { hpf (45), low (140, 3), high (6000, -2.5f) }, both ({ body (-1, -0.5f), dense (30) })), steady()),
    held (v ("Campfire story", 2.5f, "Close and warm, with the night open around you.", { hpf (60), low (150, 2), bell (3000, -1, 0.8f) }, {}, { { Distance, { { "Distance", 0.8f }, { "Room", 10 }, { "Quieter", 0 } } }, { DarkVerb, { { "Decay", 1.4f }, { "Wait", 45 } }, 9 } }), gentle()),
    held (v ("Bedtime story", 2.9f, "Soft edges and a slow, even level.", { hpf (65), low (160, 1.5f), bell (2800, -2.5f, 0.8f), high (8000, -3) }, dense (55), { { RoomVerb, { { "Decay", 0.35f }, { "Highs", 3500 } }, 10 } }), firm()),
    held (v ("Lecture hall", 2.7f, "Clear speech in a big wooden room.", { hpf (95), bell (2800, 1.5f, 0.8f) }, {}, { { HallVerb, { { "Decay", 1.1f }, { "Size", 70 }, { "Wait", 10 }, { "Highs", 5000 }, { "Lows", 250 } }, 16 } }), steady()),
    held (v ("Confession", 2, "Low, private and a little too close.", { hpf (50), low (170, 3), bell (450, -2, 1), when (bell (6500, -5, 1.8f), -14) }, dense (70), { { RoomVerb, { { "Decay", 0.6f }, { "Size", 35 }, { "Highs", 2200 }, { "Wait", 0 } }, 12 } }), firm()),
    held (v ("Old theatre", 1.1f, "Projected from the stage to the last row.", { hpf (110), bell (900, 1.5f, 0.9f), bell (2700, 2, 0.9f) }, {}, { { HallVerb, { { "Decay", 1.6f }, { "Size", 90 }, { "Wait", 24 }, { "Highs", 4200 } }, 22 } }), gentle()),
    held (v ("Phone call, near side", 0.9f, "The person in the room, holding the phone.", { hpf (90), bell (500, -1.5f, 1), high (9000, -1.5f) }, {}, { { RoomVerb, { { "Decay", 0.45f }, { "Size", 55 }, { "Lows", 250 } }, 17 } }), gentle()),
    held (worn (v ("Tape diary", 3.5f, "A quiet voice kept on an old cassette.", { hpf (90), lpf (8500, 1), bell (1200, 1.5f, 0.8f) }, {}, { { Tape, { { "Drive", 35 }, { "Highs", 7000 }, { "Flutter", 38 } } } }), dirt (12, 75)), steady()),
    };
}

inline std::vector<Preset> size()
{
    const Shelf v { "Size" };
    return {
    held (v ("Gentle giant", 3.3f, "Very large and very kind.", { hpf (35), low (120, 2), high (6500, -2) }, body (-4, -4), { { RoomVerb, { { "Decay", 0.7f }, { "Size", 110 }, { "Highs", 3500 } }, 10 } }), gentle()),
    v ("Titan", -1.6f, "Your voice with a second floor underneath it.", { hpf (30), low (90, 2), bell (2500, 3, 0.9f) }, both ({ body (-5, -6), shifted (1, -12, -5, 0, -3) }), { { HallVerb, { { "Decay", 2.6f }, { "Highs", 2800 }, { "Wait", 40 } }, 14 } }),
    v ("Elf", 0.3f, "Light, quick and bright, with a glint of silver.", { hpf (190), high (7000, 3) }, both ({ body (5, 5.5f), { { "whisper", 14 } } }), { { CombFx, { { "Note", 76 }, { "Ring", 60 } }, 12 }, { PlateVerb, { { "Decay", 1.2f }, { "Lows", 500 } }, 10 } }),
    v ("Mouse", 1, "Very small and very certain.", { hpf (260), bell (3000, 2, 1) }, body (10, 8)),
    v ("Big kid", 0.3f, "Ten years old and full of opinions.", { hpf (130) }, body (3, 2.6f)),
    v ("Broad shoulders", 1.3f, "A larger chest and a bit of gravel. The note hardly moves.", { hpf (45), low (130, 3), bell (400, -2, 1) }, both ({ body (-0.5f, -2), { { "growl", 16 } } })),
    v ("Narrow and tall", 0, "A deeper note from a thinner person.", { hpf (90), bell (1100, 2, 1) }, body (-3, 2)),
    v ("Short and wide", 1.2f, "A higher note from a bigger body.", { hpf (90) }, body (3, -3)),
    v ("Slowed right down", 1.6f, "The half-speed record, still in time.", { hpf (32), low (120, 1.5f) }, { { "pitch", -6 }, { "follow", 1 } }, { { Tape, { { "Drive", 25 }, { "Highs", 7500 }, { "Flutter", 25 } } } }),
    v ("Sped right up", 0, "A tape on fast forward, still in time.", { hpf (170) }, { { "pitch", 6 }, { "follow", 1 } }, { { Tape, { { "Drive", 20 }, { "Flutter", 20 } } } }),
    v ("Doll", 0, "Sweet, small and slightly hollow.", { hpf (230), bell (1500, 3, 1.2f), lpf (8500, 1) }, body (8, 4), { { MetalTube, { { "Length", 3 }, { "Ring", 35 } }, 14 } }),
    v ("Two sizes at once", 0.2f, "A small you and a large you, side by side.", { hpf (70) }, both ({ body (4, 4), { { "lead", -3 } }, shifted (1, -4, -3, 0, -4) })),
    };
}

inline std::vector<Preset> creatures()
{
    const Shelf v { "Creatures" };
    return {
    v ("Ogre", -0.3f, "Slow, wide and hungry.", { hpf (40), low (120, 3), bell (700, 2, 1) }, both ({ body (-5, -4), { { "growl", 40 } } }), { { Tube, { { "Drive", 35 }, { "Lean", 80 } } } }),
    v ("Troll under the bridge", -5.8f, "Thick, wet stone around a rough voice.", { hpf (50), lpf (5500, 2), bell (500, 3, 1.2f) }, both ({ body (-3, -5), { { "growl", 50 } } }), { { RoomVerb, { { "Decay", 1.6f }, { "Size", 60 }, { "Highs", 2500 }, { "Wait", 0 } }, 30 } }),
    v ("Imp", -1, "Small, spiteful and enjoying it.", { hpf (240), bell (2600, 4, 1.2f) }, both ({ body (7, 6), { { "growl", 30 } } }), { { Slapback, { { "Time", 60 } }, 14 } }),
    v ("Gremlin", 0.1f, "A cracked chatter from inside the engine.", { hpf (260), bell (1900, 4, 1.4f) }, both ({ body (6, 3), { { "growl", 65 } } }), { { Fuzz, { { "Drive", 25 } }, 35 }, { MetalTube, { { "Length", 2.5f }, { "Ring", 50 } }, 18 } }),
    v ("Fairy", -0.5f, "Tiny, with a trail of glitter.", { hpf (260), high (7000, 2) }, body (9, 6), { { Grains, { { "Size", 60 }, { "Density", 22 }, { "Pitch", 12 }, { "Reach", 500 } }, 16 }, { PlateVerb, { { "Decay", 2.4f }, { "Lows", 600 } }, 20 } }),
    v ("Banshee", 1, "High, torn and rushing past.", { hpf (240), bell (3200, 3, 1) }, both ({ body (5, 2), { { "whisper", 40 } } }), { { Vibrato, { { "Speed", 7 }, { "Depth", 45 } } }, { ReverseVerb, { { "Swell", 500 } }, 28 }, { HallVerb, { { "Decay", 4 } }, 24 } }),
    v ("Werewolf", 0, "Halfway through the change.", { hpf (55), low (130, 2), bell (2200, 3, 0.9f) }, both ({ body (-3, -4), { { "growl", 75 }, { "sweep", 1.5f }, { "sweep_hz", 0.6f } } }), { { Tube, { { "Drive", 40 } } } }),
    v ("Lizard", 2, "Dry, thin and cold, with too much breath.", { hpf (140), bell (3500, 3, 1) }, both ({ body (-2, 3), { { "whisper", 45 }, { "growl", 25 } } })),
    v ("Snake", 2.8f, "Nearly all hiss.", { hpf (200), high (5000, 3) }, { { "whisper", 80 }, { "formant", 3 } }, { { Flanger, { { "Speed", 0.15f }, { "Depth", 40 }, { "Ring", 35 } }, 25 } }),
    v ("Insect", 6.1f, "A buzzing throat behind hard wings.", { hpf (300), bell (2800, 5, 1.5f) }, body (5, 7), { { Tremolo, { { "Speed", 28 }, { "Depth", 75 } } }, { RingMod, { { "Pitch", 180 } }, 28 } }),
    v ("Hive queen", -0.1f, "One large voice, and a thousand agreeing.", { hpf (80) }, both ({ body (-2, -2), shifted (1, 5, -8, -70, 6, 20), shifted (2, 9, -9, 70, 8, 32) }), { { Tremolo, { { "Speed", 22 }, { "Depth", 30 } } }, { Chorus, { { "Depth", 45 } }, 28 } }),
    v ("Sea monster", 0.9f, "Something enormous, far below.", { hpf (30), low (100, 4), lpf (1400, 2) }, body (-9, -6), { { Vibrato, { { "Speed", 0.4f }, { "Depth", 40 } } }, { DarkVerb, { { "Decay", 6 }, { "Size", 140 } }, 38 } }),
    v ("Tree spirit", -1, "Old wood, creaking around the words.", { hpf (60), bell (380, 3, 1.3f), high (5000, -3) }, both ({ body (-4, -2), { { "growl", 30 } } }), { { CombFx, { { "Note", 38 }, { "Ring", 70 }, { "Highs", 3000 } }, 24 }, { DarkVerb, { { "Decay", 2.2f } }, 20 } }),
    v ("Stone guardian", -2.4f, "Two slabs of rock, talking.", { hpf (35), bell (250, 3, 1), lpf (4500, 2) }, both ({ body (-7, -4), { { "growl", 25 } } }), { { MetalTube, { { "Length", 12 }, { "Ring", 40 }, { "Highs", 2500 } }, 28 }, { RoomVerb, { { "Decay", 1.2f }, { "Highs", 2200 } }, 18 } }),
    v ("Slime", 2.9f, "Bubbling, with no bones at all.", { hpf (70), lpf (3800, 2) }, both ({ body (-2, -3), { { "sweep", 6 }, { "sweep_hz", 1.6f } } }), { { Vowel, { { "Vowel", 3 }, { "Focus", 90 }, { "Speed", 2.2f }, { "Depth", 1.5f } }, 50 } }),
    v ("Zombie", -0.4f, "Slack jaw, no hurry.", { hpf (60), lpf (4200, 2), bell (600, 4, 1.1f) }, both ({ body (-3, 0), { { "growl", 70 }, { "whisper", 25 } } }), { { Vibrato, { { "Speed", 0.7f }, { "Depth", 45 } } } }),
    v ("Two-headed beast", -1.6f, "They do not agree on the pitch.", { hpf (45), low (120, 2) }, both ({ body (-4, -4), { { "growl", 40 } }, shifted (1, 1.5f, -2, 65, 2, 38) }), { { Tube, { { "Drive", 28 } } } }),
    v ("Bird messenger", 3.8f, "Clipped, bright and nearly a whistle.", { hpf (400), bell (3200, 5, 1.2f) }, body (12, 5), { { Tremolo, { { "Speed", 14 }, { "Depth", 45 } } } }),
    v ("Frog", -1.5f, "A round throat with a croak in it.", { hpf (90), bell (750, 5, 1.6f) }, both ({ body (-2, 4), { { "growl", 85 } } })),
    v ("Robot-eating bear", 2.5f, "Mostly bear. Some of the robot is still talking.", { hpf (40), low (120, 3) }, both ({ body (-5, -5), { { "growl", 55 } } }), { { RingMod, { { "Pitch", 55 } }, 22 }, { Tube, { { "Drive", 38 } } } }),
    };
}

inline std::vector<Preset> people()
{
    const Shelf v { "Story voices" };
    return {
    held (v ("Wizard", 2.3f, "Aged and grand, with a hall that listens.", { hpf (60), bell (900, 1.5f, 0.9f) }, both ({ body (-2, -1), { { "growl", 15 } } }), { { HallVerb, { { "Decay", 2.8f }, { "Wait", 30 }, { "Highs", 4500 } }, 18 } }), gentle()),
    v ("Witch", -0.5f, "Pinched, cracked and delighted.", { hpf (200), bell (1500, 4, 1.3f), bell (3200, 2, 1) }, both ({ body (4, 1), { { "growl", 35 } } }), { { Vibrato, { { "Speed", 6 }, { "Depth", 28 } } } }),
    held (v ("King", 3.8f, "Broad and certain, in a hall built for him.", { hpf (50), low (130, 2), bell (2600, 1.5f, 0.9f) }, body (-2, -2), { { HallVerb, { { "Decay", 2.2f }, { "Size", 115 }, { "Wait", 32 } }, 15 } }), steady()),
    held (worn (v ("Old sea captain", 3.1f, "Salt, smoke and fifty years of shouting.", { hpf (70), bell (700, 2.5f, 1), lpf (8500, 1) }, both ({ body (-2, -1), { { "growl", 42 } } })), dirt (22)), steady()),
    held (v ("Schoolyard bully", 4.4f, "Nasal, loud and thirteen.", { hpf (160), bell (1200, 5, 1.5f), bell (2600, 2, 1) }, body (2.5f, 2)), firm()),
    held (v ("Smooth villain", 4.4f, "Low, polished and far too calm.", { hpf (45), low (130, 2.5f), bell (400, -2, 1), when (bell (6500, -5, 1.8f), -14) }, both ({ body (-2, -1.5f), dense (55) }), { { DarkVerb, { { "Decay", 1.8f }, { "Wait", 35 } }, 11 } }), firm()),
    v ("Mad inventor", -0.4f, "Darting about, never on one pitch.", { hpf (130), bell (2400, 3, 1) }, body (2, 1), { { Vibrato, { { "Speed", 3.4f }, { "Depth", 85 }, { "Shape", 5 } } }, { Slapback, { { "Time", 75 } }, 12 } }),
    held (v ("Drill instructor", 3.3f, "No warmth, no pause, all front.", { hpf (180, 3), bell (1600, 5, 1.1f), bell (3000, 3, 1) }, { { "growl", 25 } }, { { Tube, { { "Drive", 45 }, { "Lean", 20 } } }, { Slapback, { { "Time", 130 } }, 8 } }), firm()),
    held (v ("Fortune teller", 4, "Hushed, with something answering behind you.", { hpf (90), low (160, 1.5f) }, both ({ { { "whisper", 25 } }, shifted (1, -5, -15, 40, -2, 45) }), { { ReverseVerb, { { "Swell", 800 } }, 16 }, { DarkVerb, { { "Decay", 3 } }, 16 } }), gentle()),
    held (v ("Ringmaster", 3.8f, "Bright and brassy under canvas.", { hpf (140), bell (1400, 3, 1), bell (3000, 3, 0.9f) }, { { "pitch", -1 } }, { { Slapback, { { "Time", 95 } }, 14 }, { HallVerb, { { "Decay", 1.2f }, { "Highs", 4000 } }, 14 } }), firm()),
    v ("Great-grandmother", 0.8f, "Thin, kind and a little shaky.", { hpf (190), bell (1300, 2, 1), lpf (7500, 1) }, both ({ body (5, 0.5f), { { "growl", 14 }, { "whisper", 12 } } }), { { Vibrato, { { "Speed", 5 }, { "Depth", 32 } } } }),
    held (v ("Grizzled detective", 3.8f, "Rain on the window, whisky in the glass.", { hpf (50), low (150, 2.5f), high (7000, -2) }, both ({ body (-1.5f, -1), { { "growl", 28 } }, dense (45) }), { { Slapback, { { "Time", 85 }, { "Highs", 2200 } }, 9 } }), firm()),
    held (v ("Game show host", 4.3f, "All teeth.", { hpf (110), low (150, 1.5f), bell (3200, 4, 0.8f), high (9000, 2) }, both ({ { { "pitch", 1 } }, sparkle (30) }), { { Slapback, { { "Time", 70 } }, 10 }, { PlateVerb, { { "Decay", 0.9f } }, 9 } }), firm()),
    held (worn (v ("Ringside announcer", 3.5f, "One long echoing name at a time.", { hpf (180), bell (1500, 3, 0.9f) }, {}, { { TempoEcho, { { "Beat", FreeTime }, { "Time", 310 }, { "Repeats", 25 } }, 20 }, { HallVerb, { { "Decay", 2.8f }, { "Lows", 300 } }, 20 } }), dirt (30, 50)), firm()),
    held (v ("Oracle", 1, "Three ages of the same person, speaking together.", { hpf (75) }, both ({ shifted (1, 5, -7, -45, 3, 14), shifted (2, -5, -5, 45, -3, 24) }), { { voculator::Cathedral, { { "Decay", 4 } }, 20 } }), gentle()),
    v ("Head cold", -0.1f, "Blocked nose, thick with misery.", { hpf (90), bell (450, 4, 1.2f), bell (1000, -8, 1.2f), lpf (5000, 2) }, { { "formant", -1 }, { "growl", 18 } }),
    v ("Helium balloon", 0.3f, "The note stays. Everything else gets silly.", { hpf (190) }, { { "formant", 9 } }),
    v ("Heavy gas", 2, "The opposite of helium.", { hpf (40), low (110, 2) }, { { "formant", -8 } }),
    };
}

inline std::vector<Preset> machines()
{
    const Shelf v { "Machines" };
    return {
    v ("Polite robot", 0.4f, "Flat, clear and glad to help.", { hpf (140), bell (2500, 2, 1) }, oneNote (50), { { MetalTube, { { "Length", 3 }, { "Ring", 40 } }, 14 } }),
    v ("Rusty robot", -0.1f, "Joints that need oil.", { hpf (130), bell (1300, 3, 1.2f) }, both ({ oneNote (43), { { "growl", 45 } } }), { { MetalTube, { { "Length", 7 }, { "Ring", 65 } }, 26 }, { Tube, { { "Drive", 40 } } } }),
    v ("Factory line", 4.6f, "Stamped out sixteen times a second.", { hpf (120) }, oneNote (40), { { Tremolo, { { "Speed", 16 }, { "Depth", 95 }, { "Shape", 4 } } }, { MetalTube, { { "Length", 5 }, { "Ring", 75 } }, 30 } }),
    v ("Satellite", 2.4f, "Cold, thin and a long way up.", { hpf (350, 3), lpf (5000, 2) }, oneNote (57), { { RingMod, { { "Pitch", 400 } }, 14 }, { TempoEcho, { { "Beat", FreeTime }, { "Time", 260 }, { "Repeats", 35 } }, 18 } }),
    v ("Alien translator", 2.5f, "The words are yours. The mouth was not.", { hpf (110) }, {}, { { FreqShift, { { "Shift", 120 } } }, { Flanger, { { "Speed", 0.3f }, { "Ring", 50 } }, 30 } }),
    v ("Metal throat", 1.1f, "An iron pipe that learned to talk.", { hpf (100) }, {}, { { CombFx, { { "Note", 45 }, { "Ring", 90 } }, 48 } }),
    v ("Square robot", 2.6f, "The buzzer version. Harsh on purpose.", { hpf (150), lpf (7000, 1) }, {}, { { RingMod, { { "Pitch", 38 }, { "Wave", 1 } }, 70 } }),
    v ("Bell robot", 2.6f, "Every syllable rings.", { hpf (160) }, {}, { { RingMod, { { "Pitch", 520 } }, 45 }, { PlateVerb, { { "Decay", 1.4f } }, 14 } }),
    v ("Eight-bit talker", 0.6f, "Speech from a very old cartridge.", { hpf (250), lpf (4500, 2) }, oneNote (52), { { Crusher, { { "Bits", 5 }, { "Rate", 6500 } } } }),
    v ("Toy with a pull string", 1.9f, "Small speaker, small motor, wobbly string.", { hpf (400, 3), lpf (4500, 3), bell (1800, 4, 1.2f) }, body (4, 2), { { Vibrato, { { "Speed", 3 }, { "Depth", 40 } } }, { Crusher, { { "Bits", 7 }, { "Rate", 10000 } } } }),
    v ("Security drone", 2.7f, "Low, level and already recording.", { hpf (90), bell (1800, 3, 1.1f) }, both ({ oneNote (38), { { "formant", -2 } } }), { { Phaser, { { "Speed", 0.25f }, { "Ring", 60 } }, 28 }, { Slapback, { { "Time", 50 } }, 14 } }),
    v ("Mainframe", -2.3f, "A cold room full of the same voice.", { hpf (80), high (7000, -2) }, both ({ oneNote (45), layer (1, OctaveDown, -9), { { "lay2_on", 1 }, { "lay2_step", Same }, { "lay2_lev", -9 }, { "lay2_det", 12 }, { "lay2_late", 40 } } }), { { DarkVerb, { { "Decay", 3 }, { "Size", 130 } }, 24 } }),
    v ("Exoskeleton pilot", -2.6f, "You, inside something much heavier.", { hpf (70), bell (450, 4, 1.4f), lpf (6500, 2) }, both ({ { { "formant", -2 } }, shifted (1, -12, -9) }), { { MetalTube, { { "Length", 8 }, { "Ring", 50 } }, 24 }, { Tube, { { "Drive", 30 } } } }),
    v ("Learning to speak", 2.7f, "Not sure about vowels yet.", { hpf (120) }, oneNote (47), { { Vowel, { { "Focus", 130 }, { "Moved by", 1 }, { "Speed", 1.3f }, { "Depth", 3 } }, 60 } }),
    v ("Turbine", 3.6f, "The words are in the blades.", { hpf (90) }, {}, { { Flanger, { { "Speed", 2.5f }, { "Depth", 85 }, { "Ring", 75 } }, 55 }, { Tremolo, { { "Speed", 11 }, { "Depth", 50 } } } }),
    v ("Tin can robot", 0, "A budget model.", { hpf (400, 2), bell (1100, 6, 2), bell (2700, 5, 2) }, body (2, 2), { { MetalTube, { { "Length", 1.6f }, { "Ring", 78 } }, 42 } }),
    v ("Self-destruct countdown", -0.7f, "Calm voice, bad news, long corridor.", { hpf (200, 2), bell (2200, 3, 1) }, { { "tune_on", 1 }, { "tune_scale", (float) OneNote }, { "tune_note", 55 }, { "tune_speed", 40 }, { "tune_human", 0 }, { "vib_keep", 0 } }, { { MultiTap, { { "First", 140 }, { "Second", 260 }, { "Third", 420 } }, 26 }, { HallVerb, { { "Decay", 2 }, { "Lows", 350 } }, 18 } }),
    v ("Nanobots", -2.6f, "A cloud of very small machines, nearly in step.", { hpf (200) }, both ({ body (5, 6), shifted (1, 12, -8, -80, 8, 12), shifted (2, 7, -8, 80, 7, 24) }), { { Grains, { { "Size", 25 }, { "Density", 60 }, { "Reach", 120 }, { "Scatter", 2 } }, 40 } }),
    };
}

inline std::vector<Preset> broken()
{
    const Shelf v { "Broken things" };
    return {
    v ("Skipping disc", 0.4f, "Caught on the same groove again and again.", { hpf (90) }, {}, { { Stutter, { { "Time", 110 }, { "Times", 3 }, { "Chance", 45 } } } }),
    v ("Corrupted file", -0.2f, "Parts of the voice are missing or wrong.", { hpf (100) }, {}, { { Stutter, { { "Time", 25 }, { "Times", 4 }, { "Chance", 28 } } }, { Crusher, { { "Bits", 6 }, { "Rate", 7000 }, { "Jitter", 45 } } }, { Dropouts, { { "Gaps", 2 }, { "Shortest", 10 }, { "Longest", 50 }, { "Filled by", 1 } } } }),
    v ("Bad connection", 0.1f, "Frozen syllables from a video call.", { hpf (180, 2), lpf (6500, 2) }, {}, { { Crusher, { { "Bits", 10 }, { "Rate", 14000 } } }, { Dropouts, { { "Gaps", 1.6f }, { "Shortest", 60 }, { "Longest", 240 }, { "Filled by", 1 } } } }),
    v ("Chewed tape", 0.4f, "The cassette has been in the sun.", { hpf (90), lpf (6000, 2) }, {}, { { Vibrato, { { "Speed", 0.9f }, { "Depth", 110 }, { "Shape", 5 } } }, { Tape, { { "Drive", 50 }, { "Highs", 5000 }, { "Flutter", 80 } } }, { Dropouts, { { "Gaps", 0.8f }, { "Shortest", 20 }, { "Longest", 90 }, { "Depth", 14 } } } }),
    v ("Blown speaker", 0.7f, "The cone tore years ago.", { hpf (150, 2), lpf (3800, 2) }, {}, { { Fuzz, { { "Drive", 55 }, { "Highs", 3200 } }, 75 } }),
    v ("Two bits left", -1.6f, "Hardly any numbers left to say it with.", { hpf (150), lpf (6000, 1) }, {}, { { Crusher, { { "Bits", 2.6f }, { "Rate", 16000 } } } }),
    v ("Falling out of tune", 1.9f, "Sliding up and down, never landing.", {}, {}, { { FreqShift, { { "Shift", 35 }, { "Spiral", 45 }, { "Time", 60 } }, 65 } }),
    held (v ("Shortwave drift", 9, "The station keeps sliding off the dial.", { hpf (350, 3), lpf (3200, 3) }, {}, { { FreqShift, { { "Shift", -45 } } }, { Phaser, { { "Speed", 0.12f }, { "Ring", 65 } }, 45 }, { Tremolo, { { "Speed", 0.4f }, { "Depth", 45 } } } }), firm()),
    v ("Helicopter", 3.5f, "Chopped by the blades.", { hpf (110) }, {}, { { Tremolo, { { "Speed", 9 }, { "Depth", 92 }, { "Shape", 2 } } }, { RoomVerb, {}, 10 } }),
    v ("Talking through a fan", 2.1f, "Everyone has done it.", { hpf (90), bell (900, 2, 1) }, {}, { { Tremolo, { { "Speed", 19 }, { "Depth", 65 } } }, { Vibrato, { { "Speed", 9 }, { "Depth", 25 } } } }),
    v ("Memory leak", -1.4f, "Each word leaves a piece of itself behind.", { hpf (110) }, {}, { { Grains, { { "Size", 220 }, { "Density", 9 }, { "Reach", 2600 }, { "Backwards", 30 } }, 42 }, { Crusher, { { "Bits", 9 }, { "Rate", 13000 } } } }),
    };
}

inline std::vector<Preset> eerie()
{
    const Shelf v { "Eerie" };
    return {
    v ("Possessed", -1.2f, "Someone else is using your mouth, a moment late.", { hpf (50), low (120, 2) }, both ({ { { "lead", -2 } }, shifted (1, -9, -1, 0, -5, 28), shifted (2, 6, -11, 50, 3, 45) }), { { ReverseVerb, { { "Swell", 600 } }, 24 } }),
    v ("Nightmare lullaby", -0.8f, "Sweet, close, and slightly wrong.", { hpf (130), lpf (8000, 1) }, both ({ body (4, 3), shifted (1, -11, -9, 0, -4, 30) }), { { Vibrato, { { "Speed", 0.5f }, { "Depth", 40 } } }, { DarkVerb, { { "Decay", 4 } }, 26 } }),
    v ("Attic whisper", -5.8f, "Dry wood and dust, right above you.", { hpf (220), lpf (7500, 2) }, { { "whisper", 90 } }, { { RoomVerb, { { "Decay", 0.8f }, { "Size", 45 }, { "Highs", 3500 } }, 32 } }),
    v ("Phantom choir", -0.3f, "Breath with a chord hidden in it.", { hpf (130) }, both ({ { { "whisper", 45 } }, shifted (1, 3, -5, -60, 2, 30), shifted (2, 7, -6, 60, 3, 45) }), { { voculator::Cathedral, { { "Decay", 6 } }, 38 } }),
    v ("Backwards ghost", -2.7f, "Every word is followed by its own reflection.", { hpf (140) }, {}, { { ReverseEcho, { { "Time", 650 }, { "Repeats", 30 } }, 50 }, { DarkVerb, { { "Decay", 3 } }, 22 } }),
    v ("Buried alive", -4.2f, "Six feet of earth between you and them.", { hpf (60), lpf (650, 3), bell (260, 3, 1.2f) }, { { "formant", -1 } }, { { RoomVerb, { { "Decay", 0.2f }, { "Size", 30 }, { "Wait", 0 }, { "Highs", 1200 } }, 30 } }),
    v ("Twin", -1, "Your double, just behind your shoulder.", { hpf (80) }, layer (1, Same, -3, 0, -0.8f, 14, 55), { { AroundHead, { { "Angle", 150 }, { "Strength", 55 } } } }),
    v ("Cursed recording", 1, "Do not play it a third time.", { hpf (200, 2), lpf (4200, 2) }, body (-3, -1), { { Tape, { { "Drive", 55 }, { "Highs", 4200 }, { "Flutter", 65 } } }, { Stutter, { { "Time", 180 }, { "Times", 1 }, { "Chance", 15 } } }, { ReverseEcho, { { "Time", 420 } }, 26 } }),
    v ("Void", 0.4f, "The space answers with something lower.", { hpf (50) }, shifted (1, -12, -8, 0, -6, 60), { { FreqShift, { { "Shift", -12 }, { "Spiral", 55 }, { "Time", 280 } }, 30 }, { DarkVerb, { { "Decay", 9 }, { "Size", 150 } }, 36 } }),
    v ("Under your skin", -0.3f, "Whispering at both ears, not quite together.", { hpf (120), low (170, 2) }, both ({ { { "whisper", 60 } }, layer (1, Same, -3, -95, 2, 0, 20), layer (2, Same, -3, 95, -2, 0, 48) })),
    v ("Endless corridor", -1.9f, "Your footsteps have a voice too.", { hpf (110) }, {}, { { TempoEcho, { { "Beat", FreeTime }, { "Time", 190 }, { "Repeats", 62 }, { "Highs", 2200 } }, 30 }, { DarkVerb, { { "Decay", 2.6f } }, 20 } }),
    v ("Wrong number", 3.4f, "Someone breathing on the line before they speak.", { hpf (320, 4), lpf (3200, 4) }, both ({ body (-3, 0), { { "whisper", 35 } } }), { { Crusher, { { "Bits", 10 }, { "Rate", 9000 }, { "Highs", 3400 } } }, { DarkVerb, { { "Decay", 1.6f } }, 14 } }),
    v ("Haunted music box", 0.3f, "Your voice, plucked on small metal teeth.", { hpf (300) }, body (7, 3), { { CombFx, { { "Note", 69 }, { "Ring", 88 } }, 34 }, { Vibrato, { { "Speed", 0.8f }, { "Depth", 30 } } }, { PlateVerb, { { "Decay", 2.8f } }, 24 } }),
    };
}

inline std::vector<Preset> otherworldly()
{
    const Shelf v { "Otherworldly" };
    return {
    held (v ("Voice of the gods", 1.7f, "From above, from below, from everywhere.", { hpf (40), low (110, 2.5f), bell (2600, 1.5f, 0.9f) }, both ({ body (-2, -2), shifted (1, -12, -6, 0, -3), layer (2, OctaveUp, -18, 0, 0, 0, 20) }), { { voculator::Cathedral, { { "Decay", 7 }, { "Wait", 60 } }, 28 } }), steady()),
    held (v ("Angel", 2.3f, "Bright air and a long, high shimmer.", { hpf (140), high (8000, 2) }, both ({ { { "pitch", 2 }, { "formant", 1 }, { "whisper", 14 } }, layer (1, OctaveUp, -14, 0, 0, 6, 25) }), { { Grains, { { "Size", 200 }, { "Density", 14 }, { "Pitch", 12 }, { "Reach", 900 } }, 18 }, { HallVerb, { { "Decay", 6 }, { "Highs", 11000 } }, 30 } }), gentle()),
    v ("Star traveller", 2.5f, "Drifting past, slowly turning.", { hpf (120) }, {}, { { Phaser, { { "Speed", 0.08f }, { "Ring", 55 }, { "Spread", 80 } }, 40 }, { PingPong, { { "Beat", FreeTime }, { "Time", 520 }, { "Repeats", 50 } }, 22 }, { HallVerb, { { "Decay", 5 } }, 22 } }),
    v ("Time traveller", 1.7f, "Some of the words arrive early, some late.", { hpf (110) }, {}, { { ReverseEcho, { { "Time", 300 }, { "Repeats", 10 } }, 30 }, { TempoEcho, { { "Beat", FreeTime }, { "Time", 460 }, { "Repeats", 28 } }, 20 }, { Flanger, { { "Speed", 0.08f } }, 26 } }),
    v ("Telepathy", -4.1f, "No room, no direction, only the thought.", { hpf (90), low (180, 1.5f), high (8500, -3) }, layer (1, Same, -4, 0, 0, 9, 14), { { Chorus, { { "Speed", 0.2f }, { "Depth", 55 }, { "Spread", 100 } }, 40 }, { DarkVerb, { { "Decay", 1.2f } }, 14 } }),
    v ("Ice queen", 0.6f, "Every edge is frozen.", { hpf (170), bell (4500, 2, 0.9f), high (9000, 3) }, both ({ body (3, 1), { { "whisper", 18 } } }), { { CombFx, { { "Note", 81 }, { "Ring", 78 } }, 14 }, { PlateVerb, { { "Decay", 3.5f }, { "Highs", 14000 } }, 26 } }),
    v ("Fire spirit", 3.6f, "Crackling and never still.", { hpf (90), bell (2200, 2, 0.9f) }, both ({ body (-2, -1), { { "growl", 45 }, { "whisper", 30 } } }), { { Tremolo, { { "Speed", 11 }, { "Depth", 38 }, { "Shape", 5 } } }, { Tube, { { "Drive", 50 } } } }),
    v ("Wind spirit", 6.6f, "Breath that circles you.", { hpf (180), high (6000, 1.5f) }, { { "whisper", 100 }, { "formant", 1.5f } }, { { BandPassFx, { { "Frequency", 1500 }, { "Peak", 25 }, { "Slope", 0 }, { "Moved by", 1 }, { "Speed", 0.25f }, { "Depth", 1.2f } }, 70 }, { AutoPan, { { "Speed", 0.2f }, { "Depth", 85 } } }, { HallVerb, { { "Decay", 3.5f } }, 26 } }),
    v ("Thunder spirit", -0.2f, "The words arrive, then the roll behind them.", { hpf (30), low (100, 4) }, body (-6, -4), { { Tube, { { "Drive", 45 } } }, { DarkVerb, { { "Decay", 7 }, { "Size", 150 }, { "Wait", 160 }, { "Highs", 900 } }, 45 } }),
    v ("Hologram", 3.9f, "Nearly solid. It flickers.", { hpf (180), high (7000, 2) }, {}, { { RingMod, { { "Pitch", 95 } }, 14 }, { Flanger, { { "Speed", 0.5f }, { "Ring", 45 } }, 28 }, { Dropouts, { { "Gaps", 2.2f }, { "Shortest", 8 }, { "Longest", 24 }, { "Depth", 18 } } } }),
    v ("Parallel worlds", -2.6f, "Four versions of you, each a step away.", { hpf (90) }, both ({ shifted (1, 2, -5, -85, 2, 22), shifted (2, -2, -5, 85, -2, 36), shifted (3, 0.5f, -8, 0, 0, 55) }), { { DarkVerb, {}, 16 } }),
    v ("Crystal cave", -2, "Small bright echoes from every side.", { hpf (170) }, {}, { { MultiTap, { { "First", 110 }, { "Second", 190 }, { "Third", 310 }, { "Repeats", 45 }, { "Highs", 12000 }, { "Lows", 700 } }, 30 }, { PlateVerb, { { "Decay", 4 }, { "Highs", 15000 }, { "Lows", 500 } }, 26 } }),
    v ("Portal opening", 0.6f, "The voice climbs without ever arriving.", { hpf (110) }, {}, { { FreqShift, { { "Shift", 48 }, { "Spiral", 78 }, { "Time", 120 } }, 42 }, { HallVerb, { { "Decay", 4 } }, 22 } }),
    v ("Rune chant", -1.8f, "Low throats in a ring of stone.", { hpf (45), low (120, 1.5f) }, both ({ { { "pitch", -5 }, { "growl", 22 } }, shifted (1, -12, -5, -30, -3, 18), shifted (2, -5, -6, 30, 0, 32) }), { { voculator::Cathedral, { { "Decay", 3.5f }, { "Highs", 2500 } }, 28 } }),
    };
}

inline std::vector<Preset> radios()
{
    const Shelf v { "Radios and phones" };
    return {
    held (worn (v ("Police scanner", 8.9f, "Clipped, urgent and half buried.", { hpf (550, 4), lpf (3000, 4), bell (1500, 5, 1.3f) }, {}, { { Crusher, { { "Bits", 9 }, { "Rate", 11000 } } }, { Dropouts, { { "Gaps", 0.8f }, { "Shortest", 15 }, { "Longest", 50 }, { "Filled by", 2 } } } }), dirt (70, 40)), crushed()),
    held (worn (v ("Moon landing", 8.7f, "A thin voice crossing a very long way.", { hpf (450, 4), lpf (2600, 4), bell (1300, 4, 1.2f) }, {}, { { Slapback, { { "Time", 240 }, { "Highs", 2000 } }, 12 } }), dirt (48)), crushed()),
    held (v ("Voicemail", 3.2f, "Left at half past two in the morning.", { hpf (280, 3), lpf (3300, 4), bell (900, 3, 1) }, {}, { { Crusher, { { "Bits", 8 }, { "Rate", 8000 } } } }), steady()),
    held (v ("Phone on speaker", 0.9f, "The caller, lying on the kitchen table.", { hpf (420, 3), lpf (4200, 3), bell (1100, 5, 1.8f), bell (2600, 4, 1.8f) }, {}, { { RoomVerb, { { "Decay", 0.5f }, { "Size", 45 }, { "Lows", 400 } }, 22 } }), firm()),
    held (worn (v ("Headphones left on the desk", 5.1f, "Tiny, fizzy and far below ear level.", { hpf (1100, 3), bell (3600, 5, 1.4f), lpf (10000, 2) }), dirt (15, 20)), steady()),
    held (worn (v ("Drive-through speaker", 4.4f, "Would you like that with distortion?", { hpf (400, 3), lpf (3600, 3), bell (1000, 6, 2), bell (2300, 5, 2.2f) }, {}, { { Distance, { { "Distance", 2 }, { "Room", 8 }, { "Quieter", 0 } } } }), dirt (80, 45)), firm()),
    held (v ("Car radio", 1.7f, "Turned up, through door speakers.", { hpf (110, 2), bell (180, 3, 1.3f), bell (900, -2, 1), bell (3000, 2, 1), lpf (9500, 2) }, dense (50), { { RoomVerb, { { "Decay", 0.15f }, { "Size", 30 }, { "Wait", 0 } }, 18 } }), firm()),
    held (worn (v ("Baby monitor", 7.7f, "A quiet house, through a small grille.", { hpf (380, 3), lpf (4000, 3), bell (1700, 4, 1.5f) }, dense (80)), dirt (28)), crushed()),
    held (worn (v ("Gramophone horn", 3.2f, "Older than electricity. All horn.", { hpf (380, 4), lpf (2800, 3), bell (750, 5, 1.8f), bell (1500, 4, 2.2f) }, {}, { { Vibrato, { { "Speed", 1.3f }, { "Depth", 16 } } } }), dirt (45, 85)), steady()),
    held (worn (v ("Train platform", 2, "Nobody can say which train it was.", { hpf (400, 3), lpf (3200, 3), bell (1200, 5, 1.6f) }, {}, { { MultiTap, { { "First", 90 }, { "Second", 170 }, { "Third", 290 } }, 34 }, { HallVerb, { { "Decay", 3 }, { "Lows", 400 }, { "Highs", 2600 } }, 34 } }), dirt (45)), firm()),
    held (worn (v ("Supermarket tannoy", 3.9f, "Clean-up needed on aisle five.", { hpf (350, 3), lpf (4800, 2), bell (1900, 4, 1.2f) }, {}, { { HallVerb, { { "Decay", 0.9f }, { "Lows", 450 }, { "Highs", 4000 } }, 20 } }), dirt (20)), firm()),
    held (worn (v ("Intercom at the gate", 9.7f, "Buzzing, square and unfriendly.", { hpf (500, 4), lpf (2800, 3), bell (1800, 5, 1.8f) }, {}, { { RingMod, { { "Pitch", 60 } }, 10 } }), dirt (65, 25)), crushed()),
    held (v ("Television next door", 0.9f, "You can follow the plot, not the words.", { hpf (120), lpf (900, 2), bell (300, 3, 1) }, {}, { { RoomVerb, { { "Decay", 0.5f }, { "Highs", 1500 } }, 26 } }), firm()),
    held (worn (v ("Submarine radio", 4.2f, "Steel around you, water around that.", { hpf (250, 3), lpf (2200, 3), bell (800, 4, 1.4f) }, {}, { { MetalTube, { { "Length", 14 }, { "Ring", 55 } }, 26 }, { DarkVerb, { { "Decay", 2 } }, 18 } }), dirt (35)), firm()),
    };
}

inline std::vector<Preset> places()
{
    const Shelf v { "Places" };
    return {
    held (v ("Small club", 0.8f, "Low ceiling, brick wall, two drinks minimum.", { hpf (100), bell (2800, 1.5f, 0.9f) }, {}, { { RoomVerb, { { "Decay", 0.8f }, { "Size", 75 }, { "Highs", 4500 }, { "Wait", 12 } }, 22 }, { Slapback, { { "Time", 65 } }, 8 } }), steady()),
    v ("Empty swimming pool", -2.6f, "Hard tiles, no water, one voice.", { hpf (100) }, {}, { { HallVerb, { { "Decay", 3.4f }, { "Size", 75 }, { "Wait", 14 }, { "Highs", 9000 }, { "Lows", 250 } }, 38 } }),
    v ("Parking garage", -1.5f, "Concrete, low and very long.", { hpf (80) }, {}, { { Slapback, { { "Time", 155 }, { "Highs", 2800 } }, 18 }, { HallVerb, { { "Decay", 2.6f }, { "Highs", 3000 }, { "Lows", 120 } }, 28 } }),
    v ("Stairwell", -4.3f, "Five floors of hard walls above you.", { hpf (90) }, {}, { { RoomVerb, { { "Decay", 2 }, { "Size", 85 }, { "Wait", 6 }, { "Highs", 7000 } }, 34 } }),
    v ("Tunnel", -1.1f, "Your voice runs ahead and comes back.", { hpf (90) }, {}, { { MetalTube, { { "Length", 20 }, { "Ring", 45 } }, 18 }, { TempoEcho, { { "Beat", FreeTime }, { "Time", 230 }, { "Repeats", 45 }, { "Highs", 2500 } }, 24 }, { DarkVerb, { { "Decay", 2.4f } }, 20 } }),
    v ("Canyon", -0.3f, "Wide open, then the far wall answers.", { hpf (110) }, {}, { { MultiTap, { { "First", 620 }, { "Second", 1050 }, { "Third", 1500 }, { "Repeats", 20 }, { "Highs", 3000 } }, 34 } }),
    v ("Forest", 0.8f, "Soft ground and a thousand small reflections.", { hpf (90), high (7000, -1.5f) }, {}, { { Distance, { { "Distance", 4 }, { "Room", 25 }, { "Decay", 0.7f }, { "Quieter", 10 } } }, { DarkVerb, { { "Decay", 0.9f }, { "Highs", 2500 }, { "Wait", 55 } }, 12 } }),
    v ("Tiled kitchen", -5.1f, "Pans, plates and a hard floor.", { hpf (90), bell (2400, 1.5f, 1.2f) }, {}, { { RoomVerb, { { "Decay", 0.55f }, { "Size", 50 }, { "Highs", 12000 }, { "Wait", 1 } }, 28 } }),
    v ("Inside a wardrobe", -4.1f, "Coats on every side.", { hpf (80), bell (300, 3, 1), high (3500, -8) }, {}, { { RoomVerb, { { "Decay", 0.12f }, { "Size", 30 }, { "Wait", 0 }, { "Highs", 2000 } }, 25 } }),
    v ("Bottom of a well", -3, "A narrow ring of stone and one circle of sky.", { hpf (90), bell (420, 4, 2) }, {}, { { MetalTube, { { "Length", 16 }, { "Ring", 70 }, { "Highs", 3500 } }, 30 }, { DarkVerb, { { "Decay", 2.8f }, { "Size", 60 } }, 28 } }),
    v ("Barrel", -3.2f, "Head in, talking to the bottom.", { hpf (110), bell (330, 7, 2), bell (820, 4, 2.2f), lpf (4500, 2) }, {}, { { MetalTube, { { "Length", 5.5f }, { "Ring", 62 }, { "Highs", 3000 } }, 34 } }),
    v ("Behind you", 0.1f, "Close enough to turn around for. Use headphones.", {}, {}, { { AroundHead, { { "Angle", 172 } } }, { RoomVerb, { { "Decay", 0.35f } }, 6 } }),
    v ("Whispered in one ear", 2.2f, "All the way to the left. Use headphones.", { hpf (80), low (170, 2) }, both ({ { { "whisper", 45 } }, dense (60) }), { { AroundHead, { { "Angle", -90 } } } }),
    v ("Pacing the room", -2.2f, "Left to right and back while you talk. Use headphones.", {}, {}, { { AroundHead, { { "Angle", 0 }, { "Moved by", 2 }, { "Speed", 0.1f } } }, { RoomVerb, { { "Decay", 0.6f } }, 14 } }),
    v ("Top of a ladder", 0.2f, "Talking down to you from above. Use headphones.", {}, {}, { { AroundHead, { { "Angle", 0 }, { "Height", 80 } } }, { Distance, { { "Distance", 2.5f }, { "Room", 25 }, { "Quieter", 0 } } } }),
    held (v ("Outside the club", 7.5f, "The door is shut and the words are mostly bass.", { hpf (45), lpf (260, 2), low (110, 3) }, {}, { { RoomVerb, { { "Decay", 0.9f }, { "Highs", 900 } }, 18 } }), firm()),
    v ("Space helmet", -6.9f, "Your own breath and a little glass.", { hpf (110), bell (520, 4, 1.8f), bell (1800, 3, 2), lpf (7000, 2) }, { { "whisper", 10 } }, { { RoomVerb, { { "Decay", 0.18f }, { "Size", 30 }, { "Wait", 0 } }, 34 }, { MetalTube, { { "Length", 2.2f }, { "Ring", 42 } }, 14 } }),
    };
}
}

inline std::vector<Preset> moreCharacters()
{
    std::vector<Preset> all; for (auto* group : { &more::natural, &more::size, &more::creatures, &more::people, &more::machines, &more::broken, &more::eerie, &more::otherworldly, &more::radios, &more::places }) { auto v = group(); all.insert (all.end(), v.begin(), v.end()); } return all;
}
}
