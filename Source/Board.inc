Knob& Board::knob(const String& id, int x, int y, int w, int h) {
    auto* k = knobs.add(new Knob());
    addAndMakeVisible(k); k->setComponentID(id); k->setBounds(x, y, w, h); k->setTextBoxStyle(Slider::TextBoxBelow, false, w, 20);
    sa.add(new SliderParameterAttachment(*proc.state.getParameter(id), *k));
    k->updateText();
    return *k;
}
Button& Board::add(Button* b, int x, int y, int w, int h, const String& id) {
    buttons.add(b); addAndMakeVisible(b); b->setBounds(x, y, w, h);
    if (id.isNotEmpty()) { b->setClickingTogglesState(true); ba.add(new ButtonParameterAttachment(*proc.state.getParameter(id), *b)); }
    return *b;
}
void Board::combo(const String& id, int x, int y, int w) {
    auto* c = combos.add(new ComboBox()); addAndMakeVisible(c); c->setBounds(x, y, w, 34);
    auto* p = dynamic_cast<AudioParameterChoice*>(proc.state.getParameter(id));
    c->addItemList(p->choices, 1);
    ca.add(new ComboBoxParameterAttachment(*p, *c));
}
void Board::openModule(int index) {
    moduleSa.clear(); moduleBa.reset(); moduleKnobs.clear(); moduleLabels.clear();
    openIndex = index; modulePanel.setVisible(index >= 0);
    if (index < 0) return;
    const auto& m = modules[index];
    moduleTitle.setText(String(m.name) == "More" ? "Compresor" : m.name, dontSendNotification);
    moduleBa = std::make_unique<ButtonParameterAttachment>(*proc.state.getParameter(m.on), moduleOn);
    for (int i = 0; i < 5 && m.knobs[i] != nullptr; ++i) {
        auto* p = proc.state.getParameter(m.knobs[i]);
        auto* k = moduleKnobs.add(new Knob()); modulePanel.addAndMakeVisible(k); k->setComponentID(m.knobs[i]);
        k->setBounds(260 + i * 190, 56, 130, 140); k->setTextBoxStyle(Slider::TextBoxBelow, false, 130, 24);
        moduleSa.add(new SliderParameterAttachment(*p, *k)); k->updateText();
        auto* l = moduleLabels.add(new Label({}, p->getName(40))); modulePanel.addAndMakeVisible(l);
        l->setJustificationType(Justification::centred); l->setBounds(235 + i * 190, 24, 180, 28);
    }
    modulePanel.toFront(false); modulePanel.repaint();
}

struct ModuleBack : Component { void paint(Graphics& g) override { ui::panel(g, getLocalBounds().toFloat().reduced(1), 12); } };

Board::Board(Processor& p) : proc(p) {
    setLookAndFeel(&look); setSize(1536, 1024);
    button("Auto Mode", 440, 26, 215, 52).setToggleState(true, dontSendNotification);
    button("Graph Mode", 668, 26, 198, 52).setEnabled(false);
    button("Harmony Player", 878, 26, 232, 52).setEnabled(false);
    presets = &button("Presets  v", 1166, 28, 172, 46); presets->onClick = [this] { presetMenu(); };
    add(new ui::IconButton(9), 1394, 26, 50, 50).onClick = [this] {
        PopupMenu m; m.setLookAndFeel(&look);
        for (int pct : { 50, 65, 75, 100, 125 }) m.addItem("Tama\xc3\xb1o " + String(pct) + " %", [this, pct] { if (auto* e = getParentComponent()) e->setSize(1536 * pct / 100, 1024 * pct / 100); });
        m.showMenuAsync(PopupMenu::Options());
    };
    button("i", 1458, 26, 50, 50).onClick = [this] {
        AlertWindow::showAsync(MessageBoxOptions().withTitle("ModeTrack Vocal Processor 0.2")
            .withMessage(String::fromUTF8("Perillas: arrastrar o rueda. Shift: ajuste fino. Doble clic o Alt+clic: valor inicial. Clic derecho o clic en el número: escribir el valor."))
            .withButton("OK").withAssociatedComponent(this), nullptr);
    };
    add(new ui::IconButton(11), 28, 104, 46, 46, "enabled");
    combo("input", 142, 160, 116); combo("key", 334, 160, 124); combo("scale", 142, 204, 316);
    learn = &button("Learn", 144, 250, 144, 36);
    learn->setClickingTogglesState(true);
    learn->onClick = [this] {
        if (!learn->getToggleState()) { proc.set("key", (float)proc.autoKey.load()); proc.set("scale", proc.autoMinor.load() ? 1.0f : 0.0f); }
    };
    button("Auto Key", 310, 250, 148, 36, "autokey");
    knob("retune", 80, 326, 112, 120); knob("flex", 310, 326, 112, 120);
    knob("humanize", 94, 473, 84, 74); knob("formant", 330, 473, 84, 74);
    for (int i = 0; i < 4; ++i) {
        const String h = "h" + String(i + 1); const int y = 150 + i * 79;
        button("Harmony " + String(i + 1), 1066, y + 8, 100, 60, h + "on");
        auto& f = knob(h + "semi", 1172, y + 26, 98, 46);
        f.setSliderStyle(Slider::LinearHorizontal); f.setTextBoxStyle(Slider::TextBoxBelow, false, 70, 18);
        knob(h + "vol", 1274, y + 18, 56, 58); knob(h + "pan", 1334, y + 18, 56, 58); knob(h + "formant", 1394, y + 18, 56, 58);
        add(new ui::IconButton(10), 1456, y + 16, 52, 48, h + "on");
    }
    auto& hm = knob("hmix", 1140, 490, 286, 36); hm.setSliderStyle(Slider::LinearHorizontal); hm.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
    knob("ingain", 1398, 672, 58, 62); knob("outgain", 1462, 672, 58, 62);
    knob("mix", 1422, 746, 74, 62);
    knob("transpose", 1148, 866, 80, 78); knob("detune", 1278, 866, 80, 78);
    button("Bypass", 1415, 872, 76, 54, "bypass");
    for (int i = 0; i < 9; ++i) {
        auto& b = add(new ui::IconButton(i, modules[i].name), 60 + i * 114, 852, 106, 86);
        b.onClick = [this, i] { openModule(openIndex == i ? -1 : i); };
    }
    // panel del módulo elegido, sobre la zona del visor
    modulePanel.setBounds(18, 570, 1356, 232); addChildComponent(modulePanel);
    auto* back = new ModuleBack(); modulePanel.addAndMakeVisible(back); back->setBounds(modulePanel.getLocalBounds()); back->setInterceptsMouseClicks(false, false);
    modulePanel.setInterceptsMouseClicks(true, true);
    moduleTitle.setFont(FontOptions(30.0f, Font::bold)); moduleTitle.setColour(Label::textColourId, ui::hot);
    modulePanel.addAndMakeVisible(moduleTitle); moduleTitle.setBounds(30, 50, 210, 44);
    moduleOn.setButtonText("Activado / Off"); moduleOn.setClickingTogglesState(true);
    modulePanel.addAndMakeVisible(moduleOn); moduleOn.setBounds(36, 120, 160, 46);
    modulePanel.addAndMakeVisible(moduleClose); moduleClose.setBounds(1302, 12, 40, 36); moduleClose.onClick = [this] { openModule(-1); };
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
    g.setColour(Colour(0x10ffffff));
    for (int y = 0; y < 1024; y += 3) g.fillRect(0, y, 1536, 1);   // metal cepillado
    panel(g, { 4, 4, 1528, 86 }, 14); panel(g, { 18, 100, 472, 452 }, 14); panel(g, { 1054, 100, 468, 452 }, 14);
    panel(g, { 10, 562, 1372, 246 }, 14); panel(g, { 1392, 572, 134, 236 }, 14);
    panel(g, { 16, 818, 1084, 132 }, 14); panel(g, { 1120, 818, 400, 128 }, 14);
    // logotipo
    Path m; m.startNewSubPath(34, 66); m.lineTo(58, 24); m.lineTo(72, 48); m.lineTo(92, 24); m.lineTo(110, 66);
    glow(g, m, 11);
    label(g, "ModeTrack", 134, 14, 260, 46, 42, text, Justification::left);
    label(g, "V O C A L   P R O C E S S O R", 136, 58, 260, 18, 14, text.withAlpha(0.7f), Justification::left);
    label(g, "Auto-Tune", 98, 110, 200, 34, 23, text, Justification::left);
    label(g, "Input Type", 30, 160, 110, 34, 17, text, Justification::left);
    label(g, "Key", 270, 160, 60, 34); label(g, "Scale", 30, 204, 110, 34, 17, text, Justification::left);
    for (auto r : { Rectangle<float>(20, 300, 232, 150), { 256, 300, 232, 150 }, { 20, 452, 232, 96 }, { 256, 452, 232, 96 } }) panel(g, r);
    label(g, "Retune Speed", 20, 306, 232, 22); label(g, "Flex-Tune", 256, 306, 232, 22);
    label(g, "Humanize", 20, 455, 232, 20); label(g, "Formant", 256, 455, 232, 20);
    for (auto [x0, y0, y1] : { std::tuple{ 70, 424, 330 }, { 300, 424, 330 } }) { label(g, "0", x0 - 10, y0, 30, 20, 13); label(g, "100", x0 + 108, y0, 40, 20, 13); ignoreUnused(y1); }
    for (int x : { 70, 300 }) { label(g, x < 200 ? "0" : "-4", x, 522, 30, 18, 12); label(g, x < 200 ? "100" : "+4", x + 108, 522, 40, 18, 12); }
    for (auto c : { Point<float>(20, 20), { 1516, 20 }, { 20, 958 }, { 1516, 958 } }) {   // tornillos
        g.setGradientFill({ Colour(0xff9a928a), c.x - 8, c.y - 8, Colour(0xff15120f), c.x + 8, c.y + 8, false }); g.fillEllipse(c.x - 8, c.y - 8, 16, 16);
        g.setColour(Colours::black); g.drawLine(c.x - 5, c.y + 4, c.x + 5, c.y - 4, 2.5f);
    }
    Path lights; lights.startNewSubPath(30, 556); lights.lineTo(470, 556); lights.startNewSubPath(1066, 556); lights.lineTo(1510, 556);
    lights.startNewSubPath(40, 956); lights.lineTo(1500, 956); glow(g, lights, 1.5f);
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
    g.setColour(amber); g.fillPath(tri); glow(g, tri, 2.0f);
    Path ring; ring.addCentredArc(cx, cy, 250, 232, 0, -1.9f, 1.9f, true); glow(g, ring, 2.0f);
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
    glow(g, wave, 2.5f);
    // panel de armonías
    label(g, "Harmony Player", 1120, 108, 260, 36, 22, text, Justification::left);
    for (int i = 0; i < 4; ++i) {
        const int y = 150 + i * 79; panel(g, { 1062, (float)y, 452, 76 }, 8);
        label(g, "Semi", 1182, y + 6, 80, 18, 14);
        label(g, "Vol", 1274, y + 3, 56, 16, 13); label(g, "Pan", 1334, y + 3, 56, 16, 13); label(g, "Formant", 1390, y + 3, 64, 16, 13);
    }
    label(g, "Mix", 1080, 492, 50, 30, 17, hot); label(g, String((int)proc.get("hmix")) + "%", 1436, 492, 70, 30, 18);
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
    glow(g, line, 2.5f, hot);
    // medidores
    label(g, "In", 1402, 576, 50, 22); label(g, "Out", 1466, 576, 50, 22);
    for (int ch = 0; ch < 2; ++ch) {
        const float lv = jlimit(0.0f, 1.0f, (Decibels::gainToDecibels(ch ? outLevel : inLevel) + 48) / 48);
        g.setColour(Colour(0xff050404)); g.fillRoundedRectangle(1412.0f + ch * 64, 599, 30, 70, 3);
        for (int k = 0; k < 16; ++k) {
            g.setColour(k / 16.0f < lv ? (k > 11 ? amber : Colour(0xff9be035)) : Colour(0xff221d18));
            g.fillRect(1415 + ch * 64, 664 - k * 4, 24, 3);
        }
    }
    label(g, "Mix", 1392, 732, 134, 16, 14);
    label(g, "Effects", 80, 824, 200, 26, 19, text, Justification::left);
    for (int i = 0; i < 9; ++i)   // punto ámbar = módulo activo
        if (proc.get(modules[i].on) > 0.5f) { g.setColour(hot); g.fillEllipse(60.0f + i * 114 + 50, 940, 7, 7); }
    label(g, "Global Controls", 1180, 824, 240, 26, 19, text, Justification::left);
    label(g, "Transpose", 1134, 850, 108, 18, 15); label(g, "Detune", 1264, 850, 108, 18, 15);
    { Path small(m); small.applyTransform(AffineTransform::scale(0.7f).translated(8, 944)); glow(g, small, 8); }
    label(g, "ModeTrack", 110, 970, 200, 40, 28, text, Justification::left);
    label(g, String::fromUTF8("T U N E   •   E D I T   •   C R E A T E"), 518, 980, 500, 26, 17, amber);
    label(g, "v0.2", 1430, 980, 80, 26, 16, text.withAlpha(0.7f));
}

// ---- presets ----
struct Factory { const char* name; int retune, flex, humanize; float formant; int harmony; const char* fx; };   // harmony: máscara de voces
static const Factory factory[] = {
    { "Natural Vocal", 45, 35, 55, 0, 0, "compon" },        { "Modern Pop", 15, 10, 25, 0, 0, "compon eqon reverbon" },
    { "Latin Urban", 8, 5, 15, 0, 0, "compon delayon" },    { "Reggaeton", 4, 0, 10, 0.3f, 0, "compon eqon delayon" },
    { "Trap Latino", 2, 0, 5, 0, 1, "compon reverbon delayon" }, { "Drill", 6, 0, 10, -0.8f, 0, "compon tubeon" },
    { "Detroit", 0, 0, 0, 0.5f, 0, "compon eqon" },         { "Hard Auto-Tune", 0, 0, 0, 0, 0, "" },
    { "Soft Auto-Tune", 35, 25, 45, 0, 0, "" },             { "Robotic Vocal", 0, 0, 0, -1.5f, 8, "choruson tubeon" },
    { "Melodic Trap", 5, 0, 15, 0, 2, "compon reverbon delayon" }, { "R&B", 30, 30, 60, 0, 4, "compon reverbon" },
    { "Fast Retune", 3, 5, 5, 0, 0, "" },                   { "Slow Retune", 80, 30, 40, 0, 0, "" },
    { "Studio Vocal", 25, 20, 35, 0, 0, "compon eqon reverbon" } };

void Board::applyFactory(int i) {   // parte de los valores iniciales; no toca tonalidad, escala ni tipo de voz
    for (auto* p : proc.getParameters())
        if (auto* id = dynamic_cast<AudioProcessorParameterWithID*>(p))
            if (id->paramID != "key" && id->paramID != "scale" && id->paramID != "input") p->setValueNotifyingHost(p->getDefaultValue());
    const auto& f = factory[i];
    proc.set("retune", (float)f.retune); proc.set("flex", (float)f.flex); proc.set("humanize", (float)f.humanize); proc.set("formant", f.formant);
    for (int h = 0; h < 4; ++h) { proc.set("h" + String(h + 1) + "on", (f.harmony >> h) & 1 ? 1.0f : 0.0f); proc.set("h" + String(h + 1) + "vol", 40); }
    for (auto& id : StringArray::fromTokens(f.fx, " ", "")) if (id.isNotEmpty()) proc.set(id, 1.0f);
    if (String(f.fx).contains("eqon")) { proc.set("low", -1.5f); proc.set("high", 2.5f); }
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
    menu.addSeparator();
    menu.addItem("Importar...", [this] {
        chooser = std::make_unique<FileChooser>("Importar preset", File(), "*.xml");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c) {
            const auto src = c.getResult(); if (!src.existsAsFile()) return;
            if (auto x = parseXML(src); x == nullptr || !x->hasTagName("ModeTrackVocal")) return;
            presetDir().createDirectory();
            const auto dst = presetDir().getNonexistentChildFile(src.getFileNameWithoutExtension(), ".xml", false);
            if (src.copyFileTo(dst)) loadFile(dst);
        });
    });
    menu.addItem("Exportar...", [this] {
        chooser = std::make_unique<FileChooser>("Exportar preset", File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("preset.xml"), "*.xml");
        chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this](const FileChooser& c) {
            const auto dst = c.getResult(); if (dst == File()) return;
            if (auto x = proc.state.copyState().createXml()) x->writeTo(dst.withFileExtension("xml"));
        });
    });
    menu.setLookAndFeel(&look);
    menu.showMenuAsync(PopupMenu::Options().withTargetComponent(presets));
}
