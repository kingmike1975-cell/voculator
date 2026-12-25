#pragma once
#include "Panels.h"

namespace voculator
{
class PageView : public juce::Component
{
public:
    explicit PageView (Processor& p, int s) : proc (p), section (s) {}
    virtual void tick() { for (auto& k : knobs) k->tick(); for (auto& b : switches) b->tick(); for (auto& b : lists) b->tick(); }
    virtual look::Rect spot (int) const { return {}; }       // where the lesson points
protected:
    // Controls built from the table in Params.h. Touching one wakes its section, and its module when it has one.
    Knob& knob (const char* id, const char* module = nullptr);
    SwitchButton& toggle (const char* id, const char* wakes = nullptr);
    ListButton& list (const char* id, const char* module = nullptr);
    std::function<void()> waker (const char* module);
    Processor& proc; const int section; std::vector<std::unique_ptr<Knob>> knobs; std::vector<std::unique_ptr<SwitchButton>> switches; std::vector<std::unique_ptr<ListButton>> lists;
};

// One line of controls that belong together: a name that switches it on, a small picture, and its knobs.
struct Module { const char *name, *onId; std::vector<juce::Component*> parts; juce::Component* picture = nullptr; };

// The compressor's picture: level over time, with the threshold to drag.
class CompPic : public juce::Component
{
public:
    explicit CompPic (Processor& p) : proc (p) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    float yOf (float db) const { return juce::jmap (juce::jlimit (-60.0f, 0.0f, db), -60.0f, 0.0f, (float) getHeight() - 2, 4.0f); }
    Processor& proc; juce::Point<float> last; double thr = 0, ratio = 0; bool dragging = false;
};
class MorePic : public juce::Component { public: MorePic (Processor& p, int k) : proc (p), kind (k) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; private: Processor& proc; int kind; };      // what the extra tools are doing now
class WarmPic : public juce::Component { public: explicit WarmPic (Processor& p) : proc (p) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; private: Processor& proc; };

// ---------------------------------------------------------------- tone: EQ, compressor, warmth
class TonePage : public PageView
{
public:
    explicit TonePage (Processor&);
    void tick() override; void resized() override; void paint (juce::Graphics&) override; look::Rect spot (int) const override;
    void setView (int v) { view = v; resized(); } int view = 1;             // 0 spectrum, 1 both, 2 scope
    Display display; Scope scope; CompPic compPic; WarmPic warmPic; MorePic bassPic, bandsPic, densePic, excPic;
    void showModule (int i) { module = juce::jlimit (0, (int) modules.size() - 1, i); proc.setView ("toneTab", module); resized(); repaint(); } int module = 1; std::vector<Module> modules;       // in the order the sound passes through them
private:
    struct Shape : HexButton
    {
        Shape (TonePage& p, int t); void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; TonePage& page; int type; bool pulling = false;
    };
    void showBand(); juce::Rectangle<int> strip; std::vector<std::unique_ptr<HexButton>> tabs;
    std::vector<std::unique_ptr<Shape>> shapes; juce::Rectangle<int> row, chin;
    std::unique_ptr<Knob> freq, gain, q, amount, output, trigger;
    HexButton shape { "Bell" }, channel { "Stereo" }, slope { "24 dB/oct" }, power { "On" }, listen { "Listen" }, dynamic { "Only when needed" }, remove { "Remove" }, match { "Match" };
    int shownFor = -2; Band shownBand;
};

// ---------------------------------------------------------------- effects rack
class RackStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RackStrip (Processor& p) : proc (p) { setTitle ("Effects rack"); setTooltip ("Click an empty slot to add an effect. Drag to change the order. Right-click for more."); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent& e) override { hover = placeAt (e.position); repaint(); } void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    std::function<void (int)> onSelect; int selected = -1;
    void choose (int slot);                                     // the menu of effects
    look::Rect cell (int place) const { const float w = (float) getWidth() / numSlots; return { (float) place * w, 0, w, (float) getHeight() }; }
private:
    int placeAt (juce::Point<float> p) const { return juce::jlimit (0, numSlots - 1, (int) (p.x * numSlots / (float) juce::jmax (1, getWidth()))); }
    look::Rect lamp (int place) const { return cell (place).reduced (3).removeFromTop (24).removeFromLeft (26); }
    Processor& proc; int hover = -1, from = -1, to = -1; bool dragging = false;
};
class FxPic : public juce::Component                            // what the chosen effect does, drawn
{
public:
    explicit FxPic (Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    int slot = -1; double phase = 0;
private:
    void echoes (juce::Graphics&, look::Rect, const FxType&, const float* v); void filter (juce::Graphics&, look::Rect, const FxType&, const float* v); void space (juce::Graphics&, look::Rect, const FxType&, const float* v); void movement (juce::Graphics&, look::Rect, const FxType&, const float* v); void drive (juce::Graphics&, look::Rect, const FxType&, const float* v); void machine (juce::Graphics&, look::Rect, const FxType&, const float* v); void place (juce::Graphics&, look::Rect, const FxType&, const float* v);
    int dragKnob() const; Processor& proc; float at = 0; juce::Point<float> last; bool dragging = false; double reel = 0, reelAt = 0;
};
class FxPage : public PageView
{
public:
    explicit FxPage (Processor&);
    void tick() override; void resized() override; void paint (juce::Graphics&) override; look::Rect spot (int) const override;
    void select (int slot); RackStrip strip; FxPic pic;
private:
    void build(); void openSpace();
    std::vector<std::unique_ptr<Knob>> own; std::vector<std::unique_ptr<ListButton>> ownLists; std::vector<std::unique_ptr<SwitchButton>> ownSwitches; std::vector<std::pair<juce::Component*, juce::String>> cells;
    HexButton change { "Change" }, remove { "Remove" }, load { "Load file" }; int slot = -1, builtFor = -2; juce::Rectangle<int> low, head; std::unique_ptr<juce::FileChooser> chooser;
};

// ---------------------------------------------------------------- voice: autotune, pitch and body, layers, vocoder
class TunePic : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TunePic (Processor& p) : proc (p) { setTitle ("Autotune notes"); setTooltip ("Click keys to choose which notes are allowed."); }
    void tick(); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent& e) override { hover = e.position.x < keys ? noteAt (e.position.y) : -1; setMouseCursor (hover >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); } void mouseExit (const juce::MouseEvent&) override { hover = -1; }
    float yOf (float note) const { return (float) getHeight() * (0.5f - (note - middle) / span); } int noteAt (float y) const { return juce::roundToInt (middle + (0.5f - y / (float) getHeight()) * span); }
private:
    int allowed() const; static constexpr float keys = 58, span = 19; Processor& proc; float middle = 48, aim = 48; int hover = -1;
};
class VoicePage : public PageView
{
public:
    explicit VoicePage (Processor&);
    void tick() override; void resized() override; void paint (juce::Graphics&) override; look::Rect spot (int) const override;
    void showModule (int i) { module = juce::jlimit (0, (int) modules.size() - 1, i); proc.setView ("voiceTab", module); resized(); repaint(); } int module = 0; std::vector<Module> modules; TunePic pic;
private:
    std::vector<juce::Component*> tune, body; std::vector<std::unique_ptr<HexButton>> tabs; juce::Rectangle<int> top, mid, low; int shownFor = -1;
};

// ---------------------------------------------------------------- clean
class NoisePic : public juce::Component                          // what comes in, what is left, and the noise it knows
{
public:
    explicit NoisePic (Processor& p) : proc (p) { setInterceptsMouseClicks (false, false); }
    void tick(); void paint (juce::Graphics&) override;
private:
    static constexpr int points = 140; static double hz (int i) { return 40 * std::pow (450.0, i / (double) (points - 1)); } float yOf (float db) const { return juce::jmap (juce::jlimit (-110.0f, -10.0f, db), -110.0f, -10.0f, (float) getHeight() - 2, 6.0f); }
    Processor& proc; Spectrum spec; std::array<float, points> in, out, noise; bool fresh = true; int turn = 0;
};
class LevelPic : public juce::Component                          // level over time, the gate line to drag, and the fader
{
public:
    explicit LevelPic (Processor& p) : proc (p) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); setTitle ("Gate level"); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
private:
    float yOf (float db) const { return juce::jmap (juce::jlimit (-80.0f, 0.0f, db), -80.0f, 0.0f, (float) getHeight() - 2, 4.0f); }
    Processor& proc; float last = 0; double thr = 0; bool dragging = false;
};
class CleanPage : public PageView
{
public:
    explicit CleanPage (Processor&);
    void tick() override; void resized() override; void paint (juce::Graphics&) override; look::Rect spot (int) const override;
    HexButton learn { "Learn noise" }, forget { "Forget" }, hear { "Hear what goes" }; NoisePic noise; LevelPic level;
    struct Card { const char* onId; int tool; SwitchButton* head; std::vector<juce::Component*> parts; juce::Rectangle<int> box; }; std::vector<Card> cards;
private:
    juce::Rectangle<int> top; juce::uint32 began = 0; int shownLag = -1;
};

// ---------------------------------------------------------------- finish
class FinishPage : public PageView
{
public:
    explicit FinishPage (Processor&);
    void tick() override; void resized() override; void paint (juce::Graphics&) override; look::Rect spot (int) const override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override;
    std::function<void (int)> onVisit;
private:
    float yOf (float lufs) const { return juce::jmap (juce::jlimit (-36.0f, 0.0f, lufs), -36.0f, 0.0f, graph.getBottom() - 4, graph.getY() + 6); }
    std::array<look::Rect, numPages> stage; look::Rect graph, figures; bool dragging = false; int hover = -1, delivered = -1;
    HexButton hit { "Hit target" }, reset { "Reset meter" }, mono { "Mono check" };
};
}
