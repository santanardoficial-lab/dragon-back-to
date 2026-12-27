#pragma once
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

struct Knob : juce::Component {
    Knob(juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& text);
    void resized() override;
    juce::Slider slider; juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// Medidor estéreo: barra = RMS, marca = pico, LED = clipping (clic para borrar).
struct MeterView : juce::Component {
    MeterView(Meters& m, const juce::String& n) : meters(m), name(n) {}
    void tick(bool on);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { meters.clip = false; repaint(); }
    Meters& meters; juce::String name; float peak[2] {}, rms[2] {}; bool active = true;
};

// Se dibuja en 1200x1000 y el editor lo escala proporcionalmente.
class Panel : public juce::Component, private juce::Timer {
public:
    explicit Panel(DragonProcessor&);
    void paint(juce::Graphics&) override;
private:
    void timerCallback() override;
    Knob* knob(const char* id, const char* text, juce::Rectangle<int>);
    juce::TextButton* button(const juce::String&, juce::Rectangle<int>, std::function<void()>);
    juce::TextButton* toggle(const char* id, const juce::String&, juce::Rectangle<int>);
    void setParam(const char* id, float value);
    void refreshPresets();
    void askName();
    DragonProcessor& proc;
    MeterView inMeter, outMeter;
    juce::Image dragon, title, tail, meshL, meshR;
    juce::ComboBox presetBox;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::TextButton> buttons;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> attachments;
    juce::TextButton *front {}, *back {}, *compare {}, *dist[3] {}, *rooms[5] {};
    juce::String shownPreset;
};

class DragonEditor : public juce::AudioProcessorEditor {
public:
    explicit DragonEditor(DragonProcessor&);
    ~DragonEditor() override { setLookAndFeel(nullptr); }
    void resized() override;
private:
    DragonLook look;
    Panel panel;
};
