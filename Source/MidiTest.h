#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>

namespace voculator
{
// Sends one short note, to prove the host can record MIDI from this plug-in.
// The screen only calls press(). Everything else belongs to the audio thread: no locks, no allocation of its own.
class MidiTest
{
public:
    static constexpr int channel = 1, note = 45, velocity = 100;        // A2
    static constexpr double seconds = 0.5;

    void press() { request.store (true); }
    bool isSounding() const { return lamp.load(); }                     // for the button's light

    // Playback stopped or restarted: forget any waiting press. If a note is on, its note-off goes out first thing next block.
    void stop() { request.store (false); waiting = false; if (sounding) { sounding = false; oweOff = true; } lamp.store (false); }

    void process (juce::MidiBuffer& midi, int numSamples, double sampleRate)
    {
        midi.clear(); if (numSamples <= 0) return;
        int at = 0;                                                     // first free sample in this block
        const bool pressed = request.exchange (false);
        if (oweOff || (pressed && sounding)) { midi.addEvent (juce::MidiMessage::noteOff (channel, note), 0); oweOff = sounding = false; at = 1; }
        if (pressed) waiting = true;
        // A new note never shares a sample with the last note-off, so no host can put them in the wrong order.
        if (waiting && at < numSamples)
        {
            midi.addEvent (juce::MidiMessage::noteOn (channel, note, (juce::uint8) velocity), at);
            waiting = false; sounding = true; left = juce::jmax (1, juce::roundToInt (seconds * sampleRate));
        }
        else at = 0;
        if (sounding)
        {
            if (left < numSamples - at) { midi.addEvent (juce::MidiMessage::noteOff (channel, note), at + left); sounding = false; }
            else left -= numSamples - at;
        }
        lamp.store (sounding || waiting);
    }

private:
    std::atomic<bool> request { false }, lamp { false };
    bool sounding = false, waiting = false, oweOff = false; int left = 0;
};
}
