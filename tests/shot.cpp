#include "../Source/Plugin.h"
#include "../Source/Editor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
int main() {
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    p->setRateAndBufferSizeDetails(48000, 1600); p->prepareToPlay(48000, 1600);
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    juce::AudioBuffer<float> b(2, 1600); juce::MidiBuffer m; double ph = 0;
    const int notes[] = { 48, 55, 60, 63, 62, 67, 65, 60 };
    auto* board = ed->getChildComponent(0);
    for (auto* c : ed->getChildren()) if (dynamic_cast<juce::Timer*>(c)) board = c;
    for (int i = 0; i < 300; ++i) {
        const double hz = 440 * std::pow(2.0, (notes[(i / 38) % 8] + 0.3 * std::sin(i * 0.4) - 69) / 12);
        for (int s = 0; s < 1600; ++s) { ph += hz / 48000; ph -= std::floor(ph); b.setSample(0, s, (float)(0.4 * ph - 0.2)); b.setSample(1, s, b.getSample(0, s)); }
        p->processBlock(b, m);
        dynamic_cast<juce::Timer*>(board)->timerCallback();
    }
    juce::File out("/home/claude/mt/shot.png"); out.deleteFile(); juce::FileOutputStream os(out);
    juce::PNGImageFormat().writeImageToStream(ed->createComponentSnapshot(ed->getLocalBounds()), os);
    ed.reset();
}
