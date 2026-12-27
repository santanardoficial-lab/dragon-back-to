#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

inline juce::String U(const char* s) { return juce::String(juce::CharPointer_UTF8(s)); }

// Presets de fábrica (30) y de usuario, referencia A/B e historial de deshacer.
class PresetManager {
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& s);
    using Snapshot = std::vector<float>;
    juce::StringArray names() const;
    bool isFactory(const juce::String& name) const;
    void load(const juce::String& name);
    void step(int delta);
    bool save();
    bool saveAs(const juce::String& name);
    bool importFile(const juce::File& f);
    bool remove();
    void revert() { apply(saved); }
    void markSaved() { saved = capture(); }
    void undo();
    void track(bool busy);                       // guarda un paso de deshacer al soltar el control
    Snapshot capture() const;
    void apply(const Snapshot& s);
    juce::String current { "Dragon To Back Default" };
private:
    void set(const juce::String& id, float value);
    void applyOverrides(const juce::String& text);
    juce::File folder() const;
    juce::AudioProcessorValueTreeState& state;
    juce::StringArray ids;
    Snapshot saved, last;
    std::vector<Snapshot> history;
};
