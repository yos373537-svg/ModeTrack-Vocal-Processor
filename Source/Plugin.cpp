#include "Plugin.h"
#include "Editor.h"
#include "Board.inc"

static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&](String id, String name, float lo, float hi, float def, float step, String unit, bool pan = false) {
        const int decimals = step < 0.5f ? 1 : 0;
        auto text = [unit, decimals, pan](float v, int) {
            if (pan) { const int p = roundToInt(v * 100); return p == 0 ? String("C") : (p < 0 ? "L" : "R") + String(std::abs(p)); }
            return (decimals ? String(v, 1) : String(roundToInt(v))) + unit;
        };
        auto parse = [pan](const String& t) {
            const float v = t.retainCharacters("-0123456789.").getFloatValue();
            return pan ? (t.trimStart().startsWithIgnoreCase("L") ? -std::abs(v) : v) / 100.0f : v;
        };
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, name, NormalisableRange<float>(lo, hi, step), def,
              AudioParameterFloatAttributes().withStringFromValueFunction(text).withValueFromStringFunction(parse)));
    };
    auto C = [&](String id, String name, StringArray c, int def) { l.add(std::make_unique<AudioParameterChoice>(ParameterID { id, 1 }, name, c, def)); };
    auto B = [&](String id, String name, bool def) { l.add(std::make_unique<AudioParameterBool>(ParameterID { id, 1 }, name, def)); };
    C("key", "Key", { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" }, 0);
    C("scale", "Scale", { "Major","Natural Minor","Harmonic Minor","Chromatic" }, 1);
    C("input", "Input Type", { "Male","Female","Alto","Tenor","Custom" }, 0);
    for (auto& n : numbers) F(n.id, n.name, n.lo, n.hi, n.def, n.step, n.unit);
    for (auto& m : modules) B(m.on, String(m.name) + " On", false);
    B("enabled", "Auto-Tune On", true); B("bypass", "Bypass", false); B("autokey", "Auto Key", false);
    const float semis[4] = { 12, 7, -5, -12 }, pans[4] = { 0, 0.4f, -0.4f, 0 };
    for (int i = 0; i < 4; ++i) {
        const String p = "h" + String(i + 1), n = "Harmony " + String(i + 1) + " ";
        B(p + "on", n + "On", false);  F(p + "semi", n + "Semitones", -12, 12, semis[i], 1, "");
        F(p + "pan", n + "Pan", -1, 1, pans[i], 0.01f, "", true);  F(p + "formant", n + "Formant", -4, 4, 0, 0.1f, "");
        F(p + "vol", n + "Volume", 0, 100, 60, 1, "");
    }
    return l;
}

Processor::Processor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo()).withOutput("Output", juce::AudioChannelSet::stereo())),
      state(*this, nullptr, "ModeTrackVocal", layout()) {
    const char* ids[6] = { "key","scale","input","enabled","bypass","autokey" };
    for (size_t i = 0; i < 6; ++i) g[i] = state.getRawParameterValue(ids[i]);
    for (size_t i = 0; i < std::size(numbers); ++i) num[i] = state.getRawParameterValue(numbers[i].id);
    for (size_t i = 0; i < 9; ++i) moduleOn[i] = state.getRawParameterValue(modules[i].on);
    const char* suffix[5] = { "on","semi","pan","formant","vol" };
    for (int h = 0; h < 4; ++h) for (int i = 0; i < 5; ++i) hp[(size_t)h][(size_t)i] = state.getRawParameterValue("h" + juce::String(h + 1) + suffix[i]);
}

void Processor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    auto v = [&](size_t i) { return g[i]->load(); };
    auto value = [&](const char* id) { for (size_t i = 0; i < std::size(numbers); ++i) if (std::strcmp(numbers[i].id, id) == 0) return num[i]->load(); jassertfalse; return 0.f; };
    auto on = [&](size_t i) { return moduleOn[i]->load() > 0.5f; };   // orden de la tabla modules
    auto& p = params;
    p.key = (int)v(0); p.scale = (int)v(1); p.inputType = (int)v(2);
    p.retuneMs = value("retune"); p.flex = value("flex") / 100; p.humanize = value("humanize") / 100;
    p.formant = value("formant") + (on(1) ? value("throat") : 0.f);
    p.transpose = value("transpose") + (on(0) ? value("pitchsemi") : 0.f);
    p.detune = value("detune"); p.shiftCents = on(0) ? value("pitchfine") : 0.f;
    p.mix = value("mix") / 100; p.harmonyMix = value("hmix") / 100;
    p.enabled = v(3) > 0.5f; p.bypass = v(4) > 0.5f;
    if (v(5) > 0.5f) { p.key = engine.autoKey(); p.scale = engine.autoMinor() ? 1 : 0; }
    auto& s = settings;
    s.breath = on(2); s.tube = on(3); s.reverb = on(4); s.delay = on(5); s.chorus = on(6); s.eq = on(7); s.comp = on(8);
    s.air = value("air"); s.drive = value("drive"); s.tubeMix = value("tubemix");
    s.size = value("size"); s.damp = value("damp"); s.revMix = value("revmix");
    s.time = value("time"); s.feedback = value("feedback"); s.delayMix = value("delaymix");
    s.rate = value("rate"); s.depth = value("depth"); s.chorusMix = value("chorusmix");
    s.low = value("low"); s.mid = value("mid"); s.high = value("high");
    s.thresh = value("thresh"); s.ratio = value("ratio"); s.attack = value("attack"); s.release = value("release"); s.makeup = value("makeup");
    for (size_t h = 0; h < 4; ++h)
        p.harmony[h] = { hp[h][0]->load() > 0.5f, hp[h][1]->load(), hp[h][2]->load(), hp[h][3]->load(), hp[h][4]->load() / 100 };
    const int n = b.getNumSamples();
    const float inG = p.bypass ? 1.f : juce::Decibels::decibelsToGain(value("ingain"));
    const float outG = p.bypass ? 1.f : juce::Decibels::decibelsToGain(value("outgain"));
    b.applyGainRamp(0, n, lastIn, inG); lastIn = inG;
    inPeak = b.getMagnitude(0, n);
    float* right = b.getNumChannels() > 1 ? b.getWritePointer(1) : nullptr;
    engine.process(b.getWritePointer(0), right, n, p);
    if (!p.bypass) fx.process(b.getWritePointer(0), right, n, s);
    b.applyGainRamp(0, n, lastOut, outG); lastOut = outG;
    outPeak = b.getMagnitude(0, n);
    hz = engine.detectedHz(); target = engine.targetMidi();
    autoKey = engine.autoKey(); autoMinor = engine.autoMinor() ? 1 : 0;
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
