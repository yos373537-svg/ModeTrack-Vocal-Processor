#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp/VocalEngine.h"
#include "Effects.h"
#include "Params.h"
#include <tuple>

class Processor : public juce::AudioProcessor {
public:
    Processor();
    void prepareToPlay(double sr, int) override { engine.prepare(sr); fx.prepare(sr); lastIn = lastOut = 1; setLatencySamples(engine.getLatency()); }
    void releaseResources() override {}
    void reset() override { engine.reset(); fx.reset(); }
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        const auto o = l.getMainOutputChannelSet();
        return o == l.getMainInputChannelSet() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ModeTrack Vocal Processor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
    void setStateInformation(const void* d, int n) override {
        if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*x));
    }
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    void set(const juce::String& id, float v) { if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); }
    float get(const juce::String& id) const { return state.getRawParameterValue(id)->load(); }

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> hz { 0 }, target { -1000 }, inPeak { 0 }, outPeak { 0 };
    std::atomic<int> autoKey { 0 }, autoMinor { 0 };
private:
    mt::VocalEngine engine;
    mt::Params params;
    Effects fx;
    FxSettings settings;
    float lastIn = 1, lastOut = 1;
    std::array<std::atomic<float>*, std::size(numbers)> num {};
    std::array<std::atomic<float>*, 9> moduleOn {};
    std::array<std::atomic<float>*, 6> g {};
    std::array<std::array<std::atomic<float>*, 5>, 4> hp {};
};
