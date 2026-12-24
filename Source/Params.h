#pragma once
// Every control in one table: its id, range, wording and how its value reads. Plain C++, no JUCE.
//
// IDS ARE FOR EVER. Once a project is saved, never rename an id, reorder a list of choices or change a range.
// Adding new ids and adding choices to the end of a rack list is safe.
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace voculator
{
enum Kind { Lin, Log, Flag, Pick, Curve };                       // Curve: fine near the bottom, coarse at the top, and can reach 0
enum Fmt { Plain, Db, DbTp, Lufs, Pct, Msec, Secs, Hertz, Rate, RatioTo, Semis, Cents, NoteName, Octaves, Two, Whole, Down, Metres, Degrees };

inline std::string valueText (Fmt f, float v)
{
    char b[40]; auto s = [&] (const char* form, auto... x) { snprintf (b, sizeof b, form, x...); return std::string (b); };
    switch (f)
    {
        case Db:       return s ("%s%.1f dB", v > 0.04f ? "+" : "", std::abs (v) < 0.05f ? 0.0f : v);
        case Down:     return s ("%.1f dB", v);                  // an amount to take away: no plus sign
        case DbTp:     return s ("%.1f dBTP", v);
        case Lufs:     return s ("%.1f LUFS", v);
        case Pct:      return s ("%.0f%%", v);
        case Msec:     return v < 10 ? s ("%.1f ms", v) : v < 1000 ? s ("%.0f ms", v) : s ("%.2f s", v / 1000);
        case Secs:     return v < 10 ? s ("%.2f s", v) : s ("%.1f s", v);
        case Hertz:    return v < 100 ? s ("%.1f Hz", v) : v < 1000 ? s ("%.0f Hz", v) : s (v < 10000 ? "%.2f kHz" : "%.1f kHz", v / 1000);
        case Rate:     return s ("%.2f Hz", v);
        case RatioTo:  return s (v < 10 ? "%.1f:1" : "%.0f:1", v);
        case Semis:    return s ("%s%.1f st", v > 0.04f ? "+" : "", std::abs (v) < 0.05f ? 0.0f : v);
        case Cents:    return s ("%.0f cents", v);
        case NoteName: { static const char* n[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int k = (int) std::lround (v); return s ("%s%d", n[((k % 12) + 12) % 12], k / 12 - 1); }
        case Octaves:  return s ("%.1f oct", v);
        case Metres:   return v < 10 ? s ("%.1f m", v) : s ("%.0f m", v);
        case Degrees:  return s ("%.0f\xc2\xb0", v);
        case Two:      return s ("%.2f", v);
        case Whole:    return s ("%.0f", v);
        default:       return s ("%.1f", v);
    }
}

inline std::vector<std::string> choiceList (const char* s)
{
    std::vector<std::string> v; if (s == nullptr) return v; std::string t; for (; ; ++s) { if (*s == '|' || *s == 0) { v.push_back (t); t.clear(); if (*s == 0) break; } else t += *s; } return v;
}

struct Spec
{
    const char *id, *name, *label; Kind kind; float lo, hi, def; Fmt fmt; const char* tip; const char* choices = nullptr;
};

inline const std::vector<Spec>& specs()
{
    static const std::vector<Spec> list {
    // ---- sections: on, and how much of the result you hear
    { "clean_on",  "Clean on",     "Clean",   Flag, 0, 1, 0, Plain, "Cleans up the recording before anything else." },
    { "clean_mix", "Clean mix",    "Mix",     Lin, 0, 100, 100, Pct, "Blend with the sound before this section." },
    { "tone_on",   "Tone on",      "Tone",    Flag, 0, 1, 1, Plain, "EQ, compressor and warmth." },
    { "tone_mix",  "Tone mix",     "Mix",     Lin, 0, 100, 100, Pct, "Blend with the sound before this section." },
    { "voice_on",  "Voice on",     "Voice",   Flag, 0, 1, 0, Plain, "Pitch, formant, layers and tuning." },
    { "voice_mix", "Voice mix",    "Mix",     Lin, 0, 100, 100, Pct, "Blend with the sound before this section." },
    { "fx_on",     "Effects on",   "Effects", Flag, 0, 1, 0, Plain, "The rack of effects." },
    { "fx_mix",    "Effects mix",  "Mix",     Lin, 0, 100, 100, Pct, "Blend with the sound before this section." },
    { "fin_on",    "Finish on",    "Finish",  Flag, 0, 1, 0, Plain, "Limiter and final level." },
    { "fin_mix",   "Finish mix",   "Mix",     Lin, 0, 100, 100, Pct, "Blend with the sound before the limiter. Under 100% the ceiling is not guaranteed." },
    // ---- tone
    { "eq_on",      "EQ on",            "EQ",         Flag, 0, 1, 1, Plain, "The bands on the screen." },
    { "amount",     "EQ amount",        "Amount",     Lin, 0, 200, 100, Pct, "Scales every gain at once: less or more of the whole setting." },
    { "output",     "EQ output",        "EQ output",  Lin, -24, 24, 0, Db, "Level after the EQ." },
    { "comp_on",    "Compressor on",    "Compressor", Flag, 0, 1, 0, Plain, "Evens out loud and quiet words." },
    { "comp_thr",   "Comp threshold",   "Threshold",  Lin, -60, 0, -18, Db, "Level where it starts turning things down. Drag the line on the picture too." },
    { "comp_ratio", "Comp ratio",       "Ratio",      Log, 1, 20, 2, RatioTo, "How firmly it turns things down." },
    { "comp_att",   "Comp attack",      "Attack",     Log, 0.1f, 200, 30, Msec, "How fast it grabs. Slower keeps the punch of each word." },
    { "comp_rel",   "Comp release",     "Release",    Log, 10, 2000, 150, Msec, "How fast it lets go." },
    { "comp_knee",  "Comp knee",        "Knee",       Lin, 0, 24, 6, Db, "How gradually it starts around the threshold." },
    { "comp_cut",   "Comp detector low cut", "Ignore below", Log, 10, 500, 80, Hertz, "Lows under this do not trigger the compressor." },
    { "comp_mix",   "Comp mix",         "Parallel",   Lin, 0, 100, 100, Pct, "Under 100% blends in the uncompressed voice: density without losing life." },
    { "comp_up",    "Comp make-up",     "Make-up",    Lin, -12, 24, 0, Db, "Level after compression." },
    { "comp_auto",  "Comp automatic release", "Auto", Flag, 0, 1, 1, Plain, "Release adjusts itself to the voice." },
    { "glue_on",    "Warmth on",        "Warmth",     Flag, 0, 1, 0, Plain, "Soft saturation, stereo width and a small room." },
    { "glue_drive", "Warmth drive",     "Drive",      Lin, 0, 100, 0, Pct, "How much saturation." },
    { "glue_colour","Warmth colour",    "Colour",     Lin, 0, 100, 40, Pct, "Low is edgy, high is round and full." },
    { "glue_mono",  "Bass mono below",  "Bass mono",  Lin, 0, 300, 0, Hertz, "Bass under this point goes to the middle." },
    { "glue_width", "Stereo width",     "Width",      Lin, 0, 200, 100, Pct, "100% leaves it as it is. 0% is mono." },
    { "glue_air",   "Air width",        "Air",        Lin, -6, 9, 0, Db, "Spreads or narrows only the highs." },
    { "glue_room",  "Small room",       "Room",       Lin, 0, 50, 0, Pct, "How much of a small room you hear." },
    { "glue_decay", "Small room decay", "Decay",      Log, 0.15f, 1.5f, 0.4f, Secs, "How long the small room rings." },
    { "glue_cut",   "Small room low cut","Low cut",   Log, 80, 1000, 300, Hertz, "Keeps lows out of the room." },
    { "glue_tone",  "Small room tone",  "Tone",       Log, 1000, 16000, 6000, Hertz, "Darker to the left, brighter to the right." },
    // ---- voice: pitch and body
    { "engine",     "Voice engine",     "Engine",     Pick, 0, 2, 0, Plain, "Quality for recorded takes: it looks further ahead. Live for monitoring while you record. Stretch is a different method with a long delay: try it on big jumps up.", "Quality|Live|Stretch" },
    { "pitch",      "Pitch",            "Pitch",      Lin, -24, 24, 0, Semis, "Higher or lower, at the same speed." },
    { "formant",    "Body size",        "Body",       Lin, -12, 12, 0, Semis, "Down is a bigger body, up a smaller one. The note stays." },
    { "follow",     "Body follows pitch", "Follow",   Flag, 0, 1, 0, Plain, "Body size moves with pitch: chipmunks and giants." },
    { "sweep",      "Body sweep",       "Sweep",      Lin, 0, 12, 0, Semis, "Slowly grows and shrinks the body: a shifting creature." },
    { "sweep_hz",   "Body sweep speed", "Sweep rate", Log, 0.05f, 8, 0.3f, Rate, "How fast it grows and shrinks." },
    { "growl",      "Growl",            "Growl",      Lin, 0, 100, 0, Pct, "Rough vibration under the note." },
    { "whisper",    "Whisper",          "Whisper",    Lin, 0, 100, 0, Pct, "Swaps the note for breath shaped like your words." },
    { "lead",       "Main voice level", "Main voice", Lin, -60, 6, 0, Db, "Level of the main voice next to the layers. All the way down is off." },
    // ---- autotune
    { "tune_on",    "Autotune on",      "Autotune",   Flag, 0, 1, 0, Plain, "Pulls each note onto the scale." },
    { "tune_key",   "Autotune key",     "Key",        Pick, 0, 11, 0, Plain, "The home note of the song.", "C|C#|D|D#|E|F|F#|G|G#|A|A#|B" },
    { "tune_scale", "Autotune scale",   "Scale",      Pick, 0, 10, 0, Plain, "Which notes are allowed. Click keys on the keyboard to choose your own.", "Every note|Major|Minor|Harmonic minor|Major pentatonic|Minor pentatonic|Blues|Dorian|Mixolydian|My notes|One note" },
    { "tune_speed", "Autotune speed",   "Speed",      Curve, 0, 400, 80, Msec, "Time to reach the note. 0 snaps: the famous hard sound. 80 and up sounds natural." },
    { "tune_amount","Autotune amount",  "Amount",     Lin, 0, 100, 100, Pct, "How far towards the note it moves." },
    { "tune_human", "Autotune humanize","Humanize",   Lin, 0, 100, 50, Pct, "Leaves the natural movement in held notes and only centres them." },
    { "tune_note",  "Autotune one note","One note",   Lin, 28, 76, 45, NoteName, "The note for the One note scale: a monotone android." },
    { "tune_a4",    "Autotune A4",      "A4",         Lin, 430, 450, 440, Hertz, "Tuning of the band. 440 unless you know otherwise." },
    { "tune_c",  "Autotune note C",  "C",  Flag, 0, 1, 1, Plain, "" }, { "tune_cs", "Autotune note C#", "C#", Flag, 0, 1, 1, Plain, "" }, { "tune_d",  "Autotune note D",  "D",  Flag, 0, 1, 1, Plain, "" }, { "tune_ds", "Autotune note D#", "D#", Flag, 0, 1, 1, Plain, "" },
    { "tune_e",  "Autotune note E",  "E",  Flag, 0, 1, 1, Plain, "" }, { "tune_f",  "Autotune note F",  "F",  Flag, 0, 1, 1, Plain, "" }, { "tune_fs", "Autotune note F#", "F#", Flag, 0, 1, 1, Plain, "" }, { "tune_g",  "Autotune note G",  "G",  Flag, 0, 1, 1, Plain, "" },
    { "tune_gs", "Autotune note G#", "G#", Flag, 0, 1, 1, Plain, "" }, { "tune_a",  "Autotune note A",  "A",  Flag, 0, 1, 1, Plain, "" }, { "tune_as", "Autotune note A#", "A#", Flag, 0, 1, 1, Plain, "" }, { "tune_b",  "Autotune note B",  "B",  Flag, 0, 1, 1, Plain, "" },
    { "vib_keep",   "Natural vibrato",  "Vibrato",    Lin, 0, 200, 100, Pct, "How much of your own vibrato is left in held notes. 0% holds them still, 200% doubles it." },
    { "vib_add",    "Added vibrato",    "Add vibrato",Lin, 0, 200, 0, Cents, "Adds vibrato to held notes." },
    { "vib_hz",     "Added vibrato speed", "Vib rate", Lin, 2, 9, 5.5f, Rate, "Speed of the added vibrato." },
    // ---- layers: extra voices made from yours
#define VOC_LAYER(n, step, pan, det, late) \
    { "lay" n "_on",   "Layer " n " on",       "Layer " n, Flag, 0, 1, 0, Plain, "An extra voice made from yours." }, \
    { "lay" n "_step", "Layer " n " interval", "Interval", Pick, 0, 11, step, Plain, "Steps follow the autotune key. Semitones uses the knob instead.", "Semitones|Octave down|6th down|5th down|4th down|3rd down|Same note|3rd up|4th up|5th up|6th up|Octave up" }, \
    { "lay" n "_semi", "Layer " n " semitones","Semitones",Lin, -24, 24, -12, Semis, "Used when the interval is set to Semitones." }, \
    { "lay" n "_form", "Layer " n " body",     "Body",     Lin, -12, 12, 0, Semis, "Body size of this voice alone." }, \
    { "lay" n "_lev",  "Layer " n " level",    "Level",    Lin, -40, 6, -8, Db, "How loud this voice is." }, \
    { "lay" n "_pan",  "Layer " n " side",     "Side",     Lin, -100, 100, pan, Plain, "Left or right." }, \
    { "lay" n "_det",  "Layer " n " detune",   "Detune",   Lin, -50, 50, det, Cents, "Slightly off, so it sounds like someone else." }, \
    { "lay" n "_late", "Layer " n " late",     "Late",     Lin, 0, 60, late, Msec, "Comes in slightly behind you." },
    VOC_LAYER ("1", 1, 0, 0, 0) VOC_LAYER ("2", 7, -50, 6, 12) VOC_LAYER ("3", 9, 50, -6, 18)
#undef VOC_LAYER
    // ---- vocoder
    { "voc_on",     "Vocoder on",       "Vocoder",    Flag, 0, 1, 0, Plain, "Your words, played by an oscillator. It needs no second track." },
    { "voc_mode",   "Vocoder plays",    "Plays",      Pick, 0, 2, 0, Plain, "One note, a chord in the autotune key, or the note you sing.", "One note|Chord|My voice" },
    { "voc_note",   "Vocoder note",     "Note",       Lin, 24, 72, 45, NoteName, "The note it plays, or the bottom of the chord." },
    { "voc_chord",  "Vocoder chord",    "Chord",      Pick, 0, 3, 0, Plain, "Built from the autotune key and scale.", "3 notes|4 notes|5th|Octaves" },
    { "voc_wave",   "Vocoder wave",     "Wave",       Pick, 0, 2, 0, Plain, "Saw is the classic. Pulse is hollow. Noise whispers.", "Saw|Pulse|Noise" },
    { "voc_width",  "Vocoder pulse width","Pulse width", Lin, 5, 50, 50, Pct, "Thin and nasal to the left, hollow to the right. Pulse only." },
    { "voc_bands",  "Vocoder bands",    "Bands",      Lin, 8, 32, 20, Whole, "Few is a vintage machine. More is easier to understand." },
    { "voc_shift",  "Vocoder body",     "Body",       Lin, -12, 12, 0, Semis, "A bigger or smaller robot." },
    { "voc_bright", "Vocoder brightness","Bright",    Lin, -12, 12, 0, Db, "Darker or brighter." },
    { "voc_clear",  "Vocoder clear consonants", "Clear S", Lin, 0, 100, 60, Pct, "Lets noise through for s and t, so words stay clear." },
    { "voc_smooth", "Vocoder smoothness","Smooth",    Log, 4, 400, 25, Msec, "Short is crisp. Long smears words into a pad." },
    { "voc_glide",  "Vocoder glide",    "Glide",      Curve, 0, 500, 0, Msec, "Slides between notes." },
    { "voc_breath", "Vocoder breath",   "Breath",     Lin, 0, 100, 0, Pct, "Mixes air into the oscillator." },
    { "voc_mix",    "Vocoder mix",      "Mix",        Lin, 0, 100, 100, Pct, "Blend with your voice." },
    { "voc2_on",    "Vocoder oscillator 2", "Osc 2",  Flag, 0, 1, 0, Plain, "A second oscillator. Off by default: one is usually enough." },
    { "voc2_wave",  "Vocoder oscillator 2 wave", "Wave 2", Pick, 0, 2, 0, Plain, "Its own wave.", "Saw|Pulse|Noise" },
    { "voc2_semi",  "Vocoder oscillator 2 pitch", "Pitch 2", Lin, -24, 24, 0, Semis, "12 is an octave." },
    { "voc2_fine",  "Vocoder oscillator 2 fine", "Fine 2", Lin, -50, 50, 7, Cents, "A few cents gives a slow beating." },
    { "voc2_level", "Vocoder oscillator 2 level", "Level 2", Lin, 0, 100, 70, Pct, "How loud it is next to the first." },
    // ---- clean: every tool off until you switch it on
    { "cl_clip_on",  "Clipping repair on", "Clipping",   Flag, 0, 1, 0, Plain, "Redraws peaks that were cut off by recording too hot." },
    { "cl_click_on", "Mouth clicks on",    "Clicks",     Flag, 0, 1, 0, Plain, "Finds the small ticks and smacks between words, and most of those underneath them." },
    { "cl_click",    "Mouth clicks",       "Sensitivity",Lin, 0, 100, 50, Pct, "Higher finds smaller clicks. Too high can soften t and k." },
    { "cl_hum_on",   "Hum on",             "Hum",        Flag, 0, 1, 0, Plain, "Removes the buzz of mains power and its overtones." },
    { "cl_hum",      "Hum pitch",          "Mains",      Pick, 0, 1, 1, Plain, "60 Hz in North America, 50 Hz in Europe.", "50 Hz|60 Hz" },
    { "cl_hum_d",    "Hum depth",          "Depth",      Lin, 0, 100, 100, Pct, "How much of it goes." },
    { "cl_pop_on",   "Pops on",            "Pops",       Flag, 0, 1, 0, Plain, "Catches the thump of p and b hitting the microphone." },
    { "cl_pop",      "Pops",               "Sensitivity",Lin, 0, 100, 60, Pct, "Higher catches gentler thumps." },
    { "cl_ai_on",    "Changing noise on",  "Any noise",  Flag, 0, 1, 0, Plain, "Keeps the voice and pushes everything else down: traffic, fans, keyboards. Best on speech. In heavy noise quiet consonants can lose some top." },
    { "cl_ai",       "Changing noise",     "Amount",     Lin, 0, 100, 80, Pct, "How much of the other sound goes." },
    { "cl_np_on",    "Steady noise on",    "Hiss",       Flag, 0, 1, 0, Plain, "Any steady sound: hiss, fans, air conditioning. Works alone, better after Learn noise." },
    { "cl_np",       "Steady noise",       "Reduce",     Lin, 0, 30, 12, Down, "How far the noise goes down. 6 to 12 usually sounds natural." },
    { "cl_rm_on",    "Room echo on",       "Room echo",  Flag, 0, 1, 0, Plain, "Dries up a reflective room." },
    { "cl_rm",       "Room echo",          "Amount",     Lin, 0, 100, 50, Pct, "How much of the echo goes." },
    { "cl_rm_len",   "Room echo length",   "Room rings", Log, 0.15f, 2, 0.5f, Secs, "About how long the room rings. Longer reaches further." },
    { "cl_br_on",    "Breaths on",         "Breaths",    Flag, 0, 1, 0, Plain, "Turns breaths down and leaves words alone." },
    { "cl_br",       "Breaths",            "Turn down",  Lin, 0, 40, 12, Down, "How far breaths go down. A little breath sounds human." },
    { "cl_es_on",    "Sharp S on",         "Sharp S",    Flag, 0, 1, 0, Plain, "Softens s and sh only while they last." },
    { "cl_es",       "Sharp S",            "At most",    Lin, 0, 18, 6, Down, "The most it turns them down." },
    { "cl_es_hz",    "Sharp S from",       "From",       Log, 2500, 10000, 5500, Hertz, "Where the sharpness starts. Deep voices often sit lower." },
    { "cl_es_thr",   "Sharp S trigger",    "Trigger",    Lin, -30, 0, -14, Db, "How much of the sound must be s before it acts. Lower acts sooner." },
    { "cl_gt_on",    "Gate on",            "Gate",       Flag, 0, 1, 0, Plain, "Turns the gaps between words down." },
    { "cl_gt_thr",   "Gate threshold",     "Opens at",   Lin, -80, 0, -45, Db, "Level that opens it. Drag the line on the picture too." },
    { "cl_gt_rng",   "Gate range",         "Turn down",  Lin, 0, 60, 10, Down, "How far the gaps go down. 10 sounds natural, 60 is silence." },
    { "cl_gt_hold",  "Gate hold",          "Hold",       Log, 5, 1000, 120, Msec, "Stays open this long after a word." },
    { "cl_gt_rel",   "Gate release",       "Release",    Log, 5, 2000, 180, Msec, "How slowly it closes." },
    { "cl_rd_on",    "Level rider on",     "Level rider",Flag, 0, 1, 0, Plain, "A hand on the fader: brings quiet and loud lines together." },
    { "cl_rd_to",    "Level rider aim",    "Aim for",    Lin, -40, -6, -20, Db, "Level it steers towards." },
    { "cl_rd_rng",   "Level rider range",  "At most",    Lin, 0, 18, 6, Down, "The most it moves the fader, up or down." },
    { "cl_rd_spd",   "Level rider speed",  "Speed",      Log, 0.2f, 10, 1.5f, Secs, "Short follows words, long follows whole lines." },
    // ---- tone, more tools
    { "bass_on",     "Close bass on",      "Close bass", Flag, 0, 1, 0, Plain, "Holds back the bass that swells when you lean into the microphone." },
    { "bass_most",   "Close bass limit",   "At most",    Lin, 0, 18, 9, Down, "The most it takes away." },
    { "bass_hz",     "Close bass below",   "Below",      Log, 80, 400, 180, Hertz, "Where the bass starts." },
    { "bass_let",    "Close bass allowed", "Allow",      Lin, -12, 18, 3, Db, "How strong the lows may be next to the rest of the voice. Higher acts less." },
    { "dens_on",     "Density on",         "Density",    Flag, 0, 1, 0, Plain, "Parallel compression on one knob: quiet detail comes up, loud words stay." },
    { "dens",        "Density",            "Density",    Lin, 0, 100, 40, Pct, "How far the quiet detail comes up. 12 dB at most. It lifts room noise too." },
    { "dens_from",   "Density below",      "Below",      Lin, -60, -12, -38, Db, "Sounds quieter than this get the full lift." },
    { "mb_on",       "Three bands on",     "Three bands",Flag, 0, 1, 0, Plain, "A compressor each for lows, middle and highs." },
    { "mb_t1",       "Lows threshold",     "Lows",       Lin, -60, 0, -28, Db, "Level where the lows are held." },
    { "mb_t2",       "Middle threshold",   "Middle",     Lin, -60, 0, -28, Db, "Level where the middle is held." },
    { "mb_t3",       "Highs threshold",    "Highs",      Lin, -60, 0, -34, Db, "Level where the highs are held." },
    { "mb_ratio",    "Three bands ratio",  "Ratio",      Log, 1, 10, 2.5f, RatioTo, "How firmly." },
    { "mb_speed",    "Three bands speed",  "Slowness",   Log, 0.25f, 4, 1, Two, "Under 1 grabs faster, over 1 moves slower." },
    { "mb_lo",       "Three bands low split", "Low split", Log, 80, 800, 200, Hertz, "Where lows end." },
    { "mb_hi",       "Three bands high split", "High split", Log, 1200, 10000, 3500, Hertz, "Where highs begin." },
    { "mb_up",       "Three bands make-up","Make-up",    Lin, -6, 18, 0, Db, "Level afterwards." },
    { "exc_on",      "Exciter on",         "Exciter",    Flag, 0, 1, 0, Plain, "Makes new overtones for a dull voice. An EQ can only lift what is there." },
    { "exc",         "Exciter amount",     "Amount",     Lin, 0, 100, 30, Pct, "How much is added." },
    { "exc_hz",      "Exciter from",       "From",       Log, 1500, 10000, 3500, Hertz, "Only sound above this makes overtones." },
    { "exc_col",     "Exciter colour",     "Colour",     Lin, 0, 100, 40, Pct, "Left is crisp and edgy, right is smooth." },
    // ---- finish
    { "lim_push",  "Limiter push",      "Push",       Lin, 0, 24, 0, Db, "Drives the voice into the limiter. Louder, but squeeze too hard and it flattens." },
    { "lim_ceil",  "Limiter ceiling",   "Ceiling",    Lin, -6, 0, -1, DbTp, "Nothing passes this level. -1 is safe for podcasts and streaming, -3.5 for audiobooks." },
    { "lim_rel",   "Limiter release",   "Release",    Log, 10, 1000, 80, Msec, "How fast the limiter recovers. It slows itself down when working hard." },
    { "target",    "Loudness target",   "Target",     Lin, -24, -5, -16, Lufs, "Loudness you are aiming for. Also the line on the graph." },
    { "deliver",   "Delivering to",     "Deliver to", Pick, 0, 4, 0, Plain, "Sets the target and ceiling, and what the check looks for.", "Podcast|Streaming|Audiobook|Broadcast US|Broadcast EU" },
    };
    return list;
}
inline const Spec* specFor (const std::string& id) { for (auto& s : specs()) if (id == s.id) return &s; return nullptr; }
}
