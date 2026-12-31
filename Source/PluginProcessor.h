#pragma once
#include <JuceHeader.h>
class LostChorusAudioProcessor final : public juce::AudioProcessor
{
public:
 LostChorusAudioProcessor(); ~LostChorusAudioProcessor() override = default;
 void prepareToPlay(double,int) override; void releaseResources() override;
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
 const juce::String getName() const override{return JucePlugin_Name;}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;}
 bool isMidiEffect() const override{return false;} double getTailLengthSeconds() const override{return 0.05;}
 int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};}
 void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState parameters;
 static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
private:
 juce::AudioBuffer<float> delayBuffer; int writePosition=0; double currentSampleRate=44100.0,lfoPhase=0.0;
 juce::SmoothedValue<float> rateSmooth,depthSmooth,mixSmooth;
 std::atomic<float>* rateParam=nullptr; std::atomic<float>* depthParam=nullptr;
 std::atomic<float>* mixParam=nullptr; std::atomic<float>* bypassParam=nullptr;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LostChorusAudioProcessor)
};
