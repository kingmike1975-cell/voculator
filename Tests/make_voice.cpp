// Writes speech_<rate>.wav into the current folder: made-up speech, for tests on machines without a recording.
// The full tests on a Mac use the system's own voices instead, see run_tests.sh.
#include "singer.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace voculator;

int main (int argc, char** argv)
{
    const double fs = argc > 1 ? std::atof (argv[1]) : 48000, seconds = 9; Singer s (fs); s.breath = 0.004; Noise pick; const double vowels[][3] { { 600, 1040, 2400 }, { 320, 2100, 2800 }, { 480, 1750, 2500 }, { 420, 850, 2300 }, { 660, 1500, 2450 } };
    // Words of two or three syllables, some starting with an s, a longer pause after every third word
    struct Piece { double from, to, hz; int vowel; }; std::vector<Piece> pieces; double t = 0.25; int word = 0;
    while (t < seconds - 0.9) { const double base = 118 - 14 * std::fmod (t, 2.4) / 2.4; if (word % 3 == 1) { pieces.push_back ({ t, t + 0.08, 0, 0 }); t += 0.085; } for (int k = 0; k < 2 + word % 2; ++k) { const double len = 0.13 + 0.07 * pick.uni(); pieces.push_back ({ t, t + len, base + 8 * pick.bi(), (word * 2 + k * 3) % 5 }); t += len + 0.015; } t += ++word % 3 == 0 ? 0.65 : 0.1; }
    std::vector<double> x ((size_t) (seconds * fs)); double g = 0, f = 110, v[3] { 600, 1040, 2400 }; size_t at = 0; const double slow = 1 - std::exp (-1 / (0.02 * fs)), quick = 1 - std::exp (-1 / (0.02 * fs));
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double now = (double) i / fs; while (at < pieces.size() && now >= pieces[at].to) ++at; const bool on = at < pieces.size() && now >= pieces[at].from, hiss = on && pieces[at].hz <= 0;
        if (on && ! hiss) { f += (pieces[at].hz - f) * slow; for (int k = 0; k < 3; ++k) v[k] += (vowels[pieces[at].vowel][k] - v[k]) * slow; s.vowel (v[0], v[1], v[2]); } g += ((on ? 1.0 : 0.0) - g) * quick; x[i] = g * (hiss ? 0.15 : 1) * s.run (hiss ? 0 : f);
    }
    double peak = 1e-9; for (double q : x) peak = std::max (peak, std::abs (q)); std::vector<int16_t> out; for (double q : x) out.push_back ((int16_t) std::lround (q / peak * 0.5 * 32767));
    const std::string name = "speech_" + std::to_string ((int) fs) + ".wav"; FILE* file = std::fopen (name.c_str(), "wb"); if (file == nullptr) { printf ("cannot write %s\n", name.c_str()); return 1; }
    auto put = [&] (uint32_t n, size_t bytes) { std::fwrite (&n, 1, bytes, file); }; const auto bytes = (uint32_t) (out.size() * 2);
    std::fwrite ("RIFF", 1, 4, file); put (36 + bytes, 4); std::fwrite ("WAVEfmt ", 1, 8, file); put (16, 4); put (1, 2); put (1, 2); put ((uint32_t) fs, 4); put ((uint32_t) fs * 2, 4); put (2, 2); put (16, 2); std::fwrite ("data", 1, 4, file); put (bytes, 4); std::fwrite (out.data(), 2, out.size(), file); std::fclose (file); printf ("%s: %.1f s, %d words\n", name.c_str(), seconds, word); return 0;
}
