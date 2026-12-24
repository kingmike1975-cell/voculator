#pragma once
// Plain level readings audiobook publishers ask for: whole-file RMS, highest sample and noise floor. No JUCE.
#include "Blocks.h"

namespace voculator
{
class Delivery
{
public:
    void prepare (double sampleRate) { fs = sampleRate; hop = (int) (0.5 * fs); reset(); }
    void reset() { all = win = 0; count = 0; n = 0; rms = floor = peak = -120; top = 0; quiet = 1; }
    void process (double l, double r)
    {
        const double m = 0.5 * (l + r); win += m * m; top = std::max ({ top, std::abs (l), std::abs (r) }); if (++n < hop) return;
        const double p = win / n; win = 0; n = 0; peak = toDb (top); if (p < 1e-11) return;          // digital silence is not room tone
        all += p; ++count; rms = 10 * std::log10 (all / (double) count); quiet = std::min (quiet, p); floor = 10 * std::log10 (quiet);
    }
    double rms = -120, floor = -120, peak = -120;               // dB
private:
    double fs = 48000, all = 0, win = 0, top = 0, quiet = 1; long long count = 0; int n = 0, hop = 24000;
};

struct Target { const char* name; float lufs, ceiling; const char* note; };
inline const Target& deliveryTarget (int i)
{
    static const Target t[] { { "Podcast", -16, -1, "-16 LUFS, give or take 1, peaks under -1 dB." }, { "Streaming", -14, -1, "-14 LUFS, peaks under -1 dB." }, { "Audiobook", -20, -3.5f, "RMS -23 to -18 dB, peaks under -3 dB, noise floor under -60 dB." }, { "Broadcast US", -24, -2, "-24 LUFS, peaks under -2 dB." }, { "Broadcast EU", -23, -1, "-23 LUFS, peaks under -1 dB." } };
    return t[std::clamp (i, 0, 4)];
}
}
