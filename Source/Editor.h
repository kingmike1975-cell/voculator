#pragma once
#include "Pages.h"

namespace voculator
{
class Editor : public juce::AudioProcessorEditor, public look::PageHolder, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void show (int page);
    void showSide (int which);                         // 0 presets, 1 help and lesson, 2 ask
    void step();                                       // one screen frame

    Style style; Processor& proc;
    BotView bot; Switcher switcher; PresetPanel presetPanel; CleanPage clean; TonePage eq; VoicePage voice; FxPage fx; FinishPage master; MixBar mix; Lesson lesson; AskPanel ask;
private:
    void timerCallback() override { step(); }
    PageView& view (int i) { switch (i) { case CleanPageId: return clean; case TonePageId: return eq; case VoicePageId: return voice; case FxPageId: return fx; default: return master; } }
    void nextPreset (int dir);
    HexButton tabPresets { "Presets" }, tabLesson { "Help" }, tabAsk { "Ask" }, power { "EQ on" }, lock { "Lock" }, save { "Save" }, prev { "<" }, name { "Presets" }, next { ">" }, undo { "Undo" }, redo { "Redo" }, ab { "A" }, compare { "Hear original" }, freeze { "Freeze" }, viewMode { "View" };
    juce::TooltipWindow tips { this, 700 };
    juce::Rectangle<int> side, main; int which = 0, frame = 0; std::array<float, 4> meter {}; float level = 0;
};
}
