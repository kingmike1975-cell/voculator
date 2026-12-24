// Runs every starter preset on a synthetic voice at three sample rates and checks the result.
// Build, from the project folder: c++ -std=c++20 -O2 -ISource -isystem ThirdParty Tests/check_presets.cpp -o check_presets
#include "VoicePresets.h"
#include <cstdio>
#include <set>
#include <string>
using namespace voculator;

int main()
{
    int bad = 0; std::set<std::string> names;
    for (double fs : { 44100.0, 48000.0, 96000.0 })
        for (auto& p : voicePresets())
        {
            if (fs == 44100.0 && ! names.insert (p.name).second) { ++bad; printf ("FAIL duplicate name: %s\n", p.name); }
            std::array<BandRunner, numBands> eq; Compressor comp; Glue glue; Limiter lim;
            for (size_t i = 0; i < p.bands.size(); ++i) { eq[i].set (p.bands[i], 1); eq[i].prepare (fs); }
            comp.prepare (fs); glue.prepare (fs); lim.prepare (fs);
            auto cs = p.comp; cs.threshold += -20;                       // the test voice sits near -20 dB
            double ph = 0, ein = 0, eout = 0, peak = 0; unsigned rnd = 1; bool finite = true; const int n = (int) (fs * 2);
            for (int at = 0; at < n; at += 16)
            {
                double l[16], r[16];
                for (int i = 0; i < 16; ++i)
                {
                    const double t = (at + i) / fs, syl = 0.55 + 0.45 * std::sin (2 * pi * 4 * t); ph += 130 / fs; double v = 0;
                    for (int k = 1; k < 40; ++k) v += std::sin (2 * pi * ph * k) / k;
                    rnd = rnd * 1664525u + 1013904223u; const double hiss = (rnd / 4294967296.0 - 0.5) * (std::sin (2 * pi * 1.5 * t) > 0.8 ? 0.3 : 0.004);
                    l[i] = r[i] = 0.1 * v * syl + hiss; ein += l[i] * l[i];
                }
                for (auto& b : eq) b.process (l, r, 16);
                for (int i = 0; i < 16; ++i)
                {
                    if (p.useComp) comp.process (l[i], r[i], cs);
                    if (p.useGlue) glue.process (l[i], r[i], p.glue);
                    if (p.useLimiter) { l[i] *= toGain (p.push); r[i] *= toGain (p.push); lim.process (l[i], r[i], toGain (p.ceiling), 80); }
                    finite &= std::isfinite (l[i]) && std::isfinite (r[i]); eout += l[i] * l[i]; peak = std::max (peak, std::abs (l[i]));
                }
            }
            const double change = 10 * std::log10 (eout / ein); const bool ok = finite && change > -20 && change < 14 && (! p.useLimiter || toDb (peak) <= p.ceiling + 0.05);
            if (! ok) ++bad;
            if (! ok || fs == 48000.0) printf ("%s %6.0f  %-30s level %+5.1f dB  peak %+5.1f dB\n", ok ? "ok  " : "FAIL", fs, p.name, change, toDb (peak));
        }
    printf ("%d presets, %d problems\n", (int) voicePresets().size(), bad); return bad;
}
