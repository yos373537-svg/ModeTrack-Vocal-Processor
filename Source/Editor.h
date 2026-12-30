#pragma once
#include "Plugin.h"
using namespace juce;

// Perilla con valor visible y editable. Arrastre incremental: nunca salta; Shift = ajuste fino.
class Knob : public Slider {
public:
    Knob() : Slider(RotaryHorizontalVerticalDrag, TextBoxBelow) {}
    void mouseDown(const MouseEvent& e) override {
        if (e.mods.isPopupMenu()) { showTextBox(); return; }
        if (e.mods.isAltDown()) { setValue(getDoubleClickReturnValue(), sendNotificationSync); return; }
        last = e.position; rest = 0; drag = std::make_unique<ScopedDragNotification>(*this);
    }
    void mouseDrag(const MouseEvent& e) override {
        if (drag == nullptr) return;
        const auto d = e.position - last; last = e.position;
        move((d.x - d.y) / pixelsPerStep() / (e.mods.isShiftDown() ? 8.0f : 1.0f));
    }
    void mouseUp(const MouseEvent&) override { drag.reset(); }
    void mouseWheelMove(const MouseEvent&, const MouseWheelDetails& w) override {
        const float d = std::abs(w.deltaY) > std::abs(w.deltaX) ? w.deltaY : -w.deltaX;
        if (d != 0) { ScopedDragNotification n(*this); rest = 0; move(d > 0 ? 1.0f : -1.0f); }
    }
    float pixelsPerStep() const { return jmax(1.0f, 200.0f * (float)(getInterval() / (getMaximum() - getMinimum()))); }
    void move(float steps) {
        rest += steps; const int whole = (int)rest;
        if (whole != 0) { rest -= whole; setValue(getValue() + whole * getInterval(), sendNotificationSync); }
    }
private:
    Point<float> last; float rest = 0; std::unique_ptr<ScopedDragNotification> drag;
};
#include "Look.h"

// Todo se dibuja en coordenadas de la imagen de referencia (1536 x 1024) y se escala entero.
class Board : public Component, public Timer {
public:
    explicit Board(Processor&);
    ~Board() override { setLookAndFeel(nullptr); }
    void paint(Graphics&) override;
    void timerCallback() override;
    void openModule(int);
    OwnedArray<Knob> knobs;
private:
    Knob& knob(const String& id, int x, int y, int w, int h);
    Button& add(Button*, int x, int y, int w, int h, const String& paramId = {});
    TextButton& button(const String& text, int x, int y, int w, int h, const String& paramId = {}) { return static_cast<TextButton&>(add(new TextButton(text), x, y, w, h, paramId)); }
    void combo(const String& id, int x, int y, int w);
    void presetMenu();
    void applyFactory(int);
    void loadFile(const File&);
    void askName(const String& title, std::function<void(String)>);
    File presetDir() const { return File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("ModeTrack/VocalProcessor/Presets"); }

    Processor& proc; ui::Look look;
    OwnedArray<Button> buttons; OwnedArray<ComboBox> combos;
    OwnedArray<SliderParameterAttachment> sa; OwnedArray<ButtonParameterAttachment> ba; OwnedArray<ComboBoxParameterAttachment> ca;
    Component modulePanel; Label moduleTitle;
    OwnedArray<SliderParameterAttachment> moduleSa; std::unique_ptr<ButtonParameterAttachment> moduleBa;
    OwnedArray<Knob> moduleKnobs; OwnedArray<Label> moduleLabels; TextButton moduleOn, moduleClose { "X" };
    int openIndex = -1;
    TextButton* presets = nullptr; TextButton* learn = nullptr;
    std::array<float, 300> sung {}, goal {}; float inLevel = 0, outLevel = 0;
    File current; std::unique_ptr<AlertWindow> dialog; std::unique_ptr<FileChooser> chooser;
    Image background;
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
    Board board;
};
