// Prueba de la interfaz y los parámetros, y capturas sin DAW.
#include "../Source/Plugin.h"
#include "../Source/Editor.h"
#include <cstdio>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int fails = 0;
static void check(bool ok, const String& what) { if (!ok) { std::printf("FALLA %s\n", what.toRawUTF8()); ++fails; } }

static void testKnob(Processor& p, Knob& k) {
    const auto id = k.getComponentID(); const double step = k.getInterval(), start = k.getValue();
    const double base = start + step <= k.getMaximum() ? start : start - step;
    k.setValue(base, sendNotificationSync);
    k.move(1); check(std::abs(p.get(id) - (base + step)) < 1e-4, id + " sube un paso");
    check(k.getTextFromValue(k.getValue()) == p.state.getParameter(id)->getCurrentValueAsText(), id + " texto = valor real");
    k.move(-1); check(std::abs(p.get(id) - base) < 1e-4, id + " baja un paso");
    for (int i = 0; i < 8; ++i) k.move(0.125f);
    check(std::abs(p.get(id) - (base + step)) < 1e-4, id + " ajuste fino sin saltos");
    check(std::abs(k.getDoubleClickReturnValue() - p.state.getParameter(id)->convertFrom0to1(p.state.getParameter(id)->getDefaultValue())) < 1e-4, id + " restablece");
    k.setValue(k.getValueFromText(k.getTextFromValue(k.getMaximum())), sendNotificationSync);
    check(std::abs(p.get(id) - k.getMaximum()) < 1e-3, id + " entrada escrita");
    k.setValue(start, sendNotificationSync);
}
static double differenceWith(const char* onId) {   // cuánto cambia el audio al activar un módulo
    auto render = [&](bool on) {
        Processor p; p.prepareToPlay(48000, 512);
        if (on) p.set(onId, 1);
        if (String(onId) == "pitchon") p.set("pitchsemi", 5);
        if (String(onId) == "throaton") p.set("throat", 3);
        if (String(onId) == "eqon") p.set("low", 9);
        AudioBuffer<float> b(2, 512), all(1, 512 * 100); MidiBuffer m; double ph = 0;
        for (int i = 0; i < 100; ++i) {
            for (int s = 0; s < 512; ++s) { ph += 220.0 / 48000; ph -= std::floor(ph); b.setSample(0, s, (float)(0.6 * ph - 0.3)); b.setSample(1, s, b.getSample(0, s)); }
            p.processBlock(b, m); all.copyFrom(0, i * 512, b, 0, 0, 512);
        }
        return all;
    };
    auto a = render(false), b = render(true);
    double d = 0; for (int i = 0; i < a.getNumSamples(); ++i) { const double x = b.getSample(0, i); if (!std::isfinite(x)) return -1; d = std::max(d, std::abs(x - a.getSample(0, i))); }
    return d;
}
static void save(Component& ed, const char* name) {
    File out = File::getCurrentWorkingDirectory().getChildFile(name); out.deleteFile(); FileOutputStream os(out);
    PNGImageFormat().writeImageToStream(ed.createComponentSnapshot(ed.getLocalBounds()), os);
}
int main() {
    juce::ScopedJuceInitialiser_GUI init;
    Processor p; p.setRateAndBufferSizeDetails(48000, 1600); p.prepareToPlay(48000, 1600);
    std::unique_ptr<Editor> ed(static_cast<Editor*>(p.createEditor()));
    int count = 0;
    for (auto* k : ed->board.knobs) { testKnob(p, *k); ++count; }
    for (int m = 0; m < 9; ++m) {
        ed->board.openModule(m);
        for (auto* c : ed->board.getChildren()) for (auto* k : c->getChildren()) if (auto* knob = dynamic_cast<Knob*>(k)) { testKnob(p, *knob); ++count; }
        check(differenceWith(modules[m].on) > 0.001, String(modules[m].name) + " cambia el audio");
    }
    ed->board.openModule(-1);
    MemoryBlock saved; p.set("flex", 63); p.set("time", 410); p.getStateInformation(saved);
    p.set("flex", 1); p.set("time", 20); p.setStateInformation(saved.getData(), (int)saved.getSize());
    check(p.get("flex") == 63 && p.get("time") == 410, "guardar y recuperar estado");
    p.set("flex", 20); p.set("time", 300);
    AudioBuffer<float> b(2, 1600); MidiBuffer m; double ph = 0; const int notes[] = { 48, 55, 60, 63, 62, 67, 65, 60 };
    for (int i = 0; i < 300; ++i) {
        const double hz = 440 * std::pow(2.0, (notes[(i / 38) % 8] + 0.3 * std::sin(i * 0.4) - 69) / 12);
        for (int s = 0; s < 1600; ++s) { ph += hz / 48000; ph -= std::floor(ph); b.setSample(0, s, (float)(0.4 * ph - 0.2)); b.setSample(1, s, b.getSample(0, s)); }
        p.processBlock(b, m); ed->board.timerCallback();
    }
    save(*ed, "shot.png");
    ed->board.openModule(5); save(*ed, "shot_delay.png");
    std::printf("perillas probadas: %d  fallos: %d\n", count, fails);
    ed.reset(); return fails != 0;
}
