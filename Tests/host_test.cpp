// Loads the built plug-in the way a music program does, through the real VST3 file, and checks what the class tests cannot.
// Run: VoculatorHostTest <path to VOCULATOR.vst3> [ids <file>]      "ids" writes the parameter ids and names, to compare with an older build
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
#include <thread>
#if JUCE_MAC
 #include <mach/mach.h>
 extern "C" { void* objc_autoreleasePoolPush (void); void objc_autoreleasePoolPop (void*); }
 struct Pool { void* p = objc_autoreleasePoolPush(); ~Pool() { objc_autoreleasePoolPop (p); } };      // a real host empties this after every event
 static double megabytes() { task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT; task_info (mach_task_self(), TASK_VM_INFO, (task_info_t) &i, &n); return (double) i.phys_footprint / 1048576; }
#elif JUCE_WINDOWS
 // Declared here so that the whole of windows.h, with its macros, stays out of this file
 struct MemoryUse { unsigned long size, faults; size_t peakSet, set, peakPaged, paged, peakNonPaged, nonPaged, commit, peakCommit, own; };
 extern "C" { __declspec (dllimport) void* __stdcall GetCurrentProcess(); __declspec (dllimport) int __stdcall K32GetProcessMemoryInfo (void*, void*, unsigned long); }
 struct Pool { Pool() {} };
 static double megabytes() { MemoryUse m {}; m.size = sizeof (m); return K32GetProcessMemoryInfo (GetCurrentProcess(), &m, sizeof (m)) ? (double) m.own / 1048576 : 0; }
#endif
using namespace juce;
static int bad = 0;
static void check (bool ok, const String& name, double got = 0) { if (! ok) ++bad; printf ("%s %-78s %10.4f\n", ok ? "ok  " : "FAIL", name.toRawUTF8(), got); fflush (stdout); }
static void pump (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); }

struct Host
{
    AudioPluginFormatManager formats; PluginDescription what;
    Host (const String& path) { formats.addFormat (std::make_unique<VST3PluginFormat>()); OwnedArray<PluginDescription> found; for (auto* f : formats.getFormats()) f->findAllTypesForFile (found, path); if (! found.isEmpty()) what = *found[0]; }
    std::unique_ptr<AudioPluginInstance> make (double fs = 48000, int block = 512) { String e; auto p = formats.createPluginInstance (what, fs, block, e); if (p == nullptr) printf ("%s\n", e.toRawUTF8()); return p; }
};
static float voiceAt (double t) { double v = 0; const double f = 110 + 6 * std::sin (2 * MathConstants<double>::pi * 0.7 * t); for (int k = 1; k < 24; ++k) v += std::sin (2 * MathConstants<double>::pi * f * k * t) / k * (k * f > 500 && k * f < 900 ? 2 : 1); return (float) (std::fmod (t, 0.9) < 0.62 ? 0.06 * v : 0.0003 * v); }
struct Heard { std::vector<float> l, r; double peak = 0; bool finite = true; };
static Heard play (AudioProcessor& p, double fs, int block, double seconds, int ins, int outs, double from = 0)
{
    Heard h; AudioBuffer<float> b (jmax (ins, outs, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), block); MidiBuffer m; int64 at = (int64) (from * fs);
    for (int done = 0; done < seconds * fs; done += block) { b.clear(); for (int i = 0; i < block; ++i, ++at) { const float v = voiceAt ((double) at / fs), w = v * 0.7f; b.setSample (0, i, v); if (ins > 1) b.setSample (1, i, w); } p.processBlock (b, m); m.clear(); for (int i = 0; i < block; ++i) { const float x = b.getSample (0, i), y = b.getSample (outs - 1, i); h.l.push_back (x); h.r.push_back (y); h.finite &= std::isfinite (x) && std::isfinite (y); h.peak = jmax (h.peak, (double) std::abs (x), (double) std::abs (y)); } } return h;
}
static AudioProcessorParameter* named (AudioProcessor& p, const String& n) { for (auto* q : p.getParameters()) if (q->getName (100) == n) return q; return nullptr; }
static void scramble (AudioProcessor& p, int seed) { Random r (seed); for (auto* q : p.getParameters()) if (q->getName (100) != "Bypass") { float v = r.nextFloat(); if (const int n = q->getNumSteps(); n > 1 && n < 1000) v = (float) roundToInt (v * (float) (n - 1)) / (float) (n - 1); q->setValueNotifyingHost (v); } }
static void busy (AudioProcessor& p) { for (auto* n : { "Clean on", "Voice on", "Effects on", "Tone on", "Autotune on", "Layer 1 on", "Growl", "Any noise on", "Changing noise on", "Room echo on", "Mouth clicks on", "Compressor on" }) if (auto* q = named (p, n)) q->setValueNotifyingHost (String (n) == "Growl" ? 0.4f : 1.0f); }

struct App : JUCEApplicationBase
{
    const String getApplicationName() override { return "VoculatorHostTest"; } const String getApplicationVersion() override { return "1"; } bool moreThanOneInstanceAllowed() override { return true; } void anotherInstanceStarted (const String&) override {} void suspended() override {} void resumed() override {} void systemRequestedQuit() override { quit(); } void unhandledException (const std::exception*, const String&, int) override {} void shutdown() override {}
    void initialise (const String&) override { MessageManager::callAsync ([this] { run(); setApplicationReturnValue (bad > 0); quit(); }); }
    void run()
    {
        const auto args = getCommandLineParameterArray(); Host host (args[0].unquoted()); auto p = host.make(); check (p != nullptr, "the plug-in loads"); if (p == nullptr) return;
        if (args.size() > 2 && args[1] == "ids") { String s; for (auto* q : p->getParameters()) s << (dynamic_cast<HostedAudioProcessorParameter*> (q) ? dynamic_cast<HostedAudioProcessorParameter*> (q)->getParameterID() : String()) << "\t" << q->getName (100) << "\t" << String (q->getDefaultValue(), 5) << "\n"; File (args[2]).replaceWithText (s); printf ("%d parameters written\n", p->getParameters().size()); return; }

        // Mono, stereo, and mono in with stereo out
        for (auto [i, o, name] : { std::tuple { 1, 1, "mono" }, { 2, 2, "stereo" }, { 1, 2, "mono to stereo" } })
        {
            auto q = host.make(); auto set = [] (int n) { return n == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo(); }; AudioProcessor::BusesLayout want; want.inputBuses.add (set (i)); want.outputBuses.add (set (o)); check (q->setBusesLayout (want) && q->getMainBusNumInputChannels() == i && q->getMainBusNumOutputChannels() == o, String (name) + ": accepted");
            q->prepareToPlay (48000, 512); auto h = play (*q, 48000, 512, 1, i, o); double d = 0; for (size_t k = 0; k < h.l.size(); ++k) { const float v = voiceAt ((double) k / 48000), w = i == 2 ? v * 0.7f : v; d = jmax (d, (double) std::abs (h.l[k] - v), (double) std::abs (h.r[k] - w)); } check (d == 0 && q->getLatencySamples() == 0, String (name) + ": a fresh plug-in changes nothing", d);
            busy (*q); h = play (*q, 48000, 512, 2, i, o); check (h.finite && h.peak > 0.01 && h.peak < 1.5, String (name) + ": busy, finite, peak", h.peak); q->releaseResources();
        }

        // Saved, loaded, saved again: byte for byte, value for value, and the same sound
        double worst = 0, sound = 0; int unlike = 0; for (int seed = 1; seed <= 40; ++seed)
        {   Pool pool;
            auto a = host.make(), b = host.make(); scramble (*a, seed); pump (30); MemoryBlock m, m2; a->getStateInformation (m); b->setStateInformation (m.getData(), (int) m.getSize()); pump (30); b->getStateInformation (m2); unlike += m != m2;
            auto again = host.make(); again->setStateInformation (m2.getData(), (int) m2.getSize()); pump (30);       // the host keeps its own unrounded copy of what it sent to the first one, so the two that were loaded are compared
            for (int k = 0; k < b->getParameters().size(); ++k) worst = jmax (worst, (double) std::abs (again->getParameters()[k]->getValue() - b->getParameters()[k]->getValue()));
            if (seed <= 4) { auto c = host.make(); c->setStateInformation (m.getData(), (int) m.getSize()); pump (30); for (auto* q : { b.get(), c.get() }) q->prepareToPlay (48000, 256); check (b->getLatencySamples() == c->getLatencySamples(), "loaded twice: the same delay, samples", b->getLatencySamples()); const auto x = play (*b, 48000, 256, 1.5, 2, 2), y = play (*c, 48000, 256, 1.5, 2, 2); for (size_t k = 0; k < x.l.size(); ++k) sound = jmax (sound, (double) std::abs (x.l[k] - y.l[k])); }
        }
        check (unlike == 0, "saved, loaded and saved again: the same file, times it was not", unlike); check (worst == 0, "every value comes back, largest difference", worst); check (sound < 1e-6, "and sounds the same, largest difference", sound);
        { // in the middle of playing, and with rubbish
            auto a = host.make(), b = host.make(); busy (*b); MemoryBlock m; b->getStateInformation (m); a->prepareToPlay (48000, 512); play (*a, 48000, 512, 0.3, 2, 2); a->setStateInformation (m.getData(), (int) m.getSize()); auto h = play (*a, 48000, 512, 1, 2, 2); check (h.finite, "loading while it plays"); a->setStateInformation ("rubbish", 7); a->setStateInformation (m.getData(), (int) m.getSize() / 2); h = play (*a, 48000, 512, 0.3, 2, 2); check (h.finite, "a damaged save does no harm"); }

        { // Changing rate and block size on the same plug-in, busy, over and over
            busy (*p); bool fine = true; double peak = 0; int n = 0; Random r (3); for (double fs : { 44100.0, 96000.0, 48000.0, 192000.0, 44100.0, 88200.0 }) for (int block : { 1, 64, 441, 2048, 37, 512 }) { p->setPlayConfigDetails (2, 2, fs, block); p->prepareToPlay (fs, block); if (r.nextInt (3) == 0) scramble (*p, n); if (r.nextInt (3) == 0) { MemoryBlock m; p->getStateInformation (m); p->setStateInformation (m.getData(), (int) m.getSize()); } const auto h = play (*p, fs, block, 0.12, 2, 2); fine &= h.finite; peak = jmax (peak, h.peak); p->releaseResources(); ++n; } check (fine && peak < 8, "36 changes of rate and block size: finite, peak", peak); }

        { // The window, open and shut. macOS keeps some memory for every window ever shown, so an empty window of the same size is measured too.
            struct Plain : Component { void paint (Graphics& g) override { g.fillAll (Colours::grey); } }; auto q = host.make(); q->prepareToPlay (48000, 512); bool opened = true; double grown[2] {};
            for (int kind = 0; kind < 2; ++kind) { double early = 0; for (int k = 0; k < 50; ++k) { Pool pool; std::unique_ptr<Component> e; if (kind) e.reset (q->createEditorIfNeeded()); else { e = std::make_unique<Plain>(); e->setSize (1100, 700); } opened &= e != nullptr; if (e == nullptr) break; e->addToDesktop (ComponentPeer::windowIsTemporary); e->setVisible (true); if (kind) { play (*q, 48000, 512, 0.05, 2, 2); if (k % 7 == 3) scramble (*q, k); } pump (40); e->removeFromDesktop(); e.reset(); pump (5); if (k == 9) { pump (3000); early = megabytes(); } } pump (3000); grown[kind] = megabytes() - early; }
            check (opened, "the window opens and shuts 50 times"); check (grown[1] < grown[0] + 15, "memory kept after 40 windows, MB (an empty window keeps " + String (grown[0], 0) + ")", grown[1]); }
        { // Many copies, windows open at once, removed in a different order
            OwnedArray<AudioPluginInstance> all; OwnedArray<AudioProcessorEditor> ed; for (int k = 0; k < 12; ++k) { all.add (host.make().release()); all.getLast()->prepareToPlay (48000, 512); if (k % 3 == 0) { ed.add (all.getLast()->createEditorIfNeeded()); ed.getLast()->addToDesktop (ComponentPeer::windowIsTemporary); ed.getLast()->setVisible (true); } } bool fine = true; for (auto* q : all) { busy (*q); fine &= play (*q, 48000, 512, 0.3, 2, 2).finite; } pump (200); ed.clear(); while (all.size() > 0) all.remove (Random::getSystemRandom().nextInt (all.size())); pump (50); check (fine, "twelve copies at once, four windows, removed in any order"); }
        { // Playing on one thread while the window and the settings move on another, as in a real session
            auto q = host.make(); q->prepareToPlay (48000, 256); std::atomic<bool> stop { false }, fine { true }; std::thread t ([&] { double at = 0; while (! stop) { fine = fine && play (*q, 48000, 256, 0.02, 2, 2, at).finite; at += 0.02; Thread::sleep (2); } }); for (int k = 0; k < 40; ++k) { Pool pool; std::unique_ptr<AudioProcessorEditor> e (q->createEditorIfNeeded()); e->addToDesktop (ComponentPeer::windowIsTemporary); e->setVisible (true); scramble (*q, 100 + k); MemoryBlock m; q->getStateInformation (m); if (k % 2) q->setStateInformation (m.getData(), (int) m.getSize()); pump (40); } stop = true; t.join(); check (fine, "playing while the window, settings and saves move: finite"); }
        p = nullptr; printf ("%d problems\n", bad);
    }
};
static JUCEApplicationBase* create() { return new App(); }
int main (int argc, char** argv) { JUCEApplicationBase::createInstance = &create; return JUCEApplicationBase::main (argc, (const char**) argv); }
