// Acabado visual: metal cepillado, perillas con volumen, luz ámbar e iconos vectoriales.
namespace ui {
const Colour amber { 0xffff9a1f }, hot { 0xffffc247 }, text { 0xfff0ebe2 }, edge { 0xff6a4a28 };
inline void panel(Graphics& g, Rectangle<float> r, float radius = 10) {
    g.setColour(Colours::black.withAlpha(0.6f)); g.fillRoundedRectangle(r.translated(0, 3).expanded(1), radius);
    g.setGradientFill({ Colour(0xff2b2825), r.getX(), r.getY(), Colour(0xff0b0a09), r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle(r, radius);
    g.setGradientFill({ Colour(0xff8d857c), r.getX(), r.getY(), edge, r.getX(), r.getBottom(), false });
    g.drawRoundedRectangle(r, radius, 1.4f);
    g.setColour(Colours::black); g.drawRoundedRectangle(r.reduced(2), radius - 2, 1.2f);
}
inline void glow(Graphics& g, const Path& p, float width, Colour c = amber) {
    for (int i = 3; i > 0; --i) { g.setColour(c.withAlpha(0.09f)); g.strokePath(p, PathStrokeType(width + i * 4.0f, PathStrokeType::curved, PathStrokeType::rounded)); }
    g.setColour(c); g.strokePath(p, PathStrokeType(width, PathStrokeType::curved, PathStrokeType::rounded));
}
inline void label(Graphics& g, const String& s, int x, int y, int w, int h, float size = 17, Colour c = text, Justification j = Justification::centred) {
    g.setColour(c); g.setFont(FontOptions(size, Font::bold)); g.drawText(s, x, y, w, h, j);
}
inline Path icon(int kind, Rectangle<float> r) {   // 0..8 = módulos, 9 = engranaje, 10 = altavoz, 11 = encendido
    Path p; const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cx = r.getCentreX(), cy = r.getCentreY();
    auto line = [&](float a, float b, float c, float d) { p.startNewSubPath(x + a * w, y + b * h); p.lineTo(x + c * w, y + d * h); };
    switch (kind) {
        case 0: line(0, .6f, .25f, .25f); p.quadraticTo(x + w * .5f, y + h * 1.2f, x + w * .75f, y + h * .4f); p.lineTo(x + w, y + h * .55f); break;
        case 1: p.addCentredArc(cx, cy - h * .08f, w * .34f, h * .4f, 0, -2.6f, 2.0f, true); line(.34f, .78f, .34f, 1); line(.7f, .66f, .7f, 1); break;
        case 2: for (float t : { .25f, .52f, .8f }) { line(0, t, .7f, t); p.quadraticTo(x + w, y + h * t, x + w * .85f, y + h * (t - .18f)); } break;
        case 3: p.addRoundedRectangle(x + w * .25f, y, w * .5f, h * .8f, w * .2f); line(.38f, .8f, .38f, 1); line(.62f, .8f, .62f, 1); line(.5f, .25f, .5f, .55f); break;
        case 4: line(.5f, 0, 1, .25f); p.lineTo(x + w, y + h * .75f); p.lineTo(cx, y + h); p.lineTo(x, y + h * .75f); p.lineTo(x, y + h * .25f); p.closeSubPath();
                line(0, .25f, .5f, .5f); p.lineTo(x + w, y + h * .25f); line(.5f, .5f, .5f, 1); break;
        case 5: p.addEllipse(r); line(.5f, .2f, .5f, .5f); p.lineTo(x + w * .75f, y + h * .62f); break;
        case 6: for (float t : { .35f, .7f }) { line(0, t, .25f, t - .15f); p.quadraticTo(x + w * .5f, y + h * (t + .1f), x + w * .75f, y + h * t); p.lineTo(x + w, y + h * (t - .15f)); } break;
        case 7: line(.1f, 1, .1f, .5f); line(.37f, 1, .37f, 0); line(.63f, 1, .63f, .3f); line(.9f, 1, .9f, .6f); break;
        case 8: line(.5f, .1f, .5f, .9f); line(.1f, .5f, .9f, .5f); break;
        case 9: p.addEllipse(x + w * .3f, y + h * .3f, w * .4f, h * .4f);
                for (int i = 0; i < 8; ++i) { const float a = i * 0.785f; p.startNewSubPath(cx + std::cos(a) * w * .32f, cy + std::sin(a) * h * .32f); p.lineTo(cx + std::cos(a) * w * .52f, cy + std::sin(a) * h * .52f); } break;
        case 10: line(0, .35f, .25f, .35f); p.lineTo(x + w * .52f, y + h * .08f); p.lineTo(x + w * .52f, y + h * .92f); p.lineTo(x + w * .25f, y + h * .65f); p.lineTo(x, y + h * .65f); p.closeSubPath();
                 p.addCentredArc(x + w * .55f, cy, w * .2f, h * .22f, 0, 0.5f, 2.6f, true); p.addCentredArc(x + w * .55f, cy, w * .42f, h * .42f, 0, 0.5f, 2.6f, true); break;
        default: p.addCentredArc(cx, cy, w * .45f, h * .45f, 0, 0.6f, 5.68f, true); line(.5f, 0, .5f, .45f); break;
    }
    return p;
}

struct IconButton : Button {
    IconButton(int k, String t = {}) : Button(t), kind(k) {}
    int kind;
    void paintButton(Graphics& g, bool over, bool) override {
        auto r = getLocalBounds().toFloat().reduced(3);
        const bool on = getToggleState(), named = getButtonText().isNotEmpty();
        if (on) { Path p; p.addRoundedRectangle(r, 8); glow(g, p, 1.5f); }
        panel(g, r, 8);
        if (on) { g.setColour(amber.withAlpha(0.22f)); g.fillRoundedRectangle(r, 8); }
        const float s = named ? 30.0f : jmin(r.getWidth(), r.getHeight()) * 0.56f;
        auto box = Rectangle<float>(s, s).withCentre({ r.getCentreX(), named ? r.getY() + r.getHeight() * 0.36f : r.getCentreY() });
        glow(g, icon(kind, box), 2.4f, on || over ? hot : amber.darker(isEnabled() ? 0.1f : 0.8f));
        if (named) label(g, getButtonText(), 0, getHeight() - 30, getWidth(), 22, 16);
    }
};

struct Look : LookAndFeel_V4 {
    Look() {
        setColour(ComboBox::backgroundColourId, Colour(0xff0d0c0b)); setColour(ComboBox::outlineColourId, edge);
        setColour(ComboBox::textColourId, text); setColour(ComboBox::arrowColourId, hot);
        setColour(PopupMenu::backgroundColourId, Colour(0xff17140f)); setColour(PopupMenu::highlightedBackgroundColourId, amber.darker());
        setColour(Slider::textBoxTextColourId, text); setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(Slider::textBoxBackgroundColourId, Colours::transparentBlack); setColour(Slider::textBoxHighlightColourId, amber.darker());
    }
    int getSliderThumbRadius(Slider&) override { return 10; }
    Slider::SliderLayout getSliderLayout(Slider& s) override {
        auto r = s.getLocalBounds(); Slider::SliderLayout l;
        const int th = s.getHeight() >= 90 ? 24 : 18;
        l.textBoxBounds = r.removeFromBottom(th);
        l.sliderBounds = r; return l;
    }
    Label* createSliderTextBox(Slider& s) override {
        auto* l = LookAndFeel_V4::createSliderTextBox(s);
        l->setFont(FontOptions(s.getHeight() >= 90 ? 22.0f : 15.0f, Font::bold));
        l->setColour(Label::outlineColourId, Colours::transparentBlack); return l;
    }
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override {
        auto b = Rectangle<int>(x, y, w, h).toFloat();
        const float r = jmin(b.getWidth(), b.getHeight()) * 0.5f - 2, cx = b.getCentreX(), cy = b.getCentreY(), a = a0 + pos * (a1 - a0);
        const bool bipolar = s.getMinimum() == -s.getMaximum();
        Path back, val;
        back.addCentredArc(cx, cy, r - 2, r - 2, 0, a0, a1, true); val.addCentredArc(cx, cy, r - 2, r - 2, 0, bipolar ? 0.0f : a0, a, true);
        g.setColour(Colour(0xff38312a)); g.strokePath(back, PathStrokeType(3.5f));
        glow(g, val, 3.5f);
        const float k = r - 7;
        g.setColour(Colours::black.withAlpha(0.7f)); g.fillEllipse(cx - k, cy - k + 4, k * 2, k * 2);
        g.setGradientFill({ Colour(0xffa39b91), cx - k * 0.6f, cy - k, Colour(0xff14110f), cx + k * 0.6f, cy + k, false });
        g.fillEllipse(cx - k, cy - k, k * 2, k * 2);
        const float c = k * 0.8f;
        g.setGradientFill({ Colour(0xff45403a), cx - c * 0.4f, cy - c * 0.6f, Colour(0xff0a0908), cx + c, cy + c, true });
        g.fillEllipse(cx - c, cy - c, c * 2, c * 2);
        Path mark; mark.startNewSubPath(Point<float>(cx, cy).getPointOnCircumference(c * 0.4f, a)); mark.lineTo(Point<float>(cx, cy).getPointOnCircumference(c * 0.92f, a));
        glow(g, mark, 3.0f, hot);
    }
    void drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&) override {
        const float cy = y + h * 0.5f;
        g.setColour(Colour(0xff030202)); g.fillRoundedRectangle((float)x, cy - 4, (float)w, 8, 4);
        Path p; p.startNewSubPath((float)x, cy); p.lineTo(pos, cy); glow(g, p, 4);
        g.setGradientFill({ Colour(0xffffe0a0), pos, cy - 9, amber.darker(0.3f), pos, cy + 9, false }); g.fillEllipse(pos - 9, cy - 9, 18, 18);
    }
    void drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool) override {
        auto r = b.getLocalBounds().toFloat().reduced(2);
        const bool on = b.getToggleState();
        if (on) { Path p; p.addRoundedRectangle(r, 6); glow(g, p, 1.5f); }
        g.setGradientFill({ on ? hot : Colour(0xff35302a), 0, r.getY(), on ? amber.darker(0.35f) : Colour(0xff100f0d), 0, r.getBottom(), false });
        g.fillRoundedRectangle(r, 6);
        g.setColour(over ? amber : edge); g.drawRoundedRectangle(r, 6, 1.2f);
    }
    void drawButtonText(Graphics& g, TextButton& b, bool, bool) override {
        label(g, b.getButtonText(), 0, 0, b.getWidth(), b.getHeight(), jmin(17.0f, b.getHeight() * 0.55f), b.getToggleState() ? Colours::black : text);
    }
};
}
