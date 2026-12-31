#include "PluginProcessor.h"
#include "PluginEditor.h"

LostChorusAudioProcessor::LostChorusAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

LostChorusAudioProcessor::~LostChorusAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout LostChorusAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Perilla RATE (0.1 Hz a 4.5 Hz, curva logarítmica para control fino en velocidades lentas)
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("rate", 1), "Rate",
        juce::NormalisableRange<float>(0.1f, 4.5f, 0.01f, 0.45f), 0.75f));

    // Switch DEPTH (false = Low/Subtle, true = High/Deep)
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("depth", 1), "Depth", false));

    // Footswitch Bypass (true = Efecto encendido, false = Bypass)
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("active", 1), "Active", true));

    return { params.begin(), params.end() };
}

void LostChorusAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) getTotalNumOutputChannels() };

    delayLine.prepare (spec);
    delayLine.reset();

    wetLowPass.prepare (spec);
    wetLowPass.setType (juce::dsp::FirstOrderTPTFilterType::lowpass);
    wetLowPass.setCutoffFrequency (4200.0f); // Carácter cálido analógico tipo MN3007

    lfoPhase = 0.0f;
}

void LostChorusAudioProcessor::releaseResources() {}

bool LostChorusAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void LostChorusAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const bool isActive = apvts.getRawParameterValue ("active")->load() > 0.5f;
    if (! isActive)
        return;

    const float rateHz = apvts.getRawParameterValue ("rate")->load();
    const bool highDepth = apvts.getRawParameterValue ("depth")->load() > 0.5f;

    // Parámetros calibrados al carácter del EHX Small Clone
    const float baseDelayMs = highDepth ? 4.2f : 2.8f;
    const float modDepthMs  = highDepth ? 2.6f : 1.1f;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();
    const float phaseInc  = rateHz / static_cast<float>(currentSampleRate);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        // LFO suave senoidal
        const float lfo = std::sin (lfoPhase * juce::MathConstants<float>::twoPi);
        lfoPhase += phaseInc;
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;

        const float currentDelayMs = baseDelayMs + (lfo * modDepthMs);
        const float delaySamples = currentDelayMs * 0.001f * static_cast<float>(currentSampleRate);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            const float dry = data[sample];

            delayLine.pushSample (ch, dry);
            // Pequeño desfase de fase en estéreo para abrir la imagen en FL Studio
            const float chDelay = (ch == 1) ? delaySamples * 1.08f : delaySamples;
            float wet = delayLine.popSample (ch, chDelay, true);
            wet = wetLowPass.processSample (ch, wet);

            // Mezcla clásica 50/50
            data[sample] = 0.6f * dry + 0.55f * wet;
        }
    }
}

juce::AudioProcessorEditor* LostChorusAudioProcessor::createEditor()
{
    return new LostChorusAudioProcessorEditor (*this);
}

void LostChorusAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void LostChorusAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LostChorusAudioProcessor();
}
