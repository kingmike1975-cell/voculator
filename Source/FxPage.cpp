#include "Pages.h"
#include <complex>
#include <map>

namespace voculator
{
using namespace juce;
using namespace look;

static String pct (float v) { return String (roundToInt (v)) + "%"; }
static void values (const Processor& p, int slot, const FxType& t, float* v) { for (size_t i = 0; i < numFxKnobs; ++i) v[i] = i < t.knobs.size() ? knobValue (t.knobs[i], p.slotValue (slot, SlotKnob + (int) i)) : 0.0f; }
static int find (const FxType& t, const char* n) { for (size_t i = 0; i < t.knobs.size(); ++i) if (String (t.knobs[i].name) == n) return (int) i; return -1; }

// A small sign for each family of effects
static void sign (Graphics& g, Rect r, const FxType& t, Colour c)
{
    Path p; const String f (t.family); const float x = r.getX(), y = r.getCentreY(), w = r.getWidth(), h = r.getHeight(); g.setColour (c);
    if (f == "Echo") { for (int i = 0; i < 4; ++i) { const float k = std::pow (0.68f, (float) i); g.setColour (c.withMultipliedAlpha (k)); g.fillRect (x + w * (0.06f + 0.26f * (float) i), y - h * 0.45f * k, 3.0f, h * 0.9f * k); } return; }
    if (f == "Filter") { const bool lo = t.id == LowPass, hi = t.id == HighPass; for (int i = 0; i <= 30; ++i) { const float u = (float) i / 30, d = (u - 0.5f) * 6; const float v = lo ? 1 / (1 + std::exp (d * 2)) + 0.35f * std::exp (-d * d * 2) : hi ? 1 / (1 + std::exp (-d * 2)) + 0.35f * std::exp (-d * d * 2) : t.id == NotchFx ? 1 - std::exp (-d * d) : t.id == CombFx ? 0.5f + 0.5f * std::cos (u * 25) : t.id == Vowel ? 0.7f * std::exp (-d * d) + 0.9f * std::exp (-(d + 2) * (d + 2) * 2) : std::exp (-d * d); const Point<float> q (x + u * w, y + h * 0.45f - v * h * 0.75f); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } }
    else if (f == "Space") { Random rnd (3); for (int i = 0; i < 12; ++i) { const float u = (float) i / 12, v = t.id == ReverseVerb ? u * u : t.id == GatedVerb ? (u < 0.65f ? 0.9f : 0.05f) : std::exp (-3 * u); g.fillRect (x + u * w, y + h * 0.45f - v * h * 0.9f * (0.7f + 0.3f * rnd.nextFloat()), 2.0f, v * h * 0.9f); } return; }
    else if (f == "Movement") { for (int i = 0; i <= 40; ++i) { const float u = (float) i / 40; const Point<float> q (x + u * w, y - std::sin (u * 12.6f) * h * 0.38f); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } }
    else if (f == "Machine")
    {
        if (t.id == Stutter || t.id == Dropouts) { for (int i = 0; i < 6; ++i) if (t.id == Stutter || (i != 2 && i != 3)) { const float k = t.id == Stutter ? (i < 4 ? 0.85f : 0.45f) : 0.4f + 0.12f * (float) (i % 4); g.fillRect (x + w * (0.03f + 0.165f * (float) i), y - h * 0.45f * k, w * 0.09f, h * 0.9f * k); } return; }
        if (t.id == Grains) { for (int i = 0; i < 11; ++i) { const float a = std::fmod ((float) i * 0.618f, 1.0f), b = std::fmod ((float) i * 0.377f + 0.2f, 1.0f), q = 1.5f + 2.2f * std::fmod ((float) i * 0.77f, 1.0f); g.fillEllipse (x + a * w, y - h * 0.42f + b * h * 0.84f, q * 1.6f, q * 1.6f); } return; }
        if (t.id == TapeStop) { for (float s : { 0.25f, 0.75f }) { const Point<float> c0 (x + w * s, y); const float q = jmin (w * 0.21f, h * 0.45f); p.addEllipse (Rect (q * 2, q * 2).withCentre (c0)); p.addEllipse (Rect (q * 0.6f, q * 0.6f).withCentre (c0)); } }
        else if (t.id == Freeze) { const float q = jmin (w, h) * 0.45f; for (int i = 0; i < 3; ++i) { const float a = (float) i * 1.0472f + 0.5236f; p.startNewSubPath (r.getCentreX() - std::cos (a) * q, y - std::sin (a) * q); p.lineTo (r.getCentreX() + std::cos (a) * q, y + std::sin (a) * q); } p.addPath (ngon ({ r.getCentreX(), y }, q * 0.5f, 6)); }
        else for (int i = 0; i <= 60; ++i) { const float u = (float) i / 60, s = u * 4 - std::floor (u * 4); const Point<float> q (x + u * w, y - (1.4f * s - 0.7f) * h * 0.42f * (0.35f + 0.65f * std::abs (std::sin (u * 6.3f)))); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); }
    }
    else if (f == "Place")
    {
        if (t.id == Distance) for (int i = 0; i < 3; ++i) { const float k = 1.0f - 0.32f * (float) i; g.setColour (c.withMultipliedAlpha (k)); g.drawEllipse (Rect (h * 0.62f * k, h * 0.62f * k).withCentre ({ x + w * (0.2f + 0.33f * (float) i), y + h * 0.1f * (float) (1 - i) }), 1.7f); }
        else { p.addEllipse (Rect (w * 0.9f, h * 0.7f).withCentre ({ r.getCentreX(), y })); g.fillEllipse (Rect (h * 0.24f, h * 0.24f).withCentre ({ r.getCentreX(), y })); g.fillEllipse (Rect (h * 0.2f, h * 0.2f).withCentre ({ x + w * 0.86f, y - h * 0.2f })); }
    }
    else { for (int i = 0; i <= 40; ++i) { const float u = (float) i / 40, v = t.id == Crusher ? std::round (std::sin (u * 12.6f) * 2.5f) / 2.5f : jlimit (-0.7f, 0.7f, 1.6f * std::sin (u * 12.6f)); const Point<float> q (x + u * w, y - v * h * 0.42f); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } }
    g.strokePath (p, PathStrokeType (1.7f));
}

// ------------------------------------------------------------------ the strip of slots
void RackStrip::paint (Graphics& g)
{
    use (*this); auto o = proc.rackOrder(); const bool rackOn = proc.sectionOn (FxPageId);
    if (dragging && to >= 0 && to != from) { std::vector<int> v (o.begin(), o.end()); const int s = v[(size_t) from]; v.erase (v.begin() + from); v.insert (v.begin() + to, s); std::copy (v.begin(), v.end(), o.begin()); }
    for (int i = 0; i < numSlots; ++i)
    {
        const int s = o[(size_t) i]; auto r = cell (i).reduced (3); const auto* t = fxType (proc.slotType (s)); const bool on = t != nullptr && proc.slotValue (s, SlotOn) > 0.5f, sel = s == selected && t != nullptr, over = i == hover || (dragging && i == to);
        const auto box = poly ({ { r.getX() + 9, r.getY() }, { r.getRight() - 9, r.getY() }, { r.getRight(), r.getY() + 9 }, { r.getRight(), r.getBottom() - 9 }, { r.getRight() - 9, r.getBottom() }, { r.getX() + 9, r.getBottom() }, { r.getX(), r.getBottom() - 9 }, { r.getX(), r.getY() + 9 } });
        g.setColour (line.withAlpha (sel ? 0.24f : over ? 0.14f : t != nullptr ? 0.07f : 0.02f)); g.fillPath (box); if (sel) glow (g, box, line, 1.6f, 0.8f); else { g.setColour (line.withAlpha (t != nullptr ? 0.6f : 0.25f)); g.strokePath (box, PathStrokeType (1.1f)); }
        if (t == nullptr) { g.setColour (dim.withAlpha (over ? 1.0f : 0.5f)); g.setFont (font (26)); g.drawText ("+", r.withTrimmedBottom (12), Justification::centred); g.setFont (font (12.5f)); g.drawText ("Add", r.removeFromBottom (24), Justification::centred); continue; }
        drawEye (g, lamp (i).getCentre(), 7, on && rackOn ? eye : wire, on ? 0.9f : 0.0f); sign (g, r.reduced (r.getWidth() * 0.24f, 0).withTrimmedTop (20).withTrimmedBottom (30), *t, (on ? line : dim).withAlpha (on ? 1.0f : 0.5f));
        g.setColour (on ? text : dim); g.setFont (font (13, sel)); g.drawFittedText (t->name, r.removeFromBottom (28).reduced (4, 0).toNearestInt(), Justification::centred, 2, 0.75f);
        if (i + 1 < numSlots) { g.setColour (line.withAlpha (0.5f)); g.fillRect (cell (i).getRight() - 3, cell (i).getCentreY(), 6.0f, 1.4f); }
    }
}
void RackStrip::choose (int slot)
{
    PopupMenu m; std::map<String, PopupMenu> by; StringArray order; for (auto& t : fxTypes()) { if (! order.contains (t.family)) order.add (t.family); by[t.family].addItem (t.id, t.name, true, proc.slotType (slot) == t.id); }
    static const std::map<String, String> plain { { "Echo", "Echo and delay" }, { "Filter", "Filter" }, { "Space", "Reverb and space" }, { "Movement", "Movement and doubling" }, { "Drive", "Drive and dirt" }, { "Machine", "Machines and glitches" } };
    for (auto& f : order) m.addSubMenu (plain.count (f) ? plain.at (f) : f, by[f]);
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (cell (hover >= 0 ? hover : 0).toNearestInt())).withParentComponent (getTopLevelComponent()), [safe = SafePointer<RackStrip> (this), slot] (int r) { if (safe == nullptr || r <= 0) return; safe->proc.mark(); safe->proc.setSlotType (slot, r); safe->proc.setValue ("fx_on", 1); if (safe->onSelect) safe->onSelect (slot); });
}
void RackStrip::mouseDown (const MouseEvent& e)
{
    from = placeAt (e.position); to = -1; dragging = false; const int s = proc.rackOrder()[(size_t) from]; const bool full = proc.slotType (s) != 0;
    if (e.mods.isPopupMenu() && full)
    {
        PopupMenu m; m.addItem (1, "Change effect"); m.addItem (2, proc.slotValue (s, SlotOn) > 0.5f ? "Switch off" : "Switch on"); m.addItem (3, "Starting values"); m.addItem (4, "Remove"); from = -1;
        m.showMenuAsync (PopupMenu::Options().withMousePosition().withParentComponent (getTopLevelComponent()), [safe = SafePointer<RackStrip> (this), s] (int r) { if (safe == nullptr || r <= 0) return; auto& p = safe->proc; if (r == 1) return safe->choose (s); p.mark(); if (r == 2) p.setSlot (s, SlotOn, p.slotValue (s, SlotOn) > 0.5f ? 0.0f : 1.0f); if (r == 3) p.setSlotType (s, p.slotType (s)); if (r == 4) p.setSlotType (s, 0); if (safe->onSelect) safe->onSelect (r == 4 ? -1 : s); }); return;
    }
    if (full && lamp (from).contains (e.position)) { proc.mark(); proc.setSlot (s, SlotOn, proc.slotValue (s, SlotOn) > 0.5f ? 0.0f : 1.0f); from = -1; repaint(); return; }
    if (full && onSelect) onSelect (s);
}
void RackStrip::mouseDrag (const MouseEvent& e) { if (from < 0 || proc.slotType (proc.rackOrder()[(size_t) from]) == 0) return; if (e.getDistanceFromDragStart() > 8) dragging = true; if (dragging) { to = placeAt (e.position); repaint(); } }
void RackStrip::mouseUp (const MouseEvent& e)
{
    const int a = from; from = -1; if (a < 0) return; const int s = proc.rackOrder()[(size_t) a];
    if (dragging) { dragging = false; if (to >= 0 && to != a) { proc.mark(); proc.moveSlot (s, to); } } else if (proc.slotType (s) == 0 && getLocalBounds().toFloat().contains (e.position)) { hover = a; choose (s); } to = -1; repaint();
}

// ------------------------------------------------------------------ pictures
int FxPic::dragKnob() const
{
    if (slot < 0) return -1; const auto* t = fxType (proc.slotType (slot)); if (t == nullptr) return -1; const String f (t->family); for (auto* n : f == "Echo" ? std::vector<const char*> { "Time", "First", "Length" } : f == "Filter" ? std::vector<const char*> { "Frequency", "Note", "Vowel" } : f == "Space" ? std::vector<const char*> { "Decay", "Swell", "Length" } : f == "Movement" ? std::vector<const char*> { "Pitch", "Shift", "Speed", "Fast", "Detune" } : f == "Machine" ? std::vector<const char*> { "Time", "Note", "Slow down", "Shimmer", "Reach", "Gaps" } : f == "Place" ? std::vector<const char*> { "Distance", "Angle" } : std::vector<const char*> { "Drive", "Rate" }) if (const int i = voculator::find (*t, n); i >= 0) return i; return -1;
}
void FxPic::mouseMove (const MouseEvent&) { setMouseCursor (dragKnob() >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor); }
void FxPic::mouseDown (const MouseEvent& e) { const int k = dragKnob(); if (k < 0) return; proc.mark(); last = e.position; at = proc.slotValue (slot, SlotKnob + k); proc.slotParam (slot, SlotKnob + k)->beginChangeGesture(); dragging = true; }
void FxPic::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return; const int k = dragKnob(); if (k < 0) return; const auto* t = fxType (proc.slotType (slot)); at = jlimit (0.0f, 1.0f, at + (e.position.x - last.x) / (float) jmax (200, getWidth())); last = e.position; const int beat = voculator::find (*t, "Beat");
    if (beat >= 0 && (String (t->knobs[(size_t) k].name) == "Time" || String (t->knobs[(size_t) k].name) == "Speed")) proc.setSlot (slot, SlotKnob + beat, 0);        // dragging means you want it free
    proc.slotParam (slot, SlotKnob + k)->setValueNotifyingHost (at); repaint();
}
void FxPic::mouseUp (const MouseEvent&) { if (dragging && slot >= 0) if (const int k = dragKnob(); k >= 0) proc.slotParam (slot, SlotKnob + k)->endChangeGesture(); dragging = false; }

static double moveBy (const Processor& p, const FxType& t, const float* v, double phase, double* depth = nullptr)      // where the sweep is now
{
    const int by = voculator::find (t, "Moved by"), d = voculator::find (t, "Depth"), sh = voculator::find (t, "Shape"); if (depth != nullptr) *depth = d >= 0 ? v[d] : 0; if (by >= 0 && v[by] == 0) return 0; if (by >= 0 && v[by] == 2) return p.voiceLevel.load();
    const double u = phase - std::floor (phase); switch (sh >= 0 ? (int) v[sh] : 0) { case 1: return u < 0.25 ? 4 * u : u < 0.75 ? 2 - 4 * u : 4 * u - 4; case 2: return 2 * u - 1; case 3: return 1 - 2 * u; case 4: return u < 0.5 ? 1 : -1; case 5: { Random r ((int) std::floor (phase) * 7919 + 3); return r.nextDouble() * 2 - 1; } default: return std::sin (2 * pi * u); }
}
void FxPic::echoes (Graphics& g, Rect r, const FxType& t, const float* v)
{
    const Clock c { proc.tempo.load(), 0, false }; const auto& th = theme (FxPageId); std::vector<std::pair<double, float>> hits; double total = 1;
    if (t.id == MultiTap) { for (int i = 0; i < 3; ++i) hits.push_back ({ v[i] * 0.001, std::pow (0.8f, (float) i) }); total = jmax (v[0], v[1], v[2]) * 0.0012; }
    else if (t.id == MetalTube) { for (int i = 1; i < 14; ++i) hits.push_back ({ v[0] * 0.001 * i, std::pow (v[1] * 0.01f, (float) i) }); total = 0.09; }
    else { const double T = noteSeconds ((int) v[0], v[1] * 0.001, c); float a = 0.9f; for (int i = 1; i < 12 && a > 0.05f; ++i) { hits.push_back ({ T * i, jmin (0.95f, a) }); a *= v[2] * 0.01f; } total = jlimit (0.5, 6.0, T * jlimit (2.2, 6.4, (double) hits.size() + 0.4)); }
    auto X = [&] (double s) { return r.getX() + r.getHeight() * 0.42f + (float) (s / total) * (r.getWidth() - r.getHeight() * 0.65f); }; const float base = r.getBottom() - 26;
    g.setColour (grid); const double stepS = total > 3 ? 1 : total > 1 ? 0.25 : total > 0.3 ? 0.1 : 0.01; g.setFont (font (12.5f)); for (double s = 0; s <= total * 1.02; s += stepS) { g.setColour (grid); g.fillRect (X (s), r.getY() + 6, 1.0f, base - r.getY()); g.setColour (dim); g.drawText (s < 1e-6 ? String ("Now") : stepS >= 0.25 ? String (s, 2) + " s" : String (roundToInt (s * 1000)) + " ms", Rect (X (s) - 30, base + 6, 60, 15), Justification::centred); }
    // Copies of the robot walking away, furthest first
    for (int i = (int) hits.size(); --i >= 0;) { const auto [s, a] = hits[(size_t) i]; if (s > total) continue; const float h = (base - r.getY()) * (0.30f + 0.52f * a), x = X (s); const bool rev = t.id == ReverseEcho; Face f; f.eyes = { a, a, a }; f.mouth = a * proc.voiceLevel.load(); const float off = t.id == PingPong ? (i % 2 ? 0.18f : -0.12f) * h : 0; Graphics::ScopedSaveState st (g); g.beginTransparencyLayer (jlimit (0.12f, 0.9f, a)); if (rev) g.addTransform (AffineTransform::scale (-1, 1, x, 0)); drawBot (g, Rect (h * 0.9f, h).withCentre ({ x, base - h * 0.5f - 4 + jmax (off, -20.0f) }), f, th, 1.2f); g.endTransparencyLayer(); }
    Face f; f.eyes = { 0.9f, 0.9f, 0.9f }; f.mouth = proc.voiceLevel.load(); const float h = (base - r.getY()) * 0.9f; drawBot (g, Rect (h * 0.9f, h).withCentre ({ X (0), base - h * 0.5f - 2 }), f, theme (FinishPageId), 1.4f);
}
void FxPic::filter (Graphics& g, Rect r, const FxType& t, const float* v)
{
    double depth = 0; const double w = moveBy (proc, t, v, phase, &depth); auto X = [&] (double f) { return r.getX() + (float) (std::log (f / 20) / std::log (1000.0)) * r.getWidth(); }; auto Y = [&] (double d) { return jmap ((float) jlimit (-48.0, 24.0, d), -48.0f, 24.0f, r.getBottom() - 18, r.getY() + 4); };
    g.setFont (font (12.5f)); for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 }) { g.setColour (grid); g.fillRect (X (f), r.getY(), 1.0f, r.getHeight() - 18); g.setColour (dim); g.drawText (f < 1000 ? String ((int) f) : String ((int) (f / 1000)) + "k", Rect (X (f) - 20, r.getBottom() - 16, 40, 15), Justification::centred); } g.setColour (wire); g.fillRect (r.getX(), Y (0), r.getWidth(), 1.0f);
    auto curve = [&] (double move) { Path p; const int n = (int) r.getWidth() / 2; double hz_[5], a[5], bw[5]; if (t.id == Vowel) FilterFx::vowel (v[0] + v[6] * move, std::exp2 (v[2] / 12), hz_, a, bw); const double fc = std::clamp (v[0] * std::exp2 (depth * move), 20.0, 20000.0), q = 0.6 * std::pow (30.0, v[1] * 0.01), note = 440 * std::exp2 ((v[0] + 6 * depth * move - 69) / 12);
        for (int i = 0; i <= n; ++i)
        {
            const double f = 20 * std::pow (1000.0, i / (double) n); double m = 0; using C = std::complex<double>;
            if (t.id == Vowel) { C s = 0; for (int k = 0; k < 5; ++k) { const C u (0, f / hz_[k]); const double kq = bw[k] * 100 / v[1] / hz_[k]; s += (k & 1 ? -1.0 : 1.0) * a[k] * kq * u / (u * u + kq * u + 1.0); } m = 2.4 * std::abs (s); }
            else if (t.id == CombFx) { const double ring = v[1] * 0.01; m = std::sqrt (1 - ring * ring) / std::abs (1.0 - ring * std::exp (C (0, -2 * pi * f / note))); }
            else { const C u (0, f / fc); auto H = [&] (double Q) { const C den = u * u + u / Q + 1.0; return t.id == LowPass ? 1.0 / den : t.id == HighPass ? u * u / den : u / Q / den; }; C h = H (v[2] > 0.5f ? jmax (0.54, q) : q); const double trim = t.id == LowPass || t.id == HighPass ? 1 / std::sqrt (jmax (1.0, q)) : 1; C h2 = v[2] > 0.5f ? H (0.8) : C (1); if (t.id == NotchFx) { h = 1.0 - h; h2 = v[2] > 0.5f ? 1.0 - h2 : C (1); } m = std::abs (h * h2) * trim; }
            const Point<float> pt (r.getX() + (float) i * r.getWidth() / (float) n, Y (toDb (m))); if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        } return p; };
    if (w != 0 || depth != 0) { g.setColour (dim.withAlpha (0.35f)); if (const int by = voculator::find (t, "Moved by"); by >= 0 && v[by] > 0) { g.strokePath (curve (1), PathStrokeType (1)); g.strokePath (curve (v[by] == 1 ? -1 : 0), PathStrokeType (1)); } }
    auto p = curve (w); auto fill = p; fill.lineTo (r.getRight(), r.getBottom() - 18); fill.lineTo (r.getX(), r.getBottom() - 18); fill.closeSubPath(); g.setColour (line.withAlpha (0.14f)); g.fillPath (fill); glow (g, p, line, 2);
    if (t.id != Vowel && t.id != CombFx) drawEye (g, { X (std::clamp (v[0] * std::exp2 (depth * w), 20.0, 20000.0)), Y (0) }, 12, eye, 0.8f); if (t.id == Vowel) { const char* n[] { "A", "E", "I", "O", "U" }; const double at_ = std::clamp (v[0] + v[6] * w, 0.0, 4.0); for (int i = 0; i < 5; ++i) { const float x = r.getX() + r.getWidth() * (0.3f + 0.1f * (float) i), near_ = (float) jmax (0.0, 1 - std::abs (at_ - i)); g.setColour (dim.interpolatedWith (eye, near_)); g.setFont (font (22 + 14 * near_, true)); g.drawText (n[i], Rect (50, 50).withCentre ({ x, r.getY() + 34 }), Justification::centred); } }
}
void FxPic::space (Graphics& g, Rect r, const FxType& t, const float* v)
{
    const bool cloud = t.id == ReverseVerb || t.id == GatedVerb; const float len = cloud ? v[0] * 0.001f : t.id == FileVerb ? 2.0f : v[0], wait = cloud ? 0 : v[t.id == FileVerb ? 0 : 2] * 0.001f, total = jlimit (0.4f, 12.0f, len * 1.15f + wait); Random rnd (7); const float base = r.getBottom() - 20;
    if (t.id == FileVerb) { g.setColour (text); g.setFont (font (20, true)); const auto n = proc.spaceName (slot); g.drawFittedText (n.isEmpty() ? String ("Press Load file and choose an impulse response") : n, r.toNearestInt().reduced (20), Justification::centred, 2); if (n.isEmpty()) return; g.setOpacity (1); }
    g.setFont (font (12.5f)); const float st = total > 6 ? 2.0f : total > 2.5f ? 1.0f : total > 1 ? 0.25f : 0.1f; for (float s = 0; s < total; s += st) { const float x = r.getX() + s / total * r.getWidth(); g.setColour (grid); g.fillRect (x, r.getY(), 1.0f, base - r.getY()); g.setColour (dim); g.drawText (String (s, st < 1 ? 2 : 0) + " s", Rect (x + 2, base + 3, 60, 15), Justification::left); }
    const float hiCut = cloud ? v[2] : v[t.id == FileVerb ? 1 : 3], bright = jmap (std::log2 (hiCut / 500), 0.f, 5.3f, 0.4f, 1.0f);
    for (float x = 0; x < r.getWidth(); x += 4) { const float s = x / r.getWidth() * total - wait; if (s < 0) continue; const float u = s / jmax (0.01f, len); const float d = t.id == ReverseVerb ? (u > 1 ? -99.0f : -v[1] * (1 - u)) : t.id == GatedVerb ? (u > 1 ? -99.0f : -v[1] * u) : -60 * u, a = jlimit (0.0f, 1.0f, 1 + (d - 6 * rnd.nextFloat()) / 60), hh = a * (base - r.getY()) * 0.94f, dark = t.id <= DarkVerb ? jmax (0.25f, 1 - u * 1.4f) : 1.0f; g.setColour (line.withMultipliedBrightness (bright).withMultipliedAlpha ((0.3f + 0.7f * a) * (t.id == FileVerb ? 0.25f : 1.0f))); g.fillRect (r.getX() + x, base - hh, 2.4f, hh); g.setColour (eye.withMultipliedAlpha (0.65f * dark * a * (t.id == FileVerb ? 0.25f : 1.0f))); g.fillRect (r.getX() + x, base - hh, 2.4f, 2.4f); }
    g.setColour (Colours::white); g.fillRect (r.getX(), r.getY() + 4, 3.0f, base - r.getY() - 4);
}
void FxPic::movement (Graphics& g, Rect r, const FxType& t, const float* v)
{
    g.setColour (grid); g.fillRect (r.getX(), r.getCentreY(), r.getWidth(), 1.0f); const int d = voculator::find (t, "Depth"), de = voculator::find (t, "Detune"); const float amount = d >= 0 ? jmin (1.0f, v[d] / t.knobs[(size_t) d].hi) : de >= 0 ? v[de] / 30 : 0.7f; const float H = r.getHeight() * 0.42f * jmax (0.08f, amount);
    if (t.id == RingMod || t.id == FreqShift)
    {
        const float f = t.id == RingMod ? v[0] : std::abs (v[0] + v[3]) * 0.4f; Path p, e; const float k = jlimit (1.0f, 60.0f, f / 6); for (int i = 0; i <= 600; ++i) { const float u = (float) i / 600, m = std::sin (6.2832f * (k * u - (float) phase * 0.3f)), y = (t.id == RingMod && v[1] > 0.5f ? (m > 0 ? 1.0f : -1.0f) : m), s = std::sin (6.2832f * 24 * u); const Point<float> a (r.getX() + u * r.getWidth(), r.getCentreY() - y * s * r.getHeight() * 0.42f), b (a.x, r.getCentreY() - y * r.getHeight() * 0.42f); if (i == 0) { p.startNewSubPath (a); e.startNewSubPath (b); } else { p.lineTo (a); e.lineTo (b); } } g.setColour (eye.withAlpha (0.7f)); g.strokePath (e, PathStrokeType (1.4f)); glow (g, p, line, 1.5f); return;
    }
    if (t.id == Rotary) { const auto c = r.getCentre(); const float R = r.getHeight() * 0.4f; for (int i = 0; i < 2; ++i) { const float a = (float) (phase * (i ? 0.83 : 1.0)) * 6.2832f, q = R * (i ? 0.55f : 1.0f); const Point<float> m (c.x + (i ? R * 2.4f : -R * 1.2f), c.y); g.setColour (wire); g.strokePath (ngon (m, q, 14, 0.2244f), PathStrokeType (1.5f)); const Point<float> tip (m.x + std::cos (a) * q, m.y + std::sin (a) * q); Path horn = poly ({ m, { m.x + std::cos (a - 0.35f) * q, m.y + std::sin (a - 0.35f) * q }, { m.x + std::cos (a + 0.35f) * q, m.y + std::sin (a + 0.35f) * q } }); glow (g, horn, i ? line : eye, 1.8f); g.setColour (dim); g.setFont (font (13)); g.drawText (i ? "Drum" : "Horn", Rect (80, 16).withCentre ({ m.x, r.getBottom() - 8 }), Justification::centred); (void) tip; } return; }
    const int copies = t.id == Doubler ? 2 : t.id == Chorus ? 2 * ((int) v[2] + 1) : 1; const double cycles = 3;
    for (int c = 0; c < copies; ++c) { Path p; const double off = c * 0.4 / copies * (t.id == Doubler ? 2 : 1); for (int i = 0; i <= 300; ++i) { const float u = (float) i / 300; const double at_ = phase + off + (u - 0.5) * cycles, m = moveBy (proc, t, v, at_); const Point<float> q (r.getX() + u * r.getWidth(), r.getCentreY() - (float) m * H); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } glow (g, p, (c & 1 ? eye : line).withAlpha (copies > 2 ? 0.7f : 1.0f), 1.8f, 0.7f); const double now = moveBy (proc, t, v, phase + off); drawEye (g, { r.getCentreX(), r.getCentreY() - (float) now * H }, 10, c & 1 ? line : eye, 0.9f); }
    if (t.id == AutoPan) { g.setColour (dim); g.setFont (font (13)); g.drawText ("Right", r.removeFromTop (16), Justification::left); g.drawText ("Left", r.removeFromBottom (16), Justification::left); }
}
void FxPic::drive (Graphics& g, Rect r, const FxType& t, const float* v)
{
    Path w, d; const float mid = r.getCentreY(), H = r.getHeight() * 0.42f; const float dr = v[0] * 0.01f; g.setColour (grid); g.fillRect (r.getX(), mid, r.getWidth(), 1.0f); float hold = 0; const int every = t.id == Crusher ? jlimit (1, 40, (int) (48000 / v[1])) : 1; const float q = t.id == Crusher ? std::exp2 (jmin (7.0f, v[0] - 1)) : 1;
    for (int i = 0; i <= 480; ++i) { const float u = (float) i / 480, s = std::sin (u * 18.85f) * (0.55f + 0.4f * std::sin (u * 3.1416f)); float y = s; if (t.id == Crusher) { if (i % every == 0) hold = std::round (s * q) / q; y = hold; } else { const float k = t.id == Fuzz ? 6 + 90 * dr * dr : t.id == Tube ? 1 + 14 * dr * dr : 1 + 7 * dr * dr, b = t.id == Tube ? v[1] * 0.007f : t.id == Fuzz ? 0.3f : 0; y = (std::tanh (k * s + b) - std::tanh (b)) / jmax (0.4f, std::tanh (k * 0.9f)); } const Point<float> a (r.getX() + u * r.getWidth(), mid - jlimit (-1.1f, 1.1f, y) * H), b (a.x, mid - s * H); if (i == 0) { w.startNewSubPath (a); d.startNewSubPath (b); } else { w.lineTo (a); d.lineTo (b); } }
    g.setColour (dim.withAlpha (0.5f)); g.strokePath (d, PathStrokeType (1.2f)); glow (g, w, line, 2);
}
static Path wave (Rect r, int points, const std::function<float (float)>& f) { Path p; for (int i = 0; i <= points; ++i) { const float u = (float) i / (float) points; const Point<float> q (r.getX() + u * r.getWidth(), r.getCentreY() - f (u) * r.getHeight() * 0.42f); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; }
static float word (float u) { return std::sin (u * 210) * std::pow (std::abs (std::sin (u * 9.4f)), 0.8f) * (0.6f + 0.4f * std::sin (u * 23)); }       // looks like speech
static float hash (int i) { const float v = std::sin ((float) i * 12.9898f) * 43758.547f; return v - std::floor (v); }
void FxPic::machine (Graphics& g, Rect r, const FxType& t, const float* v)
{
    const auto& th = theme (FxPageId); const float loud = proc.voiceLevel.load(); g.setFont (font (13)); auto say = [&] (const String& s, Rect q, Colour c) { g.setColour (c); g.setFont (font (14)); g.drawFittedText (s, q.toNearestInt(), Justification::centred, 1); };
    if (t.id == TalkBox)
    {
        const float h = r.getHeight(); auto mid = Rect (h * 0.95f, h * 0.94f).withCentre (r.getCentre()); auto a = r.withRight (mid.getX() - 6), b = r.withLeft (mid.getRight() + 6); const float n = jlimit (5.0f, 22.0f, 8 * std::exp2 ((v[1] + v[2] - 45) / 24)); const bool pulse = v[4] > 0.5f;
        glow (g, wave (a, 600, [&] (float u) { float p = u * n - (float) phase; p -= std::floor (p); return 0.75f * (pulse ? (p < 0.5f ? 1.0f : -1.0f) : 2 * p - 1); }), line, 1.7f); Face f; f.eyes = { 0.5f + loud * 0.5f, 0.5f + loud * 0.5f, 0.5f + loud * 0.5f }; f.mouth = jmax (0.25f, loud); drawBot (g, mid, f, th, 1.5f);
        glow (g, wave (b, 600, [&] (float u) { float p = u * n - (float) phase; p -= std::floor (p); const float m = 0.5f + 0.5f * std::sin (u * 9 - (float) phase * 0.7f); return 0.9f * std::exp (-3.0f * p) * std::sin (6.2832f * p * (2 + 3 * m)); }), eye, 1.7f); say ("Synthesizer", a.removeFromBottom (18), dim); say ("Shaped by your mouth", b.removeFromBottom (18), dim);
    }
    else if (t.id == Stutter)
    {
        static constexpr int times[] { 2, 3, 4, 6, 8 }; const int count = times[jlimit (0, 4, (int) v[2])], cells = count + 4; const float w = r.getWidth() / (float) cells; const bool hold = v[5] > 0.5f; const int now = (int) std::floor (phase * 4) % cells;
        for (int i = 0; i < cells; ++i) { auto c = Rect (r.getX() + w * (float) i, r.getY() + 18, w, r.getHeight() - 36); const bool rep = i >= 2 && i < 2 + count; const float a = rep ? std::pow (10.0f, -v[4] * (float) (i - 2) / 20) : 1.0f; const int piece = rep ? 2 : i > 2 ? i - count + 1 : i; if (rep) { g.setColour (line.withAlpha (i == now ? 0.22f : 0.09f)); g.fillRect (c.reduced (2, 0)); } g.setColour (grid); g.fillRect (c.getX(), c.getY(), 1.0f, c.getHeight()); const auto p = wave (c, 160, [&] (float u) { return a * word (((float) piece + u) * 0.16f + 0.05f); }); if (rep) glow (g, p, i == 2 ? eye : line, 1.6f); else { g.setColour (dim); g.strokePath (p, PathStrokeType (1.3f)); } }
        say (hold ? "Holding: this piece goes round" : v[3] < 0.5f ? "Waits for Hold" : pct (v[3]) + " of the time", Rect (r.getX() + 2 * w, r.getY(), w * (float) count, 17), hold ? eye : text);
    }
    else if (t.id == TapeStop)
    {
        const bool stop = v[0] > 0.5f; const float R = jmin (r.getHeight() * 0.36f, r.getWidth() * 0.085f); auto left = r.removeFromLeft (R * 5.2f); if (! stop) reel += (phase - reelAt) * 2; reelAt = phase;
        for (int i = 0; i < 2; ++i) { const Point<float> c (left.getX() + R * (1.2f + 2.5f * (float) i), left.getCentreY()); glow (g, ngon (c, R, 14, 0.2244f), stop ? dim : line, 1.6f, stop ? 0.3f : 1.0f); for (int k = 0; k < 3; ++k) { const float a = (float) reel + (float) k * 2.0944f; g.setColour (stop ? dim : eye); g.drawLine ({ c, { c.x + std::cos (a) * R * 0.8f, c.y + std::sin (a) * R * 0.8f } }, 2.0f); } g.setColour (ground); g.fillEllipse (Rect (R * 0.4f, R * 0.4f).withCentre (c)); g.setColour (stop ? dim : eye); g.drawEllipse (Rect (R * 0.4f, R * 0.4f).withCentre (c), 1.4f); }
        auto c = r.withTrimmedLeft (20).withTrimmedBottom (20); const float total = 0.4f + v[1] + 0.35f + v[2] + 0.4f; auto X = [&] (float s) { return c.getX() + s / total * c.getWidth(); }; Path p; for (int i = 0; i <= 400; ++i) { const float s = total * (float) i / 400; float q = s < 0.4f ? 1.0f : s < 0.4f + v[1] ? std::pow (1 - (s - 0.4f) / v[1], v[3]) : s < 0.75f + v[1] ? 0.0f : jmin (1.0f, (s - 0.75f - v[1]) / v[2]); const Point<float> z (X (s), c.getBottom() - q * (c.getHeight() - 8)); if (i == 0) p.startNewSubPath (z); else p.lineTo (z); }
        g.setColour (grid); g.fillRect (c.getX(), c.getBottom(), c.getWidth(), 1.0f); for (float s : { 0.4f, 0.75f + v[1] }) g.fillRect (X (s), c.getY(), 1.0f, c.getHeight()); glow (g, p, line, 2.2f); auto tag = [&] (const char* s, float at_) { g.setColour (dim); g.setFont (font (13)); g.drawText (s, Rect (X (at_) + 4, c.getBottom() + 3, 80, 16), Justification::left); }; tag ("Stop on", 0.4f); tag ("Stop off", 0.75f + v[1]);
    }
    else if (t.id == Freeze)
    {
        const bool hold = v[0] > 0.5f; auto c = r.withTrimmedBottom (22); const int bars = 64; const float w = c.getWidth() / (float) bars; for (int i = 0; i < bars; ++i) { const float u = (float) i / bars, shape = (std::exp (-std::pow ((u - 0.18f) * 7, 2.0f)) + 0.7f * std::exp (-std::pow ((u - 0.42f) * 8, 2.0f)) + 0.35f * std::exp (-std::pow ((u - 0.68f) * 8, 2.0f))) * (i % 4 == 0 ? 1.0f : 0.35f), move = hold ? 1 + v[1] * 0.004f * std::sin ((float) phase * 9 + (float) i * 2.4f) : 0.55f + 0.45f * std::sin ((float) phase * 5 + (float) i * 0.7f), h = jmax (2.0f, shape * move * c.getHeight() * 0.92f); g.setColour ((hold ? eye : line).withAlpha (hold ? 0.95f : 0.45f)); g.fillRect (c.getX() + w * (float) i + 1, c.getBottom() - h, w - 2, h); }
        say (hold ? "Holding this moment" : "Turn Hold on during a vowel", r.removeFromBottom (18), hold ? eye : text);
    }
    else if (t.id == Grains)
    {
        const float h = r.getHeight() * 0.92f; auto who = Rect (h * 0.95f, h).withCentre (r.getCentre()); const int n = jlimit (6, 90, (int) (v[1] * (0.35f + v[0] * 0.004f)) + 6);
        for (int i = 0; i < n; ++i) { float life = hash (i) + (float) phase * (0.12f + 0.1f * hash (i + 900)); const int lap = (int) std::floor (life); life -= (float) lap; const int s = i * 131 + lap * 17; const float a = std::sin (life * 3.1416f), pan = (hash (s) * 2 - 1) * jmax (0.15f, v[6] * 0.01f), up = (hash (s + 5) * 2 - 1) * 0.38f - (v[3] + (hash (s + 8) * 2 - 1) * v[4]) / 90, size = 4 + std::sqrt (v[0]) * 0.9f * (0.6f + 0.6f * hash (s + 3)); const Point<float> c (r.getCentreX() + pan * r.getWidth() * 0.47f, jlimit (r.getY() + 8, r.getBottom() - 8, r.getCentreY() + up * r.getHeight())); const bool back = hash (s + 11) * 100 < v[5]; g.setColour ((back ? eye : line).withAlpha (0.75f * a)); g.fillPath (ngon (c, size * (0.4f + 0.6f * a), 6, life * 2)); }
        Face f; f.eyes = { 0.8f, 0.8f, 0.8f }; f.mouth = loud; drawBot (g, who, f, th, 1.5f); if (v[9] > 0.5f) say ("Not listening: playing what it has", r.removeFromTop (17), eye);
    }
    else
    {
        const float seconds = 3, mean = 0.0005f * (v[1] + v[2]); float s = 0.15f; int i = 0; std::vector<std::pair<float, float>> gaps; while (s < seconds && i < 60) { const float len = 0.001f * (jmin (v[1], v[2]) + std::abs (v[2] - v[1]) * hash (i * 3 + 1)); gaps.push_back ({ s / seconds, (s + len) / seconds }); s += len + jmax (0.01f, (1 / v[0] - mean) * 2 * hash (i * 7 + 2)); ++i; } const int fill = (int) v[4]; const float keep = v[3] > 59.9f ? 0.0f : std::pow (10.0f, -v[3] / 20);
        for (auto& q : gaps) { g.setColour (eye.withAlpha (0.12f)); g.fillRect (Rect (r.getX() + q.first * r.getWidth(), r.getY(), jmax (1.0f, (q.second - q.first) * r.getWidth()), r.getHeight())); }
        glow (g, wave (r, 1600, [&] (float u) { for (auto& q : gaps) if (u >= q.first && u < q.second) return fill == 1 ? 0.45f * std::sin (u * 900) : fill == 2 ? 0.25f * (hash ((int) (u * 1600)) * 2 - 1) : keep * word (u * 1.6f); return word (u * 1.6f); }), line, 1.5f);
    }
}
void FxPic::place (Graphics& g, Rect r, const FxType& t, const float* v)
{
    const auto& th = theme (FxPageId); Face f; f.eyes = { 0.9f, 0.9f, 0.9f }; f.mouth = proc.voiceLevel.load();
    if (t.id == Distance)
    {
        auto X = [&] (float m) { return r.getX() + r.getHeight() * 0.3f + std::log (m / 0.2f) / std::log (300.0f) * (r.getWidth() - r.getHeight() * 0.75f); }; const float base = r.getBottom() - 22, horizon = r.getY() + r.getHeight() * 0.30f; g.setFont (font (13));
        for (float m : { 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 60.0f }) { g.setColour (grid); g.fillRect (X (m), r.getY(), 1.0f, base - r.getY()); g.setColour (dim); g.drawText (String (valueText (Metres, m)), Rect (X (m) - 30, base + 4, 60, 16), Justification::centred); }
        const float d = v[0], u = std::log (d / 0.2f) / std::log (300.0f), h = (base - r.getY()) * (0.98f - 0.68f * u), y = lerp ((double) base, (double) horizon + h, 0.75 * u); if (v[1] > 1) for (int i = 5; --i >= 0;) { const float q = h * (0.6f + 0.32f * (float) i); g.setColour (line.withAlpha (0.004f * v[1] * (0.35f + u) * (1 - 0.17f * (float) i))); g.strokePath (ngon ({ X (d), y - h * 0.5f }, q, 14, 0.2244f), PathStrokeType (1.6f)); }
        drawBot (g, Rect (h * 0.95f, h).withCentre ({ X (d), y - h * 0.5f }), f, th, jmax (0.8f, 1.7f - u)); return;
    }
    // Seen from above, you in the middle, nose up
    auto side = r.removeFromRight (r.getWidth() * 0.26f); const auto c = r.getCentre(); const float R = r.getHeight() * 0.36f, W = jmin (R * 2.6f, r.getWidth() * 0.5f - 62); const int by = (int) v[2]; const double turn = by == 1 ? 360 * phase : by == 2 ? 80 * std::sin (2 * pi * phase) : 0; const float az = (float) ((v[0] + turn) * pi / 180), el = v[1] * 0.0174533f;
    g.setColour (grid); g.drawEllipse (Rect (W * 2, R * 2).withCentre (c), 1.4f); g.setColour (dim); g.setFont (font (13)); g.drawText ("Front", Rect (60, 16).withCentre ({ c.x, r.getY() + 5 }), Justification::centred); g.drawText ("Behind", Rect (60, 16).withCentre ({ c.x, r.getBottom() - 5 }), Justification::centred); g.drawText ("Left", Rect (60, 16).withCentre ({ c.x - W + 26, c.y }), Justification::centred); g.drawText ("Right", Rect (60, 16).withCentre ({ c.x + W - 28, c.y }), Justification::centred);
    const float H = R * 0.42f; glow (g, ngon (c, H, 14, 0.2244f), text, 1.5f, 0.5f); glow (g, poly ({ { c.x - H * 0.25f, c.y - H * 0.95f }, { c.x, c.y - H * 1.35f }, { c.x + H * 0.25f, c.y - H * 0.95f } }), text, 1.5f, 0.5f); g.setColour (text); for (float s : { -1.0f, 1.0f }) g.fillRect (Rect (H * 0.22f, H * 0.7f).withCentre ({ c.x + s * H * 1.1f, c.y }));
    const Point<float> m (c.x + std::sin (az) * W, c.y - std::cos (az) * R); g.setColour (line.withAlpha (0.35f)); g.drawLine ({ c, m }, 1.2f); const float b = R * 0.8f; f.eyes = { 0.9f, 0.9f, 0.9f }; drawBot (g, Rect (b * 0.95f, b).withCentre (m), f, th, 1.2f);
    const Point<float> e (side.getX() + 24, side.getCentreY() + R * 0.35f); g.setColour (grid); g.fillRect (e.x, e.y, side.getWidth() - 40, 1.0f); const float L = jmin (side.getWidth() - 60, R * 1.25f); const Point<float> q (e.x + std::cos (el) * L, e.y - std::sin (el) * L); g.setColour (line.withAlpha (0.6f)); g.drawLine ({ e, q }, 1.6f); drawEye (g, q, 9, eye, 0.9f); g.setColour (dim); g.drawText ("Ear level", Rect (e.x, e.y + 4, 90, 16), Justification::left);
}
void FxPic::paint (Graphics& g)
{
    use (*this); g.fillAll (ground); auto r = getLocalBounds().toFloat().reduced (12, 10); const auto* t = slot >= 0 ? fxType (proc.slotType (slot)) : nullptr;
    if (t == nullptr) { g.setColour (dim); g.setFont (font (18)); g.drawFittedText ("Click a slot above to add an effect", r.toNearestInt(), Justification::centred, 2); }
    else
    {
        float v[numFxKnobs]; values (proc, slot, *t, v); const bool on = proc.slotValue (slot, SlotOn) > 0.5f && proc.sectionOn (FxPageId); if (! on) g.beginTransparencyLayer (0.45f);
        const String f (t->family); if (f == "Echo") echoes (g, r, *t, v); else if (f == "Filter") filter (g, r, *t, v); else if (f == "Space") space (g, r, *t, v); else if (f == "Movement") movement (g, r, *t, v); else if (f == "Machine") machine (g, r, *t, v); else if (f == "Place") place (g, r, *t, v); else drive (g, r, *t, v); if (! on) g.endTransparencyLayer();
    }
    auto b = getLocalBounds().toFloat().reduced (1); glow (g, poly ({ { b.getX() + 14, b.getY() }, { b.getRight() - 14, b.getY() }, { b.getRight(), b.getY() + 14 }, { b.getRight(), b.getBottom() - 14 }, { b.getRight() - 14, b.getBottom() }, { b.getX() + 14, b.getBottom() }, { b.getX(), b.getBottom() - 14 }, { b.getX(), b.getY() + 14 } }), line, 1.4f, 0.8f);
}

// ------------------------------------------------------------------ the page
FxPage::FxPage (Processor& p) : PageView (p, FxPageId), strip (p), pic (p)
{
    addAndMakeVisible (strip); addAndMakeVisible (pic); for (auto* b : { &change, &remove, &load }) addChildComponent (b); strip.onSelect = [this] (int s) { select (s); };
    change.onClick = [this] { if (slot >= 0) strip.choose (slot); }; remove.onClick = [this] { if (slot >= 0) { proc.mark(); proc.setSlotType (slot, 0); select (-1); } }; load.onClick = [this] { openSpace(); };
    change.setTooltip ("Swap this effect for another."); load.setTooltip ("Any WAV or AIFF: a hall, a phone, a biscuit tin. The first ten seconds are used."); select (-1);
}
void FxPage::openSpace()
{
    chooser = std::make_unique<FileChooser> ("Choose an impulse response", File(), "*.wav;*.aif;*.aiff;*.flac"); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe = SafePointer<FxPage> (this)] (const FileChooser& c) { if (safe != nullptr && c.getResult() != File()) safe->proc.loadSpace (safe->slot, c.getResult()); });
}
void FxPage::select (int s) { if (s < 0) for (int k : proc.rackOrder()) if (proc.slotType (k) != 0) { s = k; break; } slot = strip.selected = pic.slot = s; builtFor = -2; build(); }
void FxPage::build()
{
    const int type = slot >= 0 ? proc.slotType (slot) : 0; if (builtFor == type) return; builtFor = type; own.clear(); ownLists.clear(); ownSwitches.clear(); cells.clear(); const auto* t = fxType (type); change.setVisible (t != nullptr); remove.setVisible (t != nullptr); load.setVisible (type == FileVerb);
    if (t == nullptr) { resized(); repaint(); return; }
    for (size_t i = 0; i < t->knobs.size(); ++i)
    {
        const auto& k = t->knobs[i]; auto* p = proc.slotParam (slot, SlotKnob + (int) i); Component* c = nullptr;
        if (k.kind == Pick) { ownLists.push_back (std::make_unique<ListButton> (proc, p, k.name, k.choices, [] (int n) { return (float) n / 127; }, [] (float n) { return roundToInt (n * 127); }, k.tip)); c = ownLists.back().get(); }
        else if (k.kind == Flag) { ownSwitches.push_back (std::make_unique<SwitchButton> (proc, p, k.name, k.tip)); c = ownSwitches.back().get(); }
        else { own.push_back (std::make_unique<Knob> (proc, k.name, p, [&k] (float n) { return String (valueText (k.fmt, knobValue (k, n))); }, k.tip)); auto& q = *own.back(); q.toNorm = [&k] (float v) { return knobNorm (k, v); }; q.zeroAt = k.lo < 0 && k.hi > 0 ? knobNorm (k, 0) : 0; c = &q; }
        addAndMakeVisible (*c); cells.push_back ({ c, dynamic_cast<Knob*> (c) != nullptr ? String() : String (k.name) });
    }
    for (int f : { (int) SlotMix, (int) SlotLevel }) { own.push_back (std::make_unique<Knob> (proc, f == SlotMix ? "Mix" : "Level", proc.slotParam (slot, f), f == SlotMix ? Knob::Format (pct) : Knob::Format (db), f == SlotMix ? "How much of the effect you hear." : "Level after this effect.")); auto& q = *own.back(); q.own = eye; addAndMakeVisible (q); cells.push_back ({ &q, {} }); }
    use (FxPageId); for (size_t i = own.size() - 2; i < own.size(); ++i) own[i]->own = theme (FxPageId).eye; resized(); repaint();
}
void FxPage::tick()
{
    if (slot >= 0 && proc.slotType (slot) == 0) select (-1); else if (slot < 0) { for (int i = 0; i < numSlots; ++i) if (proc.slotType (i) != 0) { select (-1); break; } } build(); for (auto& k : own) k->tick(); for (auto& b : ownLists) b->tick(); for (auto& b : ownSwitches) b->tick();
    if (slot >= 0) if (const auto* t = fxType (proc.slotType (slot))) { float v[numFxKnobs]; values (proc, slot, *t, v); const int b = voculator::find (*t, "Beat"), s = voculator::find (*t, "Speed"); double hz_ = 0.5; const Clock c { proc.tempo.load(), 0, false }; if (t->id == Rotary) hz_ = v[0] == 0 ? v[2] : v[0] == 1 ? v[1] : 0; else if (s >= 0 && t->knobs[(size_t) s].kind == Log) hz_ = Lfo::rate (b >= 0 ? (int) v[b] : 0, v[s], c); pic.phase += hz_ / 40; }
    strip.repaint(); pic.repaint();
}
void FxPage::resized()
{
    auto r = getLocalBounds(); strip.setBounds (r.removeFromTop (92)); r.removeFromTop (6); head = r.removeFromTop (30); auto h = head; remove.setBounds (h.removeFromRight (86)); change.setBounds (h.removeFromRight (86)); load.setBounds (h.removeFromRight (96)); r.removeFromTop (4);
    low = r.removeFromBottom (108); r.removeFromBottom (6); pic.setBounds (r); if (cells.empty()) return; const int w = jmin (96, low.getWidth() / (int) cells.size()); auto l = low.withSizeKeepingCentre (w * (int) cells.size(), low.getHeight()); for (auto& [c, n] : cells) { auto q = l.removeFromLeft (w).reduced (2, 0); c->setBounds (n.isEmpty() ? q : q.withSizeKeepingCentre (q.getWidth(), 38)); }
}
void FxPage::paint (Graphics& g)
{
    use (*this); const auto* t = slot >= 0 ? fxType (proc.slotType (slot)) : nullptr; auto h = head.toFloat().withTrimmedRight (270); if (t == nullptr) { g.setColour (dim); g.setFont (font (15)); g.drawText ("Sound runs through the slots from left to right. Drag a slot to change the order.", head, Justification::centredLeft); return; }
    g.setColour (Colours::white); g.setFont (font (19, true)); const float w = GlyphArrangement::getStringWidth (font (19, true), t->name) + 14; g.drawText (t->name, h.removeFromLeft (w), Justification::centredLeft); g.setColour (dim); g.setFont (font (14.5f)); g.drawFittedText (t->note, h.toNearestInt(), Justification::centredLeft, 1, 0.8f);
    g.setFont (font (13.5f)); for (auto& [c, n] : cells) if (n.isNotEmpty()) { g.setColour (dim); g.drawText (n, c->getBounds().withY (low.getY()).withHeight (17), Justification::centred); }
}
Rect FxPage::spot (int s) const { return s == 1 ? strip.getBounds().toFloat() : s == 2 ? pic.getBounds().toFloat() : s == 3 ? low.toFloat() : Rect(); }
}
