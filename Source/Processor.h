#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "Ask.h"
#include "Rack.h"
#include "Voice.h"
#include "Clean.h"
#include "ToneMore.h"
#include "Delivery.h"
#include "VoicePresets.h"
#include "MidiTest.h"

namespace voculator
{
// Recent samples shared with the display. One writer (audio), one reader (screen).
class Tap
{
public:
    static constexpr int size = 1 << 16;
    void push (float v)
    {
        const auto i = pos.load (std::memory_order_relaxed);
        data[(size_t) (i & (size - 1))].store (v, std::memory_order_relaxed);
        pos.store (i + 1, std::memory_order_release);
    }
    juce::uint32 position() const { return pos.load (std::memory_order_acquire); }
    void read (juce::uint32 end, float* out, int n) const
    {
        for (int i = 0; i < n; ++i)
            out[i] = data[(size_t) ((end - (juce::uint32) n + (juce::uint32) i) & (size - 1))].load (std::memory_order_relaxed);
    }
private:
    std::vector<std::atomic<float>> data = std::vector<std::atomic<float>> ((size_t) size);
    std::atomic<juce::uint32> pos { 0 };
};

// Slow readings for the scrolling pictures: a few numbers per step.
template <int Fields, int Size>
class History
{
public:
    static constexpr int size = Size;
    void push (const std::array<float, Fields>& v)
    {
        const auto i = pos.load (std::memory_order_relaxed);
        for (size_t f = 0; f < Fields; ++f) data[(size_t) (i % Size)][f].store (v[f], std::memory_order_relaxed);
        pos.store (i + 1, std::memory_order_release);
    }
    juce::uint32 position() const { return pos.load (std::memory_order_acquire); }
    float get (juce::uint32 end, int back, int field) const
    {
        if (back < 0 || (juce::uint32) back >= end || back >= Size - 4) return -120.0f;
        return data[(size_t) ((end - 1 - (juce::uint32) back) % Size)][(size_t) field].load (std::memory_order_relaxed);
    }
private:
    std::vector<std::array<std::atomic<float>, Fields>> data = std::vector<std::array<std::atomic<float>, Fields>> ((size_t) Size);
    std::atomic<juce::uint32> pos { 0 };
};

enum Page { CleanPageId, TonePageId, VoicePageId, FxPageId, FinishPageId, numPages };
enum SlotField { SlotType, SlotOn, SlotPlace, SlotMix, SlotLevel, SlotKnob };
class FileFx;

class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    using Snapshot = std::vector<float>;
    enum Field { Used, On, TypeF, Freq, Gain, Q, Width, Slope, Chan, Dyn, Trig, numFields };

    Processor();
    ~Processor() override;
private:
    explicit Processor (std::shared_ptr<std::array<std::atomic<int>, numSlots>>);
public:

    // The project of bands, as the screen sees it
    Band band (int i) const;
    void setBand (int i, const Band& b);
    void setField (int i, Field f, float value);
    juce::RangedAudioParameter* param (int i, Field f) const { return fields[(size_t) i][(size_t) f]; }
    int addBand (const Band& b);                      // returns the slot, or -1 when all 16 are taken
    double amount() const { return amountP->load() * 0.01; }

    void beginDrag (int i, Field f) { param (i, f)->beginChangeGesture(); }
    void endDrag (int i, Field f) { param (i, f)->endChangeGesture(); }

    // One finished change from a button, a list or the wheel. The host hears it as a complete move, so it can record it.
    static void tap (juce::RangedAudioParameter& p, float normalised) { p.beginChangeGesture(); p.setValueNotifyingHost (normalised); p.endChangeGesture(); }

    // Undo works on whole snapshots. Call mark() just before a change.
    void mark();
    bool undo();
    bool redo();
    bool canUndo() const { return ! undos.empty(); }
    bool canRedo() const { return ! redos.empty(); }
    Snapshot snapshot() const;
    void restore (const Snapshot&);
    // A change of everything at once fades out first and comes back when the new chain has filled. The caller waits up to an eighth of a second.
    void hush(); void unhush() { hushWant = false; }
    void switchAB();
    bool isB() const { return slotB; }

    void loadPreset (int index, bool addToCurrent); void startCharacter();
    int currentPreset = -1;                           // in the built-in list; -1 for none, or for one of the user's own
    juce::String currentOwn;                          // the user's own preset, by name
    juce::String presetTitle() const;                 // empty when nothing was loaded
    bool edited() const;                              // has anything moved since the preset was loaded or saved?
    int page = TonePageId;

    // The user's own presets: one small file each, holding every setting. They live outside the plug-in, so updates and reinstalls leave them alone.
    static juce::File ownFolder(); static inline juce::File ownFolderForTests;
    static juce::StringArray ownPresets();
    static juce::StringArray favourites(); static bool setFavourite (const juce::String& key, bool on); static juce::String favouriteKey (const Preset& p) { return juce::String (p.group) + ": " + p.name; }      // starred built-in presets, one line each in a small file beside the user's own
    bool saveOwn (const juce::String& name); bool loadOwn (const juce::String& name); bool deleteOwn (const juce::String& name);

    // A locked section stays as it is whatever preset is loaded
    bool locked (int page_) const { return (locks >> page_ & 1) != 0; }
    void setLocked (int page_, bool);
    static int sectionOf (const juce::String& parameterId);      // -1 for bypass

    // The lesson clears the EQ to practise on. Until it ends, saving a project saves the user's own settings, and ending it puts back the EQ and nothing else.
    void beginPractice(); void endPractice(); bool practising() const { return ! practice.empty(); }

    // What the window looked like, kept with the project
    int view (const char* id, int otherwise) const { return (int) state.state.getProperty (id, otherwise); }
    void setView (const char* id, int v) { state.state.setProperty (id, v, nullptr); }
    float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    void setValue (const char* id, float v);
    bool flag (const char* id) const { return value (id) > 0.5f; }
    bool sectionOn (int page_) const { return onP[(size_t) page_]->load() > 0.5f; }
    static const char* sectionId (int page_) { static const char* n[] { "clean_on", "tone_on", "voice_on", "fx_on", "fin_on" }; return n[page_]; }
    static const char* mixId (int page_) { static const char* n[] { "clean_mix", "tone_mix", "voice_mix", "fx_mix", "fin_mix" }; return n[page_]; }

    // The effects rack
    static juce::String slotId (int slot, int field) { static const char* n[] { "type", "on", "place", "mix", "level" }; return "fx" + juce::String (slot + 1) + "_" + (field < SlotKnob ? juce::String (n[field]) : juce::String::charToString ((juce::juce_wchar) ('a' + field - SlotKnob))); }
    juce::RangedAudioParameter* slotParam (int slot, int field) const { return slotP[(size_t) slot][(size_t) field]; }
    float slotValue (int slot, int field) const { return slotRaw[(size_t) slot][(size_t) field]->load(); }
    int slotType (int slot) const { return juce::roundToInt (slotValue (slot, SlotType)); }
    void setSlot (int slot, int field, float value);
    void setSlotType (int slot, int type);                                     // with that effect's starting values
    void swapEffect (int slot, int type);                                      // the same, but one that was in this slot before returns as you left it
    int addEffect (int type);                                                  // first empty slot, at the end; -1 when full
    void moveSlot (int slot, int place);                                       // place counts from 0
    std::array<int, numSlots> rackOrder() const { return Rack::sorted (rackSettings()); }
    RackSettings rackSettings() const;
    bool loadSpace (int slot, const juce::File&);                              // impulse response for "Your own space"
    juce::String spaceName (int slot) const;
    CompSettings compSettings() const;
    GlueSettings glueSettings() const;
    VoiceSettings voiceSettings() const;
    int voiceLatency (int engine) const;
    CleanSettings cleanSettings() const; MoreSettings moreSettings() const; int cleanLatency() const { return clean->latency (cleanSettings()); }
    CleanSection& cleaner() const { return *clean; }                            // noise print, lamps and pictures

    // Shared with the audio thread
    std::atomic<int> soloBand { -1 };
    std::atomic<bool> compare { false };              // hear the original at matched loudness
    std::atomic<bool> demo { false };
    std::atomic<float> loudIn { -100.0f }, loudOut { -100.0f }, rawIn { -100.0f }, peakIn { 0.0f }, peakOut { 0.0f };
    std::array<std::atomic<float>, numBands> dynNow {}, relNow {};
    Tap before, after;                                // around the EQ
    Tap cleaned;                                      // after the Clean section
    History<3, 4096> cleanHistory;                    // level in, level out, fader (dB), every 256 samples
    std::atomic<bool> hearRemoved { false };          // listen to what Clean takes away
    std::array<std::atomic<float>, 6> moreDoing {};   // close bass, three bands, density, exciter: dB now
    Tap left, right;                                  // what leaves the plugin
    History<3, 4096> compHistory;                     // level in, level out, reduction (dB), every 256 samples
    History<3, 3000> loudHistory;                     // short-term, momentary, limiter reduction, every 0.1 s
    std::atomic<float> compRed { 0.0f }, limRed { 0.0f }, momentary { -120.0f }, shortTerm { -120.0f }, integrated { -120.0f }, truePeak { -120.0f };
    std::atomic<float> bookRms { -120.0f }, bookFloor { -120.0f }, bookPeak { -120.0f }, tempo { 120.0f }, voiceLevel { 0.0f };
    History<3, 2048> tuneHistory;                     // note sung, note aimed for, note coming out, every 4 ms (0 = none)
    std::atomic<bool> resetLoudness { false }, monoCheck { false };
    double rate() const { return fs.load(); }
    MidiTest midiTest;

    juce::AudioProcessorValueTreeState state;
    std::shared_ptr<std::array<std::atomic<int>, numSlots>> slotTypes;         // lets the host show real units for rack knobs

    // AudioProcessor
    const juce::String getName() const override { return "VOCULATOR"; }
    void prepareToPlay (double, int) override;
    void releaseResources() override { midiTest.stop(); }
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { midiTest.process (m, b.getNumSamples(), fs); run (b); }
    void processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer& m) override { midiTest.process (m, b.getNumSamples(), fs); run (b); }
    bool supportsDoublePrecisionProcessing() const override { return true; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return sectionOn (FxPageId) ? 12.0 : 0.0; }       // echoes and rooms ring on after the clip ends
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    template <typename T> void run (juce::AudioBuffer<T>&);
    void timerCallback() override;                    // tells the host when the delay changes
    int wantedLatency() const;
    double demoSample();

    std::array<std::array<juce::RangedAudioParameter*, numFields>, numBands> fields {};
    std::array<std::array<std::atomic<float>*, numFields>, numBands> raw {};
    std::atomic<float>* amountP = nullptr; std::atomic<float>* outputP = nullptr; std::atomic<float>* bypassP = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;

    std::array<std::atomic<float>*, numPages> onP {}, mixP {};
    std::array<std::atomic<float>*, 9> compP {}, glueP {}; std::atomic<float>*autoP = nullptr, *eqP = nullptr, *compOnP = nullptr, *glueOnP = nullptr;
    std::array<std::atomic<float>*, 3> limP {};
    std::array<std::array<juce::RangedAudioParameter*, SlotKnob + numFxKnobs>, numSlots> slotP {}; std::array<std::array<std::atomic<float>*, SlotKnob + numFxKnobs>, numSlots> slotRaw {};
    std::array<std::unique_ptr<FileFx>, numSlots> spaces;
    int toneLatency() const { return (glueOnP->load() > 0.5f ? Glue::delay : 0) + (excOnP->load() > 0.5f ? Exciter::delay : 0); }
    int finishLatency() const { return Limiter::lookahead (fs) + Limiter::interp; }
    int voiceLag() const { return voice->latency ((int) std::lround (engineP->load())); }
    std::vector<std::atomic<float>*> specP; std::atomic<float> *engineP = nullptr, *excOnP = nullptr;             // specP: one per line of the table in Params.h
    std::unique_ptr<VoiceSection> voice; std::unique_ptr<CleanSection> clean; CloseBassFix bassFix; DensityFix dense; ThreeBands three; Exciter exciter; double cleanIn = 0, cleanOut = 0; int cleanCount = 0; std::array<bool, numPages> awake {};
    void tone (double* l, double* r, int n); void finish (double* l, double* r, int n);
    std::array<BandRunner, numBands> runners;
    Compressor comp; Glue glue; Limiter limiter; Loudness loud; Delivery book; Rack rack;
    std::array<Blend, numPages> blend; Aligned dryLine; Clock clock;
    std::array<double, 3> partMix {}; std::array<double, numMoreTools> moreMix {}; std::atomic<bool> hushWant { false }, hushed { false }; std::atomic<juce::uint32> lastBlock { 0 }; double hushMix = 1; int hushHold = 0;
    double push = 1, monoMix = 0, histIn = 0, histOut = 0, limMax = 0; int histCount = 0;
    std::array<Filter1, 2> solo;
    std::array<Filter1, 2> weight;                    // loudness weighting, before and after
    Band soloShape; int soloNow = -1;
    double soloMix = 0, compareMix = 0, bypassMix = 0, outGain = 1, dryGain = 1, energyIn = 0, energyOut = 0, energyRaw = 0;
    std::atomic<double> fs { 48000.0 };
    struct Moment { Snapshot s; int preset = -1; juce::String own; Snapshot asLoaded; };       // the settings, and what the header said about them
    Moment moment() const { return { snapshot(), currentPreset, currentOwn, asLoaded }; } void restore (const Moment&);
    void loaded (int preset, const juce::String& own) { currentPreset = preset; currentOwn = own; asLoaded = snapshot(); }
    void changed() { updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); }       // for what is saved but is not a parameter
    std::unique_ptr<juce::XmlElement> pack (const char* tag, const Snapshot&) const; Snapshot unpack (const juce::XmlElement&) const;
    void readSpaces();
    std::vector<Moment> undos, redos; Moment other; bool slotB = false; Snapshot asLoaded, practice; size_t practiceMark = 0; int locks = 0;
    std::array<std::map<int, std::array<float, numFxKnobs + 2>>, numSlots> lastUsed;          // knobs, mix and level of effects that were swapped out

    juce::Random rng; std::array<double, 7> pink {}; juce::int64 demoPos = 0; std::array<double, 4> phase {}; double demoLp = 0;
};
}
