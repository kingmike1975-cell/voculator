#include "Pages.h"

namespace voculator
{
using namespace juce;
using namespace look;

static const char* noteIds[] { "tune_c", "tune_cs", "tune_d", "tune_ds", "tune_e", "tune_f", "tune_fs", "tune_g", "tune_gs", "tune_a", "tune_as", "tune_b" };
static bool black (int n) { n = ((n % 12) + 12) % 12; return n == 1 || n == 3 || n == 6 || n == 8 || n == 10; }

// ------------------------------------------------------------------ what you sing, and where it goes
int TunePic::allowed() const { const auto s = proc.voiceSettings(); return s.scale == OneNote ? 0 : scaleMask (s.scale, s.key, s.mine); }
void TunePic::tick()
{
    const auto end = proc.tuneHistory.position(); double sum = 0; int n = 0; for (int i = 0; i < 500; i += 5) if (const float v = proc.tuneHistory.get (end, i, 0); v > 1) { sum += v; ++n; }
    if (n > 8) { const float want = (float) (sum / n); if (std::abs (want - middle) > 5) aim = want; } middle += (aim - middle) * 0.08f; repaint();
}
void TunePic::paint (Graphics& g)
{
    use (*this); g.fillAll (ground); const float W = (float) getWidth(), H = (float) getHeight(), h = H / span; const auto s = proc.voiceSettings(); const bool on = s.tune && proc.sectionOn (VoicePageId); const int mask = allowed(); const int lo = (int) std::floor (middle - span / 2) - 1, hi = lo + (int) span + 3;
    for (int k = lo; k <= hi; ++k)
    {
        const float y = yOf ((float) k); const bool ok = s.scale == OneNote ? k == (int) s.oneNote : (mask >> (((k % 12) + 12) % 12) & 1) != 0, home = ((k - s.key) % 12 + 12) % 12 == 0;
        g.setColour (line.withAlpha (ok ? (on ? (home ? 0.17f : 0.10f) : 0.05f) : 0.0f)); g.fillRect (keys, y - h / 2 + 0.5f, W - keys, h - 1); g.setColour (grid); g.fillRect (keys, y + h / 2, W - keys, 0.7f);
        // the keyboard: lit keys are allowed
        const auto r = Rect (0, y - h / 2 + 0.5f, black (k) ? keys * 0.66f : keys - 3, h - 1); g.setColour (ok ? line.withAlpha (on ? (black (k) ? 0.75f : 0.95f) : 0.45f) : black (k) ? ground.brighter (0.06f) : wire.withAlpha (0.5f)); g.fillRect (r); if (hover == k) { g.setColour (Colours::white.withAlpha (0.35f)); g.fillRect (r); }
        if (! black (k) && h > 8) { g.setColour (ok ? ground : dim); g.setFont (font (jmin (12.5f, h), true)); g.drawText (String (valueText (NoteName, (float) k)), r.withTrimmedLeft (keys * 0.5f), Justification::centred); }
    }
    // Newest at the right. Thin: what was sung. Bright: what comes out.
    const auto end = proc.tuneHistory.position(); Path sung, out; bool a = false, b = false; const int steps = (int) ((W - keys) / 1.5f); float lastOut = 0;
    for (int i = steps; --i >= 0;)
    {
        const float x = W - (float) i * 1.5f, u = proc.tuneHistory.get (end, i, 0), v = proc.tuneHistory.get (end, i, 2);
        if (u > 1) { const Point<float> q (x, yOf (u)); if (a) sung.lineTo (q); else sung.startNewSubPath (q); a = true; } else a = false;
        if (v > 1) { const Point<float> q (x, yOf (v)); if (b && std::abs (v - lastOut) < 9) out.lineTo (q); else out.startNewSubPath (q); b = true; lastOut = v; } else b = false;
    }
    { Graphics::ScopedSaveState st (g); g.reduceClipRegion (Rectangle<int> ((int) keys, 0, getWidth() - (int) keys, getHeight())); g.setColour (text.withAlpha (0.65f)); g.strokePath (sung, PathStrokeType (1.3f)); glow (g, out, eye, 2.2f); }
    const float now = proc.tuneHistory.get (end, 0, 0), aimed = proc.tuneHistory.get (end, 0, 1); auto box = Rect (W - 250, 6, 244, 22); g.setColour (ground.withAlpha (0.8f)); g.fillRect (box); g.setFont (font (15, true));
    if (now > 1) { const int cents = roundToInt (100 * (now - aimed)); g.setColour (text); g.drawText (String (valueText (NoteName, aimed)) + "   sung " + (std::abs (cents) > 99 ? String (valueText (NoteName, now)) : String (cents > 0 ? "+" : "") + String (cents) + " cents"), box.reduced (6, 0), Justification::centredRight); }
    else { g.setColour (dim); g.drawText ("Sing or speak a note", box.reduced (6, 0), Justification::centredRight); }
    g.setFont (font (13)); g.setColour (text.withAlpha (0.65f)); g.drawText ("Sung", Rect (keys + 10, 6, 50, 16), Justification::left); g.setColour (eye); g.drawText ("Coming out", Rect (keys + 52, 6, 90, 16), Justification::left);
    g.setColour (wire); g.drawRect (getLocalBounds());
}
void TunePic::mouseDown (const MouseEvent& e)
{
    if (e.position.x > keys) return; const int k = noteAt (e.position.y), c = ((k % 12) + 12) % 12; proc.mark(); const auto s = proc.voiceSettings(); proc.setValue ("voice_on", 1); proc.setValue ("tune_on", 1);
    if (s.scale == OneNote) { proc.setValue ("tune_note", (float) k); return; }
    if (s.scale != MyNotes) { const int m = scaleMask (s.scale, s.key, s.mine); for (int i = 0; i < 12; ++i) proc.setValue (noteIds[i], (float) (m >> i & 1)); proc.setValue ("tune_scale", MyNotes); } proc.setValue (noteIds[c], proc.flag (noteIds[c]) ? 0.0f : 1.0f);
}

// ------------------------------------------------------------------ the page
VoicePage::VoicePage (Processor& p) : PageView (p, VoicePageId), pic (p)
{
    addAndMakeVisible (pic); auto knobs_ = [this] (std::initializer_list<const char*> ids, const char* m) { std::vector<Component*> v; for (auto* i : ids) v.push_back (&knob (i, m)); return v; };
    tune.push_back (&toggle ("tune_on")); tune.push_back (&list ("tune_key", "tune_on")); tune.push_back (&list ("tune_scale", "tune_on")); for (auto* c : knobs_ ({ "tune_speed", "tune_amount", "tune_human", "tune_note", "tune_a4" }, "tune_on")) tune.push_back (c); for (auto* c : knobs_ ({ "vib_keep", "vib_add", "vib_hz" }, nullptr)) tune.push_back (c);
    body = knobs_ ({ "pitch", "formant" }, nullptr); body.push_back (&toggle ("follow")); for (auto* c : knobs_ ({ "sweep", "sweep_hz", "growl", "whisper", "lead" }, nullptr)) body.push_back (c); body.push_back (&list ("engine"));
    {
        Module m { "Vocoder", "voc_on", {}, nullptr }; auto add = [&m] (Component& c) { m.parts.push_back (&c); }; auto* on = "voc_on";
        add (list ("voc_mode", on)); add (knob ("voc_note", on)); add (list ("voc_chord", on)); add (list ("voc_wave", on)); for (auto* i : { "voc_width", "voc_bands", "voc_shift", "voc_bright", "voc_mix" }) add (knob (i, on));
        for (auto* i : { "voc_clear", "voc_smooth", "voc_glide", "voc_breath" }) add (knob (i, on)); add (toggle ("voc2_on", on)); add (list ("voc2_wave", on)); for (auto* i : { "voc2_semi", "voc2_fine", "voc2_level" }) add (knob (i, on)); modules.push_back (std::move (m));
    }
    static const char* ids[3][8] { { "lay1_on", "lay1_step", "lay1_semi", "lay1_form", "lay1_lev", "lay1_pan", "lay1_det", "lay1_late" }, { "lay2_on", "lay2_step", "lay2_semi", "lay2_form", "lay2_lev", "lay2_pan", "lay2_det", "lay2_late" }, { "lay3_on", "lay3_step", "lay3_semi", "lay3_form", "lay3_lev", "lay3_pan", "lay3_det", "lay3_late" } }; static const char* names[] { "Layer 1", "Layer 2", "Layer 3" };
    for (int j = 0; j < 3; ++j) { Module m { names[j], ids[j][0], {}, nullptr }; m.parts.push_back (&list (ids[j][1], ids[j][0])); for (int k = 2; k < 8; ++k) m.parts.push_back (&knob (ids[j][k], ids[j][0])); modules.push_back (std::move (m)); }
    for (size_t i = 0; i < modules.size(); ++i)
    {
        tabs.push_back (std::make_unique<HexButton> (modules[i].name)); auto& t = *tabs.back(); addAndMakeVisible (t); t.setTooltip ("Click to see it. Click again to switch it on or off.");
        t.onClick = [this, i] { if (module != (int) i) return showModule ((int) i); auto* id = modules[i].onId; proc.mark(); Processor::tap (*proc.state.getParameter (id), proc.flag (id) ? 0.0f : 1.0f); if (proc.flag (id)) proc.setValue ("voice_on", 1); };
    }
    module = jlimit (0, (int) modules.size() - 1, p.view ("voiceTab", 0));
}
void VoicePage::tick()
{
    PageView::tick(); pic.tick(); for (size_t i = 0; i < tabs.size(); ++i) { const bool on = proc.flag (modules[i].onId); tabs[i]->setToggleState (on, dontSendNotification); tabs[i]->setButtonText (String (modules[i].name) + (on ? " on" : " off")); }
    const int key = roundToInt (proc.value ("tune_scale")) * 8 + roundToInt (proc.value ("engine")); if (key != shownFor) { shownFor = key; repaint(); }
}
static void lay (Rectangle<int> r, const std::vector<Component*>& c, int most = 92)
{
    const int w = jmin (most, r.getWidth() / jmax (1, (int) c.size())); r = r.withSizeKeepingCentre (w * (int) c.size(), r.getHeight()); for (auto* k : c) { auto q = r.removeFromLeft (w); k->setBounds (dynamic_cast<HexButton*> (k) != nullptr ? q.reduced (1, 0).withSizeKeepingCentre (q.getWidth() - 2, 36) : q); }
}
void VoicePage::resized()
{
    auto r = getLocalBounds().withTrimmedTop (4); const int row = jlimit (84, 100, getHeight() / 7); low = r.removeFromBottom (row * 2 + 10); r.removeFromBottom (6); mid = r.removeFromBottom (row + 22); r.removeFromBottom (6); top = r; auto t = top.reduced (8, 6); lay (t.removeFromBottom (row), tune); t.removeFromBottom (4); pic.setBounds (t);
    lay (mid.reduced (8, 4).withTrimmedTop (14), body); auto s = low.reduced (8, 6); auto b = s.removeFromLeft (118); const int th = jmin (38, b.getHeight() / (int) tabs.size()); b = b.withSizeKeepingCentre (b.getWidth(), th * (int) tabs.size()); for (auto& x : tabs) x->setBounds (b.removeFromTop (th)); s.removeFromLeft (8);
    for (size_t i = 0; i < modules.size(); ++i) { auto& p = modules[i].parts; const bool on = (int) i == module; for (auto* c : p) c->setVisible (on); if (! on) continue; if (p.size() > 9) { const std::vector<Component*> a (p.begin(), p.begin() + 9), z (p.begin() + 9, p.end()); auto q = s; lay (q.removeFromTop (q.getHeight() / 2), a, 88); lay (q, z, 88); } else lay (s.withSizeKeepingCentre (s.getWidth(), jmin (112, s.getHeight())), p, 104); }
}
void VoicePage::paint (Graphics& g)
{
    use (*this); for (auto& b : { top, mid, low }) { const auto r = b.toFloat().reduced (1); g.setColour (panel); g.fillRect (r); glow (g, poly ({ { r.getX() + 10, r.getY() }, { r.getRight() - 10, r.getY() }, { r.getRight(), r.getY() + 10 }, { r.getRight(), r.getBottom() - 10 }, { r.getRight() - 10, r.getBottom() }, { r.getX() + 10, r.getBottom() }, { r.getX(), r.getBottom() - 10 }, { r.getX(), r.getY() + 10 } }), line, 1.3f, 0.7f); }
    const int engine = roundToInt (proc.value ("engine")); static const char* names[] { "Quality: ", "Live: ", "Stretch: " }; auto h = mid.reduced (16, 4).removeFromTop (17); g.setFont (font (13.5f)); g.setColour (dim); g.drawText ("Pitch and body", h, Justification::centredLeft); g.drawText (String (names[jlimit (0, 2, engine)]) + String (roundToInt (1000.0 * proc.voiceLatency (engine) / proc.rate())) + " ms delay" + (engine == LiveEngine ? "" : ", lined up by Cubase on playback"), h, Justification::centredRight);
    g.setFont (font (12.5f)); g.setColour (dim); for (auto& l : lists) if (l->isVisible()) g.drawText (l->label, l->getBounds().translated (0, -17).withHeight (16), Justification::centred);
    const auto b = tabs[(size_t) module]->getBounds().toFloat(); g.setColour (eye); g.fillRect (b.getX() - 4, b.getCentreY() - 8, 2.5f, 16.0f);
}
Rect VoicePage::spot (int s) const { return s == 1 ? pic.getBounds().toFloat() : s == 2 ? tune[0]->getBounds().getUnion (tune.back()->getBounds()).toFloat() : s == 3 ? mid.toFloat() : s == 5 ? low.toFloat() : Rect(); }
}
