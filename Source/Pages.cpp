#include "Pages.h"

namespace voculator
{
using namespace juce;
using namespace look;

static String pct (float v) { return String (roundToInt (v)) + "%"; }

std::function<void()> PageView::waker (const char* module) { return [this, module] { proc.setValue (Processor::sectionId (section), 1); if (module != nullptr) proc.setValue (module, 1); }; }
Knob& PageView::knob (const char* id, const char* module)
{
    const auto* s = specFor (id); jassert (s != nullptr);
    knobs.push_back (std::make_unique<Knob> (proc, s->label, proc.state.getParameter (id), [f = s->fmt] (float v) { return String (valueText (f, v)); }, s->tip)); auto& k = *knobs.back(); k.onTouch = waker (module); addAndMakeVisible (k); return k;
}
SwitchButton& PageView::toggle (const char* id, const char* wakes)
{
    const auto* s = specFor (id); switches.push_back (std::make_unique<SwitchButton> (proc, proc.state.getParameter (id), s->label, s->tip)); auto& b = *switches.back(); b.onTouch = [this, id, w = waker (wakes)] { if (proc.flag (id)) w(); }; addAndMakeVisible (b); return b;
}
ListButton& PageView::list (const char* id, const char* module)
{
    const auto* s = specFor (id); auto* p = proc.state.getParameter (id); lists.push_back (std::make_unique<ListButton> (proc, p, s->label, s->choices, [p] (int i) { return p->convertTo0to1 ((float) i); }, [p] (float n) { return roundToInt (p->convertFrom0to1 (n)); }, s->tip)); auto& b = *lists.back(); b.onTouch = waker (module); addAndMakeVisible (b); return b;
}
static void rowOf (Rectangle<int> r, std::initializer_list<Component*> c, int maxW = 96)
{
    const int w = jmin (maxW, r.getWidth() / (int) c.size()); r = r.withSizeKeepingCentre (w * (int) c.size(), r.getHeight()); for (auto* k : c) k->setBounds (r.removeFromLeft (w).reduced (2, 0));
}
static void frame (Graphics& g, Rect r, float cut = 14)
{
    const auto p = poly ({ { r.getX() + cut, r.getY() }, { r.getRight() - cut, r.getY() }, { r.getRight(), r.getY() + cut }, { r.getRight(), r.getBottom() - cut }, { r.getRight() - cut, r.getBottom() }, { r.getX() + cut, r.getBottom() }, { r.getX(), r.getBottom() - cut }, { r.getX(), r.getY() + cut } });
    glow (g, p, line, 1.4f, 0.8f);
}

// ================================================================== tone
TonePage::Shape::Shape (TonePage& p, int t) : HexButton (typeName (t)), page (p), type (t)
{
    setTooltip ("Drag onto the screen, or click to drop it in the middle.");
    icon = [t] (Graphics& g, Rect r, Colour c)
    {
        Band b; b.type = t; b.used = true; b.freq = 640; b.gain = 11; b.q = t == Notch ? 1.2f : 1.0f; b.slope = 2; b.width = 4; const auto cs = design::make (b, 1, 96000); Path q;
        for (int i = 0; i <= 22; ++i) { const float x = r.getX() + (float) i, y = r.getCentreY() - (float) jlimit (-1.0, 1.0, cs.db (20 * std::pow (1000.0, i / 22.0), 96000) / 12) * r.getHeight() * 0.5f; if (i == 0) q.startNewSubPath (x, y); else q.lineTo (x, y); }
        g.setColour (c); g.strokePath (q, PathStrokeType (1.5f));
    };
}
void TonePage::Shape::mouseDrag (const MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 5) return; pulling = true; const auto p = e.getEventRelativeTo (&page.display).position; page.display.shapeOver (type, p, page.display.getLocalBounds().toFloat().contains (p)); setMouseCursor (MouseCursor::DraggingHandCursor);
}
void TonePage::Shape::mouseUp (const MouseEvent& e)
{
    setMouseCursor (MouseCursor::NormalCursor); const auto p = e.getEventRelativeTo (&page.display).position; page.display.shapeOver (type, p, false);
    if (pulling) { if (page.display.getLocalBounds().toFloat().contains (p)) page.display.shapeDropped (type, p); }
    else if (isMouseOver()) { const float f = type == LowShelf ? 0.25f : type == HighShelf ? 0.85f : type == LowCut ? 0.12f : type == HighCut ? 0.93f : 0.5f; page.display.shapeDropped (type, { (float) page.display.getWidth() * f, (float) page.display.getHeight() * 0.5f }); }
    pulling = false; setState (buttonNormal);
}

TonePage::TonePage (Processor& p) : PageView (p, TonePageId), display (p), scope (p, display), compPic (p), warmPic (p), bassPic (p, 0), bandsPic (p, 1), densePic (p, 2), excPic (p, 3)
{
    auto many = [this] (std::initializer_list<const char*> ids, const char* m) { std::vector<Component*> v; for (auto* i : ids) v.push_back (&knob (i, m)); return v; };
    addAndMakeVisible (compPic); addAndMakeVisible (warmPic);
    for (auto* c : { &bassPic, &bandsPic, &densePic, &excPic }) addAndMakeVisible (c);
    modules.push_back ({ "Close bass", "bass_on", many ({ "bass_most", "bass_hz", "bass_let" }, "bass_on"), &bassPic });
    modules.push_back ({ "Compressor", "comp_on", many ({ "comp_thr", "comp_ratio", "comp_att", "comp_rel", "comp_knee", "comp_cut", "comp_mix", "comp_up" }, "comp_on"), &compPic }); modules.back().parts.push_back (&toggle ("comp_auto", "comp_on"));
    modules.push_back ({ "Density", "dens_on", many ({ "dens", "dens_from" }, "dens_on"), &densePic });
    modules.push_back ({ "Three bands", "mb_on", many ({ "mb_t1", "mb_t2", "mb_t3", "mb_ratio", "mb_speed", "mb_lo", "mb_hi", "mb_up" }, "mb_on"), &bandsPic });
    modules.push_back ({ "Exciter", "exc_on", many ({ "exc", "exc_hz", "exc_col" }, "exc_on"), &excPic });
    modules.push_back ({ "Warmth", "glue_on", many ({ "glue_drive", "glue_colour", "glue_width", "glue_air", "glue_mono", "glue_room", "glue_decay", "glue_cut", "glue_tone" }, "glue_on"), &warmPic });
    for (size_t i = 0; i < modules.size(); ++i)
    {
        tabs.push_back (std::make_unique<HexButton> (modules[i].name)); auto& t = *tabs.back(); addAndMakeVisible (t); t.setTooltip ("Click to see it. Click again to switch it on or off.");
        t.onClick = [this, i] { if (module != (int) i) return showModule ((int) i); auto* id = modules[i].onId; proc.mark(); Processor::tap (*proc.state.getParameter (id), proc.flag (id) ? 0.0f : 1.0f); if (proc.flag (id)) proc.setValue ("tone_on", 1); };
    }
    module = jlimit (0, (int) modules.size() - 1, p.view ("toneTab", 1));
    addAndMakeVisible (display); addAndMakeVisible (scope);
    for (int t : { (int) Bell, (int) Range, (int) LowShelf, (int) HighShelf, (int) LowCut, (int) HighCut, (int) Notch, (int) BandPass, (int) Tilt }) { shapes.push_back (std::make_unique<Shape> (*this, t)); addAndMakeVisible (*shapes.back()); }
    freq = std::make_unique<Knob> (p, "Freq", p.param (0, Processor::Freq), hz, "Where the band sits. Double-click to type, for example 3.2k.");
    gain = std::make_unique<Knob> (p, "Gain", p.param (0, Processor::Gain), db, "How much louder or quieter.");
    q = std::make_unique<Knob> (p, "Q", p.param (0, Processor::Q), [] (float v) { return String (v, 2); }, "How narrow the band is. On the screen, Shift + drag does the same.");
    trigger = std::make_unique<Knob> (p, "Trigger", p.param (0, Processor::Trig), [] (float v) { return String (v, 1) + " dB"; }, "How far this area must stick out before the band acts. The bar beside it shows where it is now.");
    amount = std::make_unique<Knob> (p, "Amount", p.state.getParameter ("amount"), pct, "Scales every gain at once: less or more of the whole setting.");
    output = std::make_unique<Knob> (p, "EQ output", p.state.getParameter ("output"), db, "Level after the EQ.");
    for (auto* k : { &freq, &gain, &q, &trigger, &amount, &output }) addAndMakeVisible (**k);
    for (auto* b : { &shape, &channel, &slope, &power, &listen, &dynamic, &remove, &match }) addAndMakeVisible (b);
    dynamic.setTooltip ("The band rests until this area sticks out from the rest of the sound."); listen.setTooltip ("Hear only the area this band covers."); match.setTooltip ("Sets EQ output so the result is as loud as the original.");
    auto sel = [this] { return display.selected; };
    power.onClick = [this, sel] { if (sel() >= 0) { proc.mark(); proc.setField (sel(), Processor::On, proc.band (sel()).on ? 0.0f : 1.0f); } };
    dynamic.onClick = [this, sel] { if (sel() >= 0) { proc.mark(); proc.setField (sel(), Processor::Dyn, proc.band (sel()).dynamic ? 0.0f : 1.0f); } };
    listen.onClick = [this, sel] { display.listenLatch = display.listenLatch == sel() ? -1 : sel(); };
    remove.onClick = [this, sel] { display.removeBand (sel()); };
    match.onClick = [this] { if (proc.loudOut > -60 && proc.loudIn > -60) { proc.mark(); proc.setValue ("output", jlimit (-24.0f, 24.0f, proc.value ("output") + proc.loudIn - proc.loudOut)); } };
    auto menu = [this, sel] (HexButton& b, Processor::Field f, StringArray names)
    {
        b.onClick = [this, sel, &b, f, names]
        {
            const int i = sel(); if (i < 0) return; PopupMenu m; const int now = roundToInt (proc.param (i, f)->convertFrom0to1 (proc.param (i, f)->getValue())); for (int k = 0; k < names.size(); ++k) m.addItem (k + 1, names[k], true, k == now);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (b).withParentComponent (getTopLevelComponent()), [safe = SafePointer<TonePage> (this), i, f] (int r) { if (safe != nullptr && r > 0) { safe->proc.mark(); safe->proc.setField (i, f, (float) (r - 1)); } });
        };
    };
    StringArray t, c, s; for (int i = 0; i < numTypes; ++i) t.add (typeName (i)); for (int i = 0; i < numChannels; ++i) c.add (channelName (i)); for (int d : slopesDb) s.add (String (d) + " dB/oct");
    menu (shape, Processor::TypeF, t); menu (channel, Processor::Chan, c); menu (slope, Processor::Slope, s);
}

void TonePage::showBand()
{
    const int i = display.selected; const bool any = i >= 0 && proc.band (i).used; const auto b = any ? proc.band (i) : Band {};
    if (i == shownFor && b == shownBand) return; const bool relayout = i != shownFor || b.type != shownBand.type || b.dynamic != shownBand.dynamic; shownFor = i; shownBand = b;
    for (auto* c : std::initializer_list<Component*> { freq.get(), &shape, &channel, &power, &listen, &remove }) c->setVisible (any);
    gain->setVisible (any && hasGain (b.type)); q->setVisible (any && (hasQ (b.type) || hasWidth (b.type))); slope.setVisible (any && hasSlope (b.type)); dynamic.setVisible (any && canBeDynamic (b.type)); trigger->setVisible (any && canBeDynamic (b.type) && b.dynamic);
    if (! any) { repaint(); return; }
    freq->setParam (proc.param (i, Processor::Freq)); gain->setParam (proc.param (i, Processor::Gain)); trigger->setParam (proc.param (i, Processor::Trig));
    const bool wide = b.type == Range; q->setParam (proc.param (i, wide ? Processor::Width : Processor::Q)); q->setLabel (wide ? "Width" : "Q"); q->format = wide ? Knob::Format ([] (float v) { return String (v, 1) + " oct"; }) : Knob::Format ([] (float v) { return String (v, 2); });
    const auto c = band (i); for (auto* k : { &freq, &gain, &q, &trigger }) (*k)->own = c; for (auto* x : { &shape, &channel, &slope, &power, &listen, &dynamic, &remove }) x->own = c;
    shape.setButtonText (typeName (b.type)); channel.setButtonText (channelName (b.channel)); slope.setButtonText (String (slopesDb[(size_t) b.slope]) + " dB/oct"); power.setButtonText (b.on ? "On" : "Off"); power.setToggleState (b.on, dontSendNotification); dynamic.setToggleState (b.dynamic, dontSendNotification);
    if (relayout) resized(); repaint();
}

void TonePage::tick()
{
    PageView::tick(); display.tick(); if (scope.isVisible()) scope.tick(); showBand(); for (size_t i = 0; i < tabs.size(); ++i) { const bool on = proc.flag (modules[i].onId); tabs[i]->setToggleState (on, dontSendNotification); tabs[i]->setButtonText (String (modules[i].name) + (on ? " on" : " off")); } if (auto* pic = modules[(size_t) module].picture) pic->repaint(); listen.setToggleState (display.listenLatch >= 0 && display.listenLatch == display.selected, dontSendNotification);
    for (auto* k : { &freq, &gain, &q, &trigger, &amount, &output }) (*k)->tick();
    if (trigger->isVisible()) repaint (trigger->getBounds().expanded (14, 0));
}
void TonePage::resized()
{
    auto r = getLocalBounds(); row = r.removeFromTop (36); int total = 0; std::vector<int> w; for (auto& s : shapes) { const int x = 54 + (int) GlyphArrangement::getStringWidth (font (14.5f), s->getButtonText()); w.push_back (x); total += x; }
    const bool tight = total > row.getWidth(); if (tight) { total = 0; for (auto& x : w) { x -= 24; total += x; } }          // no room: words only
    for (auto& s : shapes) s->bare = tight;
    const float fit = jmin (1.0f, (float) row.getWidth() / (float) total); auto line_ = row.withSizeKeepingCentre ((int) ((float) total * fit), 34); for (size_t i = 0; i < shapes.size(); ++i) shapes[i]->setBounds (line_.removeFromLeft ((int) ((float) w[i] * fit)).reduced (1, 0));
    r.removeFromTop (4);
    {
        strip = r.removeFromBottom (138); r.removeFromBottom (6); auto s = strip.reduced (10, 5); auto t = s.removeFromTop (30); const int tw = t.getWidth() / (int) tabs.size(); for (auto& b : tabs) b->setBounds (t.removeFromLeft (tw).reduced (1, 0)); s.removeFromTop (3);
        for (size_t i = 0; i < modules.size(); ++i) { const bool on = (int) i == module; auto& m = modules[i]; for (auto* p : m.parts) p->setVisible (on); if (m.picture != nullptr) m.picture->setVisible (on); if (! on) continue; auto q = s; if (m.picture != nullptr) { m.picture->setBounds (q.removeFromLeft (jlimit (110, 260, q.getWidth() - 74 * (int) m.parts.size()))); q.removeFromLeft (4); } const int w = jmin (92, q.getWidth() / (int) m.parts.size()); for (auto* p : m.parts) { auto cell = q.removeFromLeft (w); p->setBounds (dynamic_cast<HexButton*> (p) != nullptr ? cell.withSizeKeepingCentre (w, 40) : cell); } }
    }
    chin = r.removeFromBottom (100); r.removeFromBottom (6);
    display.setVisible (view != 2); scope.setVisible (view != 0);
    if (view == 0) display.setBounds (r); else if (view == 2) scope.setBounds (r); else { scope.setBounds (r.removeFromBottom (jlimit (96, 200, r.getHeight() * 27 / 100))); r.removeFromBottom (4); display.setBounds (r); }
    auto c = chin.reduced (6, 0); const bool roomy = c.getWidth() > 840; const int kr = roomy ? 74 : 66; auto right = c.removeFromRight (kr * 2 + 74); match.setBounds (right.removeFromRight (74).withSizeKeepingCentre (74, 38)); output->setBounds (right.removeFromRight (kr)); amount->setBounds (right.removeFromRight (kr));
    c.removeFromRight (18); c.removeFromLeft (roomy ? 78 : 66); auto left = c.removeFromLeft (roomy ? 112 : 104); shape.setBounds (left.removeFromTop (34)); channel.setBounds (left.removeFromTop (34)); if (slope.isVisible()) slope.setBounds (left.removeFromTop (34)); else {}
    const int tw = roomy ? 146 : 138, kw = jmin (80, (c.getWidth() - tw - 8) / 4); for (auto* k : { &freq, &gain, &q }) if ((*k)->isVisible()) (*k)->setBounds (c.removeFromLeft (kw));
    c.removeFromLeft (4); auto t = c.removeFromLeft (tw); auto a = t.removeFromTop (34); power.setBounds (a.removeFromLeft (a.getWidth() * 45 / 100)); listen.setBounds (a); if (dynamic.isVisible()) dynamic.setBounds (t.removeFromTop (34)); remove.setBounds (t.removeFromTop (34));
    if (trigger->isVisible()) { c.removeFromLeft (4); trigger->setBounds (c.removeFromLeft (kw)); }
}
void TonePage::paint (Graphics& g)
{
    use (*this); g.setColour (panel); g.fillRect (strip); frame (g, strip.toFloat().reduced (1), 10); if (module < (int) tabs.size()) { const auto b = tabs[(size_t) module]->getBounds().toFloat(); g.setColour (eye); g.fillRect (b.getX() + 14, b.getBottom() + 0.5f, b.getWidth() - 28, 2.0f); } const int i = display.selected; const auto c = chin.toFloat();
    if (i < 0) { g.setColour (dim); g.setFont (font (15)); g.drawFittedText ("Click a dot to see its controls. Shift + drag a dot for width. Hold " +
                 #if JUCE_MAC
                  String ("Option")
                 #else
                  String ("Alt")
                 #endif
                  + " while dragging to hear only that spot.", chin.withTrimmedRight (230).reduced (20, 20), Justification::centredLeft, 2); return; }
    const auto p = Point<float> (c.getX() + 34, c.getCentreY()); glow (g, ngon (p, 30, 14, 0.2244f), band (i), 1.8f); g.setColour (band (i)); g.fillPath (ngon (p, 20, 8)); g.setColour (ground); g.setFont (font (24, true)); g.drawText (String (i + 1), Rect (44, 30).withCentre (p), Justification::centred);
    if (trigger->isVisible())       // live level of this area against the trigger
    {
        const auto t = trigger->getBounds().toFloat(); const auto m = Rect (t.getRight() + 3, t.getY() + 18, 7, t.getHeight() - 36); g.setColour (wire); g.fillRect (m); const float v = jlimit (0.0f, 1.0f, (proc.relNow[(size_t) i].load() + 48) / 48), tr = (proc.band (i).trigger + 48) / 48;
        g.setColour (band (i)); g.fillRect (m.withTop (m.getBottom() - m.getHeight() * v)); g.setColour (Colours::white); g.fillRect (m.getX() - 2, m.getBottom() - m.getHeight() * tr - 1, m.getWidth() + 4, 2.0f);
    }
}
Rect TonePage::spot (int s) const { return s == 5 ? strip.toFloat() : s == 1 ? display.getBounds().toFloat() : s == 2 ? row.toFloat() : s == 3 ? (dynamic.isVisible() ? dynamic.getBounds().toFloat() : chin.toFloat()) : Rect(); }

// ------------------------------------------------------------------ pictures in the strip
void CompPic::paint (Graphics& g)
{
    use (*this); const auto s = proc.compSettings(); const bool on = proc.flag ("comp_on") && proc.sectionOn (TonePageId); const float W = (float) getWidth(), H = (float) getHeight(); g.fillAll (ground); g.setColour (grid); for (int d = -15; d > -60; d -= 15) g.fillRect (0.0f, yOf ((float) d), W, 1.0f);
    const auto end = proc.compHistory.position(); Path out; for (int i = 0; i < (int) W / 2; ++i)
    {
        const float x = W - (float) i * 2 - 1, a = proc.compHistory.get (end, i, 0), b = proc.compHistory.get (end, i, 1), r = proc.compHistory.get (end, i, 2); g.setColour (dim.withAlpha (0.18f)); g.fillRect (x, yOf (a), 2.0f, H - yOf (a)); g.setColour (line.withAlpha (0.36f)); g.fillRect (x, yOf (b), 2.0f, H - yOf (b));
        if (r > 0.02f) { g.setColour (eye.withAlpha (0.7f)); g.fillRect (x, 0.0f, 2.0f, r * H / 24); } if (i == 0) out.startNewSubPath (x, yOf (b)); else out.lineTo (x, yOf (b));
    }
    g.setColour (line); g.strokePath (out, PathStrokeType (1.3f)); const float ty = yOf (s.threshold); Path t; t.startNewSubPath (0, ty); t.lineTo (W, ty); glow (g, t, eye.withMultipliedAlpha (on ? 1.0f : 0.45f), 1.5f); drawEye (g, { 16, ty }, 9, eye, dragging ? 1.0f : 0.5f);
    g.setColour (wire); g.drawRect (getLocalBounds()); g.setFont (font (13.5f, true)); const String txt = on ? "-" + String (proc.compRed.load(), 1) + " dB" : String ("Off"); g.setColour (ground.withAlpha (0.75f)); g.fillRect (W - 60, H - 19, 57.0f, 16.0f); g.setColour (text); g.drawText (txt, Rect (W - 62, H - 19, 56, 16), Justification::centredRight);
}
void CompPic::mouseDown (const MouseEvent& e) { proc.mark(); dragging = true; last = e.position; thr = proc.value ("comp_thr"); ratio = std::log2 (proc.value ("comp_ratio")); proc.setValue ("comp_on", 1); proc.setValue ("tone_on", 1); for (auto* i : { "comp_thr", "comp_ratio" }) proc.state.getParameter (i)->beginChangeGesture(); }
void CompPic::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return; const float d = last.y - e.position.y; last = e.position;
    if (e.mods.isShiftDown()) { ratio = jlimit (0.0, std::log2 (20.0), ratio - d / 70.0); proc.setValue ("comp_ratio", (float) std::exp2 (ratio)); } else { thr = jlimit (-60.0, 0.0, thr + d / getHeight() * 60.0); proc.setValue ("comp_thr", (float) thr); }
}
void CompPic::mouseUp (const MouseEvent&) { if (dragging) for (auto* i : { "comp_thr", "comp_ratio" }) proc.state.getParameter (i)->endChangeGesture(); dragging = false; }
void WarmPic::paint (Graphics& g)
{
    use (*this); const auto s = proc.glueSettings(); const float fade = proc.flag ("glue_on") ? 1.0f : 0.45f; g.fillAll (ground); g.setColour (wire); g.drawRect (getLocalBounds()); const auto b = getLocalBounds().toFloat().reduced (4); g.setColour (grid); g.fillRect (b.getX(), b.getCentreY(), b.getWidth(), 1.0f); const double lim = 1.0 / jmax (1.0, std::abs (Glue::shape (1, s.drive * 0.01, s.colour * 0.01)), std::abs (Glue::shape (-1, s.drive * 0.01, s.colour * 0.01)));
    Path w, d; for (int i = 0; i <= 90; ++i) { const float t = (float) i / 90, sn = std::sin (t * MathConstants<float>::twoPi * 2), v = (float) (Glue::shape (sn, s.drive * 0.01, s.colour * 0.01) * lim); const Point<float> p (b.getX() + t * b.getWidth(), b.getCentreY() - v * b.getHeight() * 0.44f), q (p.x, b.getCentreY() - sn * b.getHeight() * 0.44f); if (i == 0) { w.startNewSubPath (p); d.startNewSubPath (q); } else { w.lineTo (p); d.lineTo (q); } }
    g.setColour (dim.withAlpha (0.5f)); g.strokePath (d, PathStrokeType (1)); glow (g, w, eye.withMultipliedAlpha (fade), 1.7f);
}

// ================================================================== finish
FinishPage::FinishPage (Processor& p) : PageView (p, FinishPageId)
{
    for (auto* i : { "lim_push", "lim_ceil", "lim_rel", "target" }) knob (i); list ("deliver"); knobs[3]->onTouch = nullptr; delivered = roundToInt (p.value ("deliver"));
    for (auto* b : { &hit, &reset, &mono }) addAndMakeVisible (b); hit.setTooltip ("Play the loudest part, then press. Sets Push so the last three seconds meet the target."); reset.setTooltip ("Starts the whole-track measurement again.");
    lists[0]->onTouch = [this] { const int d = roundToInt (proc.value ("deliver")); const auto& t = deliveryTarget (d); proc.setValue ("target", t.lufs); proc.setValue ("lim_ceil", t.ceiling); proc.setValue ("fin_on", 1); proc.resetLoudness = true; };
    hit.onClick = [this] { if (proc.shortTerm < -50) return; proc.mark(); proc.setValue ("fin_on", 1); proc.setValue ("lim_push", jlimit (0.0f, 24.0f, proc.value ("lim_push") + proc.value ("target") - proc.shortTerm)); proc.resetLoudness = true; };
    reset.onClick = [this] { proc.resetLoudness = true; }; mono.onClick = [this] { proc.monoCheck = ! proc.monoCheck; };
}
void FinishPage::tick() { PageView::tick(); mono.setToggleState (proc.monoCheck, dontSendNotification); hit.setEnabled (proc.shortTerm > -50); repaint (getLocalBounds().withTrimmedBottom (112)); }
void FinishPage::resized()
{
    auto q = getLocalBounds(); auto low = q.removeFromBottom (104); q.removeFromBottom (8); auto f = q.toFloat(); auto top = f.removeFromTop (jlimit (110.0f, 170.0f, f.getHeight() * 0.28f)); f.removeFromTop (12); const float gap = 26, w = (top.getWidth() - gap * (float) (numPages - 1)) / (float) numPages; for (auto& s : stage) { s = top.removeFromLeft (w); top.removeFromLeft (gap); }
    figures = f.removeFromRight (jmax (190.0f, f.getWidth() * 0.26f)); graph = f.withTrimmedRight (12); lists[0]->setBounds (low.removeFromLeft (140).withSizeKeepingCentre (136, 40)); auto b = low.removeFromRight (270); hit.setBounds (b.removeFromTop (48).reduced (2, 5)); mono.setBounds (b.removeFromLeft (135).withHeight (46).reduced (2, 5)); reset.setBounds (b.withHeight (46).reduced (2, 5)); rowOf (low, { knobs[0].get(), knobs[1].get(), knobs[2].get(), knobs[3].get() }, 118);
}
void FinishPage::paint (Graphics& g)
{
    use (*this); int bands = 0, fx = 0; for (int i = 0; i < numBands; ++i) bands += proc.band (i).used; for (int i = 0; i < numSlots; ++i) fx += proc.slotType (i) != 0 && proc.slotValue (i, SlotOn) > 0.5f; int tools = 0; { const auto cs = proc.cleanSettings(); for (bool b : { cs.clip, cs.click, cs.hum, cs.pop, cs.ai, cs.print, cs.room, cs.breath, cs.ess, cs.gate, cs.ride }) tools += b; } const String info[] { String (tools) + (tools == 1 ? " tool" : " tools"), String (bands) + (bands == 1 ? " band" : " bands") + (proc.flag ("comp_on") ? " + comp" : ""), {}, String (fx) + (fx == 1 ? " effect" : " effects"), String (proc.limRed > 0.05f ? "-" : "") + String (jmax (0.0f, proc.limRed.load()), 1) + " dB now" };
    for (int i = 0; i < numPages; ++i)
    {
        auto s = stage[(size_t) i]; const auto& t = theme (i); const auto col = i == FinishPageId ? eye : t.line; const bool on = proc.sectionOn (i);
        if (i + 1 < numPages) { Path a; const float x = s.getRight() + 4, y = s.getCentreY(); a.startNewSubPath (x, y); a.lineTo (x + 18, y); a.startNewSubPath (x + 11, y - 6); a.lineTo (x + 18, y); a.lineTo (x + 11, y + 6); glow (g, a, line, 1.6f, 0.6f); }
        const auto p = hex (s, 14); g.setColour (col.withAlpha (on ? 0.14f : hover == i ? 0.08f : 0.03f)); g.fillPath (p); if (on) glow (g, p, col, 1.5f, 0.7f); else { g.setColour (col.withAlpha (0.4f)); g.strokePath (p, PathStrokeType (1.1f)); }
        auto in = s.reduced (12, 8); auto pic = in.removeFromTop (in.getHeight() * 0.56f); Face f; const float v = on ? 0.85f : 0.0f; f.eyes = { v, v, v }; drawBot (g, pic, f, t, 1.1f);
        g.setColour (text.withAlpha (on ? 1.0f : 0.6f)); g.setFont (font (15, true)); g.drawText (i == FinishPageId ? "Limiter" : t.name, in.removeFromTop (18), Justification::centred); g.setFont (font (13)); g.setColour (on ? col.brighter (0.3f) : dim); g.drawFittedText (on ? (info[i].isEmpty() ? String ("On") : info[i]) : String ("Off"), in.toNearestInt(), Justification::centredTop, 1, 0.75f);
    }
    // Loudness over the last minutes; limiter work hangs from the top
    g.setColour (ground); g.fillRect (graph); g.setFont (font (13)); for (int d = -6; d > -36; d -= 6) { g.setColour (grid); g.fillRect (graph.getX(), yOf ((float) d), graph.getWidth(), 1.0f); g.setColour (dim); g.drawText (String (d), Rect (graph.getX() + 6, yOf ((float) d) - 16, 40, 15), Justification::left); }
    const auto end = proc.loudHistory.position(); const int cols = (int) graph.getWidth() / 2; Path sh; bool started = false; const float target = proc.value ("target");
    for (int i = 0; i < cols; ++i)
    {
        const float x = graph.getRight() - (float) i * 2 - 1, s = proc.loudHistory.get (end, i, 0), m = proc.loudHistory.get (end, i, 1), r = proc.loudHistory.get (end, i, 2); if (s <= -119) break; g.setColour (line.withAlpha (0.20f)); g.fillRect (x, yOf (m), 2.0f, graph.getBottom() - yOf (m)); if (s > target) { g.setColour (eye.withAlpha (0.35f)); g.fillRect (x, yOf (s), 2.0f, yOf (target) - yOf (s)); }
        if (r > 0.02f) { g.setColour (Colour (0xffff4a3a).withAlpha (0.75f)); g.fillRect (x, graph.getY(), 2.0f, r * graph.getHeight() / 18); } if (! started) sh.startNewSubPath (x, yOf (s)); else sh.lineTo (x, yOf (s)); started = true;
    }
    { Graphics::ScopedSaveState st (g); g.reduceClipRegion (graph.toNearestInt()); glow (g, sh, line, 1.8f, 0.7f); }
    const float ty = yOf (target); Path t; t.startNewSubPath (graph.getX(), ty); t.lineTo (graph.getRight(), ty); glow (g, t, eye, 1.5f); drawEye (g, { graph.getX() + 60, ty }, 12, eye, dragging ? 1.0f : 0.4f); g.setColour (text); g.setFont (font (14.5f, true)); g.drawText ("Target " + String (target, 1), Rect (graph.getX() + 80, ty - 22, 200, 18), Justification::left); frame (g, graph);
    // Figures
    auto num = [] (float v, int p = 1) { return v < -70 ? String ("--") : String (v, p); }; auto f = figures; const float I = proc.integrated; g.setColour (dim); g.setFont (font (14)); g.drawText ("Whole track, LUFS", f.removeFromTop (18), Justification::left); g.setColour (I > target + 1 ? eye : Colours::white); const float hs = jmin (62.0f, f.getHeight() * 0.32f); g.setFont (font (hs, true)); g.drawText (num (I), f.removeFromTop (hs * 1.1f), Justification::left);
    g.setFont (font (14)); g.setColour (dim); g.drawFittedText (I < -70 ? "Press play to measure" : std::abs (I - target) < 1 ? "On target" : String (std::abs (I - target), 1) + " dB " + (I > target ? "over" : "under") + " target", f.removeFromTop (22).toNearestInt(), Justification::left, 1, 0.8f); f.removeFromTop (6);
    const float tp = proc.truePeak; const int d = roundToInt (proc.value ("deliver")); const auto& want = deliveryTarget (d); const bool ready = I > -70; struct Row { const char* name; String value; int state; };       // state: 0 no verdict, 1 pass, 2 fail
    auto ok = [ready] (bool b) { return ready ? (b ? 1 : 2) : 0; }; std::vector<Row> rows;
    if (d == 2) rows = { { "RMS, -23 to -18", num (proc.bookRms) + " dB", ok (proc.bookRms >= -23 && proc.bookRms <= -18) }, { "Peak, under -3", num (proc.bookPeak) + " dB", ok (proc.bookPeak < -3) }, { "Noise, under -60", num (proc.bookFloor > -119 ? jmax (-69.9f, proc.bookFloor.load()) : -120) + " dB", ok (proc.bookFloor <= -60) } };
    else rows = { { "Loudness", num (I) + " LUFS", ok (std::abs (I - want.lufs) <= 1) }, { "Highest peak", tp < -100 ? String ("--") : String (tp, 1) + " dBTP", ok (tp <= want.ceiling + 0.1f) }, { "Last 3 seconds", num (proc.shortTerm), 0 } };
    g.setColour (text); g.setFont (font (14.5f, true)); g.drawText (String (want.name) + " check", f.removeFromTop (20), Justification::left); const float rowH = jmin (32.0f, f.getHeight() / 3);
    for (auto& x : rows) { auto w = f.removeFromTop (rowH); g.setColour (wire); g.fillRect (w.getX(), w.getY(), w.getWidth(), 1.0f); auto lampBox = w.removeFromLeft (18); if (x.state > 0) drawEye (g, lampBox.getCentre(), 6, x.state == 1 ? Colour (0xff4cf08a) : Colour (0xffff4a3a), 0.9f); else { g.setColour (wire); g.strokePath (ngon (lampBox.getCentre(), 5, 8), PathStrokeType (1.2f)); } w.removeFromLeft (4); g.setColour (dim); g.setFont (font (13.5f)); g.drawText (x.name, w, Justification::centredLeft); g.setColour (x.state == 2 ? Colour (0xffff8a7a) : text); g.setFont (font (14.5f, true)); g.drawText (x.value, w, Justification::centredRight); }
}
void FinishPage::mouseMove (const MouseEvent& e) { hover = -1; for (int i = 0; i < numPages; ++i) if (stage[(size_t) i].contains (e.position)) hover = i; setMouseCursor (hover >= 0 ? MouseCursor::PointingHandCursor : graph.contains (e.position) ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor); }
void FinishPage::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < numPages; ++i) if (stage[(size_t) i].contains (e.position)) { if (e.getNumberOfClicks() > 1 && i != FinishPageId && onVisit) { proc.setValue (Processor::sectionId (i), 1); onVisit (i); return; } proc.mark(); proc.setValue (Processor::sectionId (i), proc.sectionOn (i) ? 0.0f : 1.0f); return; }
    if (graph.contains (e.position)) { dragging = true; proc.mark(); proc.state.getParameter ("target")->beginChangeGesture(); mouseDrag (e); }
}
void FinishPage::mouseDrag (const MouseEvent& e) { if (dragging) proc.setValue ("target", std::round (jmap (jlimit (graph.getY(), graph.getBottom(), e.position.y), graph.getBottom() - 4, graph.getY() + 6, -36.0f, 0.0f) * 2) / 2); }
void FinishPage::mouseUp (const MouseEvent&) { if (dragging) proc.state.getParameter ("target")->endChangeGesture(); dragging = false; }
Rect FinishPage::spot (int s) const { return s == 1 ? stage[0].getUnion (stage[numPages - 1]) : s == 3 ? getLocalBounds().removeFromBottom (104).toFloat() : Rect(); }
}
