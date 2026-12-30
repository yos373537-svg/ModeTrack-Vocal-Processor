#pragma once
#include "Plugin.h"
using namespace juce;

namespace ui {
const Colour amber { 0xffff9a1f }, hot { 0xffffc247 }, text { 0xffe8e2d8 }, edge { 0xff4a3a28 };
inline void panel(Graphics& g, Rectangle<float> r, float radius = 10) {
    g.setGradientFill({ Colour(0xff1d1a18), r.getX(), r.getY(), Colour(0xff0b0a09), r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle(r, radius);
    g.setColour(edge); g.drawRoundedRectangle(r, radius, 1.5f);
}
inline void label(Graphics& g, const String& s, int x, int y, int w, int h, float size = 17, Colour c = text, Justification j = Justification::centred) {
    g.setColour(c); g.setFont(FontOptions(size, Font::bold)); g.drawText(s, x, y, w, h, j);
}

struct Look : LookAndFeel_V4 {
    Look() {
        setColour(ComboBox::backgroundColourId, Colour(0xff141210)); setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::textColourId, text); setColour(ComboBox::arrowColourId, text);
        setColour(PopupMenu::backgroundColourId, Colour(0xff17140f)); setColour(PopupMenu::highlightedBackgroundColourId, amber.darker());
    }
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override {
        auto b = Rectangle<int>(x, y, w, h).toFloat();
        const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f - 3, cx = b.getCentreX(), cy = b.getCentreY(), a = a0 + pos * (a1 - a0);
        Path back, val;
        back.addCentredArc(cx, cy, r, r, 0, a0, a1, true); val.addCentredArc(cx, cy, r, r, 0, a0, a, true);
        g.setColour(Colour(0xff3a332c)); g.strokePath(back, PathStrokeType(4));
        g.setColour(amber.withAlpha(0.25f)); g.strokePath(val, PathStrokeType(9));
        g.setColour(amber); g.strokePath(val, PathStrokeType(4));
        const float k = r - 7;
        g.setGradientFill({ Colour(0xff4b4641), cx - k * 0.5f, cy - k, Colour(0xff0c0b0a), cx + k * 0.4f, cy + k, false });
        g.fillEllipse(cx - k, cy - k, k * 2, k * 2);
        g.setColour(Colours::black); g.drawEllipse(cx - k, cy - k, k * 2, k * 2, 2);
        g.setColour(hot); g.drawLine({ Point<float>(cx, cy).getPointOnCircumference(k * 0.45f, a), Point<float>(cx, cy).getPointOnCircumference(k * 0.9f, a) }, 3.5f);
    }
    void drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&) override {
        const float cy = y + h * 0.5f;
        g.setColour(Colour(0xff050404)); g.fillRoundedRectangle((float)x, cy - 3, (float)w, 6, 3);
        g.setColour(amber); g.fillRoundedRectangle((float)x, cy - 3, pos - x, 6, 3);
        const float r = jmin(10.0f, h * 0.45f);
        g.setColour(hot); g.fillEllipse(pos - r, cy - r, r * 2, r * 2);
    }
    void drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool) override {
        auto r = b.getLocalBounds().toFloat().reduced(1);
        const bool on = b.getToggleState();
        if (on) { g.setColour(amber.withAlpha(0.3f)); g.fillRoundedRectangle(r.expanded(1), 8); }
        g.setGradientFill({ on ? hot : Colour(0xff2a2622), 0, r.getY(), on ? amber.darker(0.2f) : Colour(0xff121110), 0, r.getBottom(), false });
        g.fillRoundedRectangle(r, 6);
        g.setColour(over ? amber : edge); g.drawRoundedRectangle(r, 6, 1.2f);
    }
    void drawButtonText(Graphics& g, TextButton& b, bool, bool) override {
        label(g, b.getButtonText(), 0, 0, b.getWidth(), b.getHeight(), jmin(17.0f, b.getHeight() * 0.55f), b.getToggleState() ? Colours::black : text);
    }
};
}

// Todo se dibuja en coordenadas de la imagen de referencia (1536 x 1024) y se escala entero.
class Board : public Component, public Timer {
public:
    explicit Board(Processor&);
    ~Board() override { setLookAndFeel(nullptr); }
    void paint(Graphics&) override;
    void timerCallback() override;
private:
    Slider& knob(const String& id, int x, int y, int w, int h, const String& suffix = {});
    Slider& fader(const String& id, int x, int y, int w, int h);
    TextButton& button(const String& text, int x, int y, int w, int h, const String& paramId = {});
    void combo(const String& id, int x, int y, int w);
    void presetMenu();
    void applyFactory(int);
    void loadFile(const File&);
    void askName(const String& title, std::function<void(String)>);
    File presetDir() const { return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("ModeTrack/VocalProcessor/Presets"); }

    Processor& proc; ui::Look look;
    OwnedArray<Slider> sliders; OwnedArray<Button> buttons; OwnedArray<ComboBox> combos;
    OwnedArray<SliderParameterAttachment> sa; OwnedArray<ButtonParameterAttachment> ba; OwnedArray<ComboBoxParameterAttachment> ca;
    TextButton* presets = nullptr; TextButton* learn = nullptr;
    std::array<float, 300> sung {}, goal {}; float inLevel = 0, outLevel = 0;
    File current; std::unique_ptr<AlertWindow> dialog;
};

class Editor : public AudioProcessorEditor {
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p), board(p) {
        addAndMakeVisible(board);
        setResizable(true, true);
        setResizeLimits(768, 512, 2304, 1536);
        getConstrainer()->setFixedAspectRatio(1.5);
        const int w = (int)p.state.state.getProperty("uiWidth", 1152);
        setSize(w, w * 2 / 3);
    }
    void resized() override {
        board.setTransform(AffineTransform::scale(getWidth() / 1536.0f));
        static_cast<Processor&>(processor).state.state.setProperty("uiWidth", getWidth(), nullptr);
    }
private:
    Board board;
};
