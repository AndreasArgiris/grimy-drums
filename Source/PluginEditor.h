#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "GrimyLookAndFeel.h"

// A labelled control bound to one parameter: knob, combo or toggle depending on type
class ParamCell : public juce::Component
{
public:
    ParamCell (GrimyDrumsProcessor& p, int paramIndex, bool big = false);
    void paint (juce::Graphics&) override;
    void resized() override;

    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::ComboBox combo;
    juce::ToggleButton toggle;

private:
    const grimy::ParamDef& def;
    bool isBig;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   sAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   bAtt;
};

class GearButton : public juce::Button
{
public:
    GearButton() : juce::Button ("settings") {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class GrimyContent : public juce::Component, private juce::Timer
{
public:
    explicit GrimyContent (GrimyDrumsProcessor&);
    ~GrimyContent() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

    static constexpr int W = 960, H = 600;

private:
    void timerCallback() override;
    void buildBackground();
    void showTab (int t);
    void presetChosen();
    void refreshPresetText();

    GrimyDrumsProcessor& proc;
    juce::Image background;

    juce::ComboBox presetBox;
    juce::Label descLabel;
    juce::TextEditor notes;
    juce::OwnedArray<juce::TextButton> tabs;
    std::array<juce::OwnedArray<ParamCell>, 4> pages;
    int currentTab = 0;

    std::unique_ptr<ParamCell> swingKnob, glueKnob, mixKnob;
    std::unique_ptr<ParamCell> swingOn, glueOn, bypass;
    GearButton gear;

    juce::Rectangle<int> leftPanel, rightPanel, contentArea;
    int shownPreset = -1;
    float shownGr = -1.0f;
};

class GrimyDrumsEditor : public juce::AudioProcessorEditor
{
public:
    explicit GrimyDrumsEditor (GrimyDrumsProcessor&);
    ~GrimyDrumsEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    grimy::GrimyLookAndFeel lnf;
    GrimyContent content;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrimyDrumsEditor)
};
