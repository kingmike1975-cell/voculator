// Quality, Live and Stretch side by side on seven made-up voices, against the same singer really singing the wanted note.
// Pitch error, shape error (how far the tone colour is off) and noise added. Quality must not be the worse one. No JUCE.
// Build: c++ -std=c++20 -O3 -I ThirdParty Tests/voice_bench.cpp -o voice_bench       Run: voice_bench [rate]
#include "measure.h"
#include <future>
struct Person { const char* name; std::function<double(double)> f0; double breath, rough; bool moves; };
static double wob (double t) { return std::sin (2*pi*7.3*t) * 0.5 + std::sin (2*pi*13.1*t + 1) * 0.35 + std::sin (2*pi*23.7*t + 2) * 0.3; }
static const std::vector<Person>& people() { static const std::vector<Person> p {
  { "steady",  [] (double) { return 98.0; }, 0.004, 0, false },
  { "low",     [] (double) { return 73.4; }, 0.004, 0, false },
  { "slide",   [] (double t) { return 82 * std::exp2 (t * 0.5); }, 0.004, 0, false },
  { "vibrato", [] (double t) { return 110 * std::exp2 (0.5 / 12 * std::sin (2*pi*5.5*t)); }, 0.004, 0, false },
  { "breathy", [] (double t) { return 104 * std::exp2 (0.15 / 12 * std::sin (2*pi*1.1*t)); }, 0.12, 0, false },
  { "rough",   [] (double t) { return 92 * std::exp2 (0.12 / 12 * wob (t)); }, 0.03, 0.12, false },
  { "words",   [] (double t) { const double u = std::fmod (t, 0.7); return u > 0.55 ? 0.0 : (92 + 14 * std::sin (t * 2.1)) * std::exp2 (-u * 0.25); }, 0.02, 0.04, true } }; return p; }
// The person, at another pitch and body size: this is also how the perfect answer is made
static std::vector<double> person (const Person& p, double fs, double seconds, const std::function<double(double)>& semis, double form)
{
  Singer s (fs); s.breath = p.breath; const double k = std::exp2 (form / 12); std::vector<double> x ((size_t) (seconds * fs)); double hold = 100, amp = 1, to = 1, ph = 0; Noise r; r.s = 777; double g = 0;
  for (size_t i = 0; i < x.size(); ++i) { const double t = i / fs, f = p.f0 (t); const double m = p.moves ? 0.5 + 0.5 * std::sin (2*pi*1.6*t) : 0; s.vowel ((600 - 260 * m) * k, (1040 + 900 * m) * k, (2400 + 200 * m) * k); s.hz[3] = 3100 * k; if (f > 0) hold = f;
    ph += hold / fs; if (ph >= 1) { ph -= 1; to = 1 + p.rough * r.bi(); } amp += (to - amp) * 0.004; g += ((f > 0 ? 1 : 0) - g) * 0.004; 
    const double v = s.run (hold * std::exp2 (semis (t) / 12)) * amp; Noise& n = s.rnd; double& last = s.last2; const double w = n.bi(), c = w - 0.9 * last; last = c; x[i] = g * v + (1 - g) * 0.05 * c; } return x;
}
static double voicedAt (const Person& p, double t) { for (double d : { -0.03, -0.015, 0.0, 0.015, 0.03 }) if (p.f0 (t + d) <= 0) return 0; return 1; }
struct Score { double cents, env, noise, level; };
// y is late by `delay` samples; ideal is not
static Score judge (const Person& p, double fs, const std::vector<double>& y, double delay, const std::vector<double>& ideal, const std::function<double(double)>& semis)
{
  const double T = (double) ideal.size() / fs; auto flat = [&] (const std::vector<double>& a, double d, std::vector<double>& when) { // bend time so the target pitch becomes a steady 100 Hz
     std::vector<double> o; double t = 0.25, hold = 100; const auto& sc = Sinc::get(); while (t < T - 0.35) { const double u = t * fs + d; const auto i = (int64_t) u; if (i + 10 >= (int64_t) a.size()) break; const double q = (u - i) * Sinc::fine; const int k = (int) q; const float* w = sc.t.data() + (size_t) k * 16; double v = 0; for (int j = 0; j < 16; ++j) { const int64_t z = i - 7 + j; if (z >= 0) v += w[j] * a[(size_t) z]; } o.push_back (v); when.push_back (t); const double f = p.f0 (t); if (f > 0) hold = f; t += 100 / (hold * std::exp2 (semis (t) / 12)) / fs; } return o; };
  std::vector<double> wy, wi; const auto a = flat (y, delay, wy), b = flat (ideal, 0, wi); Score s {}; double sq = 0; int n = 0; double onY = 0, offY = 0, onI = 0, offI = 0;
  for (size_t i = 0; i + (size_t) (0.13 * fs) < a.size(); i += (size_t) (0.05 * fs)) { bool ok = true; for (size_t j = i; j < i + (size_t) (0.13 * fs); j += 200) ok &= voicedAt (p, wy[j]) > 0; if (! ok) continue; 
     const double len = 0.12, from = i / fs; if ((i / (size_t) (0.05 * fs)) % 3) continue; for (int k = 1; k < 40; ++k) { onY += std::pow (toneAt (a, fs, from, len, k * 100), 2); onI += std::pow (toneAt (b, fs, from, len, k * 100), 2); for (double d : { 0.35, 0.5, 0.65 }) { offY += std::pow (toneAt (a, fs, from, len, (k + d - 1) * 100), 2) / 3; offI += std::pow (toneAt (b, fs, from, len, (k + d - 1) * 100), 2) / 3; } } }
  // Pitch by the tracker, every 4 ms, next to its reading of the real singer. A lost note counts as 100 cents, an octave slip as 1200.
  { const auto ta = track (a, fs, false), tb = track (b, fs, false); for (size_t k = 0; k < ta.f.size() && k < tb.f.size(); ++k) { const double w = ta.time (k); if (w < 0.03 * fs || w + 0.03 * fs >= (double) wy.size()) continue; bool ok = tb.f[k].voiced; for (double q = -0.03; q <= 0.03; q += 0.01) ok &= voicedAt (p, wy[(size_t) (w + q * fs)]) > 0; if (! ok) continue; const double e = ta.f[k].voiced ? 100 * (ta.f[k].note - tb.f[k].note) : 100; sq += e * e; ++n; } }
  s.cents = std::sqrt (sq / std::max (1, n)); s.noise = 10 * std::log10 (offY / onY + 1e-9) - 10 * std::log10 (offI / onI + 1e-9);
  // envelope: thirds of an octave, 60 ms at a time, level aside
  std::vector<std::vector<double>> ey, ei; const size_t H = (size_t) (0.06 * fs); for (double f = 160; f < 7000; f *= 1.26) { for (int w = 0; w < 2; ++w) { Svf q1, q2; q1.set (f, 4.3, fs); q2.set (f, 4.3, fs); std::vector<double> e; double sum = 0; const auto& src = w ? ideal : y; const size_t d = w ? 0 : (size_t) delay; for (size_t i = 0; i + 1 < ideal.size() && i + d < src.size(); ++i) { const double v = q2.band (q1.band (src[i + d])); sum += v * v; if ((i + 1) % H == 0) { e.push_back (10 * std::log10 (sum / H + 1e-10)); sum = 0; } } (w ? ei : ey).push_back (e); } }
  double es = 0, lv = 0; int en = 0, ln = 0; for (size_t j = 4; j + 5 < ei[0].size() && j < ey[0].size(); ++j) { if (! voicedAt (p, (j + 0.5) * 0.06)) continue; double top = -200, mean = 0, wt = 0; for (auto& e : ei) top = std::max (top, e[j]); for (size_t k = 0; k < ei.size(); ++k) if (ei[k][j] > top - 40) { mean += ey[k][j] - ei[k][j]; ++wt; } mean /= wt; lv += mean; ++ln; for (size_t k = 0; k < ei.size(); ++k) if (ei[k][j] > top - 40) { es += std::pow (ey[k][j] - ei[k][j] - mean, 2); ++en; } } s.env = std::sqrt (es / en); s.level = lv / ln; return s;
}
struct Job { const char* name; double semis, form; bool tune; };
static Score one (int engine, const Person& p, const Job& j, double fs)
{
    const double T = 2.4; auto want = [&] (double t) { const double f = p.f0 (t); return j.tune ? (f > 0 ? std::round (noteOf (f)) - noteOf (f) : 0) : j.semis; }; const auto x = person (p, fs, T, [] (double) { return 0.0; }, 0), ideal = person (p, fs, T, want, j.form);
    VoiceSettings s; s.live = engine == LiveEngine; s.blocks = engine == StretchEngine; s.pitch = j.semis; s.formant = j.form; s.tune = j.tune; s.speed = 0; s.human = 0; VoiceSection v; v.prepare (fs); v.use (engine); std::vector<double> y; for (size_t i = 0; i + chunk <= x.size(); i += chunk) { double l[chunk], r[chunk]; std::copy (&x[i], &x[i] + chunk, l); std::copy (l, l + chunk, r); v.process (l, r, chunk, s, [] (auto) {}); y.insert (y.end(), l, l + chunk); } return judge (p, fs, y, v.latency (engine), ideal, want);
}
int main (int argc, char** argv)
{
    const double fs = argc > 1 ? atof (argv[1]) : 48000; const Job jobs[] { { "tune", 0, 0, true }, { "-12", -12, 0, false }, { "-5", -5, 0, false }, { "+4", 4, 0, false }, { "+7", 7, 0, false }, { "body -4", 0, -4, false }, { "body +4", 0, 4, false } }; const char* names[] { "Quality", "Live", "Stretch" }; double sum[3][3] {}; Sinc::get();
    printf ("each cell: cents off / shape dB / noise added dB, averaged over the voices\n%-10s", ""); for (auto& j : jobs) printf ("%18s", j.name); printf ("\n");
    for (int e = 0; e < 3; ++e) { printf ("%-10s", names[e]); for (auto& j : jobs) { std::vector<std::future<Score>> f; for (auto& p : people()) if (! j.tune || (std::string (p.name) != "slide" && std::string (p.name) != "words")) f.push_back (std::async (std::launch::async, one, e, std::cref (p), std::cref (j), fs)); Score m {}; for (auto& q : f) { const auto s = q.get(); m.cents += s.cents / (double) f.size(); m.env += s.env / (double) f.size(); m.noise += s.noise / (double) f.size(); } printf ("    %4.1f/%4.1f/%5.1f", m.cents, m.env, m.noise); fflush (stdout); sum[e][0] += m.cents / 7; sum[e][1] += m.env / 7; sum[e][2] += m.noise / 7; } printf ("    all: %.1f / %.1f / %.1f\n", sum[e][0], sum[e][1], sum[e][2]); }
    for (int e = 1; e < 3; ++e) { const std::string who = std::string ("Quality is no worse than ") + names[e]; check (sum[0][0] < sum[e][0] + 0.3, who + ", cents", sum[0][0], sum[e][0]); check (sum[0][1] < sum[e][1] + 0.1, who + ", shape dB", sum[0][1], sum[e][1]); check (sum[0][2] < sum[e][2], who + ", noise dB", sum[0][2], sum[e][2]); }
    printf ("%d problems\n", bad); return bad;
}
