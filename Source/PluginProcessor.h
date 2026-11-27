#pragma once
#include <JuceHeader.h>
#include "Presets.h"

class GrimyDrumsProcessor : public juce::AudioProcessor
{
public:
    GrimyDrumsProcessor();
    ~GrimyDrumsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset.load(); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    void applyPreset (int index);
    void resetToInit();
    float getGainReductionDb() const { return grDb.load(); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentPreset { 0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void setParamsFromValues (const float* values);

    grimy::GrimyEngine engine;
    std::array<std::atomic<float>*, grimy::NumParams> raw {};
    std::atomic<float> grDb { 0.0f };
    bool wasBypassed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrimyDrumsProcessor)
};
