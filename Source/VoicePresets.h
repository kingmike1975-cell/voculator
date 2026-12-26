#pragma once
// Starter presets for the voice suite, in the same format as Presets.h.
// They set only Tone and Finish. Whole-chain presets are in Characters.h. Values are starting points from common practice, not measured
// or listened to on real recordings yet. Tune them on real takes.
//
// Compressor thresholds are relative to the measured loudness of the track (-3 = 3 dB below it).
#include "Characters.h"
#include "MoreCharacters.h"
#include "SongVoices.h"
#include <algorithm>
#include <string_view>

namespace voculator
{
inline const std::vector<Preset>& voicePresets()
{
    using namespace make;
    const CompSettings gentle = c (-3, 2.0f, 10, 0, 8, 100, 100, 2), steady = c (-4, 3, 5, 0, 8, 90, 100, 3.5f), firm = c (-6, 4, 3, 0, 6, 110, 100, 5);
    const GlueSettings clean = g (0, 40, 0, 100, 0), warm = g (8, 45, 0, 100, 0);
    auto fix = [] (const char* gr, const char* n, const char* note, std::vector<Band> b) { return Preset { gr, n, note, std::move (b) }; };

    static const std::vector<Preset> list {
    // AKG C414. The first four leave the highs alone: they are for the versions that are not bright.
    fix ("AKG C414", "C414, low shelf", "The everyday start: eases the lows, leaves the top as it is.", { low (150, -3) }),
    fix ("AKG C414", "C414, firmer low shelf", "More off the lows, plus a cut under the voice.", { hpf (60), low (160, -5) }),
    fix ("AKG C414", "C414, too close", "Undoes heavy bass build-up from working right on the mic.", { hpf (90, 3), low (180, -5), when (bell (130, -5, 1.2f), -8) }),
    fix ("AKG C414", "C414, reflective room", "Thins boxy room tone.", { hpf (90, 3), bell (380, -3, 1.2f), bell (750, -2, 1.5f) }),
    fix ("AKG C414", "C414, off to the side", "For speaking past the mic: a little weight back, nothing added on top.", { hpf (55), low (170, 1.5f), bell (420, -1.5f, 1.1f) }),
    fix ("AKG C414", "C414, sibilant voice", "Leaves the tone alone and holds the esses down only when they come.", { hpf (60), low (150, -2), when (bell (6600, -7, 1.7f), -14) }),
    // For other C414s: the brighter gold-grille B-XL II or XLII, then older models.
    fix ("AKG C414", "C414 gold grille (B-XL II)", "The brighter one: eases the 4 to 10 kHz lift and catches esses.", { hpf (75), bell (190, -2, 0.9f), bell (6300, -2.5f, 0.6f), when (bell (7200, -6, 1.6f), -15) }),
    fix ("AKG C414", "C414 B-ULS, add presence", "Older and neutral: a little clarity so it cuts through.", { hpf (75), bell (200, -2, 0.9f), bell (3600, 2, 0.8f), high (10000, 1.5f), when (bell (6800, -4, 1.8f), -15) }),
    fix ("AKG C414", "C414 EB brass, silky", "Vintage brass capsule: softens the sparkle only when it bites.", { hpf (75), bell (220, -1.5f, 0.9f), when (high (8000, -4), -16), when (bell (6500, -4, 2), -15) }),
    fix ("AKG C414", "C414 EB nylon, open up", "Vintage nylon capsule: lifts a darker top.", { hpf (75), bell (240, -2, 1), bell (4200, 2, 0.8f), high (10000, 2.5f), when (bell (6800, -5, 1.8f), -15) }),

    // Field recordings. Noise reduction and a gate are new modules; these are the EQ half of the job.
    fix ("Field mics", "Wind and handling", "Steep cut under the voice.", { hpf (120, 4), when (low (200, -6), -8) }),
    fix ("Field mics", "Lavalier under clothing", "Brings back clarity, removes chest boom.", { hpf (90, 3), bell (650, -3, 1.2f), bell (4500, 4, 0.8f), high (9000, 3), when (bell (7000, -5, 2), -14) }),
    fix ("Field mics", "Shotgun indoors", "Reduces hollow room colour.", { hpf (100, 3), bell (300, -3, 1.2f), bell (900, -2, 1.6f), bell (3500, 1.5f, 0.9f) }),
    fix ("Field mics", "Handheld recorder", "Less hiss, less rumble, more body.", { hpf (100, 3), bell (220, 1.5f, 1), bell (3000, -2, 1.2f), high (9000, -4), lpf (14000, 1) }),
    fix ("Field mics", "Phone or video call rescue", "Fills out a thin call and softens its rasp.", { hpf (150), bell (300, 3, 0.9f), when (bell (2500, -5, 1.3f), -12), lpf (7500, 2) }),
    fix ("Field mics", "Generator or hum, 60 Hz", "Mains hum and its overtones.", { hpf (80, 3), notch (60, 12), notch (120, 16), notch (180, 20), notch (240, 24) }),
    fix ("Field mics", "Generator or hum, 50 Hz", "The same for mains in Europe, the UK, Africa and most of Asia.", { hpf (70, 3), notch (50, 12), notch (100, 16), notch (150, 20), notch (200, 24) }),
    fix ("Field mics", "Headset or gaming mic", "Takes off the honk and plastic, adds some body.", { hpf (90, 2), bell (200, 2, 0.9f), bell (1100, -3, 1.3f), bell (3200, -2, 1.4f), when (bell (6500, -5, 1.8f), -14) }),
    fix ("Field mics", "USB desk mic", "Less desk, less box, softer esses.", { hpf (95, 3), bell (380, -3, 1.1f), bell (3000, 1.5f, 0.8f), when (bell (7000, -5, 1.8f), -14) }),
    fix ("Field mics", "Dynamic broadcast mic", "Opens the top of a dark, close dynamic mic.", { hpf (60), bell (260, -2.5f, 1), bell (4000, 2.5f, 0.8f), high (9000, 2.5f) }),

    // Finished voices: EQ, compressor, warmth, limiter. Group, name, note, EQ, comp, glue, push, LUFS target, ceiling
    chain ("Finished voice", "Podcast, C414", "Low shelf and gentle levelling. No added brightness.", { hpf (60), low (150, -3) }, gentle, clean, 4, -16),
    chain ("Finished voice", "Podcast, natural", "Even and clear at -16 LUFS.", { hpf (80, 3), bell (230, -2, 1), bell (3300, 1.5f, 0.8f), when (bell (6500, -5, 2), -14) }, gentle, clean, 4, -16),
    chain ("Finished voice", "Podcast, radio close", "Big, near and controlled.", { hpf (65), low (140, 2.5f), bell (320, -2.5f, 1), bell (3800, 2.5f, 0.8f), when (bell (6800, -6, 1.8f), -14) }, firm, warm, 5, -16),
    chain ("Finished voice", "Commercial read", "Bright, dense and up front.", { hpf (85, 3), bell (260, -3, 1), bell (3200, 3, 0.8f), high (10000, 2.5f), when (bell (7000, -7, 1.6f), -14) }, firm, warm, 6, -16),
    chain ("Finished voice", "Trailer voice", "Deep chest and slow weight. For a bigger body too, try Trailer giant in Characters.", { hpf (45), low (120, 4), bell (350, -3, 1), bell (2800, 2, 0.9f), when (bell (6500, -5, 1.8f), -14) }, firm, g (18, 50, 0, 100, 0), 5, -16),
    chain ("Finished voice", "Narration, gentle", "Hours of easy listening.", { hpf (75), bell (240, -1.5f, 1), bell (3000, 1, 0.7f), when (bell (6500, -5, 2), -14) }, gentle, clean, 2, -20, -3.5f),
    chain ("Finished voice", "Audiobook, C414", "Steady levels with room to breathe. No added brightness. Set Deliver to on Audiobook for the check.", { hpf (65), low (150, -2.5f), when (bell (6500, -4, 2), -14) }, steady, clean, 2, -20, -3.5f),
    chain ("Finished voice", "Documentary", "Warm, calm and even.", { hpf (60), low (130, 1.5f), bell (300, -2, 1), when (bell (6500, -5, 2), -14) }, steady, warm, 3, -18),
    chain ("Finished voice", "E-learning", "Clear on small speakers, never tiring.", { hpf (90, 3), bell (260, -2.5f, 1), bell (2600, 1.5f, 0.8f), when (bell (6800, -5, 1.8f), -14) }, steady, clean, 4, -16),
    chain ("Finished voice", "Radio spot", "Dense and level. It holds its place over music.", { hpf (80, 3), low (140, 1.5f), bell (300, -3, 1), bell (3000, 2, 0.8f), when (bell (7000, -6, 1.7f), -14) }, firm, g (14, 50, 0, 100, 0), 7, -14),
    chain ("Finished voice", "Live stream", "Survives shouting and whispering in one breath.", { hpf (90, 3), bell (280, -2.5f, 1), bell (3200, 1.5f, 0.8f), when (bell (6800, -6, 1.8f), -14) }, c (-8, 5, 3, 0, 8, 100, 100, 5), clean, 5, -14),
    chain ("Finished voice", "Phone menu", "Plain and clear after a phone line has narrowed it.", { hpf (150, 3), lpf (7000, 2), bell (350, -2, 1), bell (2200, 2.5f, 0.8f) }, firm, clean, 5, -18, -3),
    chain ("Finished voice", "Singer, forward", "Keeps a sung lead steady and airy.", { hpf (90), bell (280, -2.5f, 1.1f), bell (3000, 2, 0.8f), high (11000, 3), when (bell (7200, -6, 1.8f), -14) }, steady, warm, 3, -16),
    };
    return list;
}

// Whole-chain presets, each group in one piece: the characters, and the voices for songs (tuning and vocoder included).
namespace lists
{
    inline bool sung (const Preset& p) { const std::string_view g (p.group); if (g == "Tuning" || g == "Vocoder") return true; for (auto& s : songVoices()) if (g == s.group) return true; return false; }
    inline std::vector<Preset> whole (bool songs)
    {
        auto all = characters(); for (auto& more : { moreCharacters(), songVoices() }) all.insert (all.end(), more.begin(), more.end());
        std::vector<std::string_view> order; auto place = [&] (const std::vector<Preset>& from) { for (auto& p : from) if (std::find (order.begin(), order.end(), p.group) == order.end()) order.push_back (p.group); };
        if (songs) place (songVoices()); place (all); std::vector<Preset> out;
        for (auto g : order) for (auto& p : all) if (g == p.group && sung (p) == songs) out.push_back (p);
        return out;
    }
    inline const std::vector<Preset>& people() { static const auto v = whole (false); return v; }
    inline const std::vector<Preset>& singers() { static const auto v = whole (true); return v; }
}

// Everything the plug-in offers: characters, voices for songs, microphones and finished voices, then the mixing presets.
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all = [] { auto v = lists::people(); for (auto* more : { &lists::singers(), &voicePresets(), &mixPresets() }) v.insert (v.end(), more->begin(), more->end()); return v; }();
    return all;
}
// Where each part starts and ends: 0 characters, 1 microphones and finished voices, 2 the mixing presets
inline std::pair<int, int> shelf (int which) { const int c = (int) lists::people().size(), s = c + (int) lists::singers().size(), v = s + (int) voicePresets().size(), all = (int) presets().size(); return which == 0 ? std::pair { 0, c } : which == 1 ? std::pair { s, v } : std::pair { v, all }; }
inline std::pair<int, int> wholeChain() { return { 0, shelf (1).first }; }                       // characters and voices for songs
// What the list shows: 0 Characters, 1 Studio, 2 Music. The mixing presets for vocals are on Studio.
inline int shelfOf (int preset) { const int c = shelf (0).second, s = shelf (1).first, v = shelf (1).second; return preset < c ? 0 : preset < s ? 2 : preset < v || std::string_view (presets()[(size_t) preset].group) == "Voice" ? 1 : 2; }
inline std::vector<int> onShelf (int which) { std::vector<int> v; for (int i = 0; i < (int) presets().size(); ++i) if (shelfOf (i) == which) v.push_back (i); return v; }
}
