Slider& Board::knob(const String& id, int x, int y, int w, int h, const String& suffix) {
    auto* s = sliders.add(new Slider(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
    addAndMakeVisible(s); s->setBounds(x, y, w, h); s->setPopupDisplayEnabled(true, true, this); s->setTextValueSuffix(suffix);
    sa.add(new SliderParameterAttachment(*proc.state.getParameter(id), *s));
    return *s;
}
Slider& Board::fader(const String& id, int x, int y, int w, int h) {
    auto& s = knob(id, x, y, w, h); s.setSliderStyle(Slider::LinearHorizontal); return s;
}
TextButton& Board::button(const String& t, int x, int y, int w, int h, const String& id) {
    auto* b = new TextButton(t); buttons.add(b); addAndMakeVisible(b); b->setBounds(x, y, w, h);
    if (id.isNotEmpty()) { b->setClickingTogglesState(true); ba.add(new ButtonParameterAttachment(*proc.state.getParameter(id), *b)); }
    return *b;
}
void Board::combo(const String& id, int x, int y, int w) {
    auto* c = combos.add(new ComboBox()); addAndMakeVisible(c); c->setBounds(x, y, w, 34);
    auto* p = dynamic_cast<AudioParameterChoice*>(proc.state.getParameter(id));
    c->addItemList(p->choices, 1);
    ca.add(new ComboBoxParameterAttachment(*p, *c));
}

Board::Board(Processor& p) : proc(p) {
    setLookAndFeel(&look); setSize(1536, 1024);
    button("Auto Mode", 440, 26, 215, 52).setToggleState(true, dontSendNotification);
    button("Graph Mode", 668, 26, 198, 52).setEnabled(false);
    button("Harmony Player", 878, 26, 232, 52).setEnabled(false);
    presets = &button("Presets  v", 1178, 30, 144, 42); presets->onClick = [this] { presetMenu(); };
    button("i", 1462, 28, 44, 44).onClick = [this] {
        AlertWindow::showAsync(MessageBoxOptions().withTitle("ModeTrack Vocal Processor 0.1").withMessage(String::fromUTF8("Fase 1: Auto Mode, armonías y presets. Edición gráfica y efectos: pendientes.")).withButton("OK").withAssociatedComponent(this), nullptr);
    };
    button("I/O", 30, 112, 34, 30, "enabled");
    combo("input", 142, 160, 116); combo("key", 334, 160, 124); combo("scale", 142, 204, 316);
    learn = &button("Learn", 144, 252, 144, 32);
    learn->setClickingTogglesState(true);
    learn->onClick = [this] {   // al soltar Learn fija la tonalidad escuchada
        if (!learn->getToggleState()) { proc.set("key", (float)proc.autoKey.load()); proc.set("scale", proc.autoMinor.load() ? 1.0f : 0.0f); }
    };
    button("Auto Key", 310, 252, 148, 32, "autokey");
    knob("retune", 82, 328, 104, 96); knob("flex", 312, 328, 104, 96, " %");
    knob("humanize", 92, 474, 82, 60, " %"); knob("formant", 322, 474, 82, 60, " st");
    for (int i = 0; i < 4; ++i) {
        const String h = "h" + String(i + 1); const int y = 150 + i * 79;
        button("Harmony " + String(i + 1), 1066, y + 8, 100, 58, h + "on");
        fader(h + "semi", 1188, y + 30, 100, 20); fader(h + "vol", 1188, y + 53, 100, 12);
        knob(h + "pan", 1297, y + 24, 52, 48); knob(h + "formant", 1381, y + 24, 52, 48, " st");
        button("ON", 1464, y + 20, 42, 38, h + "on");
    }
    fader("hmix", 1140, 496, 280, 24);
    knob("mix", 1424, 728, 64, 58, " %");
    knob("transpose", 1154, 868, 68, 62, " st"); knob("detune", 1284, 868, 68, 62, " ct");
    button("Bypass", 1415, 872, 76, 54, "bypass");
    startTimerHz(30);
}

void Board::timerCallback() {
    std::rotate(sung.begin(), sung.begin() + 1, sung.end()); std::rotate(goal.begin(), goal.begin() + 1, goal.end());
    const float hz = proc.hz.load();
    sung.back() = hz > 0 ? 69 + 12 * std::log2(hz / 440) : 0;
    goal.back() = hz > 0 ? proc.target.load() : 0;
    inLevel = jmax(proc.inPeak.load(), inLevel * 0.85f); outLevel = jmax(proc.outPeak.load(), outLevel * 0.85f);
    repaint(490, 92, 560, 470); repaint(10, 560, 1520, 250);
}

void Board::paint(Graphics& g) {
    using namespace ui;
    g.fillAll(Colour(0xff0a0908));
    panel(g, { 4, 4, 1528, 86 }, 14); panel(g, { 18, 100, 472, 452 }, 14); panel(g, { 1054, 100, 468, 452 }, 14);
    panel(g, { 10, 562, 1372, 246 }, 14); panel(g, { 1392, 572, 134, 236 }, 14);
    panel(g, { 16, 818, 1084, 132 }, 14); panel(g, { 1120, 818, 400, 128 }, 14);
    // logotipo
    Path m; m.startNewSubPath(34, 66); m.lineTo(58, 24); m.lineTo(72, 48); m.lineTo(92, 24); m.lineTo(110, 66);
    g.setColour(amber); g.strokePath(m, PathStrokeType(11));
    label(g, "ModeTrack", 134, 14, 260, 46, 42, text, Justification::left);
    label(g, "V O C A L   P R O C E S S O R", 136, 58, 260, 18, 14, text.withAlpha(0.7f), Justification::left);
    label(g, "Auto-Tune", 98, 110, 200, 34, 23, text, Justification::left);
    label(g, "Input Type", 30, 160, 110, 34, 17, text, Justification::left);
    label(g, "Key", 270, 160, 60, 34); label(g, "Scale", 30, 204, 110, 34, 17, text, Justification::left);
    for (auto r : { Rectangle<float>(20, 300, 232, 150), { 256, 300, 232, 150 }, { 20, 452, 232, 96 }, { 256, 452, 232, 96 } }) panel(g, r);
    label(g, "Retune Speed", 20, 306, 232, 22); label(g, "Flex-Tune", 256, 306, 232, 22);
    label(g, "Humanize", 20, 455, 232, 20); label(g, "Formant", 256, 455, 232, 20);
    label(g, String((int)proc.get("retune")), 20, 424, 232, 22, 21); label(g, String((int)proc.get("flex")), 256, 424, 232, 22, 21);
    label(g, String((int)proc.get("humanize")), 20, 529, 232, 18); label(g, String(proc.get("formant"), 1), 256, 529, 232, 18);
    // medidor central
    const float cx = 768, cy = 318;
    g.setGradientFill({ Colour(0xff2a1a0a), cx, cy, Colour(0xff080706), cx, cy + 220, true });
    g.fillEllipse(cx - 260, cy - 224, 520, 470);
    const float hz = proc.hz.load(), tgt = proc.target.load();
    float dev = 0;
    if (hz > 0 && tgt > 0) dev = jlimit(-50.0f, 50.0f, 100 * (69 + 12 * std::log2(hz / 440) - tgt));
    for (int i = 0; i <= 40; ++i) {
        const float a = -2.3f + 4.6f * i / 40, c = i * 2.5f - 50;
        const bool lit = hz > 0 && ((dev >= 0 && c >= 0 && c <= dev) || (dev < 0 && c <= 0 && c >= dev));
        g.setColour(lit ? hot : Colour(0xff4a433c));
        g.drawLine({ Point<float>(cx, cy).getPointOnCircumference(152, a), Point<float>(cx, cy).getPointOnCircumference(186, a) }, 8);
    }
    Path tri; const float da = -2.3f + 4.6f * (dev + 50) / 100;
    const auto tip = Point<float>(cx, cy).getPointOnCircumference(150, da);
    tri.addTriangle(tip, Point<float>(cx, cy).getPointOnCircumference(192, da - 0.07f), Point<float>(cx, cy).getPointOnCircumference(192, da + 0.07f));
    g.setColour(amber); g.fillPath(tri);
    static const char* names[12] = { "C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B" };
    const bool autoK = proc.get("autokey") > 0.5f || learn->getToggleState();
    const int key = autoK ? proc.autoKey.load() : (int)proc.get("key");
    const int scale = autoK ? (proc.autoMinor.load() ? 1 : 0) : (int)proc.get("scale");
    static const char* scales[4] = { "Major", "Minor", "Harmonic Minor", "Chromatic" };
    label(g, hz > 0 && tgt > 0 ? names[((int)tgt % 12 + 12) % 12] : "-", (int)cx - 100, 220, 200, 120, 130, amber);
    label(g, String(names[key]) + " " + scales[scale], (int)cx - 150, 342, 300, 36, 30, hot);
    label(g, "-50", 520, 310, 60, 30, 22); label(g, "+50", 956, 310, 60, 30, 22);
    Path wave; wave.startNewSubPath(550, 470);
    for (int i = 0; i < 110; ++i) {
        const float v = sung[sung.size() - 110 + (size_t)i];
        wave.lineTo(550 + i * 4.0f, 470 - (v > 0 ? 14 + jlimit(0.0f, 45.0f, outLevel * 60) * (0.6f + 0.4f * std::sin(i * 0.7f)) : 0));
    }
    g.setColour(amber); g.strokePath(wave, PathStrokeType(2.5f));
    // panel de armonías
    label(g, "Harmony Player", 1120, 108, 260, 36, 22, text, Justification::left);
    for (int i = 0; i < 4; ++i) {
        const int y = 150 + i * 79; panel(g, { 1062, (float)y, 452, 76 }, 8);
        const int st = (int)proc.get("h" + String(i + 1) + "semi");
        label(g, (st > 0 ? "+" : "") + String(st), 1194, y + 6, 60, 22, 17, text, Justification::left);
        label(g, "Pan", 1290, y + 4, 66, 18, 15); label(g, "Formant", 1368, y + 4, 78, 18, 15);
    }
    label(g, "Mix", 1080, 492, 50, 30, 17, hot); label(g, String((int)proc.get("hmix")) + "%", 1436, 492, 70, 30);
    // graph mode: visor de tono en vivo (C3-C5)
    label(g, "Graph Mode", 40, 574, 200, 36, 22, text, Justification::left);
    label(g, String::fromUTF8("Visor en vivo (edición pendiente)"), 270, 578, 500, 30, 16, text.withAlpha(0.5f), Justification::left);
    const Rectangle<float> area { 76, 624, 1294, 172 };
    auto yOf = [&](float midi) { return area.getBottom() - (jlimit(48.0f, 72.0f, midi) - 48) / 24 * area.getHeight(); };
    g.setColour(Colour(0xff2a251f));
    for (int i = 0; i <= 24; i += 2) g.fillRect(area.getX(), yOf(48.0f + i), area.getWidth(), 1.0f);
    for (int i = 0; i <= 3; ++i) if (i < 3) label(g, "C" + String(5 - i), 22, (int)yOf(72.0f - i * 12) - 10, 40, 20, 17);
    Path line; bool open = false;
    for (size_t i = 0; i < sung.size(); ++i) {
        const float x = area.getX() + area.getWidth() * i / sung.size();
        if (goal[i] > 0) { g.setColour(amber.withAlpha(0.55f)); g.fillRect(x, yOf(goal[i]) - 5, area.getWidth() / sung.size() + 0.5f, 10.0f); }
        if (sung[i] > 0) { if (open) line.lineTo(x, yOf(sung[i])); else line.startNewSubPath(x, yOf(sung[i])); }
        open = sung[i] > 0;
    }
    g.setColour(hot); g.strokePath(line, PathStrokeType(2.5f));
    // medidores
    label(g, "In", 1402, 580, 50, 24); label(g, "Out", 1466, 580, 50, 24);
    for (int ch = 0; ch < 2; ++ch) {
        const float lv = jlimit(0.0f, 1.0f, (Decibels::gainToDecibels(ch ? outLevel : inLevel) + 48) / 48);
        for (int s = 0; s < 18; ++s) {
            g.setColour(s / 18.0f < lv ? (s > 13 ? amber : Colour(0xff8fd134)) : Colour(0xff201c18));
            g.fillRect(1415 + ch * 64, 694 - s * 5, 24, 4);
        }
    }
    label(g, "Mix", 1392, 708, 134, 18, 15); label(g, String((int)proc.get("mix")) + "%", 1392, 786, 134, 18, 16);
    // efectos: se muestran atenuados hasta que existan
    label(g, "Effects", 80, 824, 200, 26, 19, text, Justification::left);
    const char* fx[9] = { "Pitch","Throat","Breath","Tube","Reverb","Delay","Chorus","EQ","More" };
    for (int i = 0; i < 9; ++i) {
        const int x = 60 + i * 114; panel(g, { (float)x, 854, 104, 80 }, 8);
        label(g, fx[i], x, 882, 104, 22, 17, text.withAlpha(0.35f)); label(g, "pronto", x, 908, 104, 18, 13, text.withAlpha(0.25f));
    }
    label(g, "Global Controls", 1180, 824, 240, 26, 19, text, Justification::left);
    label(g, "Transpose", 1134, 850, 108, 18, 15); label(g, "Detune", 1264, 850, 108, 18, 15);
    label(g, String((int)proc.get("transpose")), 1134, 926, 108, 18); label(g, String((int)proc.get("detune")), 1264, 926, 108, 18);
    g.setColour(amber); g.strokePath(m, PathStrokeType(8), AffineTransform::scale(0.7f).translated(8, 944));
    label(g, "ModeTrack", 110, 970, 200, 40, 28, text, Justification::left);
    label(g, String::fromUTF8("T U N E   •   E D I T   •   C R E A T E"), 518, 980, 500, 26, 17, amber);
    label(g, "v0.1", 1430, 980, 80, 26, 16, text.withAlpha(0.7f));
}

// ---- presets ----
struct Factory { const char* name; int retune, flex, humanize; float formant; int harmony; };   // harmony: máscara de voces
static const Factory factory[] = {
    { "Natural Vocal", 45, 35, 55, 0, 0 },  { "Modern Pop", 15, 10, 25, 0, 0 },    { "Latin Urban", 8, 5, 15, 0, 0 },
    { "Reggaeton", 4, 0, 10, 0.3f, 0 },     { "Trap Latino", 2, 0, 5, 0, 1 },      { "Drill", 6, 0, 10, -0.8f, 0 },
    { "Detroit", 0, 0, 0, 0.5f, 0 },        { "Hard Auto-Tune", 0, 0, 0, 0, 0 },   { "Soft Auto-Tune", 35, 25, 45, 0, 0 },
    { "Robotic Vocal", 0, 0, 0, -1.5f, 8 }, { "Melodic Trap", 5, 0, 15, 0, 2 },    { "R&B", 30, 30, 60, 0, 4 },
    { "Fast Retune", 3, 5, 5, 0, 0 },       { "Slow Retune", 80, 30, 40, 0, 0 },   { "Studio Vocal", 25, 20, 35, 0, 0 } };

void Board::applyFactory(int i) {   // no toca tonalidad, escala ni tipo de voz
    const auto& f = factory[i];
    proc.set("retune", (float)f.retune); proc.set("flex", (float)f.flex); proc.set("humanize", (float)f.humanize); proc.set("formant", f.formant);
    for (int h = 0; h < 4; ++h) { proc.set("h" + String(h + 1) + "on", (f.harmony >> h) & 1 ? 1.0f : 0.0f); proc.set("h" + String(h + 1) + "vol", 40); }
    current = File(); presets->setButtonText(f.name);
}
void Board::loadFile(const File& f) {
    MemoryBlock d; if (auto x = parseXML(f)) if (x->hasTagName("ModeTrackVocal")) {
        proc.state.replaceState(ValueTree::fromXml(*x)); current = f; presets->setButtonText(f.getFileNameWithoutExtension());
    }
}
void Board::askName(const String& title, std::function<void(String)> done) {
    dialog = std::make_unique<AlertWindow>(title, "Nombre del preset", MessageBoxIconType::NoIcon);
    dialog->addTextEditor("n", current.existsAsFile() ? current.getFileNameWithoutExtension() : "Mi preset");
    dialog->addButton("OK", 1); dialog->addButton("Cancelar", 0);
    addAndMakeVisible(*dialog); dialog->setCentrePosition(768, 480);
    dialog->enterModalState(true, ModalCallbackFunction::create([this, done](int r) {
        const auto n = File::createLegalFileName(dialog->getTextEditorContents("n")).trim();
        dialog->setVisible(false);
        if (r == 1 && n.isNotEmpty()) done(n);
    }), false);
}
void Board::presetMenu() {
    PopupMenu menu, fac;
    for (int i = 0; i < numElementsInArray(factory); ++i) fac.addItem(factory[i].name, [this, i] { applyFactory(i); });
    menu.addSubMenu(String::fromUTF8("Fábrica"), fac);
    PopupMenu user;
    for (auto& f : presetDir().findChildFiles(File::findFiles, false, "*.xml")) user.addItem(f.getFileNameWithoutExtension(), [this, f] { loadFile(f); });
    menu.addSubMenu("Mis presets / favoritos", user);
    menu.addSeparator();
    auto save = [this](File f) { presetDir().createDirectory(); if (auto x = proc.state.copyState().createXml()) if (x->writeTo(f)) { current = f; presets->setButtonText(f.getFileNameWithoutExtension()); } };
    auto target = [this](const String& n) { return presetDir().getNonexistentChildFile(n, ".xml", false); };
    menu.addItem("Guardar como...", [this, save, target] { askName("Guardar preset", [save, target](String n) { save(target(n)); }); });
    const bool own = current.existsAsFile();
    menu.addItem("Guardar cambios", own, false, [this, save] { save(current); });
    menu.addItem("Duplicar", own, false, [this] { current.copyFileTo(presetDir().getNonexistentChildFile(current.getFileNameWithoutExtension() + " copia", ".xml", false)); });
    menu.addItem("Renombrar...", own, false, [this, target] { askName("Renombrar preset", [this, target](String n) { auto f = target(n); if (current.moveFileTo(f)) { current = f; presets->setButtonText(n); } }); });
    menu.addItem("Eliminar", own, false, [this] { current.moveToTrash(); current = File(); presets->setButtonText("Presets  v"); });
    menu.setLookAndFeel(&look);
    menu.showMenuAsync(PopupMenu::Options().withTargetComponent(presets));
}
