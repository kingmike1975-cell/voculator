// "Ask", for a voice: clean speech must get "nothing needed", and each fault added on purpose must be named. No JUCE.
// Build like clean_test. Run: voice_check_test rate speech.wav [more.wav ...]
#include "../Source/VoiceCheck.h"
#include "measure.h"
#include <map>
using V = std::vector<double>;
static V read (const char* f) { FILE* h = fopen (f, "rb"); V s; if (h == nullptr) return s; std::vector<char> b (32000000); const size_t got = fread (b.data(), 1, b.size(), h); fclose (h); size_t p = 12; while (p + 8 < got && std::memcmp (&b[p], "data", 4) != 0) { uint32_t k; std::memcpy (&k, &b[p + 4], 4); p += 8 + k; } for (p += 8; p + 4 <= got; p += 4) { float v; std::memcpy (&v, &b[p], 4); s.push_back (v); } return s; }
static V echoed (const V& s, double fs, double T, double much) { Noise n; const int L = (int) (T * fs * 0.8); V ir ((size_t) L); double e = 0; for (int i = 0; i < L; ++i) { ir[(size_t) i] = n.bi() * std::pow (10, -3.0 * i / (T * fs)); e += ir[(size_t) i] * ir[(size_t) i]; } int N = 1 << 18; while (N < (int) s.size() + L) N *= 2; Fourier F; F.prepare (N); const auto z = (size_t) N; V a (z), b (z), c (z), d (z); for (size_t i = 0; i < s.size(); ++i) a[i] = s[i]; for (size_t i = 0; i < ir.size(); ++i) c[i] = ir[i] * much / std::sqrt (e); F.run (a.data(), b.data()); F.run (c.data(), d.data()); for (size_t i = 0; i < z; ++i) { const double p = a[i] * c[i] - b[i] * d[i], q = a[i] * d[i] + b[i] * c[i]; a[i] = p; b[i] = -q; } F.run (a.data(), b.data()); V x = s; for (size_t i = 0; i < x.size(); ++i) x[i] += a[i] / N; return x; }
int main (int argc, char** argv)
{
    const double fs = atof (argv[1]); std::map<std::string, std::pair<int, int>> hits; int extra = 0;
    for (int f = 2; f < argc; ++f)
    {
        V s = read (argv[f]); const V once = s; while ((double) s.size() < VoiceCheck::seconds * fs) s.insert (s.end(), once.begin(), once.end()); s.resize ((size_t) (VoiceCheck::seconds * fs)); const double g = 0.08 / rmsOf (s, fs, 0, 9.9); Noise n; for (auto& v : s) v = v * g + 0.00008 * n.bi(); const std::string who = std::string (argv[f]).substr (std::string (argv[f]).rfind ('/') + 1);
        auto ask = [&] (const V& x) { return VoiceCheck::advise (VoiceCheck::measure (x, fs)); }; auto names = [] (const std::vector<Advice>& a) { std::string t; for (auto& q : a) t += (t.empty() ? "" : ", ") + q.name; return t.empty() ? std::string ("nothing needed") : t; };
        auto clean = [&] (const char* what, const V& x) { const auto a = ask (x); check (a.empty(), who + ", " + what + ": " + names (a), (double) a.size(), 0); };
        auto fault = [&] (const char* want, const char* what, const V& x) { const auto a = ask (x); bool got = false; for (auto& q : a) { if (q.name == want) got = true; else ++extra; } auto& h = hits[std::string (want) + " (" + what + ")"]; h.first += got; ++h.second; printf ("     %-7s %s, %s: %s\n", got ? "found" : "MISSED", who.c_str(), what, names (a).c_str()); };
        auto with = [&] (auto fn) { V x = s; fn (x); return x; };
        const auto t0 = std::clock(); clean ("clean", s); printf ("     takes %.2f s\n", (double) (std::clock() - t0) / CLOCKS_PER_SEC);
        clean ("microphone 8 dB darker above 3 kHz", with ([&] (V& x) { Svf h; h.set (3000, 0.6, fs); for (auto& v : x) v -= 0.6 * h.high (v); })); clean ("microphone 4 dB brighter above 6 kHz", with ([&] (V& x) { Svf h; h.set (6000, 0.6, fs); for (auto& v : x) v += 0.58 * h.high (v); })); clean ("10 dB quieter", with ([&] (V& x) { for (auto& v : x) v *= 0.316; }));
        fault ("Noise", "steady, 30 dB under", with ([&] (V& x) { Noise q; for (auto& v : x) v += 0.004 * q.bi(); }));
        fault ("Changing noise", "comes and goes", with ([&] (V& x) { Noise q; for (size_t i = 0; i < x.size(); ++i) x[i] += 0.006 * std::pow (10.0, -0.8 * (1 + std::sin (2 * pi * (double) i / fs / 2.7))) * q.bi(); }));
        for (double hz : { 50.0, 60.0 }) fault ("Hum", hz < 55 ? "50 Hz" : "60 Hz", with ([&] (V& x) { for (size_t i = 0; i < x.size(); ++i) for (int h = 1; h < 6; ++h) x[i] += 0.002 / h * std::sin (2 * pi * hz * h * (double) i / fs + h); }));
        fault ("Pops", "5 in ten seconds", with ([&] (V& x) { for (double t = 1.1; t < 9; t += 1.7) for (int i = 0; i < (int) (0.06 * fs); ++i) x[(size_t) (t * fs) + (size_t) i] += 0.4 * std::sin (2 * pi * 45 * i / fs) * std::sin (pi * i / (0.06 * fs)); }));
        fault ("Mouth clicks", "15 in ten seconds", with ([&] (V& x) { Noise q; for (double t = 0.37; t < 9.5; t += 0.61) for (int i = 0; i < (int) (0.0015 * fs); ++i) x[(size_t) (t * fs) + (size_t) i] += 0.12 * q.bi() * std::exp (-i / (0.0004 * fs)); }));
        fault ("Sharp S", "8 dB up", with ([&] (V& x) { Svf h; h.set (5500, 0.7, fs); for (auto& v : x) v += 1.5 * h.high (v); }));
        fault ("Room echo", "0.5 s", echoed (s, fs, 0.5, 0.6)); fault ("Room echo", "0.9 s", echoed (s, fs, 0.9, 0.6)); fault ("Mud", "8 dB up at 300 Hz", with ([&] (V& x) { Svf b; b.set (300, 1.4, fs); for (auto& v : x) v += 1.51 * b.band (v); })); fault ("Harsh", "9 dB up at 3.2 kHz", with ([&] (V& x) { Svf b; b.set (3200, 2, fs); for (auto& v : x) v += 1.82 * b.band (v); }));
        fault ("Uneven level", "16 dB swings", with ([&] (V& x) { for (size_t i = 0; i < x.size(); ++i) x[i] *= std::pow (10.0, (std::sin (2 * pi * (double) i / fs / 5) * 8 - 8) / 20); })); fault ("Quiet", "20 dB down", with ([&] (V& x) { for (auto& v : x) v *= 0.1; })); fault ("Cut-off peaks", "8 dB too hot", with ([&] (V& x) { double top = 0; for (double v : x) top = std::max (top, std::abs (v)); for (auto& v : x) v = std::clamp (v * 2.5 / top, -1.0, 1.0); }));
        { V x (s.size()); const auto a = ask (x); check (a.empty() && VoiceCheck::measure (x, fs).voice < -100, who + ", silence: no advice"); }
    }
    int all = 0, got = 0; for (auto& [name, h] : hits) { all += h.second; got += h.first; check (h.first == h.second, "found: " + name + ", of " + std::to_string (h.second) + " voices", h.first, h.second); }
    printf ("     %d of %d faults named; %d other things named beside them in %d recordings with a fault\n%d problems\n", got, all, extra, all, bad);
}
