#pragma once
// "Ask", for a voice: ten seconds of someone speaking, measured, with a gentle setting for each thing found.
// Plain C++ so it can be tested alone. It never judges how bright a microphone is: a C414 or any other that is not bright is not a fault.
#include "Clean.h"
#include "Dsp.h"
#include <memory>
#include <string>
#include <utility>

namespace voculator
{
struct VoiceReadings
{
    double voice = -200, floor = -200, worst = -200, wander = 0;          // level of the words, of the quiet between them (above 400 Hz), and how much that quiet moves, dB
    double hum = -200, humHz = 0;                           // strongest mains tone against the voice, dB
    int pops = 0, clicks = 0; double ess = -200, essHz = 6000;       // s sounds against the words, dB, and where they sit
    double echo = 0; int ends = 0;                          // seconds to fade by 60 dB, from the word ends that could be measured
    double mud = 0, mudHz = 300, harsh = 0, harshHz = 3000; // how far the area stands above both of its neighbours, dB
    double peak = -200, uneven = 0; bool flat = false;      // highest peak, spread between quiet and loud lines, peaks cut off
    bool quietFound = false;                                // there were pauses to listen to
};
struct Advice
{
    std::string name, why, does;                            // what it is, in a plain sentence, and what pressing apply would do
    std::vector<std::pair<const char*, float>> set;         // controls and their values
    Band fix; bool useBand = false;                         // or a band on the Tone page
    double weight = 0;
};

class VoiceCheck
{
public:
    static constexpr double seconds = 10;
    static VoiceReadings measure (const std::vector<double>& in, double fs)
    {
        VoiceReadings r; const auto N = (int64_t) in.size(); if (N < (int64_t) fs * 2) return r; std::vector<double> x (in); { Svf dc; dc.set (20, 0.7, fs); for (auto& v : x) v = dc.high (v); }
        // Levels every 10 ms: whole, above 400 Hz, above 4.5 kHz
        const int hop = (int) (0.01 * fs); const auto M = (size_t) (N / hop); std::vector<double> all (M), mids (M), tops (M), high (x.size()); { Svf a, b, c, d; a.set (400, 0.7, fs); b.set (4500, 0.54, fs); c = b; c.set (4500, 1.3, fs); d.set (90, 0.7, fs); for (size_t k = 0; k < M; ++k) { double e = 0, m = 0, t = 0; for (int i = 0; i < hop; ++i) { const size_t j = k * (size_t) hop + (size_t) i; const double v = d.high (x[j]), u = a.high (x[j]), w = c.high (b.high (x[j])); high[j] = u; e += v * v; m += u * u; t += w * w; } all[k] = dB (e / hop); mids[k] = dB (m / hop); tops[k] = dB (t / hop); } }
        for (double v : in) r.peak = std::max (r.peak, 20 * std::log10 (std::abs (v) + 1e-12)); const double loud = rank (all, 0.95); std::vector<double> words; for (double v : all) if (v > loud - 20) words.push_back (v); r.voice = power (words); double midVoice; { std::vector<double> w; for (size_t k = 0; k < M; ++k) if (all[k] > loud - 20) w.push_back (mids[k]); midVoice = power (w); }
        // The quiet between words: the lowest 80 ms stretches
        std::vector<double> slow (M); for (size_t k = 0; k < M; ++k) { double s = 0; int n = 0; for (size_t j = k > 4 ? k - 4 : 0; j < std::min (M, k + 4); ++j) { s += std::pow (10.0, mids[j] / 10); ++n; } slow[k] = dB (s / n); }
        const double low = rank (slow, 0.03); r.quietFound = low < midVoice - 12; r.floor = r.voice + low - midVoice; { std::vector<double> each; double least = 999; int run = 0; for (size_t k = 0; k <= M; ++k) if (k < M && slow[k] < midVoice - 14) { ++run; least = std::min (least, slow[k]); } else { if (run > 15) each.push_back (least); run = 0; least = 999; } if (each.size() > 2) { const double a = rank (each, 0.1), b = rank (each, 0.9); r.wander = b - a; r.worst = r.voice + b - midVoice; } }
        hum (x, fs, r); echo (mids, midVoice, r); sharp (all, tops, loud, x, fs, hop, r); shape (x, fs, r); lines (all, loud, r);
        // Pops and clicks: counted by the tools that would remove them
        { auto t = std::make_unique<PopFix>(); t->prepare (fs); bool in_ = false; double l[1], q[1]; for (double v : x) { l[0] = q[0] = v; t->process (l, q, 1, 0.5); if (! in_ && t->down < 0.4) { ++r.pops; in_ = true; } if (t->down > 0.9) in_ = false; } }
        { auto t = std::make_unique<ClickFix>(); t->prepare (fs); double l[chunk], q[chunk]; for (int64_t i = 0; i < N; i += chunk) { for (int j = 0; j < chunk; ++j) l[j] = q[j] = i + j < N ? x[(size_t) (i + j)] : 0; t->process (l, q, chunk, 0.5); } r.clicks = t->fixed; }
        // Peaks cut off: several samples in a row at the very top, again and again
        { double top = 0; for (double v : in) top = std::max (top, std::abs (v)); int run = 0, cut = 0; for (double v : in) { if (std::abs (v) > top * 0.997) { if (++run == 3) ++cut; } else run = 0; } r.flat = cut >= 4 && top > 0.05; }
        return r;
    }
    // What to do about it. Limits were set by measuring clean speech and the same speech with each fault added (Tests/voice_check_test.cpp).
    static std::vector<Advice> advise (const VoiceReadings& r)
    {
        std::vector<Advice> out; auto n = [] (double v) { return std::to_string ((int) std::lround (v)); }; auto add = [&] (const char* name, std::string why, std::string does, std::vector<std::pair<const char*, float>> set, double weight) { out.push_back ({ name, std::move (why), std::move (does), std::move (set), {}, false, weight }); };
        auto band = [&] (const char* name, std::string why, double hz, double gain, double q, bool moving, double weight) { Advice a { name, std::move (why), "Tone: " + n (hz) + " Hz, " + n (gain) + " dB" + (moving ? ", only when it sticks out" : ""), {}, {}, true, weight }; a.fix.used = true; a.fix.freq = (float) hz; a.fix.gain = (float) gain; a.fix.q = (float) q; a.fix.dynamic = moving; if (moving) a.fix.trigger = -14; out.push_back (a); };
        if (r.voice < -100) return out; const double noise = r.floor - r.voice; const bool room = r.echo > 0.27;
        if (r.flat) add ("Cut-off peaks", "The loudest peaks were cut flat while recording. Turn the preamp down next time.", "Clean: Clipping", { { "clean_on", 1.0f }, { "cl_clip_on", 1.0f } }, 9);
        else if (r.peak > -1) add ("Too loud", "Your peaks come within 1 dB of the top. Turn the preamp down a little next time.", "Tone: EQ output -4 dB", { { "eq_on", 1.0f }, { "output", -4.0f } }, 5);
        else if (const double lift = std::min (-22 - r.voice, -3 - r.peak); r.voice < -32 && lift >= 2) add ("Quiet", "Your voice sits at " + n (r.voice) + " dB, lower than it needs to be.", "Tone: EQ output +" + n (std::min (lift, 12.0)) + " dB", { { "eq_on", 1.0f }, { "output", (float) std::round (std::min (lift, 12.0)) } }, 4);
        if (r.hum > -60) add ("Hum", "A steady " + n (r.humHz) + " Hz buzz from mains power runs under everything.", "Clean: Hum, " + n (r.humHz) + " Hz", { { "clean_on", 1.0f }, { "cl_hum_on", 1.0f }, { "cl_hum", r.humHz < 55 ? 0.0f : 1.0f }, { "cl_hum_d", 100.0f } }, 8);
        if (const bool moves = r.wander > 6 && r.uneven < 8; (moves ? r.worst - r.voice : noise) > -45 && ! room && r.quietFound)
        {
            if (moves) add ("Changing noise", "Some pauses are only " + n (r.voice - r.worst) + " dB below your voice, and the sound in them keeps changing.", "Clean: Any noise, 60%", { { "clean_on", 1.0f }, { "cl_ai_on", 1.0f }, { "cl_ai", 60.0f } }, 7);
            else { const double cut = std::round (std::clamp (noise + 52, 6.0, 12.0)); add ("Noise", "A steady noise sits " + n (-noise) + " dB below your voice. You hear it in the pauses.", "Clean: Hiss, " + n (cut) + " dB", { { "clean_on", 1.0f }, { "cl_np_on", 1.0f }, { "cl_np", (float) cut } }, 7); }
        }
        if (room) add ("Room echo", std::string ("The room rings on after your words.") + (noise > -45 ? " It fills the pauses, so listen again afterwards: I cannot judge the noise under it." : ""), "Clean: Room echo, 40%", { { "clean_on", 1.0f }, { "cl_rm_on", 1.0f }, { "cl_rm", 40.0f }, { "cl_rm_len", (float) (std::round (std::clamp ((r.echo - 0.2) * 4, 0.3, 1.0) * 10) / 10) } }, 6);
        if (r.pops >= 2) add ("Pops", "I heard " + n (r.pops) + " thumps of air hitting the microphone, like p and b.", "Clean: Pops, 50%", { { "clean_on", 1.0f }, { "cl_pop_on", 1.0f }, { "cl_pop", 50.0f } }, 6);
        if (r.clicks >= 4) add ("Mouth clicks", "I heard " + n (r.clicks) + " small ticks or smacks.", "Clean: Clicks, 50%", { { "clean_on", 1.0f }, { "cl_click_on", 1.0f }, { "cl_click", 50.0f } }, 5);
        if (r.ess > -4) { const double from = std::round (std::clamp (r.essHz * 0.65, 3500.0, 7000.0) / 100) * 100; add ("Sharp S", "Your s sounds are nearly as strong as your words.", "Clean: Sharp S, 4 dB from " + n (from) + " Hz", { { "clean_on", 1.0f }, { "cl_es_on", 1.0f }, { "cl_es", 4.0f }, { "cl_es_hz", (float) from }, { "cl_es_thr", -14.0f } }, 5); }
        if (r.mud > 12) band ("Mud", "The low mids are thick and cover detail.", std::round (std::min (r.mudHz, 380.0) / 10) * 10, -3, 1, false, 4);
        if (r.harsh > 4.5) band ("Harsh", "One area in the upper mids stands out and can tire the ear.", std::round (r.harshHz / 100) * 100, -3, 1.4, true, 4);
        if (r.uneven > 8) add ("Uneven level", "Some lines are about " + n (r.uneven) + " dB louder than others.", "Clean: Level rider, 4 dB", { { "clean_on", 1.0f }, { "cl_rd_on", 1.0f }, { "cl_rd_to", (float) std::round (std::clamp (r.voice, -40.0, -6.0)) }, { "cl_rd_rng", 4.0f } }, 3);
        std::stable_sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.weight > b.weight; }); return out;
    }
private:
    static double dB (double p) { return 10 * std::log10 (p + 1e-20); }
    static double rank (std::vector<double> v, double p) { if (v.empty()) return -200; const auto k = (size_t) (p * (double) (v.size() - 1)); std::nth_element (v.begin(), v.begin() + (int64_t) k, v.end()); return v[k]; }
    static double power (const std::vector<double>& v) { double s = 0; for (double q : v) s += std::pow (10.0, q / 10); return dB (s / std::max<size_t> (1, v.size())); }
    // Mains hum: tones at 50 or 60 Hz and overtones that are there in the quiet moments too, clear of what lies beside them
    static void hum (const std::vector<double>& x, double fs, VoiceReadings& r)
    {
        const auto n = (int64_t) (0.25 * fs), N = (int64_t) x.size();
        auto tone = [&] (double f) { std::vector<double> each; const double w = 2 * pi * f / fs, cr = std::cos (w), ci = std::sin (w); for (int64_t a = 0; a + n <= N; a += n / 2) { double re = 0, im = 0, c = 1, d = 0; for (int64_t i = 0; i < n; ++i) { const double v = x[(size_t) (a + i)] * (0.5 - 0.5 * std::cos (2 * pi * (double) i / (double) n)); re += v * c; im += v * d; const double t = c * cr - d * ci; d = c * ci + d * cr; c = t; } each.push_back (dB ((re * re + im * im) * 8 / ((double) n * (double) n))); } return rank (each, 0.05); };        // a hum is there in every quarter second, a voice is not
        for (double f : { 50.0, 60.0 }) { int clear = 0; double top = -200; for (int h : { 1, 2, 3, 5 }) { const double t = tone (f * h), side = std::max (tone (f * h - 13), tone (f * h + 13)); if (t > side + 8) { ++clear; top = std::max (top, t); } } if (clear >= 2 && top - r.voice > r.hum) { r.hum = top - r.voice; r.humHz = f; } }
    }
    // Room echo: nothing can fall faster than the room lets it, so the steepest falls anywhere tell how long the room rings
    static void echo (const std::vector<double>& m, double voice, VoiceReadings& r)
    {
        const double bottom = r.floor - r.voice + voice + 5; std::vector<double> times; constexpr int n = 8;
        for (size_t k = 0; k + n <= m.size(); ++k) { double sx = 0, sy = 0, sxx = 0, sxy = 0; bool in = m[k] > voice - 25 && m[k + n - 1] > bottom; for (int i = 0; i < n && in; ++i) { const double v = m[k + (size_t) i]; sx += i; sy += v; sxx += i * i; sxy += i * v; } if (! in) continue; const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx); if (slope < -0.4) times.push_back (0.6 / -slope); }
        r.ends = (int) times.size(); r.echo = times.size() < 20 ? 0 : rank (times, 0.1);
    }
    // s and sh: moments when most of the sound is above 4.5 kHz
    static void sharp (const std::vector<double>& all, const std::vector<double>& tops, double loud, const std::vector<double>& x, double fs, int hop, VoiceReadings& r)
    {
        std::vector<double> s; std::vector<size_t> at; for (size_t k = 0; k < all.size(); ++k) if (tops[k] > all[k] - 3 && tops[k] > loud - 35) { s.push_back (tops[k]); at.push_back (k); } if (s.size() < 8) return; const double strong = rank (s, 0.8); r.ess = strong - r.voice;
        double best = -200; for (double f = 3500; f < std::min (11000.0, fs * 0.4); f *= 1.12) { Svf b; b.set (f, 3, fs); double e = 0; for (size_t k : at) { b.clear(); for (int i = 0; i < hop; ++i) { const double v = b.band (x[k * (size_t) hop + (size_t) i]); e += v * v; } } if (dB (e) > best) { best = dB (e); r.essHz = f; } }
    }
    // Mud and harshness: the average of the whole, an area against the areas on both sides of it
    static void shape (const std::vector<double>& x, double fs, VoiceReadings& r)
    {
        constexpr int n = 4096; Fourier fft; fft.prepare (n); std::vector<double> re (n), im (n), p (n / 2, 0.0); for (size_t a = 0; a + n <= x.size(); a += n / 2) { for (int i = 0; i < n; ++i) { re[(size_t) i] = x[a + (size_t) i] * (0.5 - 0.5 * std::cos (2 * pi * i / n)); im[(size_t) i] = 0; } fft.run (re.data(), im.data()); for (int i = 0; i < n / 2; ++i) p[(size_t) i] += re[(size_t) i] * re[(size_t) i] + im[(size_t) i] * im[(size_t) i]; }
        auto area = [&] (double lo, double hi) { double s = 0; for (int i = 1; i < n / 2; ++i) { const double f = i * fs / n, w = std::clamp (std::min (f + fs / n / 2, hi) - std::max (f - fs / n / 2, lo), 0.0, fs / n); s += p[(size_t) i] * w; } return dB (s / std::log2 (hi / lo)); };
        auto top = [&] (double lo, double hi, double& where) { double best = -999; for (double f = lo; f <= hi; f *= 1.06) if (const double v = area (f / 1.2, f * 1.2); v > best) { best = v; where = f; } return best; };
        r.mud = top (220, 420, r.mudHz) - area (600, 1300); r.harsh = -99;
        for (double f = 2200; f <= 4600; f *= 1.06) if (const double d = area (f / 1.2, f * 1.2) - std::max (area (f / 2.16, f / 1.44), area (f * 1.44, f * 2.16)); d > r.harsh) { r.harsh = d; r.harshHz = f; }        // above BOTH sides, so a dark or a bright microphone does not count
    }
    // Lines: the level of each second and a half of talk
    static void lines (const std::vector<double>& all, double loud, VoiceReadings& r)
    {
        std::vector<double> v; for (size_t a = 0; a + 150 <= all.size(); a += 50) { std::vector<double> w; for (size_t k = a; k < a + 150; ++k) if (all[k] > loud - 30) w.push_back (all[k]); if (w.size() > 60) v.push_back (power (w)); } if (v.size() > 3) r.uneven = rank (v, 0.9) - rank (v, 0.1);
    }
};
}
