// Measures the delay, CPU cost and pitch/formant behaviour of Signalsmith Stretch on a synthetic vowel.
// Build: c++ -std=c++17 -O3 -I <signalsmith-stretch> -I <signalsmith linear>/include pitch_probe.cpp -o pitch_probe
#include "signalsmith-stretch.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
static constexpr double pi = 3.14159265358979323846;
static constexpr float fs = 48000;

// A 120 Hz buzz with one resonance at 1000 Hz: a voice with a single, easy to measure formant.
static std::vector<float> vowel (int n, double f0, double formant)
{
    std::vector<float> x ((size_t) n);
    for (int k = 1; k * f0 < 8000; ++k)
    {
        const double f = k * f0, d = (f - formant) / 150.0, a = 0.02 + 1.0 / (1 + d * d);
        for (int i = 0; i < n; ++i) x[(size_t) i] += (float) (0.05 * a * std::sin (2 * pi * f * i / fs + k * k));
    }
    return x;
}
static double level (const std::vector<float>& x, double f)        // one frequency, Hann window
{
    double re = 0, im = 0; const int from = (int) x.size() / 2, n = 24000;
    for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * i / n), v = w * x[(size_t) (from + i)]; re += v * std::cos (2 * pi * f * i / fs); im += v * std::sin (2 * pi * f * i / fs); }
    return re * re + im * im;
}
static void measure (const std::vector<float>& x, double& pitch, double& formant)
{
    double best = 0; const size_t from = x.size() / 2;              // pitch: strongest repeat between 60 and 400 Hz
    for (int lag = (int) (fs / 400); lag <= (int) (fs / 60); ++lag) { double s = 0; for (size_t i = 0; i < 12000; ++i) s += x[from + i] * x[from + i - (size_t) lag]; if (s > best * 1.02) { best = s; pitch = fs / lag; } }
    double sum = 0; formant = 0;                                    // formant: centre of energy, 400 Hz to 3 kHz
    for (double f = 400; f < 3000; f += 5) { const double e = level (x, f); sum += e; formant += e * f; } formant /= sum;
}
int main (int argc, char** argv)
{
    const float base = argc > 1 ? (float) std::atof (argv[1]) : 120;   // 0 lets the library find the pitch itself
    const auto in = vowel ((int) fs * 3, 120, 1000);
    struct Setup { const char* name; int block, interval; bool split; }; // block 0 = the library's own preset
    const Setup setups[] { { "default", 0, 0, false }, { "default, split work", 0, 0, true }, { "short 60 ms", 2880, 720, false }, { "short 40 ms", 1920, 480, false }, { "tiny 25 ms", 1200, 300, false } };
    struct Shift { float pitch, formant; bool hold; }; const Shift shifts[] { { 0, 0, false }, { -5, 0, true }, { 0, -5, true }, { 7, 0, true }, { 7, 0, false } };
    for (auto& s : setups)
        for (auto& h : shifts)
        {
            signalsmith::stretch::SignalsmithStretch<float> st;
            if (s.block == 0) st.presetDefault (1, fs, s.split); else st.configure (1, s.block, s.interval, s.split);
            st.setTransposeSemitones (h.pitch, 8000 / fs); st.setFormantSemitones (h.formant, h.hold); st.setFormantBase (base / fs);
            std::vector<float> out (in.size()); const int b = 256; double worst = 0, all = 0;
            for (size_t i = 0; i + b <= in.size(); i += b)
            {
                const float* a[] { in.data() + i }; float* o[] { out.data() + i }; const auto t = std::chrono::steady_clock::now();
                st.process (a, b, o, b); const double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t).count(); worst = std::max (worst, ms); all += ms;
            }
            double p = 0, f = 0; measure (out, p, f);
            printf ("%-20s pitch %+.0f formant %+.0f hold %d | delay %5.1f ms | pitch %6.1f Hz | formant %6.0f Hz | CPU %4.1f%%, worst block %.2f of 5.33 ms\n", s.name, h.pitch, h.formant, h.hold, (st.inputLatency() + st.outputLatency()) * 1000 / fs, p, f, all / (in.size() / fs * 1000) * 100, worst);
        }
}
