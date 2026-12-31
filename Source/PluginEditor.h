#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class LostChorusLookAndFeel final:public juce::LookAndFeel_V4{public:LostChorusLookAndFeel();void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&)override;};
class LostChorusAudioProcessorEditor final:public juce::AudioProcessorEditor
{public:explicit LostChorusAudioProcessorEditor(LostChorusAudioProcessor&);~LostChorusAudioProcessorEditor()override;void paint(juce::Graphics&)override;void resized()override;
private:LostChorusAudioProcessor& audioProcessor;LostChorusLookAndFeel lookAndFeel;juce::Slider rate,depth,mix;juce::Label rateLabel,depthLabel,mixLabel,subtitle;juce::TextButton bypass{"BYPASS"};
using Attachment=juce::AudioProcessorValueTreeState::SliderAttachment;std::unique_ptr<Attachment> rateAttachment,depthAttachment,mixAttachment;std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>bypassAttachment;
JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LostChorusAudioProcessorEditor)};
