#include "Panels.h"

namespace voculator
{
using namespace juce;
using namespace look;

// ------------------------------------------------------------------ text helpers
static TextLayout layoutFor (const String& s, float width, float size, Colour c)
{
    AttributedString a; a.append (s, font (size), c); a.setLineSpacing (size * 0.32f); a.setWordWrap (AttributedString::byWord);
    TextLayout t; t.createLayout (a, width); return t;
}
void look::paragraph (Graphics& g, const String& s, Rect r, float size, Colour c) { layoutFor (s, r.getWidth(), size, c).draw (g, r); }
float look::paragraphHeight (const String& s, float width, float size) { return layoutFor (s, width, size, Colours::white).getHeight(); }

void look::thumb (Graphics& g, Rect r, const Preset& p)
{
    g.setColour (ground); g.fillPath (hex (r, 7)); g.setColour (wire); g.strokePath (hex (r, 7), PathStrokeType (1.0f));
    const auto in = r.reduced (8, 3);
    if (p.bank == EqSounds || p.bank == MasterBank || p.bank == EqMastering)
    {
        drawCurve (g, in, p.bands, p.bank == EqSounds ? 10.0f : 4.0f, 1.3f);
        if (p.bank == MasterBank) for (int i = 0; i < 3; ++i) { g.setColour (theme (i + 1).line); g.fillPath (ngon ({ in.getX() + 4 + (float) i * 9, in.getBottom() - 3 }, 3, 8)); }
    }
    else if (p.bank == CharacterBank)
    {
        // A small head, and a lamp for each section it uses, in that section's colour
        const Point<float> c0 (in.getX() + 9, in.getCentreY()); g.setColour (line); g.strokePath (poly ({ { c0.x - 7, c0.y - 6 }, { c0.x - 4, c0.y - 10 }, { c0.x + 4, c0.y - 10 }, { c0.x + 7, c0.y - 6 }, { c0.x + 7, c0.y + 5 }, { c0.x, c0.y + 10 }, { c0.x - 7, c0.y + 5 } }), PathStrokeType (1.2f)); g.fillRect (c0.x - 4, c0.y - 3, 2.6f, 2.6f); g.fillRect (c0.x + 1.6f, c0.y - 3, 2.6f, 2.6f); g.fillRect (c0.x - 3, c0.y + 3, 6.0f, 1.4f);
        bool voice = false; for (auto& s : p.set) { const String id (s.first); voice = voice || ! (id.startsWith ("dens") || id.startsWith ("bass_") || id.startsWith ("mb_") || id.startsWith ("exc")); }
        const bool used[] { ! p.bands.empty() || p.useComp || p.useGlue, voice, ! p.fx.empty() }; for (int i = 0; i < 3; ++i) { g.setColour (used[i] ? theme (i + 1).line : wire); g.fillPath (ngon ({ in.getX() + 23 + (float) i * 9, in.getCentreY() }, 3.2f, 8)); }
    }
    else if (p.bank == CompBank)
    {
        auto s = p.comp; s.threshold = -24; Path q;
        for (int i = 0; i <= 30; ++i) { const float l = -48 + (float) i * 1.6f, o = l - (float) Compressor::reduction (l, s); const Point<float> pt (jmap (l, -48.f, 0.f, in.getX(), in.getRight()), jmap (o, -48.f, 0.f, in.getBottom(), in.getY())); if (i == 0) q.startNewSubPath (pt); else q.lineTo (pt); }
        g.setColour (line); g.strokePath (q, PathStrokeType (1.6f));
    }
    else
    {
        const float v[] { p.glue.drive / 40, std::abs (p.glue.width - 100) / 30 + p.glue.airWidth / 5 + p.glue.monoBelow / 400, p.glue.room / 12 };
        for (int i = 0; i < 3; ++i) { const float w = in.getWidth() / 3 - 4, h = jlimit (0.06f, 1.0f, v[i]) * in.getHeight(); g.setColour (i == 1 ? eye : line); g.fillRect (in.getX() + (float) i * (w + 5), in.getBottom() - h, w, h); }
    }
}

// ------------------------------------------------------------------ knob
Knob::Knob (Processor& p, String l, RangedAudioParameter* pr, Format f, const String& tip) : format (std::move (f)), proc (p), label (std::move (l)), param (pr)
{
    setTitle (label); setTooltip (tip); setMouseCursor (MouseCursor::UpDownResizeCursor);
}

void Knob::paint (Graphics& g)
{
    use (*this); if (param == nullptr) return;
    const auto col = own.isTransparent() ? line : own; const float v = param->getValue(), def = param->getDefaultValue(), a = isEnabled() ? 1.0f : 0.3f;
    auto r = getLocalBounds().toFloat(); const auto top = r.removeFromTop (17), low = r.removeFromBottom (18); const float R = jmin (r.getWidth(), r.getHeight()) * 0.5f - 4; const auto c = r.getCentre();
    g.setFont (font (13.5f)); g.setColour (dim.withMultipliedAlpha (a)); g.drawFittedText (label, top.toNearestInt(), Justification::centred, 1, 0.75f);
    g.setColour (ground); g.fillPath (ngon (c, R, 14, 0.2244f)); g.setColour (wire.withMultipliedAlpha (a)); g.strokePath (ngon (c, R, 14, 0.2244f), PathStrokeType (1.4f));
    const float from = -2.4f, to = 2.4f, ang = from + (to - from) * v, zero = zeroAt >= 0 ? zeroAt : param->convertFrom0to1 (0) < 0 && param->convertFrom0to1 (1) > 0 ? param->convertTo0to1 (0) : param->convertFrom0to1 (0) < 0 && param->convertFrom0to1 (1) <= 0 ? 1.0f : 0.0f;
    ignoreUnused (def); const float z = from + (to - from) * zero; Path arc; arc.addCentredArc (c.x, c.y, R, R, 0, jmin (z, ang), jmax (z, ang), true); glow (g, arc, col.withMultipliedAlpha (a), 2.6f, over || dragging ? 1.0f : 0.5f);
    drawEye (g, c, R * 0.52f, col.withMultipliedAlpha (a), over || dragging ? 0.8f : 0.25f, ang - MathConstants<float>::halfPi);
    if (entry == nullptr) { g.setColour (text.withMultipliedAlpha (a)); g.setFont (font (14.5f, true)); g.drawFittedText (format (param->convertFrom0to1 (v)), low.toNearestInt(), Justification::centred, 1, 0.8f); }
}

void Knob::mouseDown (const MouseEvent& e) { if (param == nullptr || ! isEnabled()) return; proc.mark(); at = param->getValue(); last = e.position; dragging = true; param->beginChangeGesture(); if (onTouch) onTouch(); }
void Knob::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return; const auto d = e.position - last; last = e.position;
    at = jlimit (0.0f, 1.0f, at + (d.x - d.y) / (e.mods.isShiftDown() || e.mods.isCommandDown() ? 1000.0f : 190.0f)); param->setValueNotifyingHost (at); repaint();
}
void Knob::mouseUp (const MouseEvent&) { if (dragging) { param->endChangeGesture(); dragging = false; repaint(); } }
void Knob::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    if (param == nullptr || ! isEnabled()) return; const auto t = Time::getMillisecondCounter(); if (t - lastWheel > 600) proc.mark(); lastWheel = t;
    Processor::tap (*param, jlimit (0.0f, 1.0f, param->getValue() + (w.isReversed ? -1 : 1) * (w.deltaY + w.deltaX) * 0.12f)); if (onTouch) onTouch();
}
void Knob::mouseDoubleClick (const MouseEvent&)
{
    if (param == nullptr || ! isEnabled()) return;
    entry = std::make_unique<TextEditor>(); addAndMakeVisible (*entry); entry->setBounds (getLocalBounds().removeFromBottom (24)); entry->setFont (font (14.5f)); entry->setJustification (Justification::centred);
    entry->setText (format (param->convertFrom0to1 (param->getValue())), false); entry->selectAll(); entry->grabKeyboardFocus();
    entry->onReturnKey = [this] { typed (entry->getText()); }; entry->onEscapeKey = [this] { typed ({}); }; entry->onFocusLost = [this] { typed (entry != nullptr ? entry->getText() : String()); };
}
void Knob::typed (const String& s)
{
    if (entry == nullptr) return;
    auto e = std::shared_ptr<TextEditor> (std::move (entry)); e->onFocusLost = nullptr; MessageManager::callAsync ([e] {});
    const auto t = s.trim().toLowerCase();
    if (t.containsAnyOf ("0123456789")) { float v = t.retainCharacters ("-.0123456789").getFloatValue(); if (t.contains ("k")) v *= 1000; proc.mark(); param->beginChangeGesture(); param->setValueNotifyingHost (jlimit (0.0f, 1.0f, toNorm ? toNorm (v) : param->convertTo0to1 (v))); param->endChangeGesture(); if (onTouch) onTouch(); }
    repaint();
}

// ------------------------------------------------------------------ lists and mix
ListButton::ListButton (Processor& p, RangedAudioParameter* q, const String& l, const char* choices, std::function<float (int)> toN, std::function<int (float)> fromN, const String& tip) : HexButton (l), label (l), proc (p), param (q), to (std::move (toN)), from (std::move (fromN))
{
    setTooltip (tip); setTitle (l); for (auto& s : choiceList (choices)) names.add (s);
    onClick = [this]
    {
        PopupMenu m; m.addSectionHeader (label); const int now = from (param->getValue()); for (int k = 0; k < names.size(); ++k) m.addItem (k + 1, names[k], true, k == now);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (*this).withParentComponent (getTopLevelComponent()), [safe = SafePointer<ListButton> (this)] (int r) { if (safe != nullptr && r > 0) { safe->proc.mark(); Processor::tap (*safe->param, safe->to (r - 1)); if (safe->onTouch) safe->onTouch(); } });
    };
}
void ListButton::tick() { const int n = jlimit (0, names.size() - 1, from (param->getValue())); if (n != shown) { shown = n; setButtonText (names[n]); } }

void MixBar::paint (Graphics& g)
{
    use (*this); const auto r = getLocalBounds().toFloat().reduced (2); const auto p = hex (r, r.getHeight() * 0.36f); const float v = param()->getValue();
    { Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); g.setColour (line.withAlpha (0.07f)); g.fillRect (r); g.setColour (line.withAlpha (0.34f)); g.fillRect (r.withWidth (r.getWidth() * v)); }
    g.setColour (line.withAlpha (isMouseOverOrDragging() ? 1.0f : 0.6f)); g.strokePath (p, PathStrokeType (1.2f)); g.setColour (look::text); g.setFont (font (14.5f)); g.drawText ("Mix " + String (roundToInt (v * 100)) + "%", r, Justification::centred);
}
void MixBar::mouseDown (const MouseEvent&) { proc.mark(); at = param()->getValue(); param()->beginChangeGesture(); }
void MixBar::mouseDrag (const MouseEvent& e) { param()->setValueNotifyingHost (jlimit (0.0f, 1.0f, at + (float) e.getDistanceFromDragStartX() / (float) getWidth())); repaint(); }
void MixBar::mouseUp (const MouseEvent&) { param()->endChangeGesture(); repaint(); }

// ------------------------------------------------------------------ robot
void BotView::tick (const Face& f)
{
    face.eyes = f.eyes; face.mouth = f.mouth; face.flare = f.flare;
    if (proc.page == FinishPageId) { face.flare = 0; const int s[] { CleanPageId, TonePageId, FxPageId }; for (size_t i = 0; i < 3; ++i) face.eyes[i] = proc.sectionOn (s[i]) ? 0.35f + 0.65f * f.eyes[i] : 0.0f; }
    ++count; const int c = count % 170; face.blink = c < 4 || (count % 510 > 176 && count % 510 < 180);
    repaint();
}
void BotView::paint (Graphics& g) { use (*this); drawBot (g, getLocalBounds().toFloat().reduced (8), face, theme (current), 1.6f); }

void Switcher::paint (Graphics& g)
{
    use (*this); const int now = current; const float w = (float) getWidth() / (float) numPages;
    for (int i = 0; i < numPages; ++i)
    {
        const auto& t = theme (i); auto r = Rect ((float) i * w, 0, w, (float) getHeight()).reduced (2); const auto box = poly ({ { r.getX() + 8, r.getY() }, { r.getRight() - 8, r.getY() }, { r.getRight(), r.getY() + 8 }, { r.getRight(), r.getBottom() }, { r.getX(), r.getBottom() }, { r.getX(), r.getY() + 8 } });
        const bool on = proc.sectionOn (i), here = i == now;
        g.setColour (t.line.withAlpha (here ? 0.24f : i == hover ? 0.14f : 0.05f)); g.fillPath (box); g.setColour (t.line.withAlpha (here ? 1.0f : 0.4f)); g.strokePath (box, PathStrokeType (here ? 1.8f : 1.0f));
        Face f; const float p = on ? 0.8f : 0.0f; f.eyes = { p, p, p };
        const auto name = r.removeFromBottom (18); Graphics::ScopedSaveState s (g); if (! on && ! here) g.setOpacity (0.6f);
        drawBot (g, r.reduced (4, 4), f, t, 0.9f);
        g.setColour (here ? Colours::white : t.text.withAlpha (0.8f)); g.setFont (font (12.5f, here)); g.drawFittedText (t.name, name.toNearestInt(), Justification::centred, 1, 0.8f);
    }
    use (now);
}

// ------------------------------------------------------------------ presets
PresetPanel::PresetPanel (Processor& p) : proc (p), list (*this)
{
    addAndMakeVisible (view); view.setViewedComponent (&list, false); view.setScrollBarsShown (true, false); view.setScrollBarThickness (9);
    for (auto* b : { &whole, &sound, &master, &own }) { addAndMakeVisible (b); b->setClickingTogglesState (false); }
    whole.onClick = [this] { pick (0); }; sound.onClick = [this] { pick (1); }; master.onClick = [this] { pick (2); }; own.onClick = [this] { pick (3); }; own.setTooltip ("Presets you saved. Each one holds every setting, Clean included.");
    addChildComponent (title); title.setFont (font (14.5f)); title.setJustification (Justification::centredLeft); title.setIndents (8, 0); title.setTextToShowWhenEmpty ("Name it", theme (1).dim); title.setTitle ("Name of your preset"); title.setInputRestrictions (60); title.onTextChange = [this] { lampSave(); }; title.onReturnKey = [this] { saveNow(); }; addChildComponent (save); save.onClick = [this] { saveNow(); }; whole.setTooltip ("Complete voices. Sets every section except Clean, and keeps your key."); sound.setTooltip ("Microphones, field recordings and finished voices. Sets Tone and Finish."); master.setTooltip ("Voices for songs, in your key and tempo, then presets for mixing and mastering.");
    addAndMakeVisible (stack); stack.setClickingTogglesState (true); stack.setTooltip ("On: a preset joins the bands you already have. Off: it replaces them.");
    addAndMakeVisible (search); search.setFont (font (14.5f)); search.setJustification (Justification::centredLeft); search.setIndents (8, 0); search.setTextToShowWhenEmpty ("Search presets", theme (1).dim); search.onTextChange = [this] { build(); }; search.setTitle ("Search presets");
    search.onEscapeKey = [this] { search.clear(); build(); };
    which = proc.currentOwn.isNotEmpty() ? 3 : proc.currentPreset >= 0 ? shelfOf (proc.currentPreset) : jlimit (0, 3, proc.view ("shelf", 0)); if (which < 3 && proc.currentPreset >= 0) open.set (which, headingOf (proc.currentPreset));
}
static const char* const favouritesTitle = "Favourites";
void PresetPanel::pick (int shelf_) { view.setViewPosition (0, 0); which = shelf_; proc.setView ("shelf", which); refresh(); }
void PresetPanel::lampSave() { const bool there = mine.contains (title.getText().trim(), true); save.setButtonText (there ? "Replace" : "Save"); save.setEnabled (title.getText().trim().isNotEmpty()); }
void PresetPanel::askName() { if (which != 3) pick (3); title.setText (proc.currentOwn, false); lampSave(); title.grabKeyboardFocus(); title.selectAll(); }
void PresetPanel::saveNow()
{
    const auto n = title.getText().trim(); if (n.isEmpty()) return; const bool ok = proc.saveOwn (n); title.setText (ok ? String() : n, false); title.setTextToShowWhenEmpty (ok ? "Saved" : "Could not save there", dim); title.giveAwayKeyboardFocus(); search.clear(); refresh(); if (ok) reveal();
}

void PresetPanel::refresh()
{
    stack.setVisible (proc.page == TonePageId && (which == 1 || which == 2)); title.setVisible (which == 3); save.setVisible (which == 3); int k = 0; for (auto* b : { &whole, &sound, &master, &own }) b->setToggleState (which == k++, dontSendNotification);
    use (proc.page); search.setTextToShowWhenEmpty ("Search presets", dim); search.applyColourToAllText (look::text); title.applyColourToAllText (look::text); resized();
}

String PresetPanel::headingOf (int i) { const String g (presets()[(size_t) i].group); return g == "Voice" ? "Sung in a mix" : g; }
void PresetPanel::toggle (const String& group)
{
    const auto was = open[which]; open.set (which, was == group ? String() : group); build();
    for (auto& r : rows) if (r.preset < 0 && r.own < 0 && r.title == group && (r.y < view.getViewPositionY() || was != group)) { view.setViewPosition (0, was == group ? jmax (0, r.y - view.getHeight() / 2) : r.y); break; }      // the group you opened starts at the top
}
void PresetPanel::star (int i)
{
    const auto key = Processor::favouriteKey (presets()[(size_t) i]); const int y = view.getViewPositionY(), was = list.getHeight(); const bool on = ! stars.contains (key);
    if (! Processor::setFavourite (key, on)) return; build(); if (y > 0) view.setViewPosition (0, jmax (0, y + (openGroup() == favouritesTitle ? 0 : list.getHeight() - was)));      // the list stays still under the mouse
}
String PresetPanel::openGroup() const { return open[which]; }
int PresetPanel::rowOf (const String& t) const { for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i].preset >= 0 ? t == presets()[(size_t) rows[(size_t) i].preset].name : rows[(size_t) i].own < 0 && t == rows[(size_t) i].title) return i; return -1; }
Rectangle<int> PresetPanel::starArea (int i) const { const auto& r = rows[(size_t) i]; return { list.getWidth() - 34, r.y, 34, 34 }; }

void PresetPanel::build()
{
    rows.clear(); mine = Processor::ownPresets(); stars = Processor::favourites(); lampSave(); const auto q = search.getText().trim();
    int y = 0; const float width = (float) jmax (100, view.getWidth() - 12);
    auto heading = [&] (const String& t, int count) { const int h = count > 0 ? 36 : 30; rows.push_back ({ y, h, -1, -1, t, count }); y += h; };
    auto add = [&] (int i) { const auto& p = presets()[(size_t) i]; const int h = jmax (46, 27 + (int) std::ceil (paragraphHeight (p.note, width - 76, 13.0f)) + 6); rows.push_back ({ y, h, i, -1, {}, 0, stars.contains (Processor::favouriteKey (p)) }); y += h; };
    // With a search every shelf is looked through, so nobody has to know where a preset lives
    for (int s = 0; s < 4; ++s)
    {
        if (q.isEmpty() ? s != which : s == 3 && mine.isEmpty()) continue;
        if (s == 3) { bool first = true; for (int i = 0; i < mine.size(); ++i) if (q.isEmpty() || mine[i].containsIgnoreCase (q)) { if (first) { heading ("Mine", 0); first = false; } rows.push_back ({ y, 34, -1, i, {} }); y += 34; } continue; }
        const auto all = onShelf (s);
        if (q.isNotEmpty()) { String group; for (int i : all) { const auto& p = presets()[(size_t) i]; const auto h = headingOf (i); if (! (String (p.name) + " " + p.note + " " + h).containsIgnoreCase (q)) continue; if (group != h) heading (group = h, 0); add (i); } continue; }
        // One group open at a time, so the whole shelf stays in view
        std::vector<std::pair<String, std::vector<int>>> groups; for (int i : all) if (stars.contains (Processor::favouriteKey (presets()[(size_t) i]))) { if (groups.empty()) groups.push_back ({ favouritesTitle, {} }); groups[0].second.push_back (i); }
        for (int i : all) { const auto h = headingOf (i); if (groups.empty() || groups.back().first != h) groups.push_back ({ h, {} }); groups.back().second.push_back (i); }
        for (auto& [name, in] : groups) { heading (name, (int) in.size()); if (name == open[s]) for (int i : in) add (i); }
    }
    list.setSize ((int) width, jmax (y, 90)); list.repaint();
}

bool PresetPanel::isLoaded (const Row& r) const { return r.own >= 0 ? proc.currentOwn == mine[r.own] : r.preset >= 0 && proc.currentPreset == r.preset; }
void PresetPanel::reveal()
{
    if (proc.presetTitle().isEmpty()) return; const int s = proc.currentOwn.isNotEmpty() ? 3 : shelfOf (proc.currentPreset); if (s != which && search.isEmpty()) pick (s);
    if (s < 3 && search.isEmpty() && std::none_of (rows.begin(), rows.end(), [this] (auto& r) { return isLoaded (r); })) { open.set (s, headingOf (proc.currentPreset)); build(); }
    for (auto& r : rows) if (isLoaded (r) && (r.y < view.getViewPositionY() || r.y + r.h > view.getViewPositionY() + view.getHeight())) view.setViewPosition (0, r.y - view.getHeight() / 3); list.repaint();
}
void PresetPanel::paint (Graphics&) {}
void PresetPanel::resized()
{
    auto r = getLocalBounds();
    { auto t = r.removeFromTop (34); const int w = t.getWidth(); whole.setBounds (t.removeFromLeft (w * 35 / 100)); sound.setBounds (t.removeFromLeft (w * 23 / 100)); master.setBounds (t.removeFromLeft (w * 22 / 100)); own.setBounds (t); r.removeFromTop (4); } if (stack.isVisible()) { stack.setBounds (r.removeFromBottom (34)); r.removeFromBottom (4); }
    if (title.isVisible()) { auto t = r.removeFromBottom (32); r.removeFromBottom (4); save.setBounds (t.removeFromRight (84)); title.setBounds (t.reduced (2, 1)); }
    search.setBounds (r.removeFromTop (30).reduced (2, 0)); r.removeFromTop (6); view.setBounds (r); build();
}

int PresetPanel::List::rowAt (int y) const { for (int i = 0; i < (int) owner.rows.size(); ++i) if (auto& r = owner.rows[(size_t) i]; (r.preset >= 0 || r.own >= 0 || r.count > 0) && y >= r.y && y < r.y + r.h) return i; return -1; }
void PresetPanel::List::mouseMove (const MouseEvent& e) { const int h = rowAt (e.y); if (h != hover) { hover = h; repaint(); } setMouseCursor (h >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); }
void PresetPanel::List::mouseUp (const MouseEvent& e)
{
    const int i = rowAt (e.y); if (e.getDistanceFromDragStart() > 6 || i < 0) return; const auto r = owner.rows[(size_t) i];
    if (r.count > 0) { owner.toggle (r.title); return; } if (r.preset >= 0 && owner.starArea (i).contains (e.getPosition())) { owner.star (r.preset); return; }
    if (r.own < 0) { if (owner.onLoad) owner.onLoad (r.preset); repaint(); return; }
    const auto n = owner.mine[r.own]; if (! e.mods.isPopupMenu()) { if (owner.onOwn) owner.onOwn (n); repaint(); return; }
    PopupMenu m; m.addSectionHeader (n); m.addItem (1, "Load"); m.addItem (2, "Replace with what I have now"); m.addItem (3, "Move to the bin");
    m.showMenuAsync (PopupMenu::Options().withMousePosition().withParentComponent (getTopLevelComponent()), [safe = SafePointer<List> (this), n] (int k) { if (safe == nullptr || k <= 0) return; auto& o = safe->owner; if (k == 1 && o.onOwn) o.onOwn (n); if (k == 2) o.proc.saveOwn (n); if (k == 3) o.proc.deleteOwn (n); o.build(); });
}
void PresetPanel::List::paint (Graphics& g)
{
    use (*this); const auto clip = g.getClipBounds();
    if (owner.rows.empty()) { g.setColour (dim); g.setFont (font (14)); if (owner.which == 3 && owner.search.isEmpty()) paragraph (g, "Nothing saved yet. Set things up the way you like, type a name below and press Save. Your presets stay on this computer through updates, and every project can use them.", getLocalBounds().toFloat().reduced (8, 6), 14, dim); else g.drawText ("Nothing matches that", getLocalBounds(), Justification::centred); return; }
    for (auto& r : owner.rows)
    {
        if (r.y + r.h < clip.getY() || r.y > clip.getBottom()) continue; auto b = Rect (0, (float) r.y, (float) getWidth(), (float) r.h);
        const bool on = owner.isLoaded (r), over = hover >= 0 && &r == &owner.rows[(size_t) jmin (hover, (int) owner.rows.size() - 1)]; if (r.own >= 0) { if (on || over) { g.setColour (line.withAlpha (on ? 0.26f : 0.12f)); g.fillRect (b.reduced (0, 1)); } drawEye (g, { 22, b.getCentreY() }, 7, eye, on ? 0.9f : 0.3f); g.setColour (on ? Colours::white : look::text); g.setFont (font (14.5f, on)); g.drawFittedText (owner.mine[r.own], Rectangle<int> (42, r.y, getWidth() - 46, r.h), Justification::centredLeft, 1, 0.8f); continue; }
        if (r.count > 0)      // a group: an arrow, its name and how many are inside
        {
            const bool isOpen = owner.openGroup() == r.title; if (over || isOpen) { g.setColour (line.withAlpha (over ? 0.16f : 0.08f)); g.fillRect (b.reduced (0, 1)); }
            Path arrow; arrow.addTriangle (-4, -4.5f, -4, 4.5f, 4, 0); g.setColour (line); g.fillPath (arrow, AffineTransform::rotation (isOpen ? MathConstants<float>::halfPi : 0).translated (14, b.getCentreY()));
            g.setFont (font (15, true)); g.drawText (r.title, b.withTrimmedLeft (28).withTrimmedRight (40), Justification::centredLeft); g.setColour (dim); g.setFont (font (13)); g.drawText (String (r.count), b.withTrimmedRight (10), Justification::centredRight); continue;
        }
        if (r.preset < 0) { g.setColour (line); g.setFont (font (15, true)); g.drawText (r.title, b.withTrimmedLeft (4).withTrimmedBottom (3), Justification::bottomLeft); continue; }
        const auto& p = presets()[(size_t) r.preset];
        if (on || over) { g.setColour (line.withAlpha (on ? 0.26f : 0.12f)); g.fillRect (b.reduced (0, 1)); }
        thumb (g, Rect (4, b.getY() + 7, 58, 28), p);
        g.setColour (on ? Colours::white : look::text); g.setFont (font (14.5f, on)); g.drawFittedText (p.name, Rectangle<int> (70, r.y + 5, getWidth() - 106, 18), Justification::left, 1, 0.8f);
        if (r.star || over) { Path star; star.addStar ({ (float) getWidth() - 17, b.getY() + 15 }, 5, 3.2f, 7.5f); g.setColour (r.star ? eye : dim); if (r.star) g.fillPath (star); else g.strokePath (star, PathStrokeType (1.2f)); }
        paragraph (g, p.note, Rect (70, b.getY() + 25, b.getWidth() - 76, b.getHeight() - 26), 13, dim);
    }
}

// ------------------------------------------------------------------ lesson
#if JUCE_MAC
 #define VOCULATOR_ALT "Option"
#else
 #define VOCULATOR_ALT "Alt"
#endif

const std::vector<Lesson::Step>& Lesson::steps() const
{
    using L = Lesson&; auto now = [] (Processor& p, int i) { return p.band (i); };
    static const std::vector<Step> eq {
        { "Meet the screen", "An EQ turns parts of a sound up or down. Low notes sit on the left of my face, high ones on the right. The dim line is your sound going in. The bright shape is what comes out. My mouth shows the same thing as a wave.\n\nNo music playing? Use my practice sound.", 1, nullptr },
        { "Make a band", "A band is one spot you want to change. Double-click anywhere on the screen to make one.\n\nEach band gets its own colour.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used) return true; return false; } },
        { "Frequency: where", "Drag the dot left and right. This picks which part of the sound you are touching. Listen to how the character moves.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && std::abs (std::log2 (now (l.proc, i).freq / l.base[(size_t) i].freq)) > 1) return true; return false; } },
        { "Gain: how much", "Drag the dot up to boost and down to cut. Zero is the middle line.\n\nTry at least 6 dB so you hear it. In real life 2 or 3 is often plenty.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && std::abs (now (l.proc, i).gain) >= 6) return true; return false; } },
        { "Q: how wide", "Hold Shift and drag the dot. Up makes it narrow, for one bad note. Down makes it wide, for a gentle change in tone.\n\nThe scroll wheel does it too.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && std::abs (std::log2 (now (l.proc, i).q / l.base[(size_t) i].q)) > 1) return true; return false; } },
        { "Cuts and shelves", "A low cut removes everything below a point. That is how you zap rumble. A shelf raises or lowers everything past a point.\n\nDrag the Low cut shape from the row at the top onto the screen.", 2, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && now (l.proc, i).type == LowCut) return true; return false; } },
        { "Grab a range", "Hold Shift and drag across an empty stretch of the screen. You now hold everything between two points. Drag up or down to move it all together, or pull the edges.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && now (l.proc, i).type == Range) return true; return false; } },
        { "Hunt the whistle", "My practice sound hides a whistle in the Harsh area. Make a band there and boost it. Narrow it with Shift. Hold " VOCULATOR_ALT " while you drag to hear only that spot.\n\nWhen the whistle is loudest, pull the dot down 6 dB or more.", 1, [now] (L l) { for (int i = 0; i < numBands; ++i) { auto b = now (l.proc, i); if (b.used && b.type == Bell && b.freq > 2350 && b.freq < 3100 && b.gain <= -6) return true; } return false; } },
        { "Only when needed", "Some problems come and go, like sharp esses. Turn on \"Only when needed\" under the screen and the band rests until its area sticks out. The ring around the dot fills as it wakes up.", 3, [now] (L l) { for (int i = 0; i < numBands; ++i) if (now (l.proc, i).used && now (l.proc, i).dynamic) return true; return false; } },
        { "Check yourself", "Press \"Hear original\". I match the volume first, because louder always seems better.\n\nIf you prefer the original, undo and use less.", 4, [] (L l) { return l.proc.compare.load() != l.baseCompare; } },
        { "You are ready", "Start with a preset that names your problem, then drag its dots to fit your sound. Or press Ask and I will listen for you.\n\nCutting usually beats boosting. Your own settings come back when you finish.", 0, nullptr } };
    static const std::vector<Step> fx {
        { "The rack", "Eight slots, played from left to right. Click an empty one to choose an effect. Click a full one to see its controls. Drag a slot to move it: order matters.", 1, nullptr },
        { "The picture", "Each kind of effect draws what it does. Echoes are copies of me walking away: drag one to change the gap. Filters show their curve, spaces show how the ring dies away.", 2, nullptr },
        { "On the beat", "Beat follows the tempo in Cubase. Choose Free to set the time yourself.", 3, nullptr },
        { "Mix and Duck", "Mix sets how much you hear. Duck pulls an echo or a space down while you speak and lets it bloom in the gaps, so the words stay clear.", 3, nullptr } };
    static const std::vector<Step> ms {
        { "The whole chain", "Clean, Tone, Voice, Effects, then the limiter. My eyes show which robots are working. Click a head in the chain to switch it on or off, double-click to visit it.", 1, nullptr },
        { "Where is it going?", "Pick what you are making in Deliver to. It sets the loudness target and the ceiling, and the check on the right looks for what that place asks for.", 3, nullptr },
        { "Loudness", "LUFS is how loud people feel a recording is. Podcasts sit near -16. Audiobooks use plain RMS instead, plus a quiet background.", 1, nullptr },
        { "Push and ceiling", "Push raises the level into the limiter, which stops anything passing the ceiling. Play the loudest part and press Hit target. If the red drips stay past 3 dB or so, back off.", 3, nullptr } };
    static const std::vector<Step> cl {
        { "Clean goes first", "I tidy the recording before anyone else touches it. Red on the picture is what I take away. Take as little as you can: a little noise sounds more natural than a scrubbed voice.", 1, nullptr },
        { "Learn the noise", "Play a second or two where nobody talks and press Learn noise. Then I know exactly what to remove. Hear what goes plays only the part I take away: if you hear words in it, use less.", 2, nullptr },
        { "Repairs", "Switch on only what you need. Hiss is for steady sounds, fans included. Any noise copes with traffic and keyboards, but can dull a voice that was fine.", 3, nullptr },
        { "Breaths, S and level", "Breaths and sharp s are turned down only while they last. The level rider moves a fader for you, so quiet lines come up before the compressor sees them.", 5, nullptr },
        { "The gate", "Drag the line just above the noise. The gaps go down by the amount you choose. 10 dB sounds natural, silence sounds like a hole.", 6, nullptr } };
    static const std::vector<Step> vo {
        { "The notes", "The keyboard on the left shows which notes are allowed. The thin line is what you sang, the bright one is what comes out. Click keys to choose your own notes.", 1, nullptr },
        { "Autotune", "Pick the key and scale of the song first. Speed decides the character: 0 snaps hard, 80 and up sounds natural. Humanize keeps the life in long notes.", 2, nullptr },
        { "Pitch and body", "Pitch moves the note. Body changes how big the speaker is and leaves the note alone. Try both down 3 for a giant.", 3, nullptr },
        { "Vocoder and layers", "The vocoder plays your words on an oscillator: one note, one wave is the classic. Layers add extra singers in the key you picked.", 5, nullptr },
        { "Quality or Live", "Quality looks further ahead for the cleanest result, and Cubase lines the track up. Live is quick enough to hear while you record. Stretch is there to compare on big jumps up.", 3, nullptr } };
    return page == TonePageId ? eq : page == FxPageId ? fx : page == FinishPageId ? ms : page == CleanPageId ? cl : vo;
}

Lesson::Lesson (Processor& p, Display& d) : proc (p), display (d)
{
    for (auto* b : { &back, &next, &sound, &begin, &midi, &folder }) addAndMakeVisible (b); begin.strong = true; begin.onClick = [this] { start(); };
    midi.setTooltip ("Sends one short A2 note out of the plug-in, to check that Cubase can record MIDI from it."); midi.onClick = [this] { proc.midiTest.press(); };
    folder.setTooltip ("Opens the folder with the presets you saved, to copy or share them."); folder.onClick = [] { auto f = Processor::ownFolder(); f.createDirectory(); f.revealToUser(); };
    back.onClick = [this] { go (at - 1); }; next.onClick = [this] { if (at + 1 >= (int) steps().size()) { stop(); if (onEnd) onEnd(); } else go (at + 1); };
    sound.setClickingTogglesState (true); sound.onClick = [this] { proc.demo = sound.getToggleState(); };
    sound.setTooltip ("Replaces your track with a short built-in loop until the lesson ends.");
}
void Lesson::start() { if (running) return; page = proc.page; running = true; if (page == TonePageId) { proc.beginPractice(); display.select (-1); } go (0); resized(); }
void Lesson::stop()
{
    if (! running) return; running = false; proc.demo = false; proc.compare = false; sound.setToggleState (false, dontSendNotification);
    proc.endPractice(); display.select (-1); resized(); repaint();         // the exercise bands go, the user's EQ returns, everything else stays
}
void Lesson::go (int i) { at = jlimit (0, (int) steps().size() - 1, i); passed = false; for (int k = 0; k < numBands; ++k) base[(size_t) k] = proc.band (k); baseCompare = proc.compare; back.setEnabled (at > 0); next.setButtonText (at + 1 == (int) steps().size() ? "Finish" : "Next"); repaint(); }
void Lesson::tick()
{
    if (! running) return; if (page == TonePageId && ! proc.practising()) { stop(); return; }          // a preset or a project was loaded meanwhile
    const auto& s = steps()[(size_t) at];
    for (int k = 0; k < numBands; ++k) if (auto b = proc.band (k); b.used && ! base[(size_t) k].used) base[(size_t) k] = b;       // measure a new band from where it began
    if (s.done && ! passed && s.done (*this)) { passed = true; repaint(); }
    if (next.strong != (passed || ! s.done)) { next.strong = passed || ! s.done; next.repaint(); }
}
void Lesson::resized()
{
    for (auto* b : { &back, &next, &sound }) b->setVisible (running); for (auto* b : { &begin, &midi, &folder }) b->setVisible (! running); auto r = getLocalBounds().reduced (4);
    if (! running) { for (auto* b : { &folder, &midi }) { b->setBounds (r.removeFromBottom (34)); r.removeFromBottom (4); } begin.setBounds (r.removeFromTop (38)); return; }
    auto b = r.removeFromBottom (36); back.setBounds (b.removeFromLeft (b.getWidth() / 2)); next.setBounds (b); r.removeFromBottom (4); sound.setBounds (r.removeFromBottom (36));
}
void Lesson::paint (Graphics& g)
{
    use (*this);
    if (! running)
    {
        auto r = getLocalBounds().toFloat().reduced (8, 6).withTrimmedTop (48).withTrimmedBottom (78); const String what (theme (proc.page).name); auto foot = r.removeFromBottom (18);
        paragraph (g, "A short tour of the " + what + " page" + (proc.page == TonePageId ? ", with a practice sound. It clears the EQ to practise on. Your own EQ comes back when you finish or leave, and your project keeps your EQ throughout." : ". It changes nothing."), r, 15, text);
        g.setColour (dim); g.setFont (font (13)); g.drawText ("VOCULATOR " JucePlugin_VersionString, foot, Justification::centredLeft); return;
    }
    const auto& s = steps()[(size_t) at]; auto r = getLocalBounds().toFloat().reduced (8, 6);
    auto dots = r.removeFromTop (14); for (size_t i = 0; i < steps().size(); ++i) { g.setColour ((int) i <= at ? line : wire); g.fillPath (ngon ({ dots.getX() + 5 + (float) i * 16, dots.getCentreY() }, (int) i == at ? 5.5f : 3.5f, 8)); }
    r.removeFromTop (8); g.setColour (Colours::white); g.setFont (font (18, true)); g.drawText (s.title, r.removeFromTop (24), Justification::left); r.removeFromTop (4);
    const float h = paragraphHeight (s.body, r.getWidth(), 15); paragraph (g, s.body, r.withHeight (h + 4), 15, text);
    if (passed) { auto b = r.withTrimmedTop (h + 14).withHeight (26); g.setColour (line.withAlpha (0.3f)); g.fillPath (hex (b.withWidth (150), 9)); g.setColour (Colours::white); g.setFont (font (15, true)); g.drawText ("You got it", b.withWidth (150), Justification::centred); }
}

// ------------------------------------------------------------------ ask
AskPanel::AskPanel (Processor& p, Display& d) : proc (p), display (d), list (*this)
{
    for (auto* c : std::initializer_list<Component*> { &voice, &mix, &view, &again, &all }) addAndMakeVisible (c); view.setViewedComponent (&list, false); view.setScrollBarsShown (true, false); view.setScrollBarThickness (8); list.setInterceptsMouseClicks (false, true);
    voice.setTooltip ("Speak for ten seconds. I look for noise, hum, pops, sharp S, room echo, mouth clicks, mud, harshness and level."); mix.setTooltip ("Play a finished track. I look for areas that stick out.");
    voice.onClick = [this] { startVoice(); }; mix.onClick = [this] { start(); }; again.onClick = [this] { open(); }; all.onClick = [this] { applyAll(); }; lamps();
}
void AskPanel::begin (bool v)
{
    forVoice = v; need = v ? VoiceCheck::seconds : 6; rate = proc.rate(); ask.start (rate); found.clear(); advice.clear(); rows.clear(); buttons.clear(); readings = {}; sound.clear(); if (v) sound.reserve ((size_t) (rate * (need + 1))); heard = 0; still = 0; mode = Listening; began = Time::getMillisecondCounter(); lastPos = (v ? proc.after : proc.before).position(); lamps(); resized(); repaint();
}
void AskPanel::lamps() { voice.setToggleState (forVoice, dontSendNotification); mix.setToggleState (! forVoice, dontSendNotification); }
bool AskPanel::applied (size_t i) const
{
    if (i >= rows.size()) return false; auto& r = rows[i]; if (r.useBand) return r.slot >= 0 && proc.band (r.slot).used && std::abs (proc.band (r.slot).freq / r.fix.freq - 1) < 0.01f;
    return std::all_of (r.set.begin(), r.set.end(), [&] (auto& s) { return std::abs (proc.value (s.first) - s.second) < 0.01f * jmax (1.0f, std::abs (s.second)); });
}
void AskPanel::doIt (size_t i)
{
    auto& r = rows[i]; for (auto& s : r.set) proc.setValue (s.first, s.second); if (r.useBand) { proc.setValue ("eq_on", 1); r.slot = proc.addBand (r.fix); if (r.slot >= 0) display.select (r.slot); }
}
void AskPanel::apply (size_t i) { if (i >= rows.size() || applied (i)) return; proc.mark(); doIt (i); if (onFix) onFix (rows[i].useBand || String (rows[i].set.back().first) == "output" ? TonePageId : CleanPageId); resized(); repaint(); }
void AskPanel::applyAll() { proc.mark(); int page = -1; for (size_t i = 0; i < rows.size(); ++i) if (! applied (i)) { doIt (i); if (page < 0) page = rows[i].useBand || String (rows[i].set.back().first) == "output" ? TonePageId : CleanPageId; } if (page >= 0 && onFix) onFix (page); resized(); repaint(); }
// It hears the sound after what you already have on, so it never suggests the same fix twice.
void AskPanel::listen()
{
    const auto pos = (forVoice ? proc.after : proc.before).position();
    if (! forVoice) { if (pos - lastPos >= (uint32) Spectrum::n / 2) { lastPos = pos; if (ask.addFrame (spec.analyse (proc.after, pos).data())) heard = ask.numFrames() * Spectrum::n * 0.5 / proc.rate(); } return; }
    if (proc.rate() != rate) { begin (true); return; }
    const int n = (int) jmin (pos - lastPos, (uint32) Tap::size - 8192u); if (n <= 0) return; lastPos = pos; block.resize ((size_t) n); proc.after.read (pos, block.data(), n); float top = 0; for (float v : block) top = jmax (top, std::abs (v));
    if (sound.empty() && top < 0.002f) return;         // waits for the first word
    still = top < 1.0e-6f ? still + n : 0; if (still > rate) return;                // playback has stopped
    for (float v : block) sound.push_back (v); heard = (double) sound.size() / rate;
}
void AskPanel::finish()
{
    mode = Done;
    if (forVoice)
    {
        readings = VoiceCheck::measure (sound, rate); if (! readings.quietFound) mode = Unsure; else advice = VoiceCheck::advise (readings); sound = {};
        if (proc.flag ("clean_on") && (proc.flag ("cl_np_on") || proc.flag ("cl_ai_on"))) advice.erase (std::remove_if (advice.begin(), advice.end(), [] (auto& a) { return a.name == "Noise" || a.name == "Changing noise"; }), advice.end());        // one noise tool is enough, and it needs a few seconds to settle
        for (auto& a : advice) rows.push_back ({ a.name, a.why, a.does, a.set, a.fix, a.useBand });
    }
    else { found = ask.finish(); for (auto& f : found) rows.push_back ({ f.name, f.why, "Tone: " + hz (f.fix.freq), {}, f.fix, true }); }
    buttons.clear(); for (size_t i = 0; i < rows.size(); ++i) { auto* b = buttons.add (new HexButton ("Apply")); b->setTitle ("Apply: " + rows[i].name); b->onClick = [this, i] { apply (i); }; list.addAndMakeVisible (b); } view.setViewPosition (0, 0); resized();
}
void AskPanel::tick()
{
    if (mode == Done) { bool left = false; for (int i = 0; i < buttons.size(); ++i) { const bool on = applied ((size_t) i); left |= ! on; if (buttons[i]->isEnabled() == on) { buttons[i]->setEnabled (! on); buttons[i]->setButtonText (on ? "Done" : "Apply"); } } all.setEnabled (left); return; }       // Undo brings Apply back
    if (mode != Listening) return; listen(); if (mode != Listening) return;
    if (heard >= need) finish(); else if (heard < 0.1 && Time::getMillisecondCounter() - began > (forVoice ? 15000u : 6000u)) { mode = Silent; resized(); }
    repaint();
}
float AskPanel::rowHeight (const Row& r, float w) const { return 24 + paragraphHeight (r.why, w - 8, 13.5f) + 4 + paragraphHeight (r.does, w - 8, 13.5f) + 16; }
String AskPanel::summary() const { return forVoice && mode == Done ? "Your voice is at " + String (roundToInt (readings.voice)) + " dB. The pauses are " + String (roundToInt (readings.voice - readings.floor)) + " dB below it." : String(); }
void AskPanel::resized()
{
    auto r = getLocalBounds().reduced (4); auto t = r.removeFromTop (32); voice.setBounds (t.removeFromLeft (t.getWidth() / 2)); mix.setBounds (t); r.removeFromTop (34);
    auto b = r.removeFromBottom (36); again.setButtonText (mode == Idle ? "Listen" : "Listen again"); again.setVisible (mode != Listening); const bool many = mode == Done && rows.size() > 1; all.setVisible (many); if (many) all.setBounds (b.removeFromRight (b.getWidth() / 2)); again.setBounds (b); r.removeFromBottom (4);
    view.setVisible (mode == Done && ! rows.empty()); view.setBounds (r); const int w = r.getWidth() - 10; float y = 0; for (size_t i = 0; i < rows.size(); ++i) { if ((int) i < buttons.size()) buttons[(int) i]->setBounds (w - 72, (int) y, 70, 28); y += rowHeight (rows[i], (float) w); } if (summary().isNotEmpty()) y += paragraphHeight (summary(), (float) w - 8, 13.5f) + 8; list.setSize (w, jmax (1, (int) std::ceil (y)));
}
void AskPanel::List::paint (Graphics& g)
{
    use (owner); const float w = (float) getWidth(); float y = 0;
    for (auto& r : owner.rows) { g.setColour (line); g.setFont (font (15.5f, true)); g.drawText (r.name, Rect (4, y + 3, w - 82, 20), Justification::left); const float h = paragraphHeight (r.why, w - 8, 13.5f); paragraph (g, r.why, Rect (4, y + 28, w - 8, h + 2), 13.5f, dim); paragraph (g, r.does, Rect (4, y + 32 + h, w - 8, 40), 13.5f, text); y += owner.rowHeight (r, w); }
    if (const auto s = owner.summary(); s.isNotEmpty()) paragraph (g, s, Rect (4, y, w - 8, 60), 13.5f, dim);
}
void AskPanel::paint (Graphics& g)
{
    use (*this); auto r = getLocalBounds().toFloat().reduced (8, 6).withTrimmedTop (34); g.setColour (Colours::white); g.setFont (font (18, true)); auto head = r.removeFromTop (28); auto say = [&] (const char* h, const String& s) { g.drawText (h, head, Justification::left); paragraph (g, s, r, 15, text); };
    if (mode == Listening)
    {
        g.drawText (forVoice && heard <= 0 ? "Start talking" : "Listening", head, Justification::left); const float p = (float) jlimit (0.0, 1.0, heard / need); auto b = r.removeFromTop (22); g.setColour (wire); g.strokePath (hex (b, 8), PathStrokeType (1.2f));
        { Graphics::ScopedSaveState s (g); g.reduceClipRegion (hex (b, 8)); g.setColour (line.withAlpha (0.6f)); g.fillRect (b.withWidth (b.getWidth() * p)); }
        paragraph (g, forVoice ? "Speak as you normally do for ten seconds, with a pause between sentences. A recording works too." : "Play the busiest part of your track. I need about six seconds.", r.withTrimmedTop (12), 15, text);
    }
    else if (mode == Idle) say ("Ask", "Choose your voice or the whole mix. I listen for a few seconds, then point out what I hear with a gentle setting for each.\n\nNothing changes until you press Apply.");
    else if (mode == Silent) say ("I hear nothing", forVoice ? "Turn on Monitor on the track, or press play in Cubase, then ask me again." : "Press play in Cubase, then ask me again.");
    else if (mode == Unsure) say ("I can't tell", "I found no quiet moment. Either the noise is nearly as loud as your voice, or there was no pause. Leave a second between sentences and try again.");
    else if (rows.empty()) say (forVoice ? "Nothing needed" : "Sounds balanced", forVoice ? "This is a clean recording. " + summary() : "Nothing sticks out to me. If something still bothers you, make a band, boost it and sweep until you find it.");
    else g.drawText ("Here is what I hear", head, Justification::left);
}
}
