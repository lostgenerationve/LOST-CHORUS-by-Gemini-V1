#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
LostChorusAudioProcessor::LostChorusAudioProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),parameters(*this,nullptr,"LOST_CHORUS_STATE",createParameterLayout())
{rateParam=parameters.getRawParameterValue("RATE");depthParam=parameters.getRawParameterValue("DEPTH");mixParam=parameters.getRawParameterValue("MIX");bypassParam=parameters.getRawParameterValue("BYPASS");}
juce::AudioProcessorValueTreeState::ParameterLayout LostChorusAudioProcessor::createParameterLayout()
{using APF=juce::AudioParameterFloat;std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
p.push_back(std::make_unique<APF>("RATE","Rate",juce::NormalisableRange<float>(0.05f,8.0f,0.01f,0.45f),0.8f,"Hz"));
p.push_back(std::make_unique<APF>("DEPTH","Depth",juce::NormalisableRange<float>(0.0f,1.0f,0.001f),0.65f));
p.push_back(std::make_unique<APF>("MIX","Mix",juce::NormalisableRange<float>(0.0f,1.0f,0.001f),0.5f));
p.push_back(std::make_unique<juce::AudioParameterBool>("BYPASS","Bypass",false));return {p.begin(),p.end()};}
void LostChorusAudioProcessor::prepareToPlay(double sr,int)
{currentSampleRate=sr;delayBuffer.setSize(juce::jmax(2,getTotalNumOutputChannels()),juce::jmax(2048,(int)std::ceil(sr*0.06)),false,true,true);delayBuffer.clear();writePosition=0;lfoPhase=0;
rateSmooth.reset(sr,0.025);depthSmooth.reset(sr,0.025);mixSmooth.reset(sr,0.025);rateSmooth.setCurrentAndTargetValue(*rateParam);depthSmooth.setCurrentAndTargetValue(*depthParam);mixSmooth.setCurrentAndTargetValue(*mixParam);}
void LostChorusAudioProcessor::releaseResources(){delayBuffer.setSize(0,0);}
bool LostChorusAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{auto in=l.getMainInputChannelSet();return (in==juce::AudioChannelSet::mono()||in==juce::AudioChannelSet::stereo())&&in==l.getMainOutputChannelSet();}
void LostChorusAudioProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&)
{juce::ScopedNoDenormals noDenormals;const int chs=juce::jmin(b.getNumChannels(),delayBuffer.getNumChannels()),n=b.getNumSamples(),len=delayBuffer.getNumSamples();if(chs==0||len==0)return;
rateSmooth.setTargetValue(*rateParam);depthSmooth.setTargetValue(*depthParam);mixSmooth.setTargetValue(*mixParam);const bool bypass=bypassParam->load()>0.5f;
for(int i=0;i<n;++i){float rate=rateSmooth.getNextValue(),depth=depthSmooth.getNextValue(),mix=mixSmooth.getNextValue();double inc=juce::MathConstants<double>::twoPi*rate/currentSampleRate;
for(int c=0;c<chs;++c){float dry=b.getSample(c,i);delayBuffer.setSample(c,writePosition,dry);double phase=lfoPhase+(c==1?0.65:0.0);float delayMs=12.0f+5.5f*depth*(float)std::sin(phase);
float ds=juce::jlimit(2.0f,(float)len-2.0f,delayMs*0.001f*(float)currentSampleRate);float rp=(float)writePosition-ds;while(rp<0)rp+=(float)len;
int a=(int)rp,bb=(a+1)%len;float f=rp-a;float wet=delayBuffer.getSample(c,a)*(1-f)+delayBuffer.getSample(c,bb)*f;if(!bypass)b.setSample(c,i,dry*(1-mix)+wet*mix);}
writePosition=(writePosition+1)%len;lfoPhase+=inc;if(lfoPhase>=juce::MathConstants<double>::twoPi)lfoPhase-=juce::MathConstants<double>::twoPi;}}
juce::AudioProcessorEditor* LostChorusAudioProcessor::createEditor(){return new LostChorusAudioProcessorEditor(*this);}
void LostChorusAudioProcessor::getStateInformation(juce::MemoryBlock& d){auto s=parameters.copyState();std::unique_ptr<juce::XmlElement>x(s.createXml());copyXmlToBinary(*x,d);}
void LostChorusAudioProcessor::setStateInformation(const void* d,int sz){std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,sz));if(x&&x->hasTagName(parameters.state.getType()))parameters.replaceState(juce::ValueTree::fromXml(*x));}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new LostChorusAudioProcessor();}
