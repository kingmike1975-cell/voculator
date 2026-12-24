// Mouth clicks: how many are caught, how much of each goes, and what happens to speech that has none. No JUCE.
// Build like clean_test. Run: click_test rate speech.wav [more.wav ...]
#include "../Source/Clean.h"
#include "measure.h"
#include <memory>
using V = std::vector<double>;
static V read (const char* f) { FILE* h = fopen (f, "rb"); V s; if (h == nullptr) return s; std::vector<char> b (32000000); const size_t got = fread (b.data(), 1, b.size(), h); fclose (h); size_t p = 12; while (p + 8 < got && std::memcmp (&b[p], "data", 4) != 0) { uint32_t k; std::memcpy (&k, &b[p + 4], 4); p += 8 + k; } for (p += 8; p + 4 <= got; p += 4) { float v; std::memcpy (&v, &b[p], 4); s.push_back (v); } return s; }
struct Mended { V y; int repairs; double load; };
static Mended run (const V& x, double fs, double amount) { auto c = std::make_unique<ClickFix>(); c->prepare (fs); Mended o; const auto t0 = std::clock(); for (size_t i = 0; i < x.size() + (size_t) c->latency(); i += chunk) { double l[chunk], r[chunk]; for (int j = 0; j < chunk; ++j) l[j] = r[j] = i + (size_t) j < x.size() ? x[i + (size_t) j] : 0; c->process (l, r, chunk, amount); o.y.insert (o.y.end(), l, l + chunk); } o.load = (double) (std::clock() - t0) / CLOCKS_PER_SEC / ((double) x.size() / fs); o.y.erase (o.y.begin(), o.y.begin() + c->latency()); o.repairs = c->fixed; return o; }
static double db (double p) { return 10 * std::log10 (p + 1e-20); }
int main (int argc, char** argv)
{
    const double fs = atof (argv[1]); double inAll = 0, outAll = 0, seconds = 0, harm = 0, energy = 0, consIn = 0, consOut = 0; int clicks = 0, caught = 0, falseOnes = 0, all = 0, down6 = 0; V before, after;
    for (int f = 2; f < argc; ++f)
    {
        V s = read (argv[f]); const double g = 0.1 / rmsOf (s, fs, 0, (double) (s.size() - 1) / fs); for (auto& v : s) v *= g; Noise room; for (auto& v : s) v += 0.00003 * room.bi(); seconds += (double) s.size() / fs;
        { // speech without clicks
            const auto o = run (s, fs, 0.5); falseOnes += o.repairs; double d = 0, e = 0; for (size_t i = 0; i < s.size(); ++i) { d += std::pow (o.y[i] - s[i], 2); e += s[i] * s[i]; } harm += d; energy += e; printf ("     clean %s: %d repairs in clean speech, change %.1f dB below it, load %.2f%%\n", argv[f] + std::string (argv[f]).rfind ('/') + 1, o.repairs, db (e / (d + 1e-20)), 100 * o.load);
            // consonants: the loudest rise of the highs in each 0.1 s must survive
            Svf h; h.set (3000, 0.7, fs); Svf h2 = h; V a (s.size()), b (s.size()); for (size_t i = 0; i < s.size(); ++i) { a[i] = h.high (s[i]); b[i] = h2.high (o.y[i]); } const auto w = (size_t) (0.003 * fs); for (size_t i = w; i + w < s.size(); i += w) { double p = 0, q = 0, was = 0; for (size_t k = i; k < i + w; ++k) { p += a[k] * a[k]; q += b[k] * b[k]; was += a[k - w] * a[k - w]; } if (p > 10 * was && p / (double) w > 1e-6) { consIn += p; consOut += q; } } }
        for (int kind = 0; kind < 3; ++kind) // ticks of different kinds inside loud words
        {
            V x = s; Noise n; n.s = 31 + (uint32_t) kind; std::vector<std::pair<size_t, size_t>> where; for (double t = 0.3; t < (double) s.size() / fs - 0.3; t += 0.12 + 0.07 * n.uni())
            {
                const auto at = (size_t) (t * fs); if (rmsOf (s, fs, t - 0.012, t + 0.012) < 0.05) continue; const double local = rmsOf (s, fs, t - 0.012, t + 0.012), hz = 1500 + 4500 * n.uni(), fall = kind == 0 ? 0.0003 : 0.0003 + 0.0005 * n.uni(), size = local * (kind == 2 ? 0.5 : 1.0); const auto len = (size_t) (fall * 5 * fs); double pow = 0; V c (len); for (size_t i = 0; i < len; ++i) { const double u = (double) i / fs; c[i] = std::exp (-u / fall) * (kind == 0 ? n.bi() : std::sin (2 * pi * hz * u)); pow = std::max (pow, std::abs (c[i])); } for (size_t i = 0; i < len; ++i) x[at + i] += c[i] * size / pow; where.push_back ({ at, len });
            }
            const auto o = run (x, fs, 0.5); double in = 0, out = 0; int got = 0, loud = 0; auto highs = [&] (const V& q) { Svf h, k; h.set (2500, 0.7, fs); k = h; V z (q.size()); for (size_t i = 0; i < q.size() && i < s.size(); ++i) z[i] = k.high (h.high (q[i])); return z; }; const V hs = highs (s), hx = highs (x), hy = highs (o.y); const auto ms = (size_t) (0.001 * fs); auto most = [&] (const V& q, size_t at) { double top = 0; for (size_t a = at - ms; a < at + 2 * ms; a += ms / 4) { double e = 0; for (size_t i = a; i < a + ms / 2; ++i) e += q[i] * q[i]; top = std::max (top, e); } return top; }; for (auto [at, len] : where) { double a = 0, b = 0; for (size_t i = at - (size_t) (0.001 * fs); i < at + len + (size_t) (0.001 * fs); ++i) { a += std::pow (x[i] - s[i], 2); b += std::pow (o.y[i] - s[i], 2); } in += a; out += b; all += 1; down6 += b < a * 0.25; const double was = db (most (hx, at) / most (hs, at)), now = db (most (hy, at) / most (hs, at)); if (was > 6) { ++loud; got += now < 3; before.push_back (was); after.push_back (now); } } clicks += loud; caught += got; inAll += in; outAll += out;
            printf ("     %s: %d of %d that stuck out are gone (%d repairs), all together down by %.1f dB\n", kind == 0 ? "sharp ticks" : kind == 1 ? "wet smacks " : "quiet smacks", got, loud, o.repairs, db (in / out));
        }
    }
    { // creaky voice: uneven single pulses that ring, 25 to 50 a second
        V x ((size_t) (4 * fs)); Noise n; Svf a, b, c; a.set (600, 6, fs); b.set (1500, 8, fs); c.set (2600, 9, fs); double next = 0.05 * fs; for (size_t i = 0; i < x.size(); ++i) { double e = 0; if ((double) i >= next) { e = 1; next += fs * (0.02 + 0.02 * n.uni()); } x[i] = a.band (e) + 0.6 * b.band (e) + 0.3 * c.band (e); } double p = 0; for (double v : x) p = std::max (p, std::abs (v)); for (auto& v : x) v *= 0.4 / p; const auto o = run (x, fs, 0.5); double d = 0, e = 0; for (size_t i = 0; i < x.size(); ++i) { d += std::pow (o.y[i] - x[i], 2); e += x[i] * x[i]; } check (db (d / e) < -40, "creaky voice: change, dB below it", db (d / e), -40); }
    printf ("     %.0f s of speech, %d false repairs\n", seconds, falseOnes); check (falseOnes / seconds < 0.5, "clean speech: repairs a second", falseOnes / seconds, 0.5); check (db (harm / energy) < -35, "clean speech: change, dB below it", db (harm / energy), -35); check (std::abs (db (consOut / consIn)) < 0.3, "clean speech: starts of consonants keep their level, dB", db (consOut / consIn));
    auto middle = [] (V v) { std::sort (v.begin(), v.end()); return v.empty() ? 99 : v[v.size() / 2]; };       // sticks out: the highs in half a millisecond, against the same moment without the click
    check (down6 > 0.7 * all, "clicks under words: share caught (6 dB closer, sample by sample)", (double) down6 / all, 0.7);
    check (caught > 0.7 * clicks, "clicks under words: share that no longer stick out", (double) caught / clicks, 0.7); check (middle (after) < 2, "clicks under words: a typical one sticks out by, dB, was " + std::to_string (middle (before)).substr (0, 4), middle (after), 2); check (db (inAll / outAll) > 6, "clicks under words: sample by sample, go down by, dB", db (inAll / outAll), 6); printf ("%d problems\n", bad); return bad;
}
