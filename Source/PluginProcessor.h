#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/Engine.h"
#include "PresetManager.h"

struct Meters {
    std::atomic<float> peak[2] {}, rms[2] {};
    std::atomic<bool> clip { false };
};

class DragonProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    DragonProcessor();
    ~DragonProcessor() override { stopTimer(); }
    void prepareToPlay(double sampleRate, int) override { rate = sampleRate; engine.prepare(sampleRate); }
    void releaseResources() override {}
    void reset() override { engine.prepare(rate); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Dragon To Back"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void toggleCompare();
    void endCompare();
    bool isComparing() const { return comparing.load(); }

    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    Meters input, output;
    std::atomic<bool> mouseBusy { false };
private:
    void timerCallback() override { if (! comparing.load()) presets.track(mouseBusy.load()); }
    dt::Settings read();
    dt::Engine engine;
    double rate = 48000;
    PresetManager::Snapshot modified;
    std::atomic<bool> comparing { false };
    float inSlow = 0, outSlow = 0, refRatio = 1;
};
