#include "Processor.h"
#include "Editor.h"

namespace voculator
{
using namespace juce;

static const char* fieldIds[] { "used", "on", "type", "freq", "gain", "q", "width", "slope", "chan", "dyn", "trig" };

// Five digits are kept of a value on a curved scale. Without this it moves by a hair each time it goes to the host's 0 to 1 and back, and a saved project never quite matches the one it came from.
static float tidy (double v) { if (v == 0) return 0; const double unit = std::pow (10.0, std::floor (std::log10 (std::abs (v))) - 4); return (float) (std::round (v / unit) * unit); }
static NormalisableRange<float> logRange (float lo, float hi)
{
    return { lo, hi,
             [] (float a, float b, float n) { return jlimit (a, b, tidy ((double) a * std::pow ((double) b / a, (double) n))); },
             [] (float a, float b, float v) { return (float) (std::log ((double) v / a) / std::log ((double) b / a)); },
             [] (float a, float b, float v) { return jlimit (a, b, v); } };
}

// ---------------------------------------------------------------- your own space: an impulse response from a file
class FileFx : public Fx
{
public:
    FileFx() : conv (juce::dsp::Convolution::NonUniform { 1024 }) {}
    void prepare (double sampleRate) override { fs = sampleRate; mem.allocate ((size_t) (0.6 * fs) + 64); conv.prepare ({ fs, (uint32) chunk, 2 }); }
    void load (const File& f) { conv.loadImpulseResponse (f, dsp::Convolution::Stereo::yes, dsp::Convolution::Trim::yes, (size_t) (10 * fs), dsp::Convolution::Normalise::yes); ready = true; }
    void start (Arena&, double, int) override { mem.rewind(); for (auto& l : line) l.take (mem, 0.255 * fs); for (auto& s : lp) s.clear(); for (auto& s : hp) s.clear(); conv.reset(); wait.clear(); }
    void process (double* l, double* r, int n, const float* v, const FxInput& in) override
    {
        if (! ready.load()) { std::fill (l, l + n, 0.0); std::fill (r, r + n, 0.0); return; }
        float a[chunk], b[chunk]; float* ch[] { a, b }; for (size_t c = 0; c < 2; ++c) { lp[c].set (v[1], 0.71, fs); hp[c].set (v[2], 0.71, fs); }
        for (int i = 0; i < n; ++i) { const double w = wait.to (v[0] * 0.001 * fs, glideFor (90, fs)) + 1; line[0].write (l[i]); line[1].write (r[i]); a[i] = (float) hp[0].high (line[0].read (w)); b[i] = (float) hp[1].high (line[1].read (w)); }
        dsp::AudioBlock<float> block (ch, 2, (size_t) n); conv.process (dsp::ProcessContextReplacing<float> (block));
        for (int i = 0; i < n; ++i) { const double x = v[1] > 19500 ? a[i] : lp[0].low (a[i]), y = v[1] > 19500 ? b[i] : lp[1].low (b[i]), m = 0.5 * (x + y), g = v[4] > 0 ? toGain (-v[4] * in.level[(size_t) i]) : 1, s = v[3] * 0.01; l[i] = 4 * g * lerp (m, x, s); r[i] = 4 * g * lerp (m, y, s); }
    }
    std::atomic<bool> ready { false };
private:
    double fs = 48000; dsp::Convolution conv; Arena mem; std::array<Line, 2> line; std::array<Svf, 2> lp, hp; Glide wait;
};

using SlotTypes = std::shared_ptr<std::array<std::atomic<int>, numSlots>>;

// A switch is on or off. JUCE's own hands a half-way value written by the host straight back, and saves it as on or off, so a reloaded project would not match.
struct Switch : AudioParameterBool { using AudioParameterBool::AudioParameterBool; float getValue() const override { return get() ? 1.0f : 0.0f; } };
static AudioProcessorValueTreeState::ParameterLayout layout (SlotTypes slotTypes)
{
    AudioProcessorValueTreeState::ParameterLayout l;
    const StringArray types { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch", "Band pass", "Tilt", "Range" };
    const StringArray chans { "Stereo", "Mid", "Side", "Left", "Right" };
    StringArray slopes; for (int s : slopesDb) slopes.add (String (s) + " dB/oct");
    auto fmt = [] (int places, const char* unit)
    {
        return AudioParameterFloatAttributes().withLabel (unit)
            .withStringFromValueFunction ([places] (float v, int) { return String (v, places); });
    };

    // The table in Params.h, first, so the host lists the useful controls before the bands and slots
    for (auto& s : specs())
    {
        const ParameterID id { s.id, 1 };
        if (s.kind == Flag) l.add (std::make_unique<Switch> (id, s.name, s.def > 0.5f));
        else if (s.kind == Pick) { StringArray c; for (auto& t : choiceList (s.choices)) c.add (t); l.add (std::make_unique<AudioParameterChoice> (id, s.name, c, (int) s.def)); }
        else l.add (std::make_unique<AudioParameterFloat> (id, s.name, s.kind == Curve ? NormalisableRange<float> (s.lo, s.hi, [] (float a, float b, float n) { return jlimit (a, b, tidy (a + (b - a) * n * n)); }, [] (float a, float b, float v) { return std::sqrt (jlimit (0.0f, 1.0f, (v - a) / (b - a))); }, [] (float a, float b, float v) { return jlimit (a, b, v); }) : s.kind == Log ? logRange (s.lo, s.hi) : NormalisableRange<float> (s.lo, s.hi), s.def, AudioParameterFloatAttributes().withStringFromValueFunction ([f = s.fmt] (float v, int) { return String (valueText (f, v)); })));
    }
    l.add (std::make_unique<Switch> (ParameterID { "bypass", 1 }, "Bypass", false));

    for (int i = 0; i < numSlots; ++i)
    {
        const String n = "Effect " + String (i + 1) + " "; auto id = [i] (int f) { return ParameterID { Processor::slotId (i, f), 1 }; };
        l.add (std::make_unique<AudioParameterInt> (id (SlotType), n + "type", 0, 255, 0, AudioParameterIntAttributes().withAutomatable (false).withStringFromValueFunction ([] (int v, int) { auto* t = fxType (v); return String (t != nullptr ? t->name : "Empty"); })),
               std::make_unique<Switch> (id (SlotOn), n + "on", true),
               std::make_unique<AudioParameterInt> (id (SlotPlace), n + "place", 1, numSlots, i + 1, AudioParameterIntAttributes().withAutomatable (false)),
               std::make_unique<AudioParameterFloat> (id (SlotMix), n + "mix", NormalisableRange<float> (0, 100), 100.0f, fmt (0, "%")),
               std::make_unique<AudioParameterFloat> (id (SlotLevel), n + "level", NormalisableRange<float> (-24, 12), 0.0f, fmt (1, "dB")));
        for (int k = 0; k < numFxKnobs; ++k)
            l.add (std::make_unique<AudioParameterFloat> (id (SlotKnob + k), n + "control " + String (k + 1), NormalisableRange<float> (0, 1), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction ([slotTypes, i, k] (float v, int) -> String
            {
                auto* t = fxType ((*slotTypes)[(size_t) i]); if (t == nullptr || k >= (int) t->knobs.size()) return String (v, 2); const auto& q = t->knobs[(size_t) k]; const float x = knobValue (q, v);
                if (q.kind == Pick) return String (choiceList (q.choices)[(size_t) x]); if (q.kind == Flag) return x > 0.5f ? "On" : "Off"; return String (q.name) + " " + valueText (q.fmt, x);
            })));
    }
    const float freqs[] { 100, 250, 600, 1200, 2500, 5000, 8000, 12000 };
    for (int i = 0; i < numBands; ++i)
    {
        const String n = "Band " + String (i + 1) + " ";
        auto id = [i] (int f) { return ParameterID { "b" + String (i + 1) + "_" + fieldIds[f], 1 }; };
        l.add (std::make_unique<Switch> (id (0), n + "Used", false),
               std::make_unique<Switch> (id (1), n + "On", true),
               std::make_unique<AudioParameterChoice> (id (2), n + "Shape", types, 0),
               std::make_unique<AudioParameterFloat> (id (3), n + "Frequency", logRange (20, 20000), freqs[i % 8], fmt (0, "Hz")),
               std::make_unique<AudioParameterFloat> (id (4), n + "Gain", NormalisableRange<float> (-24, 24), 0.0f, fmt (1, "dB")),
               std::make_unique<AudioParameterFloat> (id (5), n + "Q", logRange (0.1f, 40), 1.0f, fmt (2, "")),
               std::make_unique<AudioParameterFloat> (id (6), n + "Width", logRange (0.5f, 10), 2.0f, fmt (2, "oct")),
               std::make_unique<AudioParameterChoice> (id (7), n + "Slope", slopes, 2),
               std::make_unique<AudioParameterChoice> (id (8), n + "Channel", chans, 0),
               std::make_unique<Switch> (id (9), n + "Only when needed", false),
               std::make_unique<AudioParameterFloat> (id (10), n + "Trigger", NormalisableRange<float> (-48, 0), -18.0f, fmt (1, "dB")));
    }
    return l;
}
static SlotTypes& slotTypesFor() { thread_local SlotTypes t; t = std::make_shared<std::array<std::atomic<int>, numSlots>>(); return t; }

Processor::Processor() : Processor (slotTypesFor()) {}
Processor::Processor (std::shared_ptr<std::array<std::atomic<int>, numSlots>> t)
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo()).withOutput ("Output", AudioChannelSet::stereo())),
      state (*this, nullptr, "Voculator", layout (t)), slotTypes (t)
{
    for (int i = 0; i < numBands; ++i)
        for (int f = 0; f < numFields; ++f)
        {
            const String id = "b" + String (i + 1) + "_" + fieldIds[f];
            fields[(size_t) i][(size_t) f] = state.getParameter (id);
            raw[(size_t) i][(size_t) f] = state.getRawParameterValue (id);
        }
    for (int i = 0; i < numSlots; ++i)
    {
        for (int f = 0; f < SlotKnob + numFxKnobs; ++f) { slotP[(size_t) i][(size_t) f] = state.getParameter (slotId (i, f)); slotRaw[(size_t) i][(size_t) f] = state.getRawParameterValue (slotId (i, f)); }
        spaces[(size_t) i] = std::make_unique<FileFx>(); rack.file[(size_t) i] = spaces[(size_t) i].get();
    }
    auto get = [this] (const char* id) { return state.getRawParameterValue (id); };
    amountP = get ("amount"); outputP = get ("output"); bypassP = get ("bypass"); eqP = get ("eq_on"); compOnP = get ("comp_on"); glueOnP = get ("glue_on");
    for (int i = 0; i < numPages; ++i) { onP[(size_t) i] = get (sectionId (i)); mixP[(size_t) i] = get (mixId (i)); }
    const char* cs[] { "comp_thr", "comp_ratio", "comp_att", "comp_rel", "comp_knee", "comp_cut", "comp_mix", "comp_up", "comp_auto" };
    const char* gs[] { "glue_drive", "glue_colour", "glue_mono", "glue_width", "glue_air", "glue_room", "glue_decay", "glue_cut", "glue_tone" };
    for (size_t i = 0; i < 9; ++i) { compP[i] = get (cs[i]); glueP[i] = get (gs[i]); }
    autoP = compP[8]; limP = { get ("lim_push"), get ("lim_ceil"), get ("lim_rel") };
    for (auto& s : specs()) specP.push_back (get (s.id));
    engineP = get ("engine"); excOnP = get ("exc_on"); voice = std::make_unique<VoiceSection>(); clean = std::make_unique<CleanSection>(); (void) voiceSettings(); (void) cleanSettings(); (void) moreSettings();        // finds its controls once, here
    startTimerHz (10);
    bypassParam = dynamic_cast<AudioParameterBool*> (state.getParameter ("bypass"));
}
Processor::~Processor() { stopTimer(); }

// ---------------------------------------------------------------- rack
void Processor::setSlot (int slot, int field, float v)
{
    auto* p = slotParam (slot, field); const float n = jlimit (0.0f, 1.0f, p->convertTo0to1 (v)); if (n != p->getValue()) p->setValueNotifyingHost (n);
}
void Processor::setSlotType (int slot, int type)
{
    auto* t = fxType (type); if (t == nullptr) { setSlot (slot, SlotType, 0); return; }
    (*slotTypes)[(size_t) slot] = type; setSlot (slot, SlotType, 0);            // empty while the knobs move, so nothing plays with half-set values
    for (int k = 0; k < numFxKnobs; ++k) setSlot (slot, SlotKnob + k, k < (int) t->knobs.size() ? knobNorm (t->knobs[(size_t) k], t->knobs[(size_t) k].def) : 0.0f);
    setSlot (slot, SlotMix, t->mix); setSlot (slot, SlotLevel, 0); setSlot (slot, SlotOn, 1); setSlot (slot, SlotType, (float) type);
}
void Processor::swapEffect (int slot, int type)
{
    const int now = slotType (slot); if (type == now) return; auto& kept = lastUsed[(size_t) slot];
    if (now != 0) { auto& k = kept[now]; for (int i = 0; i < numFxKnobs + 2; ++i) k[(size_t) i] = slotValue (slot, i < numFxKnobs ? SlotKnob + i : i == numFxKnobs ? SlotMix : SlotLevel); }
    setSlotType (slot, type); if (const auto it = kept.find (type); it != kept.end()) for (int i = 0; i < numFxKnobs + 2; ++i) setSlot (slot, i < numFxKnobs ? SlotKnob + i : i == numFxKnobs ? SlotMix : SlotLevel, it->second[(size_t) i]);
}
int Processor::addEffect (int type)
{
    for (int s : rackOrder()) if (slotType (s) == 0) { int last = -1, at = 0; for (int k : rackOrder()) { if (slotType (k) != 0) last = at; ++at; } setSlotType (s, type); moveSlot (s, last + 1); setValue ("fx_on", 1); return s; }
    return -1;
}
void Processor::moveSlot (int slot, int place)
{
    auto o = rackOrder(); std::vector<int> v; for (int s : o) if (s != slot) v.push_back (s); v.insert (v.begin() + jlimit (0, numSlots - 1, place), slot); for (int i = 0; i < numSlots; ++i) setSlot (v[(size_t) i], SlotPlace, (float) (i + 1));
}
RackSettings Processor::rackSettings() const
{
    RackSettings r; for (int i = 0; i < numSlots; ++i) { auto& s = r[(size_t) i]; auto v = [&] (int f) { return slotRaw[(size_t) i][(size_t) f]->load (std::memory_order_relaxed); }; s.type = roundToInt (v (SlotType)); if (fxType (s.type) == nullptr) s.type = 0; s.on = v (SlotOn) > 0.5f; s.place = roundToInt (v (SlotPlace)); s.mix = v (SlotMix); s.level = v (SlotLevel); for (int k = 0; k < numFxKnobs; ++k) s.knob[(size_t) k] = v (SlotKnob + k); }
    return r;
}
bool Processor::loadSpace (int slot, const File& f) { if (! f.existsAsFile()) return false; spaces[(size_t) slot]->load (f); state.state.setProperty ("space" + String (slot + 1), f.getFullPathName(), nullptr); changed(); return true; }
String Processor::spaceName (int slot) const { const String p = state.state.getProperty ("space" + String (slot + 1), ""); return p.isEmpty() ? String() : File::isAbsolutePath (p) && File (p).existsAsFile() ? File (p).getFileNameWithoutExtension() : "Missing: " + p.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false); }      // the path may come from the other kind of computer

// ---------------------------------------------------------------- bands
Band Processor::band (int i) const
{
    auto v = [&] (Field f) { return raw[(size_t) i][f]->load (std::memory_order_relaxed); };
    Band b;
    b.used = v (Used) > 0.5f; b.on = v (On) > 0.5f; b.type = jlimit (0, numTypes - 1, roundToInt (v (TypeF)));
    b.freq = v (Freq); b.gain = v (Gain); b.q = v (Q); b.width = v (Width);
    b.slope = jlimit (0, (int) slopesDb.size() - 1, roundToInt (v (Slope))); b.channel = jlimit (0, numChannels - 1, roundToInt (v (Chan)));
    b.dynamic = v (Dyn) > 0.5f; b.trigger = v (Trig);
    return b;
}

void Processor::setField (int i, Field f, float value)
{
    auto* p = param (i, f);
    const float n = jlimit (0.0f, 1.0f, p->convertTo0to1 (value));
    if (n != p->getValue()) p->setValueNotifyingHost (n);
}

void Processor::setBand (int i, const Band& b)
{
    const float v[] { b.used ? 1.0f : 0.0f, b.on ? 1.0f : 0.0f, (float) b.type, b.freq, b.gain, b.q, b.width,
                      (float) b.slope, (float) b.channel, b.dynamic ? 1.0f : 0.0f, b.trigger };
    // Values first, "used" last, so a new band never sounds at its old settings.
    for (int f = numFields; --f >= 0;) setField (i, (Field) f, v[f]);
}

int Processor::addBand (const Band& b)
{
    for (int i = 0; i < numBands; ++i)
        if (! band (i).used) { auto n = b; n.used = n.on = true; setBand (i, n); return i; }
    return -1;
}

void Processor::setValue (const char* id, float v)
{
    auto* p = state.getParameter (id); const float n = jlimit (0.0f, 1.0f, p->convertTo0to1 (v));
    if (n != p->getValue()) p->setValueNotifyingHost (n);
}

CompSettings Processor::compSettings() const
{
    CompSettings c; auto v = [this] (size_t i) { return compP[i]->load (std::memory_order_relaxed); };
    c.threshold = v (0); c.ratio = v (1); c.attack = v (2); c.release = v (3); c.knee = v (4); c.detectorCut = v (5); c.mix = v (6); c.makeup = v (7); c.autoRelease = autoP->load() > 0.5f;
    return c;
}

GlueSettings Processor::glueSettings() const
{
    auto v = [this] (size_t i) { return glueP[i]->load (std::memory_order_relaxed); };
    return { v (0), v (1), v (2), v (3), v (4), v (5), v (6), v (7), v (8) };
}

// The value of a control from the table. Its place is looked up only the first time.
#define VOC_VALUE(name_) ([this] { static const size_t at = [] { size_t i = 0; while (std::string_view (specs()[i].id) != name_) ++i; return i; }(); return (double) specP[at]->load (std::memory_order_relaxed); }())
VoiceSettings Processor::voiceSettings() const
{
    VoiceSettings s; auto on = [] (double v) { return v > 0.5; }; auto whole = [] (double v) { return (int) std::lround (v); };
    { const int e = whole (VOC_VALUE ("engine")); s.live = e == LiveEngine; s.blocks = e == StretchEngine; } s.pitch = VOC_VALUE ("pitch"); s.formant = VOC_VALUE ("formant"); s.follow = on (VOC_VALUE ("follow")); s.sweep = VOC_VALUE ("sweep"); s.sweepHz = VOC_VALUE ("sweep_hz"); s.growl = VOC_VALUE ("growl") * 0.01; s.whisper = VOC_VALUE ("whisper") * 0.01; s.lead = VOC_VALUE ("lead");
    s.tune = on (VOC_VALUE ("tune_on")); s.key = whole (VOC_VALUE ("tune_key")); s.scale = whole (VOC_VALUE ("tune_scale")); s.speed = VOC_VALUE ("tune_speed"); s.amount = VOC_VALUE ("tune_amount") * 0.01; s.human = VOC_VALUE ("tune_human") * 0.01; s.oneNote = std::round (VOC_VALUE ("tune_note")); s.a4 = VOC_VALUE ("tune_a4");
    static const size_t firstNote = [] { size_t i = 0; while (std::string_view (specs()[i].id) != "tune_c") ++i; return i; }(); s.mine = 0; for (size_t i = 0; i < 12; ++i) s.mine |= (specP[firstNote + i]->load() > 0.5f) << i;
    s.vibKeep = VOC_VALUE ("vib_keep") * 0.01; s.vibAdd = VOC_VALUE ("vib_add") * 0.01; s.vibHz = VOC_VALUE ("vib_hz");
    static const size_t firstLayer = [] { size_t i = 0; while (std::string_view (specs()[i].id) != "lay1_on") ++i; return i; }();
    for (size_t j = 0; j < numLayers; ++j) { auto v = [&] (size_t k) { return (double) specP[firstLayer + j * 8 + k]->load (std::memory_order_relaxed); }; s.layer[j] = { on (v (0)), whole (v (1)), v (2), v (3), v (4), v (5) * 0.01, v (6), v (7) }; }
    auto& c = s.voc; c.on = on (VOC_VALUE ("voc_on")); c.mode = whole (VOC_VALUE ("voc_mode")); c.note = std::round (VOC_VALUE ("voc_note")); c.chord = whole (VOC_VALUE ("voc_chord")); c.wave = whole (VOC_VALUE ("voc_wave")); c.width = VOC_VALUE ("voc_width") * 0.01; c.bands = whole (VOC_VALUE ("voc_bands")); c.shift = VOC_VALUE ("voc_shift"); c.bright = VOC_VALUE ("voc_bright"); c.clear = VOC_VALUE ("voc_clear") * 0.01; c.smooth = VOC_VALUE ("voc_smooth"); c.glide = VOC_VALUE ("voc_glide"); c.noise = VOC_VALUE ("voc_breath") * 0.01; c.mix = VOC_VALUE ("voc_mix") * 0.01;
    c.osc2 = on (VOC_VALUE ("voc2_on")); c.wave2 = whole (VOC_VALUE ("voc2_wave")); c.semi2 = VOC_VALUE ("voc2_semi"); c.fine2 = VOC_VALUE ("voc2_fine"); c.level2 = VOC_VALUE ("voc2_level") * 0.01;
    return s;
}
CleanSettings Processor::cleanSettings() const
{
    CleanSettings s; auto on = [] (double v) { return v > 0.5; };
    s.clip = on (VOC_VALUE ("cl_clip_on")); s.click = on (VOC_VALUE ("cl_click_on")); s.hum = on (VOC_VALUE ("cl_hum_on")); s.pop = on (VOC_VALUE ("cl_pop_on")); s.ai = on (VOC_VALUE ("cl_ai_on")); s.print = on (VOC_VALUE ("cl_np_on")); s.room = on (VOC_VALUE ("cl_rm_on")); s.breath = on (VOC_VALUE ("cl_br_on")); s.ess = on (VOC_VALUE ("cl_es_on")); s.gate = on (VOC_VALUE ("cl_gt_on")); s.ride = on (VOC_VALUE ("cl_rd_on"));
    s.clickAmt = VOC_VALUE ("cl_click") * 0.01; s.humHz = on (VOC_VALUE ("cl_hum")) ? 60 : 50; s.humDepth = VOC_VALUE ("cl_hum_d") * 0.01; s.popAmt = VOC_VALUE ("cl_pop") * 0.01; s.aiAmt = VOC_VALUE ("cl_ai") * 0.01; s.printDb = VOC_VALUE ("cl_np"); s.roomAmt = VOC_VALUE ("cl_rm") * 0.01; s.roomLen = VOC_VALUE ("cl_rm_len"); s.breathDb = -VOC_VALUE ("cl_br");
    s.essDb = VOC_VALUE ("cl_es"); s.essHz = VOC_VALUE ("cl_es_hz"); s.essThr = VOC_VALUE ("cl_es_thr"); s.gateThr = VOC_VALUE ("cl_gt_thr"); s.gateRange = VOC_VALUE ("cl_gt_rng"); s.gateHold = VOC_VALUE ("cl_gt_hold"); s.gateRel = VOC_VALUE ("cl_gt_rel"); s.rideTo = VOC_VALUE ("cl_rd_to"); s.rideRange = VOC_VALUE ("cl_rd_rng"); s.rideSpeed = VOC_VALUE ("cl_rd_spd");
    return s;
}
MoreSettings Processor::moreSettings() const
{
    MoreSettings s; auto on = [] (double v) { return v > 0.5; }; s.on = { on (VOC_VALUE ("bass_on")), on (VOC_VALUE ("dens_on")), on (VOC_VALUE ("mb_on")), on (VOC_VALUE ("exc_on")) };
    s.bassMost = VOC_VALUE ("bass_most"); s.bassHz = VOC_VALUE ("bass_hz"); s.bassAllow = VOC_VALUE ("bass_let"); s.density = VOC_VALUE ("dens") * 0.01; s.densFrom = VOC_VALUE ("dens_from"); s.thr = { VOC_VALUE ("mb_t1"), VOC_VALUE ("mb_t2"), VOC_VALUE ("mb_t3") }; s.ratio = VOC_VALUE ("mb_ratio"); s.speed = VOC_VALUE ("mb_speed"); s.lo = VOC_VALUE ("mb_lo"); s.hi = VOC_VALUE ("mb_hi"); s.up = VOC_VALUE ("mb_up"); s.excite = VOC_VALUE ("exc") * 0.01; s.excHz = VOC_VALUE ("exc_hz"); s.excColour = VOC_VALUE ("exc_col") * 0.01;
    return s;
}
int Processor::voiceLatency (int engine) const { return voice->latency (engine); }

// Back to a plain voice before a character is put on. What belongs to the recording, the song or the delivery stays:
// the Clean section, key and scale, tuning reference, engine, loudness target and ceiling.
void Processor::startCharacter()
{
    for (auto& s : specs())
    {
        const String id (s.id); if (id.startsWith ("cl") || id == "tune_key" || id == "tune_a4" || id == "engine" || id == "target" || id == "deliver" || id == "lim_ceil") continue;
        if (id == "tune_scale" ? roundToInt (value ("tune_scale")) != OneNote : id.startsWith ("tune_") && id.length() <= 7 && s.kind == Flag && id != "tune_on") continue;
        setValue (s.id, s.def);
    }
    for (int i = 0; i < numBands; ++i) { setBand (i, Band()); setField (i, Used, 0); }
    for (int i = 0; i < numSlots; ++i) { for (int k = 0; k < numFxKnobs; ++k) setSlot (i, SlotKnob + k, 0); setSlotType (i, 0); setSlot (i, SlotMix, 100); setSlot (i, SlotLevel, 0); setSlot (i, SlotOn, 1); setSlot (i, SlotPlace, (float) (i + 1)); }
}

void Processor::loadPreset (int index, bool addToCurrent)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    endPractice(); mark();
    const auto& p = presets()[(size_t) index]; const auto before = snapshot();
    const bool eq = p.bank == EqSounds || p.bank == EqMastering;
    const bool whole = p.bank == CharacterBank; if (whole || locks != 0) hush(); const ScopeGuard done { [&] { if (whole || locks != 0) unhush(); } };
    if (whole) startCharacter();

    setValue ("tone_on", 1);
    if (eq || p.bank == MasterBank || p.bank == CharacterBank)
    {
        setValue ("eq_on", 1);
        if (addToCurrent && eq) for (auto& b : p.bands) addBand (b);
        else
        {
            for (int i = 0; i < numBands; ++i)
            {
                if (i < (int) p.bands.size()) setBand (i, p.bands[(size_t) i]);
                else setField (i, Used, 0);
            }
            setValue ("amount", 100);
            if (p.bank == MasterBank) setValue ("output", 0);
        }
    }
    if (p.useComp)
    {
        const auto& c = p.comp;
        const float heard = c.detectorCut < 60 ? rawIn.load() : loudIn.load();        // match what the detector will hear
        const float level = heard > -60 ? heard : -18.0f;
        setValue ("comp_thr", level + c.threshold); setValue ("comp_ratio", c.ratio); setValue ("comp_att", c.attack); setValue ("comp_rel", c.release);
        setValue ("comp_auto", c.autoRelease); setValue ("comp_knee", c.knee); setValue ("comp_cut", c.detectorCut); setValue ("comp_mix", c.mix); setValue ("comp_up", c.makeup);
        setValue ("comp_on", 1);
    }
    if (p.useGlue)
    {
        const auto& g = p.glue; const float v[] { g.drive, g.colour, g.monoBelow, g.width, g.airWidth, g.room, g.decay, g.roomCut, g.roomTone };
        const char* ids[] { "glue_drive", "glue_colour", "glue_mono", "glue_width", "glue_air", "glue_room", "glue_decay", "glue_cut", "glue_tone" };
        for (int i = 0; i < 9; ++i) setValue (ids[i], v[i]);
        setValue ("glue_on", 1);
    }
    if (p.useLimiter) { setValue ("lim_push", p.push); setValue ("lim_ceil", p.ceiling); setValue ("target", p.target); setValue ("fin_on", 1); resetLoudness = true; }
    if (p.bank == CharacterBank)
    {
        bool sings = false; for (auto& [id, v] : p.set) { setValue (id, v); const String s (id); sings = sings || ! (s.startsWith ("dens") || s.startsWith ("bass_") || s.startsWith ("mb_") || s.startsWith ("exc")); }
        if (sings) setValue ("voice_on", 1);
        for (auto& f : p.fx) { const int s = addEffect (f.type); if (s < 0) break; const auto* t = fxType (f.type); for (auto& [n, v] : f.knobs) for (size_t k = 0; k < t->knobs.size(); ++k) if (String (t->knobs[k].name) == n) setSlot (s, SlotKnob + (int) k, knobNorm (t->knobs[k], v)); if (f.mix >= 0) setSlot (s, SlotMix, f.mix); setSlot (s, SlotLevel, f.level); }
        if (p.useComp) setValue ("comp_up", p.comp.makeup + p.trim); else setValue ("output", p.trim);
        setValue ("fin_on", 1); resetLoudness = true;
    }
    if (locks != 0) { auto& ps = getParameters(); for (int i = 0; i < ps.size(); ++i) if (const int s = sectionOf (static_cast<RangedAudioParameter*> (ps[i])->paramID); s >= 0 && locked (s) && ps[i]->getValue() != before[(size_t) i]) ps[i]->setValueNotifyingHost (before[(size_t) i]); }
    loaded (index, {});
}

// ---------------------------------------------------------------- undo and A/B
Processor::Snapshot Processor::snapshot() const
{
    Snapshot s;
    for (auto* p : getParameters()) s.push_back (p->getValue());
    return s;
}

void Processor::hush()
{
    hushed = false; hushWant = true; if (Time::getMillisecondCounter() - lastBlock.load() > 150) return;       // nothing is playing
    for (int i = 0; i < 62 && ! hushed; ++i) Thread::sleep (2);
}
void Processor::restore (const Snapshot& s)
{
    auto& ps = getParameters(); int changes = 0; for (int i = 0; i < jmin (ps.size(), (int) s.size()); ++i) changes += ps[i]->getValue() != s[(size_t) i];
    const bool big = changes > 12; if (big) hush(); const ScopeGuard done { [&] { if (big) unhush(); } };
    for (int i = 0; i < jmin (ps.size(), (int) s.size()); ++i)
        if (ps[i] != bypassParam && ps[i]->getValue() != s[(size_t) i]) ps[i]->setValueNotifyingHost (s[(size_t) i]);
}

void Processor::restore (const Moment& m) { restore (m.s); currentPreset = m.preset; currentOwn = m.own; asLoaded = m.asLoaded; }

void Processor::mark()
{
    auto m = moment();
    if (! undos.empty() && undos.back().s == m.s) return;
    undos.push_back (std::move (m)); redos.clear();
    if (undos.size() > 200) undos.erase (undos.begin());
}

bool Processor::undo()
{
    auto now = moment();
    while (! undos.empty())
    {
        const auto m = undos.back(); undos.pop_back();
        if (m.s != now.s) { redos.push_back (std::move (now)); restore (m); return true; }
    }
    return false;
}

bool Processor::redo()
{
    if (redos.empty()) return false;
    const auto m = redos.back(); redos.pop_back(); undos.push_back (moment()); restore (m); return true;
}

void Processor::switchAB()
{
    endPractice(); auto now = moment();
    if (! other.s.empty()) { mark(); restore (other); }
    other = std::move (now); slotB = ! slotB; changed();
}

// ---------------------------------------------------------------- locks, the lesson's practice EQ, the user's own presets
int Processor::sectionOf (const String& id)
{
    if (id == "bypass") return -1; auto starts = [&] (std::initializer_list<const char*> l) { return std::any_of (l.begin(), l.end(), [&] (auto* t) { return id.startsWith (t); }); };
    if (starts ({ "clean_", "cl_" })) return CleanPageId; if (starts ({ "fin_", "lim_" }) || id == "target" || id == "deliver") return FinishPageId; if (starts ({ "fx" })) return FxPageId;
    if (starts ({ "voice_", "tune_", "vib_", "lay", "voc", "sweep" }) || id == "engine" || id == "pitch" || id == "formant" || id == "follow" || id == "growl" || id == "whisper" || id == "lead") return VoicePageId;
    return TonePageId;
}
void Processor::setLocked (int p, bool on) { locks = on ? locks | 1 << p : locks & ~(1 << p); changed(); }

static bool isEq (const String& id) { return id == "eq_on" || id == "amount" || id == "output" || (id[0] == 'b' && CharacterFunctions::isDigit (id[1])); }
void Processor::beginPractice()
{
    if (practising()) return; practice = snapshot(); practiceMark = undos.size(); setValue ("eq_on", 1); for (int i = 0; i < numBands; ++i) setField (i, Used, 0); setValue ("amount", 100);
}
void Processor::endPractice()
{
    if (! practising()) return; const auto mine = std::exchange (practice, {}); auto& ps = getParameters(); auto id = [&] (int i) { return static_cast<RangedAudioParameter*> (ps[i])->paramID; };
    auto want = snapshot(); bool elsewhere = false; for (int i = 0; i < ps.size(); ++i) { if (isEq (id (i))) want[(size_t) i] = mine[(size_t) i]; else elsewhere |= id (i) != "tone_on" && want[(size_t) i] != mine[(size_t) i]; }
    if (! elsewhere) want = mine; restore (want);                      // practising can switch Tone on: off again, unless something else there is in use now
    while (! undos.empty() && undos.size() > practiceMark) undos.pop_back(); redos.clear(); if (elsewhere) undos.push_back ({ mine, currentPreset, currentOwn, asLoaded });
}

String Processor::presetTitle() const { return currentOwn.isNotEmpty() ? currentOwn : isPositiveAndBelow (currentPreset, (int) presets().size()) ? String (presets()[(size_t) currentPreset].name) : String(); }
bool Processor::edited() const
{
    auto& ps = getParameters(); if (asLoaded.size() != (size_t) ps.size()) return true;
    for (int i = 0; i < ps.size(); ++i) if (ps[i] != bypassParam && std::abs (ps[i]->getValue() - asLoaded[(size_t) i]) > 1.0e-4f) return true;
    return false;
}

// Every setting that is not at its starting value, by id, so presets and projects survive new controls being added.
std::unique_ptr<XmlElement> Processor::pack (const char* tag, const Snapshot& s) const
{
    auto x = std::make_unique<XmlElement> (tag); auto& ps = getParameters();
    for (int i = 0; i < ps.size(); ++i) if (ps[i] != bypassParam && s[(size_t) i] != ps[i]->getDefaultValue()) { auto* e = x->createNewChildElement ("SET"); e->setAttribute ("id", static_cast<RangedAudioParameter*> (ps[i])->paramID); e->setAttribute ("to", (double) s[(size_t) i]); }
    return x;
}
Processor::Snapshot Processor::unpack (const XmlElement& x) const
{
    auto& ps = getParameters(); std::map<String, float> set; for (auto* e : x.getChildWithTagNameIterator ("SET")) if (const double v = e->getDoubleAttribute ("to", -1); v >= 0 && v <= 1) set[e->getStringAttribute ("id")] = (float) v;
    Snapshot s; for (auto* p : ps) { const auto it = set.find (static_cast<RangedAudioParameter*> (p)->paramID); s.push_back (it != set.end() ? it->second : p->getDefaultValue()); } return s;
}

File Processor::ownFolder()
{
    if (ownFolderForTests != File()) return ownFolderForTests;
   #if JUCE_MAC
    return File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Library/Audio/Presets/Qbot Audio/VOCULATOR");
   #else
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Qbot Audio/VOCULATOR/Presets");
   #endif
}
static const char* const ownEnding = ".vocpreset";
static File ownFile (const String& name) { return Processor::ownFolder().getChildFile (File::createLegalFileName (name.trim()).trimCharactersAtEnd (". ") + ownEnding); }
StringArray Processor::ownPresets() { StringArray n; for (auto& f : ownFolder().findChildFiles (File::findFiles, false, String ("*") + ownEnding)) n.add (f.getFileNameWithoutExtension()); n.sortNatural(); return n; }
static File starFile() { return Processor::ownFolder().getChildFile ("favourites.txt"); }
StringArray Processor::favourites() { StringArray n; n.addLines (starFile().loadFileAsString()); n.removeEmptyStrings(); return n; }
bool Processor::setFavourite (const String& key, bool on)
{
    auto n = favourites(); n.removeString (key); if (on) n.add (key); const auto f = starFile();       // read again first: another window may have added one
    return f.getParentDirectory().createDirectory() && f.replaceWithText (n.joinIntoString ("\n") + "\n");
}
static String printText (const NoisePrint& np) { MemoryBlock b (NoisePrint::points); for (int i = 0; i < NoisePrint::points; ++i) b[i] = (char) (uint8) jlimit (0, 255, roundToInt ((np.db[(size_t) i].load() + 160) * 2)); return b.toBase64Encoding(); }      // half a dB per step
static bool readPrint (NoisePrint& np, const String& text)
{
    MemoryBlock b; if (text.isEmpty() || ! b.fromBase64Encoding (text) || b.getSize() != NoisePrint::points) return false;
    for (int i = 0; i < NoisePrint::points; ++i) np.db[(size_t) i] = (float) (uint8) b[i] * 0.5f - 160.0f; ++np.version; return true;
}

bool Processor::saveOwn (const String& wanted)
{
    endPractice(); const auto f = ownFile (wanted); const auto name = f.getFileNameWithoutExtension(); if (name.isEmpty() || ! f.getParentDirectory().createDirectory()) return false;
    auto x = pack ("VOCULATOR", snapshot()); x->setAttribute ("made", JucePlugin_VersionString); if (clean->print.known) x->setAttribute ("noiseprint", printText (clean->print));
    for (int i = 0; i < numSlots; ++i) { const String id = "space" + String (i + 1), p = state.state.getProperty (id, ""); if (p.isNotEmpty() && slotType (i) == FileVerb) x->setAttribute (id, p); }
    if (! x->writeTo (f)) return false; loaded (-1, name); changed(); return true;
}
bool Processor::loadOwn (const String& name)
{
    const auto x = parseXMLIfTagMatches (ownFile (name), "VOCULATOR"); if (x == nullptr) return false;
    endPractice(); mark(); auto want = unpack (*x); const auto now = snapshot(); auto& ps = getParameters(); for (int i = 0; i < ps.size(); ++i) if (const int s = sectionOf (static_cast<RangedAudioParameter*> (ps[i])->paramID); s >= 0 && locked (s)) want[(size_t) i] = now[(size_t) i];
    hush(); if (! locked (CleanPageId) && readPrint (clean->print, x->getStringAttribute ("noiseprint"))) { clean->print.learning = false; clean->print.known = true; }
    if (! locked (FxPageId)) { for (int i = 0; i < numSlots; ++i) if (const String id = "space" + String (i + 1); x->hasAttribute (id)) state.state.setProperty (id, x->getStringAttribute (id), nullptr); readSpaces(); }
    restore (want); unhush(); resetLoudness = true; loaded (-1, File::createLegalFileName (name)); return true;
}
bool Processor::deleteOwn (const String& name) { const auto f = ownFile (name); if (! f.existsAsFile() || ! f.moveToTrash()) return false; if (currentOwn == name) currentOwn = {}; return true; }

// ---------------------------------------------------------------- audio
bool Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet(), i = l.getMainInputChannelSet(); const auto mono = AudioChannelSet::mono(), stereo = AudioChannelSet::stereo();
    return (o == stereo && (i == stereo || i == mono)) || (o == mono && i == mono);
}

int Processor::wantedLatency() const
{
    return (sectionOn (CleanPageId) ? cleanLatency() : 0) + (sectionOn (TonePageId) ? toneLatency() : 0) + (sectionOn (VoicePageId) ? voiceLag() : 0) + (sectionOn (FxPageId) ? Rack::latency (rackSettings(), fs) : 0) + (sectionOn (FinishPageId) ? finishLatency() : 0);
}

void Processor::timerCallback() { for (int i = 0; i < numSlots; ++i) (*slotTypes)[(size_t) i] = slotType (i); if (wantedLatency() != getLatencySamples()) setLatencySamples (wantedLatency()); }

void Processor::prepareToPlay (double sampleRate, int)
{
    fxTypes(); presets();                                       // builds the lists now, not on the audio thread
    fs = sampleRate; rack.prepare (fs); voice->prepare (fs); clean->prepare (fs); for (auto& s : spaces) s->prepare (fs); reset(); setLatencySamples (wantedLatency());
}

void Processor::reset()
{
    const double sr = fs; midiTest.stop();
    for (int i = 0; i < numBands; ++i) { runners[(size_t) i].set (band (i), amount()); runners[(size_t) i].prepare (sr); }
    for (auto& w : weight)
    {
        // The two-stage weighting used by loudness meters, approximated.
        Cascade c; Band hs; hs.type = HighShelf; hs.freq = 1500; hs.gain = 4; hs.q = 0.71f;
        c.add (design::make (hs, 1, sr).s[0]);
        Band hp; hp.type = LowCut; hp.freq = 38; hp.q = 0.5f; hp.slope = 1;
        c.add (design::make (hp, 1, sr).s[0]);
        w.c = c; w.clear();
    }
    for (auto& s : solo) s.clear();
    comp.prepare (sr); glue.prepare (sr); limiter.prepare (sr); loud.prepare (sr); book.prepare (sr); rack.prepare (sr); clean->restart(); bassFix.prepare (sr); dense.prepare (sr); three.prepare (sr); exciter.prepare (sr); cleanIn = cleanOut = 0; cleanCount = 0; { const auto m = moreSettings(); for (size_t i = 0; i < numMoreTools; ++i) moreMix[i] = m.on[i] ? 1 : 0; } voice->use ((int) std::lround (engineP->load())); for (int i = 0; i < numPages; ++i) awake[(size_t) i] = sectionOn (i);
    const int most = (int) (sr * 0.75); for (int i = 0; i < numPages; ++i) { blend[(size_t) i].prepare (sr, most / 2); blend[(size_t) i].jump (sectionOn (i)); } dryLine.prepare (sr, most);
    partMix = { flag ("eq_on") ? 1.0 : 0.0, flag ("comp_on") ? 1.0 : 0.0, flag ("glue_on") ? 1.0 : 0.0 };
    push = Decibels::decibelsToGain ((double) limP[0]->load()); hushMix = 1; hushHold = 0; monoMix = histIn = histOut = limMax = 0; histCount = 0;
    outGain = Decibels::decibelsToGain ((double) outputP->load()); dryGain = 1; energyIn = energyOut = energyRaw = 0;
    bypassMix = bypassP->load() > 0.5f ? 1 : 0; soloMix = compareMix = 0; soloNow = -1;
}

// A short built-in loop for the tutorial: a chord, noise and a steady 2.7 kHz whistle to hunt for.
double Processor::demoSample()
{
    const double sr = fs, t = (double) demoPos++ / sr, beat = std::fmod (t, 0.5);
    double w = rng.nextDouble() * 2 - 1, n = 0;
    const double poles[] { 0.99765, 0.96300, 0.57000 }, gains[] { 0.0990460, 0.2965164, 1.0526913 };
    for (size_t i = 0; i < 3; ++i) { pink[i] = poles[i] * pink[i] + w * gains[i]; n += pink[i]; }
    double chord = 0; const double notes[] { 110.0, 164.81, 220.0, 277.18 };
    for (size_t i = 0; i < 4; ++i) { phase[i] = std::fmod (phase[i] + notes[i] / sr, 1.0); chord += phase[i] * 2 - 1; }
    demoLp += (chord - demoLp) * (1 - std::exp (-2 * pi * 1800 / sr));
    const double kick = std::sin (2 * pi * (55 * beat - 6 * std::exp (-beat * 28) / 4)) * std::exp (-beat * 9);
    return 0.018 * n + 0.028 * demoLp + 0.16 * kick + 0.022 * std::sin (2 * pi * 2700 * t);
}

static inline void approach (double& v, double to, double ramp) { if (v != to) v = to > v ? jmin (to, v + ramp) : jmax (to, v - ramp); }

// EQ, compressor, warmth
void Processor::tone (double* l, double* r, int n)
{
    const double sr = fs, ramp = 1.0 / (0.010 * sr), wantOut = Decibels::decibelsToGain ((double) outputP->load()); double dl[chunk], dr[chunk]; std::copy (l, l + n, dl); std::copy (r, r + n, dr);
    const bool eqOn = eqP->load() > 0.5f, compOn = compOnP->load() > 0.5f, glueOn = glueOnP->load() > 0.5f; const auto cs = compSettings(); const auto gs = glueSettings(); const auto ms = moreSettings();
    for (size_t i = 0; i < numMoreTools; ++i) if (ms.on[i] && moreMix[i] <= 0) switch (i) { case CloseBass: bassFix.prepare (sr); break; case Density: dense.prepare (sr); break; case Bands3: three.prepare (sr); break; default: exciter.prepare (sr); break; }
    if (glueOn && partMix[2] <= 0) glue.prepare (sr);           // same sizes, so this does not allocate
    if (compOn && partMix[1] <= 0) comp.prepare (sr);
    for (int at = 0; at < n; at += 16) for (auto& b : runners) b.process (l + at, r + at, jmin (16, n - at));
    for (int i = 0; i < n; ++i)
    {
        outGain += (wantOut - outGain) * ramp * 2; approach (partMix[0], eqOn ? 1.0 : 0.0, ramp);
        double x = dl[i] + partMix[0] * (l[i] * outGain - dl[i]), y = dr[i] + partMix[0] * (r[i] * outGain - dr[i]); after.push ((float) (0.5 * (x + y)));
        auto more = [&] (size_t which, auto& tool) { approach (moreMix[which], ms.on[which] ? 1.0 : 0.0, ramp); if (moreMix[which] <= 0) return; double a = x, b = y; tool.process (a, b, ms); x += moreMix[which] * (a - x); y += moreMix[which] * (b - y); };
        more (CloseBass, bassFix); const double preComp = jmax (std::abs (x), std::abs (y)); approach (partMix[1], compOn ? 1.0 : 0.0, ramp);
        if (partMix[1] > 0) { double a = x, b = y; comp.process (a, b, cs); x += partMix[1] * (a - x); y += partMix[1] * (b - y); }
        histIn = jmax (histIn, preComp); histOut = jmax (histOut, std::abs (x), std::abs (y));
        if (++histCount >= 256) { compHistory.push ({ (float) toDb (histIn), (float) toDb (histOut), compOn ? (float) comp.reductionDb() : 0.0f }); histIn = histOut = 0; histCount = 0; }
        more (Density, dense); more (Bands3, three); more (Excite, exciter);
        approach (partMix[2], glueOn ? 1.0 : 0.0, ramp); if (partMix[2] > 0) { double a = x, b = y; glue.process (a, b, gs); x += partMix[2] * (a - x); y += partMix[2] * (b - y); }
        l[i] = x; r[i] = y;
    }
    moreDoing[0] = ms.on[CloseBass] ? (float) -bassFix.cut : 0.0f; for (size_t b = 0; b < 3; ++b) moreDoing[1 + b] = ms.on[Bands3] ? (float) -three.red[b] : 0.0f; moreDoing[4] = ms.on[Density] ? (float) toDb (dense.g) : 0.0f; moreDoing[5] = ms.on[Excite] ? (float) toDb (exciter.level()) : -120.0f;
    compRed = compOn ? (float) comp.reductionDb() : 0.0f;
}
void Processor::finish (double* l, double* r, int n)
{
    const double wantPush = Decibels::decibelsToGain ((double) limP[0]->load()), ceiling = Decibels::decibelsToGain ((double) limP[1]->load()), rel = limP[2]->load(), glide = 2.0 / (0.010 * fs);
    for (int i = 0; i < n; ++i) { push += (wantPush - push) * glide; l[i] *= push; r[i] *= push; limiter.process (l[i], r[i], ceiling, rel); limMax = jmax (limMax, limiter.reductionDb()); }
}

template <typename T>
void Processor::run (AudioBuffer<T>& buffer)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples(), ins = jmin (2, getMainBusNumInputChannels(), buffer.getNumChannels()), outs = jmin (2, getMainBusNumOutputChannels(), buffer.getNumChannels());
    if (outs == 0 || total == 0) return;

    if (auto* head = getPlayHead())
        if (auto p = head->getPosition()) { if (auto b = p->getBpm()) if (*b > 1) clock.bpm = *b; clock.playing = p->getIsPlaying(); if (auto q = p->getPpqPosition()) clock.ppq = *q; else clock.playing = false; }
    tempo = (float) clock.bpm;

    const double sr = fs, ramp = 1.0 / (0.010 * sr);
    const bool isDemo = demo, bypassed = bypassP->load() > 0.5f, comparing = compare, mono = monoCheck; const double am = amount();
    std::array<bool, numPages> on; for (int i = 0; i < numPages; ++i) on[(size_t) i] = sectionOn (i);
    const auto fx = rackSettings(); const int lagTone = toneLatency(), lagFx = Rack::latency (fx, fs), lagFin = finishLatency(); const auto vs = voiceSettings(); const auto cl = cleanSettings(); const int lagClean = clean->latency (cl); const bool hearing = hearRemoved && on[CleanPageId]; const int lagVoice = voice->latency (vs.engine()), lag = (on[CleanPageId] ? lagClean : 0) + (on[TonePageId] ? lagTone : 0) + (on[VoicePageId] ? lagVoice : 0) + (on[FxPageId] ? lagFx : 0) + (on[FinishPageId] ? lagFin : 0);
    for (int i = 0; i < numBands; ++i) runners[(size_t) i].set (band (i), am);
    // A section that wakes up starts clean. Changing engine fades the Voice section out, swaps, and lets it fill again.
    const bool swapping = voice->engine() != vs.engine();
    for (int i = 0; i < numPages; ++i)
    {
        auto& up = awake[(size_t) i]; const bool sleeping = blend[(size_t) i].asleep(); if (! on[(size_t) i] || (i == VoicePageId && swapping)) { if (sleeping) up = false; }
        if (on[(size_t) i] && ! up) { up = true; if (i == CleanPageId) clean->restart(); else if (i == FinishPageId) limiter.prepare (sr); else if (i == FxPageId) rack.restart(); else if (i == VoicePageId) voice->use (vs.engine()); }
    }
    const bool voiceOn = on[VoicePageId] && voice->engine() == vs.engine();
    if (resetLoudness.exchange (false)) { loud.reset(); book.reset(); }

    const int want = soloBand.load();
    if (want >= 0)
    {
        const auto b = band (want);
        if (want != soloNow || ! (b == soloShape)) { soloShape = b; soloNow = want; for (auto& s : solo) s.c = design::region (b, sr); }
    }

    float pkIn = 0, pkOut = 0; lastBlock = Time::getMillisecondCounter(); const bool quiet = hushWant; if (quiet) hushHold = lag + (int) (0.06 * sr);
    const double k = 1.0 - std::exp (-1.0 / (1.5 * sr));

    for (int start = 0; start < total; start += chunk)
    {
        const int n = jmin (chunk, total - start);
        double l[chunk], r[chunk], dl[chunk], dr[chunk], al[chunk], ar[chunk];
        for (int i = 0; i < n; ++i)
        {
            if (isDemo) l[i] = r[i] = demoSample();
            else { l[i] = ins > 0 ? (double) buffer.getSample (0, start + i) : 0.0; r[i] = ins > 1 ? (double) buffer.getSample (1, start + i) : l[i]; }
            if (! std::isfinite (l[i])) l[i] = 0;
            if (! std::isfinite (r[i])) r[i] = 0;
            dl[i] = l[i]; dr[i] = r[i];
            before.push ((float) (0.5 * (l[i] + r[i])));
            pkIn = jmax (pkIn, (float) std::abs (l[i]), (float) std::abs (r[i]));
        }
        dryLine.process (dl, dr, al, ar, n, lag);               // the untouched sound, in step with the processed one

        // Clean, Tone, Voice, Effects, Finish. Each keeps its own dry sound in time.
        auto section = [&] (int s, int delay, auto&& work)
        {
            auto& b = blend[(size_t) s]; double x[chunk], y[chunk]; std::copy (l, l + n, x); std::copy (r, r + n, y);
            const bool go = s == VoicePageId ? voiceOn : on[(size_t) s]; if (go || ! b.asleep()) work(); const double m = mixP[(size_t) s]->load() * 0.01; b.process (x, y, l, r, n, delay, go, 1 - m, m);
        };
        for (int i = 0; i < n; ++i) cleanIn = jmax (cleanIn, std::abs (l[i]), std::abs (r[i]));
        section (CleanPageId, lagClean, [&] { clean->process (l, r, n, cl, hearing); });
        for (int i = 0; i < n; ++i) { cleaned.push ((float) (0.5 * (l[i] + r[i]))); cleanOut = jmax (cleanOut, std::abs (l[i]), std::abs (r[i])); }
        if ((cleanCount += n) >= 256) { cleanHistory.push ({ (float) toDb (cleanIn), (float) toDb (cleanOut), (cl.gate ? clean->doing[Gate].load() : 0.0f) + (cl.ride ? clean->doing[Ride].load() : 0.0f) }); cleanIn = cleanOut = 0; cleanCount = 0; }
        section (TonePageId, lagTone, [&] { tone (l, r, n); });
        section (VoicePageId, voice->latency (voice->engine()), [&] { voice->process (l, r, n, vs, [this] (VoiceSection::Shown q) { tuneHistory.push ({ q.sung, q.target, q.out }); }); });
        section (FxPageId, lagFx, [&] { rack.process (l, r, n, fx, clock); });
        section (FinishPageId, lagFin, [&] { finish (l, r, n); });
        clock.ppq += clock.playing ? n * clock.bpm / (60 * sr) : 0;

        for (int i = 0; i < n; ++i)
        {
            double x = l[i], y = r[i]; const double dryL = al[i], dryR = ar[i];
            const double wi = weight[0].run (0.5 * (dryL + dryR)), wo = weight[1].run (0.5 * (x + y));
            if (std::abs (dryL) + std::abs (dryR) > 1e-4)       // hold the reading through silence
            {
                energyIn += (wi * wi - energyIn) * k; const double flat = 0.5 * (dryL + dryR); energyRaw += (flat * flat - energyRaw) * k; energyOut += (wo * wo - energyOut) * k;
            }
            const double hl = bypassed ? dryL : x, hr = bypassed ? dryR : y; book.process (hl, hr);
            if (loud.process (hl, hr))
            {
                loudHistory.push ({ (float) loud.shortTerm, (float) loud.momentary, on[FinishPageId] ? (float) limMax : 0.0f }); limRed = (float) limMax; limMax = 0;
                momentary = (float) loud.momentary; shortTerm = (float) loud.shortTerm; integrated = (float) loud.integrated; truePeak = (float) toDb (loud.peak); bookRms = (float) book.rms; bookFloor = (float) book.floor; bookPeak = (float) book.peak;
            }

            approach (hushMix, hushHold > 0 ? 0.0 : 1.0, ramp); if (! quiet && hushHold > 0) --hushHold; if (hushMix < 1) { const double h = hushMix * hushMix * (3 - 2 * hushMix); x *= h; y *= h; }

            // Listening tools: solo, matched before/after, mono check, bypass
            approach (soloMix, want >= 0 ? 1.0 : 0.0, ramp);
            if (soloMix > 0) { x += soloMix * (solo[0].run (x) - x); y += soloMix * (solo[1].run (y) - y); }
            approach (compareMix, comparing ? 1.0 : 0.0, ramp);
            const double match = energyIn > 1e-9 && energyOut > 1e-9 ? jlimit (0.06, 16.0, std::sqrt (energyOut / energyIn)) : 1.0;
            dryGain += (match - dryGain) * ramp;
            x += compareMix * (dryL * dryGain - x); y += compareMix * (dryR * dryGain - y);
            approach (monoMix, mono ? 1.0 : 0.0, ramp);
            if (monoMix > 0) { const double m = 0.5 * (x + y); x += monoMix * (m - x); y += monoMix * (m - y); }
            approach (bypassMix, bypassed ? 1.0 : 0.0, ramp);
            x += bypassMix * (dryL - x); y += bypassMix * (dryR - y);

            left.push ((float) x); right.push ((float) y);
            pkOut = jmax (pkOut, (float) std::abs (x), (float) std::abs (y));
            if (outs > 1) { buffer.setSample (0, start + i, (T) x); buffer.setSample (1, start + i, (T) y); } else buffer.setSample (0, start + i, (T) (0.5 * (x + y)));
        }
    }

    if (want < 0 && soloMix <= 0) { soloNow = -1; for (auto& s : solo) s.clear(); }
    for (size_t i = 0; i < numBands; ++i)
    {
        dynNow[i].store ((float) runners[i].dynamicAmount(), std::memory_order_relaxed);
        relNow[i].store ((float) runners[i].relativeLevel(), std::memory_order_relaxed);
    }
    if (quiet && hushMix <= 0) hushed = true;
    voiceLevel = (float) rack.level();
    if (pkIn > peakIn.load()) peakIn = pkIn;
    if (pkOut > peakOut.load()) peakOut = pkOut;
    rawIn = (float) (10 * std::log10 (energyRaw + 1e-12)); loudIn = (float) (10 * std::log10 (energyIn + 1e-12)); loudOut = (float) (10 * std::log10 (energyOut + 1e-12));
}

// ---------------------------------------------------------------- saving
void Processor::readSpaces() { for (int i = 0; i < numSlots; ++i) { const String p = state.state.getProperty ("space" + String (i + 1), ""); if (File::isAbsolutePath (p) && File (p).existsAsFile()) spaces[(size_t) i]->load (File (p)); else spaces[(size_t) i]->ready = false; } }

void Processor::getStateInformation (MemoryBlock& m)
{
    auto copy = state.copyState();
    copy.setProperty ("presetName", isPositiveAndBelow (currentPreset, (int) presets().size()) ? String (presets()[(size_t) currentPreset].name) : String(), nullptr);      // by name, so the list can grow
    copy.setProperty ("ownPreset", currentOwn, nullptr); copy.setProperty ("page", page, nullptr); copy.setProperty ("locks", locks, nullptr); copy.setProperty ("slotB", slotB, nullptr);
    copy.removeProperty ("noiseprint", nullptr); if (clean->print.known) copy.setProperty ("noiseprint", printText (clean->print), nullptr);
    if (const auto mine = practice; ! mine.empty()) { auto& ps = getParameters(); for (int i = 0; i < ps.size(); ++i) if (auto* p = static_cast<RangedAudioParameter*> (ps[i]); isEq (p->paramID)) copy.getChildWithProperty ("id", p->paramID).setProperty ("value", p->convertFrom0to1 (mine[(size_t) i]), nullptr); }      // never the lesson's practice EQ
    if (auto xml = copy.createXml())
    {
        if (! other.s.empty()) { auto x = pack ("OTHER", other.s); x->setAttribute ("preset", isPositiveAndBelow (other.preset, (int) presets().size()) ? presets()[(size_t) other.preset].name : ""); x->setAttribute ("own", other.own); xml->addChildElement (x.release()); }
        if (presetTitle().isNotEmpty() && asLoaded.size() == (size_t) getParameters().size()) xml->addChildElement (pack ("LOADED", asLoaded).release());          // so a changed preset is still shown as changed
        copyXmlToBinary (*xml, m);
    }
}

void Processor::setStateInformation (const void* d, int n)
{
    auto xml = getXmlFromBinary (d, n); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return;
    auto take = [&] (const char* tag) { std::unique_ptr<XmlElement> x (xml->getChildByName (tag)); if (x != nullptr) xml->removeChildElement (x.get(), false); return x; }; const auto otherXml = take ("OTHER"), loadedXml = take ("LOADED");
    auto numberOf = [] (const String& name) { for (int i = 0; name.isNotEmpty() && i < (int) presets().size(); ++i) if (name == presets()[(size_t) i].name) return i; return -1; };
    practice.clear(); undos.clear(); redos.clear(); for (auto& l : lastUsed) l.clear();              // they belong to what was here before: Undo must not bring that into this project
    state.replaceState (ValueTree::fromXml (*xml)); auto get = [this] (const char* id, const var& otherwise) { return state.state.getProperty (id, otherwise); };
    currentOwn = get ("ownPreset", "").toString(); currentPreset = currentOwn.isNotEmpty() ? -1 : numberOf (get ("presetName", "").toString()); page = jlimit (0, numPages - 1, (int) get ("page", (int) TonePageId)); locks = (int) get ("locks", 0) & ((1 << numPages) - 1);
    slotB = get ("slotB", false); other = {}; if (otherXml != nullptr) { other.s = unpack (*otherXml); other.preset = numberOf (otherXml->getStringAttribute ("preset")); other.own = otherXml->getStringAttribute ("own"); other.asLoaded = other.s; }
    asLoaded = loadedXml != nullptr ? unpack (*loadedXml) : snapshot();
    { auto& np = clean->print; const bool has = readPrint (np, get ("noiseprint", "").toString()); np.learning = false; np.known = has; }
    readSpaces();
}

AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new voculator::Processor(); }
