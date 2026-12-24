// Whisper: how close the vowels stay to the spoken ones, how bright and loud it is, and that it stays steady. No JUCE.
// Build like voice_test. Run: whisper_test rate speech.wav [more.wav ...]
#include "measure.h"
#include <cstring>
using V = std::vector<double>;
static V read (const char* f) { FILE* h = fopen (f, "rb"); V s; if (h == nullptr) return s; std::vector<char> b (32000000); const size_t got = fread (b.data(), 1, b.size(), h); fclose (h); size_t p = 12; while (std::memcmp (&b[p], "data", 4) != 0) { uint32_t k; std::memcpy (&k, &b[p + 4], 4); p += 8 + k; } for (p += 8; p + 4 <= got; p += 4) { float v; std::memcpy (&v, &b[p], 4); s.push_back (v); } return s; }
using M=std::vector<V>;
static M pic(const V&x,double fs,double off){ int n=fs>50000?4096:2048,hop=(int)(.01*fs); Fourier F;F.prepare(n); M o; for(size_t a=0;a+n+off<x.size();a+=hop){ V re(n),im(n); for(int i=0;i<n;++i)re[i]=x[a+(size_t)off+i]*(.5-.5*cos(2*pi*i/n)); F.run(re.data(),im.data()); V p; for(double f=200;f<=5000;f*=1.05){ double s=0,w=0; double sd=std::max(110.0,f*.04); for(int b=1;b<n/2;++b){ double d=(b*fs/n-f)/sd; if(std::abs(d)>3)continue; double g=std::exp(-.5*d*d); s+=g*(re[b]*re[b]+im[b]*im[b]); w+=g;} p.push_back(s/w);} o.push_back(p);} return o; }
// How far the shape of each moment (200 to 5000 Hz, over eight runs of the noise) is from the voice's own, dB, once the steady difference in brightness is taken out
static double shape (const V& s, const std::vector<V>& outs, double fs)
{
    const M A = pic (s, fs, 0); double best = 99, top = 0; for (auto& r : A) { double e = 0; for (double v : r) e += v; top = std::max (top, e); }
    for (int off = 0; off <= 24; off += 4)
    {
        M B; for (auto& o : outs) { const M b = pic (o, fs, off * fs / 1000); if (B.empty()) B = b; else for (size_t i = 0; i < B.size(); ++i) for (size_t j = 0; j < B[i].size(); ++j) B[i][j] += b[i][j]; } double total = 0; int count = 0, n = 0; V tilt (A[0].size());
        for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < std::min (A.size(), B.size()); ++i) { double e = 0; for (double v : A[i]) e += v; if (e < top * 0.003) continue; V d; double m = 0; for (size_t j = 0; j < A[i].size(); ++j) { d.push_back (10 * std::log10 (B[i][j] / (double) outs.size() + 1e-15) - 10 * std::log10 (A[i][j] + 1e-15)); m += d.back(); } m /= (double) d.size(); if (pass == 0) { for (size_t j = 0; j < d.size(); ++j) tilt[j] += d[j] - m; ++n; } else { double v = 0; for (size_t j = 0; j < d.size(); ++j) v += std::pow (d[j] - m - tilt[j] / n, 2); total += std::sqrt (v / (double) d.size()); ++count; } } best = std::min (best, total / count);
    }
    return best;
}
int main (int argc, char** argv)
{
    const double fs = atof (argv[1]); for (int f = 2; f < argc; ++f)
    {
        V s = read (argv[f]); const double g = 0.08 / rmsOf (s, fs, 0, (double) s.size() / fs - 0.01); for (auto& v : s) v *= g; s.resize (s.size() + (size_t) (fs / 2)); const std::string who = std::string (argv[f]).substr (std::string (argv[f]).rfind ('/') + 1) + ": "; std::vector<V> outs;
        for (size_t q = 0; q < 8; ++q) { V x (q * 777); x.insert (x.end(), s.begin(), s.end()); VoiceSettings w; w.whisper = 1; auto o = voice (x, fs, w); o.l.erase (o.l.begin(), o.l.begin() + (std::ptrdiff_t) (q * 777) + o.delay); o.l.resize (s.size()); outs.push_back (o.l); if (q == 0) printf ("     %.1f%% of one core, voice section included\n", 100 * o.seconds / ((double) x.size() / fs)); }
        const double d = shape (s, outs, fs); check (d < 2.5, who + "vowels keep their shape, dB away", d, 2.5); const double loud = 20 * std::log10 (rmsOf (outs[0], fs, 0, (double) s.size() / fs - 0.01) / rmsOf (s, fs, 0, (double) s.size() / fs - 0.01)); check (std::abs (loud) < 3, who + "about as loud as the voice, dB", loud, 0);
    }
    { Breath b; b.prepare (fs); Noise n; double top = 0, end = 0; bool fine = true; for (int i = 0; i < (int) (4 * fs); i += 32) { double x[32], l[32], r[32]; const int part = (int) (i / fs); for (int j = 0; j < 32; ++j) x[j] = part == 0 ? 4 * n.bi() : part == 1 ? std::sin (2 * pi * 3000.0 * (i + j) / fs) : part == 2 ? ((i + j) % 700 == 0 ? 8.0 : 0.0) : 0; b.process (x, l, r, 32); for (int j = 0; j < 32; ++j) { fine = fine && std::isfinite (l[j]) && std::isfinite (r[j]); top = std::max (top, std::abs (l[j])); if (i > 3.9 * fs) end = std::max (end, std::abs (l[j])); } } check (fine && top < 40, "loud noise, a pure tone and bare pulses: stays finite, peak", top, 40); check (end < 1e-5, "silence in, silence out", end, 0); }
    printf ("%d problems\n", bad); return bad;
}
