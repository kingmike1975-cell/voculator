#pragma once
#include "Scope.h"
#include "VoiceCheck.h"

namespace voculator
{
// A knob is a robot eye in its socket. Drag up or down, double-click to type a value.
class Knob : public juce::Component, public juce::SettableTooltipClient
{
public:
    using Format = std::function<juce::String (float)>;
    Knob (Processor& p, juce::String label, juce::RangedAudioParameter* param, Format f, const juce::String& tip);
    void setParam (juce::RangedAudioParameter* p) { param = p; repaint(); }
    void setLabel (const juce::String& s) { label = s; setTitle (s); repaint(); }
    juce::Colour own; Format format;
    std::function<float (float)> toNorm; float zeroAt = -1;       // for controls whose saved 0 to 1 means something else
    std::function<void()> onTouch;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void tick() { if (param != nullptr && param->getValue() != shown) { shown = param->getValue(); repaint(); } }
private:
    void typed (const juce::String&);
    Processor& proc; juce::String label; juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::TextEditor> entry; float at = 0, shown = -1; bool over = false, dragging = false; juce::uint32 lastWheel = 0; juce::Point<float> last;
};

// Buttons that show and change a setting: on/off, or a list that opens as a menu.
class SwitchButton : public HexButton
{
public:
    SwitchButton (Processor& p, juce::RangedAudioParameter* q, const juce::String& text, const juce::String& tip) : HexButton (text), proc (p), param (q) { setTooltip (tip); onClick = [this] { proc.mark(); Processor::tap (*param, param->getValue() > 0.5f ? 0.0f : 1.0f); if (onTouch) onTouch(); }; }
    void tick() { setToggleState (param->getValue() > 0.5f, juce::dontSendNotification); }
    std::function<void()> onTouch;
private:
    Processor& proc; juce::RangedAudioParameter* param;
};
class ListButton : public HexButton
{
public:
    ListButton (Processor&, juce::RangedAudioParameter*, const juce::String& label, const char* choices, std::function<float (int)> toNorm, std::function<int (float)> fromNorm, const juce::String& tip);
    void tick(); std::function<void()> onTouch; juce::String label; juce::StringArray names;
private:
    Processor& proc; juce::RangedAudioParameter* param; std::function<float (int)> to; std::function<int (float)> from; int shown = -1;
};

// Drag sideways: how much of a section you hear.
class MixBar : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit MixBar (Processor& p) : proc (p) { setTitle ("Section mix"); setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); setTooltip ("How much of this section you hear. Double-click for 100%."); }
    void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override { proc.mark(); Processor::tap (*param(), 1); repaint(); }
    void tick() { if (param()->getValue() != shown) { shown = param()->getValue(); repaint(); } }
private:
    juce::RangedAudioParameter* param() const { return proc.state.getParameter (Processor::mixId (proc.page)); }
    Processor& proc; float at = 0, shown = -1;
};

// The big robot. It reacts to the sound and blinks.
class BotView : public juce::Component
{
public:
    explicit BotView (Processor& p) : proc (p) { setTitle ("VOCULATOR"); setInterceptsMouseClicks (false, false); }
    void tick (const look::Face& fromSound);
    void paint (juce::Graphics&) override;
    look::Face face;
private:
    Processor& proc; int count = 0;
};

// Five small heads: the section switcher.
class Switcher : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Switcher (Processor& p) : proc (p) { setTitle ("Sections"); setTooltip ("Switch between the five robots. A lit robot is working on your sound."); }
    std::function<void (int)> onPick;
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onPick && contains (e.getPosition())) onPick (juce::jlimit (0, numPages - 1, e.x * numPages / getWidth())); }
    void mouseMove (const juce::MouseEvent& e) override { hover = e.x * numPages / getWidth(); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
private:
    Processor& proc; int hover = -1;
};

// Presets: characters, studio (microphones and finished voices), music, and the user's own. The name box saves what is set now.
class PresetPanel : public juce::Component
{
public:
    explicit PresetPanel (Processor&); juce::Component& listForTests() { return list; }
    void resized() override;
    void paint (juce::Graphics&) override;
    void refresh();                                    // after a page change
    void reveal();                                     // scroll to the loaded preset
    std::function<void (int)> onLoad; std::function<void (const juce::String&)> onOwn;
    void toggle (const juce::String& group); void star (int preset); juce::Rectangle<int> starArea (int row) const; int rowOf (const juce::String& title) const;       // a group folds; a star keeps a preset at the top
    juce::String openGroup() const;
    void askName();                                    // opens Mine, ready to type a name
    int shelfShown() const { return which; } bool stacking() const { return stack.getToggleState(); }
private:
    struct List : juce::Component
    {
        explicit List (PresetPanel& o) : owner (o) {}
        void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
        void mouseUp (const juce::MouseEvent&) override; int rowAt (int y) const;
        PresetPanel& owner; int hover = -1;
    };
    struct Row { int y, h, preset, own; juce::String title; int count = 0; bool star = false; };         // preset: in the built-in list; own: in mine; neither: a heading, with how many are under it
    static juce::String headingOf (int preset);
    void build(); void pick (int shelf); bool isLoaded (const Row&) const; void lampSave(); void saveNow();
    Processor& proc; List list; juce::Viewport view; std::vector<Row> rows; juce::StringArray mine, stars, open { {}, {}, {}, {} };      // open: the one unfolded group on each shelf
    HexButton whole { "Characters" }, sound { "Studio" }, master { "Music" }, own { "Mine" }, stack { "Add on top" }, save { "Save" }; juce::TextEditor search, title; int which = 0;
    friend struct List;
};

// The robot explains: one step at a time, most of them hands-on. Opening the Help tab changes nothing; the lesson begins with its own button.
class Lesson : public juce::Component
{
public:
    Lesson (Processor&, Display&);
    ~Lesson() override { stop(); }
    void start(); void stop();
    void tick();
    void resized() override; void paint (juce::Graphics&) override;
    std::function<void()> onEnd; std::function<void (int)> onPage;
    int spotlight() const { return running ? steps()[(size_t) at].spot : 0; }
    bool running = false;
    struct Step { const char *title, *body; int spot; std::function<bool (Lesson&)> done; };
private:
    const std::vector<Step>& steps() const;
    void go (int);
    Processor& proc; Display& display; int at = 0, page = 0; bool passed = false; std::array<Band, numBands> base; bool baseCompare = false;
    HexButton back { "Back" }, next { "Next" }, sound { "Play practice sound" };
public:
    HexButton begin { "Start the lesson" }, midi { "MIDI test" }, folder { "My presets folder" };
};

// Ask Voculator: listens, then lists what it heard with a fix for each.
class AskPanel : public juce::Component
{
public:
    AskPanel (Processor&, Display&);
    void open() { begin (forVoice); }                  // when its tab is pressed
    void start() { begin (false); }                    // the mix: areas that stick out
    void startVoice() { begin (true); }                // ten seconds of someone speaking
    void tick(); void apply (size_t); void applyAll(); bool applied (size_t) const;
    void resized() override; void paint (juce::Graphics&) override;
    std::function<void (int page)> onFix;
    std::vector<Finding> found; std::vector<Advice> advice; VoiceReadings readings;
    bool finished() const { return mode == Done; } bool unsure() const { return mode == Unsure; }
private:
    struct Row { juce::String name, why, does; std::vector<std::pair<const char*, float>> set; Band fix; bool useBand = false; int slot = -1; };
    struct List : juce::Component { explicit List (AskPanel& o) : owner (o) {} void paint (juce::Graphics&) override; AskPanel& owner; };
    void begin (bool voice); void listen(); void finish(); void doIt (size_t); void lamps(); float rowHeight (const Row&, float width) const; juce::String summary() const;
    Processor& proc; Display& display; Ask ask; Spectrum spec; juce::uint32 lastPos = 0; double heard = 0, need = 6, rate = 48000; juce::uint32 began = 0; int still = 0; enum { Idle, Listening, Done, Silent, Unsure } mode = Idle; bool forVoice = true;
    std::vector<double> sound; std::vector<float> block; std::vector<Row> rows; List list; juce::Viewport view; juce::OwnedArray<HexButton> buttons;
    HexButton voice { "My voice" }, mix { "The mix" }, again { "Listen" }, all { "Apply all" };
};

namespace look { void thumb (Graphics&, Rect, const Preset&); void paragraph (Graphics&, const juce::String&, Rect, float size, Colour); float paragraphHeight (const juce::String&, float width, float size); }
}
