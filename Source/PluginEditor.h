#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class PedalLookAndFeelV2 : public juce::LookAndFeel_V4
{
public:
    PedalLookAndFeelV2()
    {
        setColour (juce::Slider::thumbColourId, juce::Colours::white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class LostChorusAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LostChorusAudioProcessorEditor (LostChorusAudioProcessor&);
    ~LostChorusAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew (juce::Graphics& g, float cx, float cy, float r);

    LostChorusAudioProcessor& audioProcessor;
    PedalLookAndFeelV2 pedalLookAndFeel;

    juce::Slider rateSlider;
    juce::ToggleButton depthToggle;
    juce::ToggleButton bypassButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> depthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LostChorusAudioProcessorEditor)
};
