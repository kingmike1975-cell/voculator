#include "Pages.h"

namespace voculator
{
using namespace juce;
using namespace look;

// ------------------------------------------------------------------ what the extra Tone tools do right now
void MorePic::paint (Graphics& g)
{
    use (*this); static const char* ids[] { "bass_on", "mb_on", "dens_on", "exc_on" }; const bool on = proc.flag (ids[kind]) && proc.sectionOn (TonePageId); const float fade = on ? 1.0f : 0.45f; g.fillAll (ground); g.setColour (wire); g.drawRect (getLocalBounds()); auto r = getLocalBounds().toFloat().reduced (6, 5); auto foot = r.removeFromBottom (15);
    static const char* names[4][3] { { "Lows", nullptr, nullptr }, { "Lows", "Middle", "Highs" }, { "Lift", nullptr, nullptr }, { "Added", nullptr, nullptr } }; const int n = kind == 1 ? 3 : 1, first = kind == 0 ? 0 : kind == 1 ? 1 : kind == 2 ? 4 : 5; const bool rises = kind >= 2; const float w = r.getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float v = proc.moreDoing[(size_t) (first + i)].load(), most = kind == 3 ? 60.0f : kind == 2 ? 12.0f : 18.0f, part = kind == 3 ? jlimit (0.0f, 1.0f, (v + 70) / most) : jlimit (0.0f, 1.0f, std::abs (v) / most); auto c = r.withX (r.getX() + w * (float) i).withWidth (w).withSizeKeepingCentre (jmin (46.0f, w - 6), r.getHeight()); g.setColour (line.withAlpha (0.12f)); g.fillRect (c);
        const float h = c.getHeight() * part; g.setColour ((rises ? line : eye).withAlpha (0.85f * fade)); g.fillRect (rises ? c.withTop (c.getBottom() - h) : c.withHeight (h)); g.setFont (font (13)); g.setColour (dim); g.drawText (names[kind][i], foot.withX (r.getX() + w * (float) i).withWidth (w), Justification::centred);
        if (on && kind != 3 && std::abs (v) > 0.1f) { g.setColour (text); g.setFont (font (13, true)); g.drawText ((v > 0 ? "+" : "") + String (v, 1), c.expanded (10, 0).withSizeKeepingCentre (60, 16), Justification::centred); }
    }
}

// ------------------------------------------------------------------ noise
void NoisePic::tick()
{
    if (++turn % 2 != 0) return; const double bin = proc.rate() / Spectrum::n; const float toDensity = (float) (10 * std::log10 (3 * proc.rate() / Spectrum::n)); auto& c = proc.cleaner(); const bool known = c.print.known, busy = proc.sectionOn (CleanPageId) && (proc.flag ("cl_np_on") || proc.flag ("cl_rm_on"));
    auto read = [&] (const Tap& t, std::array<float, points>& to)
    {
        const auto& p = spec.analyse (t, t.position()); for (int i = 0; i < points; ++i) { const double f = hz (i), a = f * 0.975 / bin, b = f * 1.025 / bin; double e = 0; int n = 0; for (int k = jmax (1, (int) std::floor (a)); k <= jmin (Spectrum::n / 2 - 1, (int) std::ceil (b)); ++k) { e += p[(size_t) k]; ++n; } const float d = f > proc.rate() * 0.49 ? -140.0f : (float) (10 * std::log10 (e / jmax (1, n) + 1e-14)); auto& v = to[(size_t) i]; v = fresh ? d : v + (d - v) * (d > v ? 0.5f : 0.14f); }
    };
    read (proc.before, in); read (proc.cleaned, out);
    for (int i = 0; i < points; ++i)
    {
        float d = -140; if (known) { const double p = jmin ((double) NoisePrint::points - 2, hz (i) / NoisePrint::spacing()); const auto k = (size_t) p; d = jmap ((float) (p - (double) k), c.print.db[k].load(), c.print.db[k + 1].load()) + toDensity; }
        else if (busy) { const double p = jlimit (0.0, SpectralFix::shown - 1.001, std::log (hz (i) / 50) / std::log (400.0) * (SpectralFix::shown - 1)); d = c.picture().seenNoise[(size_t) p].load() - 43.8f + toDensity; }
        noise[(size_t) i] = d;
    }
    fresh = false; repaint();
}
void NoisePic::paint (Graphics& g)
{
    use (*this); g.fillAll (ground); const float W = (float) getWidth(), H = (float) getHeight(); auto x = [W] (double f) { return (float) (std::log (f / 40) / std::log (450.0)) * W; };
    for (double f : { 100.0, 1000.0, 10000.0 }) { g.setColour (grid.brighter (0.25f)); g.fillRect (x (f), 0.0f, 1.0f, H); g.setColour (dim); g.setFont (font (13)); g.drawText (f < 1000 ? "100" : f < 10000 ? "1k" : "10k", Rect (x (f) + 4, H - 18, 40, 15), Justification::left); } for (double f : { 50.0, 200.0, 500.0, 2000.0, 5000.0 }) { g.setColour (grid); g.fillRect (x (f), 0.0f, 1.0f, H); }
    if (fresh) return; auto shape = [&] (const std::array<float, points>& v) { Path p; for (int i = 0; i < points; ++i) { const Point<float> q (W * (float) i / (points - 1), yOf (v[(size_t) i])); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; };
    // The band between the two lines is what has been taken away
    Path gone = shape (in); for (int i = points; --i >= 0;) gone.lineTo (W * (float) i / (points - 1), yOf (out[(size_t) i])); gone.closeSubPath(); g.setColour (Colour (0xffff6a5a).withAlpha (0.28f)); g.fillPath (gone); { auto under = shape (out); under.lineTo (W, H); under.lineTo (0, H); under.closeSubPath(); g.setColour (line.withAlpha (0.13f)); g.fillPath (under); }
    g.setColour (dim.withAlpha (0.7f)); g.strokePath (shape (in), PathStrokeType (1.1f)); glow (g, shape (out), line, 1.6f, 0.7f);
    const bool known = proc.cleaner().print.known; if (known || noise[40] > -130) { Path d; const float dashes[] { 6, 4 }; PathStrokeType (1.5f).createDashedStroke (d, shape (noise), dashes, 2); g.setColour (eye.withAlpha (known ? 0.95f : 0.5f)); g.fillPath (d); }
    auto key = Rect (10, 7, W - 20, 16); g.setFont (font (13)); float at = key.getX(); auto word = [&] (const String& s, Colour c) { g.setColour (c); const float w = (float) GlyphArrangement::getStringWidth (font (13), s) + 6; g.drawText (s, Rect (at, key.getY(), w, 16), Justification::left); at += w + 12; }; word ("Coming in", dim); word ("Left over", line); word ("Taken away", Colour (0xffff6a5a)); if (known) word ("Learned noise", eye); else if (noise[40] > -130) word ("Noise, my guess", eye.withAlpha (0.7f));
    g.setColour (wire); g.drawRect (getLocalBounds());
}

// ------------------------------------------------------------------ level, gate and fader
void LevelPic::paint (Graphics& g)
{
    use (*this); const bool sec = proc.sectionOn (CleanPageId), gate = sec && proc.flag ("cl_gt_on"), ride = sec && proc.flag ("cl_rd_on"); const float W = (float) getWidth(), H = (float) getHeight(); g.fillAll (ground); g.setColour (grid); for (int d = -20; d > -80; d -= 20) g.fillRect (0.0f, yOf ((float) d), W, 1.0f);
    const auto end = proc.cleanHistory.position(); Path out, fader; const float mid = H * 0.32f; for (int i = 0; i < (int) W / 2; ++i)
    {
        const float x = W - (float) i * 2 - 1, a = proc.cleanHistory.get (end, i, 0), b = proc.cleanHistory.get (end, i, 1), f = jlimit (-18.0f, 18.0f, proc.cleanHistory.get (end, i, 2)); g.setColour (dim.withAlpha (0.2f)); g.fillRect (x, yOf (a), 2.0f, H - yOf (a)); g.setColour (line.withAlpha (0.34f)); g.fillRect (x, yOf (b), 2.0f, H - yOf (b)); const float fy = mid - f / 18 * H * 0.28f; if (i == 0) { out.startNewSubPath (x, yOf (b)); fader.startNewSubPath (x, fy); } else { out.lineTo (x, yOf (b)); fader.lineTo (x, fy); }
    }
    g.setColour (line); g.strokePath (out, PathStrokeType (1.2f)); if (gate || ride) { g.setColour (Colours::white.withAlpha (0.16f)); g.fillRect (0.0f, mid, W, 1.0f); glow (g, fader, eye, 1.5f, 0.6f); }
    const float y = yOf (proc.value ("cl_gt_thr")); { Path t; t.startNewSubPath (0, y); t.lineTo (W, y); glow (g, t, eye.withMultipliedAlpha (gate ? 1.0f : 0.4f), 1.4f, 0.7f); drawEye (g, { 14, y }, 8, eye, dragging ? 1.0f : 0.5f); }
    g.setFont (font (13)); g.setColour (dim); g.drawText (gate ? "Drag the line to set the gate" : "Drag the line to start the gate", Rect (10, 6, W - 20, 15), Justification::left); if (gate || ride) { const float v = proc.cleanHistory.get (end, 0, 2); g.setFont (font (13.5f, true)); g.setColour (ground.withAlpha (0.8f)); g.fillRect (W - 108, H - 20, 104.0f, 17.0f); g.setColour (text); g.drawText ("Fader " + String (v > 0.05f ? "+" : "") + String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB", Rect (W - 112, H - 20, 104, 17), Justification::centredRight); }
    g.setColour (wire); g.drawRect (getLocalBounds());
}
void LevelPic::mouseDown (const MouseEvent& e) { proc.mark(); dragging = true; last = e.position.y; thr = proc.value ("cl_gt_thr"); proc.setValue ("clean_on", 1); proc.setValue ("cl_gt_on", 1); proc.state.getParameter ("cl_gt_thr")->beginChangeGesture(); }
void LevelPic::mouseDrag (const MouseEvent& e) { if (! dragging) return; thr = jlimit (-80.0, 0.0, thr + (last - e.position.y) / getHeight() * 80.0); last = e.position.y; proc.setValue ("cl_gt_thr", (float) thr); }
void LevelPic::mouseUp (const MouseEvent&) { if (dragging) proc.state.getParameter ("cl_gt_thr")->endChangeGesture(); dragging = false; }

// ------------------------------------------------------------------ the page
CleanPage::CleanPage (Processor& p) : PageView (p, CleanPageId), noise (p), level (p)
{
    for (auto* c : std::initializer_list<Component*> { &learn, &forget, &hear, &noise, &level }) addAndMakeVisible (c);
    auto card = [this] (const char* on, int tool, std::initializer_list<const char*> ids) { Card c { on, tool, &toggle (on), {}, {} }; for (auto* i : ids) if (specFor (i)->kind == Pick) c.parts.push_back (&list (i, on)); else c.parts.push_back (&knob (i, on)); cards.push_back (std::move (c)); };
    card ("cl_clip_on", Unclip, {}); card ("cl_click_on", Unclick, { "cl_click" }); card ("cl_hum_on", Hum, { "cl_hum", "cl_hum_d" }); card ("cl_pop_on", Pops, { "cl_pop" }); card ("cl_ai_on", Voices, { "cl_ai" }); card ("cl_np_on", Spectral, { "cl_np" }); card ("cl_rm_on", Spectral, { "cl_rm", "cl_rm_len" });
    card ("cl_br_on", Breaths, { "cl_br" }); card ("cl_es_on", Ess, { "cl_es", "cl_es_hz", "cl_es_thr" }); card ("cl_gt_on", Gate, { "cl_gt_thr", "cl_gt_rng", "cl_gt_hold", "cl_gt_rel" }); card ("cl_rd_on", Ride, { "cl_rd_to", "cl_rd_rng", "cl_rd_spd" });
    learn.setTooltip ("Play a second or two of room noise with nobody talking. Press again to stop, or I stop after 4 seconds."); forget.setTooltip ("Throws the learned noise away and goes back to guessing."); hear.setTooltip ("Plays only what is being taken away. If you hear words in it, use less.");
    learn.onClick = [this] { auto& np = proc.cleaner().print; if (np.learning) { np.learning = false; return; } proc.mark(); proc.setValue ("clean_on", 1); proc.setValue ("cl_np_on", 1); np.heard = 0; began = Time::getMillisecondCounter(); np.learning = true; };
    forget.onClick = [this] { auto& np = proc.cleaner().print; np.learning = false; np.known = false; }; hear.onClick = [this] { proc.hearRemoved = ! proc.hearRemoved; };
}
void CleanPage::tick()
{
    PageView::tick(); noise.tick(); level.repaint(); auto& np = proc.cleaner().print; if (np.learning && (np.heard > 4.0f || Time::getMillisecondCounter() - began > 30000)) np.learning = false; learn.setButtonText (np.learning ? "Learning " + String (np.heard.load(), 1) + " s" : np.known ? "Learn again" : "Learn noise"); learn.setToggleState (np.learning, dontSendNotification); forget.setEnabled (np.known); hear.setToggleState (proc.hearRemoved, dontSendNotification);
    const int lag = proc.cleanLatency(); if (lag != shownLag) { shownLag = lag; repaint (top); } for (auto& c : cards) repaint (c.box.withHeight (6).translated (0, 36));
}
void CleanPage::resized()
{
    auto r = getLocalBounds().withTrimmedTop (4); const int row = jlimit (126, 150, getHeight() * 20 / 100); auto low = r.removeFromBottom (row); r.removeFromBottom (6); auto high = r.removeFromBottom (row); r.removeFromBottom (6); top = r.removeFromTop (34); r.removeFromTop (3); auto t = top; learn.setBounds (t.removeFromLeft (124).reduced (1, 0)); forget.setBounds (t.removeFromLeft (76).reduced (1, 0)); hear.setBounds (t.removeFromLeft (140).reduced (1, 0));
    noise.setBounds (r.removeFromLeft (r.getWidth() * 58 / 100)); r.removeFromLeft (6); level.setBounds (r);
    auto place = [this] (Rectangle<int> b, size_t from, size_t to) { float units = 0; auto need = [] (const Card& c) { return jmax (1.15f, (float) c.parts.size() + 0.12f); }; for (size_t i = from; i < to; ++i) units += need (cards[i]); const float w = (float) b.getWidth() / units; float x = (float) b.getX(); for (size_t i = from; i < to; ++i) { auto& c = cards[i]; const float cw = w * need (c); c.box = Rectangle<int> ((int) x, b.getY(), (int) (x + cw) - (int) x, b.getHeight()).reduced (2, 0); x += cw; auto in = c.box.reduced (4, 4); auto h = in.removeFromTop (32); c.head->setBounds (h.withSizeKeepingCentre (jmin (132, h.getWidth()), 32)); in.removeFromTop (6); if (c.parts.empty()) continue; const int pw = jmin (96, in.getWidth() / (int) c.parts.size()); in = in.withSizeKeepingCentre (pw * (int) c.parts.size(), jmin (104, in.getHeight())); for (auto* k : c.parts) { auto q = in.removeFromLeft (pw); k->setBounds (dynamic_cast<HexButton*> (k) != nullptr ? q.reduced (1, 0).withSizeKeepingCentre (q.getWidth() - 2, 34) : q); } } };
    place (high, 0, 7); place (low, 7, cards.size());
}
void CleanPage::paint (Graphics& g)
{
    use (*this); auto& c = proc.cleaner(); const bool sec = proc.sectionOn (CleanPageId);
    for (auto& k : cards)
    {
        const bool on = proc.flag (k.onId); const auto r = k.box.toFloat().reduced (0.5f); g.setColour (panel); g.fillRect (r); const auto p = poly ({ { r.getX() + 9, r.getY() }, { r.getRight() - 9, r.getY() }, { r.getRight(), r.getY() + 9 }, { r.getRight(), r.getBottom() - 9 }, { r.getRight() - 9, r.getBottom() }, { r.getX() + 9, r.getBottom() }, { r.getX(), r.getBottom() - 9 }, { r.getX(), r.getY() + 9 } }); if (on && sec) glow (g, p, line, 1.3f, 0.7f); else { g.setColour (wire); g.strokePath (p, PathStrokeType (1.1f)); }
        // a lamp under the name: how hard it is working now
        if (on && sec && k.tool != Hum && k.tool != Spectral) { const float d = c.doing[(size_t) k.tool].load(), v = k.tool == Voices ? d : k.tool == Unclip || k.tool == Unclick ? (d > 0 ? 1.0f : 0.0f) : jlimit (0.0f, 1.0f, std::abs (d) / 12); const float w = r.getWidth() - 28; g.setColour (line.withAlpha (0.15f)); g.fillRect (r.getX() + 14, r.getY() + 37, w, 2.5f); g.setColour (eye.withAlpha (0.9f)); g.fillRect (r.getX() + 14, r.getY() + 37, w * v, 2.5f); }
        if (k.parts.empty()) { g.setColour (dim); g.setFont (font (13)); const int n = (int) c.doing[(size_t) k.tool].load(); g.drawFittedText (on && sec ? String (n) + (n == 1 ? " peak\nrepaired" : " peaks\nrepaired") : String ("For peaks\ncut off flat"), k.box.reduced (6, 0).withTrimmedTop (44).withTrimmedBottom (10), Justification::centred, 3, 0.8f); }
    }
    const int lag = proc.cleanLatency(); g.setFont (font (13.5f)); g.setColour (dim); g.drawText (lag == 0 ? "No delay" : String (roundToInt (lag * 1000 / proc.rate())) + " ms delay, lined up by Cubase on playback", top.withTrimmedLeft (350), Justification::centredRight);
}
Rect CleanPage::spot (int s) const { return s == 1 ? noise.getBounds().toFloat() : s == 2 ? learn.getBounds().getUnion (hear.getBounds()).toFloat() : s == 3 ? cards[0].box.getUnion (cards[6].box).toFloat() : s == 5 ? cards[7].box.getUnion (cards.back().box).toFloat() : s == 6 ? level.getBounds().toFloat() : Rect(); }
}
