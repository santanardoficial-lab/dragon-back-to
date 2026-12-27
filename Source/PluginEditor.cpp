#include "PluginEditor.h"
#include <BinaryData.h>
using R = juce::Rectangle<int>;

Knob::Knob(juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& text) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    label.setColour(juce::Label::textColourId, pal::ink);
    addAndMakeVisible(slider); addAndMakeVisible(label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(s, id, slider);
}
void Knob::resized() {
    auto r = getLocalBounds();
    label.setBounds(r.removeFromBottom(18));
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmin(84, r.getWidth()), r.getHeight() > 200 ? 30 : 20);
    slider.setBounds(r);
}

void MeterView::tick(bool on) {
    active = on;
    for (int c = 0; c < 2; ++c) {
        peak[c] = juce::jmax(meters.peak[c].exchange(0.0f), peak[c] * 0.88f);
        rms[c] = juce::jmax(meters.rms[c].load(), rms[c] * 0.85f);
    }
    repaint();
}
void MeterView::paint(juce::Graphics& g) {
    g.setColour(pal::ink); g.fillRoundedRectangle(getLocalBounds().toFloat(), 8);
    g.setColour(juce::Colours::white); g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(name, 8, 4, 90, 16, juce::Justification::centredLeft);
    g.setColour(meters.clip ? pal::red : juce::Colour(0xff3a1012));
    g.fillEllipse((float) getWidth() - 20, 6, 12, 12);
    const float w = (float) getWidth() - 34;
    auto toX = [w](float v) { return juce::jlimit(0.0f, w, (dt::gainToDb(v) + 60.0f) * w / 60.0f); };
    for (int c = 0; c < 2; ++c) {
        const float y = 26.0f + c * 18;
        g.setColour(juce::Colours::white); g.drawText(c == 0 ? "L" : "R", 8, (int) y - 2, 14, 16, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff33363c)); g.fillRect(24.0f, y, w, 12.0f);
        g.setColour(pal::silver); g.fillRect(24.0f, y, toX(rms[c]), 12.0f);
        g.setColour(pal::red); g.fillRect(24.0f + juce::jmax(0.0f, toX(peak[c]) - 3), y, 3.0f, 12.0f);
    }
    g.setColour(juce::Colours::white);
    g.drawText(juce::String(dt::gainToDb(juce::jmax(peak[0], peak[1])), 1) + " dB", 8, 64, 80, 16, juce::Justification::centredLeft);
    g.drawText(active ? "ACTIVO" : "BYPASS", getWidth() - 80, 64, 72, 16, juce::Justification::centredRight);
}

Knob* Panel::knob(const char* id, const char* text, R r) {
    auto* k = knobs.add(new Knob(proc.apvts, id, U(text)));
    addAndMakeVisible(k); k->setBounds(r);
    return k;
}
juce::TextButton* Panel::button(const juce::String& text, R r, std::function<void()> fn) {
    auto* b = buttons.add(new juce::TextButton(text));
    addAndMakeVisible(b); b->setBounds(r); b->onClick = std::move(fn);
    return b;
}
juce::TextButton* Panel::toggle(const char* id, const juce::String& text, R r) {
    auto* b = button(text, r, nullptr);
    b->setClickingTogglesState(true);
    attachments.add(new juce::AudioProcessorValueTreeState::ButtonAttachment(proc.apvts, id, *b));
    return b;
}
void Panel::setParam(const char* id, float value) {
    auto* p = proc.apvts.getParameter(id);
    p->setValueNotifyingHost(p->convertTo0to1(value));
}

Panel::Panel(DragonProcessor& p) : proc(p), inMeter(p.input, "INPUT"), outMeter(p.output, "OUTPUT") {
    setSize(1200, 1000);
    auto img = [](const char* data, int size) { return juce::ImageCache::getFromMemory(data, size); };
    dragon = img(BinaryData::dragon_png, BinaryData::dragon_pngSize);
    title = img(BinaryData::titulo_png, BinaryData::titulo_pngSize);
    tail = img(BinaryData::cola_png, BinaryData::cola_pngSize);
    meshL = img(BinaryData::malla_izq_png, BinaryData::malla_izq_pngSize);
    meshR = img(BinaryData::malla_der_png, BinaryData::malla_der_pngSize);

    // Barra superior
    toggle("power", "ON", { 12, 10, 60, 40 });
    addAndMakeVisible(presetBox); presetBox.setBounds(80, 12, 290, 36);
    presetBox.onChange = [this] {
        const int i = presetBox.getSelectedItemIndex();
        const auto all = proc.presets.names();
        if (i >= 0 && i < all.size()) { proc.endCompare(); proc.presets.load(all[i]); shownPreset = {}; }
    };
    button("<", { 376, 10, 46, 40 }, [this] { proc.endCompare(); proc.presets.step(-1); });
    button(">", { 426, 10, 46, 40 }, [this] { proc.endCompare(); proc.presets.step(1); });
    button("Guardar", { 480, 10, 100, 40 }, [this] { proc.endCompare(); if (! proc.presets.save()) askName(); });
    button("Guardar como", { 584, 10, 130, 40 }, [this] { proc.endCompare(); askName(); });
    button("Cargar", { 718, 10, 86, 40 }, [this] {
        chooser = std::make_unique<juce::FileChooser>("Cargar preset", juce::File(), "*.dtbpreset");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                if (fc.getResult().existsAsFile()) { proc.endCompare(); proc.presets.importFile(fc.getResult()); refreshPresets(); }
            });
    });
    button("Eliminar", { 808, 10, 86, 40 }, [this] { proc.endCompare(); if (proc.presets.remove()) refreshPresets(); });
    compare = button("Comparar", { 898, 10, 108, 40 }, [this] { proc.toggleCompare(); });
    button("Deshacer", { 1010, 10, 90, 40 }, [this] { proc.endCompare(); proc.presets.undo(); });
    button("Reiniciar", { 1104, 10, 86, 40 }, [this] { proc.endCompare(); proc.presets.load("Dragon To Back Default"); });

    // Zona central
    knob("position", "POSICIÓN 3D", { 450, 292, 300, 312 });
    knob("air", "AIR", { 236, 248, 140, 170 });    knob("body", "BODY", { 824, 248, 140, 170 });
    knob("width", "WIDTH %", { 236, 452, 140, 170 }); knob("depth", "DEPTH %", { 824, 452, 140, 170 });
    front = button(U("◀  FRENTE"), { 64, 262, 150, 80 }, [this] {
        const bool on = ! front->getToggleState(); setParam("back", 0); setParam("front", on ? 1.0f : 0.0f); });
    back = button(U("ATRÁS  ▶"), { 986, 262, 150, 80 }, [this] {
        const bool on = ! back->getToggleState(); setParam("front", 0); setParam("back", on ? 1.0f : 0.0f); });
    const char* dn[3] = { "Cerca", "Medio", "Lejos" };
    for (int i = 0; i < 3; ++i)
        dist[i] = button(dn[i], { 74, 402 + i * 46, 130, 40 }, [this, i] { setParam("distance", (float) i); });
    toggle("monoSafe", "Mono seguro", { 986, 368, 150, 40 });
    knob("outGain", "Salida dB", { 1008, 416, 108, 124 });
    addAndMakeVisible(inMeter); inMeter.setBounds(56, 548, 170, 88);
    addAndMakeVisible(outMeter); outMeter.setBounds(974, 548, 170, 88);
    toggle("posOn", "ON", { 762, 262, 46, 26 }); toggle("airOn", "ON", { 346, 242, 44, 24 });
    toggle("bodyOn", "ON", { 934, 242, 44, 24 }); toggle("widthOn", "ON", { 346, 446, 44, 24 });
    toggle("stereoOn", "ON", { 388, 762, 44, 24 });

    // Posición L/R
    auto* pan = knob("pan", "", { 220, 672, 760, 70 });
    pan->slider.setSliderStyle(juce::Slider::LinearHorizontal);
    button("L", { 160, 672, 52, 48 }, [this] { setParam("pan", -100); });
    button("R", { 988, 672, 52, 48 }, [this] { setParam("pan", 100); });
    button("C", { 1048, 672, 52, 48 }, [this] { setParam("pan", 0); });

    // Stereo Depth
    knob("presence", "Presencia", { 58, 838, 118, 140 });
    knob("separation", "Separación", { 182, 838, 118, 140 });
    knob("sat", "Densidad", { 306, 838, 118, 140 });

    // Ambiente
    toggle("ambOn", "Activar", { 456, 790, 90, 34 });
    const char* rn[5] = { "Room", "Studio", "Hall", "Plate", "Ambient" };
    for (int i = 0; i < 5; ++i)
        rooms[i] = button(rn[i], { 560 + i * 117, 790, 111, 34 }, [this, i] { setParam("roomType", (float) i); });
    struct K { const char* id; const char* text; };
    const K amb[6] = { {"level","Nivel"}, {"size","Tamaño"}, {"time","Tiempo s"}, {"diffusion","Difusión"}, {"ambWidth","Anchura"}, {"preDelay","Pre Delay"} };
    for (int i = 0; i < 6; ++i) knob(amb[i].id, amb[i].text, { 452 + i * 116, 838, 112, 140 });

    refreshPresets();
    timerCallback();
    startTimerHz(30);
}

void Panel::refreshPresets() {
    const auto all = proc.presets.names();
    presetBox.clear(juce::dontSendNotification);
    presetBox.addItemList(all, 1);
    presetBox.setSelectedId(all.indexOf(proc.presets.current) + 1, juce::dontSendNotification);
    shownPreset = proc.presets.current;
}

void Panel::askName() {
    auto* w = new juce::AlertWindow("Guardar como", "Nombre del preset", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("n", proc.presets.isFactory(proc.presets.current) ? "Mi preset" : proc.presets.current);
    w->addButton("Guardar", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<Panel> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w](int ok) {
        if (ok == 1 && safe != nullptr) { safe->proc.presets.saveAs(w->getTextEditorContents("n")); safe->refreshPresets(); }
    }), true);
}

void Panel::timerCallback() {
    auto v = [this](const char* id) { return (int) proc.apvts.getRawParameterValue(id)->load(); };
    proc.mouseBusy = juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown();
    if (shownPreset != proc.presets.current) refreshPresets();
    compare->setToggleState(proc.isComparing(), juce::dontSendNotification);
    compare->setButtonText(proc.isComparing() ? "Oyendo A" : "Comparar");
    front->setToggleState(v("front") == 1, juce::dontSendNotification);
    back->setToggleState(v("back") == 1, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) dist[i]->setToggleState(v("distance") == i, juce::dontSendNotification);
    for (int i = 0; i < 5; ++i) rooms[i]->setToggleState(v("roomType") == i, juce::dontSendNotification);
    const bool on = v("power") == 1;
    inMeter.tick(on); outMeter.tick(on);
}

// Cuerpo de dragón plateado enroscado alrededor de la perilla, con la cabeza del arte original.
static void drawCoil(juce::Graphics& g, juce::Point<float> c, const juce::Image& head) {
    const int n = 90;
    for (int i = n; i >= 0; --i) {
        const float t = (float) i / (float) n;                 // 0 = cuello, 1 = cola
        const float ang = -0.85f + t * 5.9f, size = 34.0f * (1 - t) + 6.0f;
        const auto p = c.getPointOnCircumference(186.0f, ang);
        auto scale = juce::Rectangle<float>(size, size).withCentre(p);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white, scale.getTopLeft(), pal::steel, scale.getBottomRight(), false));
        g.fillEllipse(scale);
        g.setColour(pal::ink.withAlpha(0.35f)); g.drawEllipse(scale, 1.0f);
        if (i % 6 == 0) {                                      // cresta roja
            juce::Path spike;
            spike.addTriangle(c.getPointOnCircumference(186.0f + size * 0.45f, ang - 0.05f),
                              c.getPointOnCircumference(186.0f + size * 0.85f, ang + 0.02f),
                              c.getPointOnCircumference(186.0f + size * 0.45f, ang + 0.07f));
            g.setColour(pal::red); g.fillPath(spike);
        }
    }
    g.drawImageWithin(head, (int) c.x - 224, (int) c.y - 190, 120, 88, juce::RectanglePlacement::centred);
}

void Panel::paint(juce::Graphics& g) {
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, 600, 200, juce::Colour(0xffd4d7dc), 600, 1000, true));
    g.fillAll();
    g.drawImage(meshL, R(0, 200, 44, 440).toFloat());
    g.drawImage(meshR, R(1156, 200, 44, 440).toFloat());
    g.drawImageWithin(dragon, 40, 58, 300, 185, juce::RectanglePlacement::centred);
    g.drawImageWithin(title, 340, 58, 580, 172, juce::RectanglePlacement::centred);
    g.drawImageWithin(tail, 960, 62, 190, 180, juce::RectanglePlacement::centred);
    drawCoil(g, { 600.0f, 434.0f }, dragon);
    g.setColour(pal::ink); g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
    g.drawText(U("3D STEREO POSITION & DEPTH   |   DRAGON AUDIO – BY DANTE"), 340, 210, 580, 18, juce::Justification::centred);
    g.drawText("DISTANCIA", 74, 380, 130, 20, juce::Justification::centred);
    g.drawText(U("POSICIÓN"), 500, 656, 200, 20, juce::Justification::centred);
    auto box = [&g](R r, const char* name) {
        g.setColour(juce::Colours::white.withAlpha(0.75f)); g.fillRoundedRectangle(r.toFloat(), 12);
        g.setColour(pal::steel); g.drawRoundedRectangle(r.toFloat(), 12, 1.5f);
        g.setColour(pal::red); g.fillRect(r.getX() + 16, r.getY(), r.getWidth() - 32, 3);
        g.setColour(pal::ink); g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
        g.drawText(name, r.getX(), r.getY() + 10, r.getWidth(), 22, juce::Justification::centred);
    };
    box({ 40, 752, 400, 236 }, "STEREO DEPTH"); box({ 448, 752, 712, 236 }, "AMBIENTE");
}

DragonEditor::DragonEditor(DragonProcessor& p) : AudioProcessorEditor(p), panel(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(panel);
    panel.sendLookAndFeelChange();
    setResizable(true, true);
    setResizeLimits(720, 600, 1800, 1500);
    getConstrainer()->setFixedAspectRatio(1.2);
    setSize(1080, 900);
}
void DragonEditor::resized() { panel.setTransform(juce::AffineTransform::scale((float) getWidth() / 1200.0f)); }
