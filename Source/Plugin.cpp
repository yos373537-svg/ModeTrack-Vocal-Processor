#include "Plugin.h"
#include "Editor.h"
#include "Board.inc"

static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto F = [&](String id, String name, float lo, float hi, float def, float step) { l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, name, NormalisableRange<float>(lo, hi, step), def)); };
    auto C = [&](String id, String name, StringArray c, int def) { l.add(std::make_unique<AudioParameterChoice>(ParameterID { id, 1 }, name, c, def)); };
    auto B = [&](String id, String name, bool def) { l.add(std::make_unique<AudioParameterBool>(ParameterID { id, 1 }, name, def)); };
    C("key", "Key", { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" }, 0);
    C("scale", "Scale", { "Major","Natural Minor","Harmonic Minor","Chromatic" }, 1);
    C("input", "Input Type", { "Male","Female","Alto","Tenor","Custom" }, 0);
    F("retune", "Retune Speed", 0, 100, 15, 1);  F("flex", "Flex-Tune", 0, 100, 20, 1);
    F("humanize", "Humanize", 0, 100, 30, 1);    F("formant", "Formant", -4, 4, 0, 0.1f);
    F("transpose", "Transpose", -12, 12, 0, 1);  F("detune", "Detune", -50, 50, 0, 1);
    F("mix", "Mix", 0, 100, 100, 1);             F("hmix", "Harmony Mix", 0, 100, 100, 1);
    B("enabled", "Auto-Tune On", true);          B("bypass", "Bypass", false);
    B("autokey", "Auto Key", false);
    const float semis[4] = { 12, 7, -5, -12 }, pans[4] = { 0, 0.4f, -0.4f, 0 };
    for (int i = 0; i < 4; ++i) {
        const String p = "h" + String(i + 1), n = "Harmony " + String(i + 1) + " ";
        B(p + "on", n + "On", false);  F(p + "semi", n + "Semitones", -12, 12, semis[i], 1);
        F(p + "pan", n + "Pan", -1, 1, pans[i], 0.01f);  F(p + "formant", n + "Formant", -4, 4, 0, 0.1f);
        F(p + "vol", n + "Volume", 0, 100, 60, 1);
    }
    return l;
}

Processor::Processor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo()).withOutput("Output", juce::AudioChannelSet::stereo())),
      state(*this, nullptr, "ModeTrackVocal", layout()) {
    const char* ids[14] = { "key","scale","input","retune","flex","humanize","formant","transpose","detune","mix","hmix","enabled","bypass","autokey" };
    for (int i = 0; i < 14; ++i) g[(size_t)i] = state.getRawParameterValue(ids[i]);
    const char* suffix[5] = { "on","semi","pan","formant","vol" };
    for (int h = 0; h < 4; ++h) for (int i = 0; i < 5; ++i) hp[(size_t)h][(size_t)i] = state.getRawParameterValue("h" + juce::String(h + 1) + suffix[i]);
}

void Processor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    auto v = [&](int i) { return g[(size_t)i]->load(); };
    auto& p = params;
    p.key = (int)v(0); p.scale = (int)v(1); p.inputType = (int)v(2);
    p.retuneMs = v(3); p.flex = v(4) / 100; p.humanize = v(5) / 100; p.formant = v(6);
    p.transpose = v(7); p.detune = v(8); p.mix = v(9) / 100; p.harmonyMix = v(10) / 100;
    p.enabled = v(11) > 0.5f; p.bypass = v(12) > 0.5f;
    if (v(13) > 0.5f) { p.key = engine.autoKey(); p.scale = engine.autoMinor() ? 1 : 0; }
    for (size_t h = 0; h < 4; ++h)
        p.harmony[h] = { hp[h][0]->load() > 0.5f, hp[h][1]->load(), hp[h][2]->load(), hp[h][3]->load(), hp[h][4]->load() / 100 };
    const int n = b.getNumSamples();
    inPeak = b.getMagnitude(0, n);
    engine.process(b.getWritePointer(0), b.getNumChannels() > 1 ? b.getWritePointer(1) : nullptr, n, p);
    outPeak = b.getMagnitude(0, n);
    hz = engine.detectedHz(); target = engine.targetMidi();
    autoKey = engine.autoKey(); autoMinor = engine.autoMinor() ? 1 : 0;
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
