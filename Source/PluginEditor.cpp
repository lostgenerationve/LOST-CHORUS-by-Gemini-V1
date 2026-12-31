#include "PluginEditor.h"

void PedalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (10.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Marcas radiales blancas alrededor de la perilla (estilo Small Clone)
    const int numTicks = 13;
    g.setColour (juce::Colours::white);
    for (int i = 0; i < numTicks; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        float rIn  = radius + 4.0f;
        float rOut = radius + 12.0f;
        g.drawLine (centre.x + std::sin (a) * rIn,  centre.y - std::cos (a) * rIn,
                    centre.x + std::sin (a) * rOut, centre.y - std::cos (a) * rOut, 2.2f);
    }

    // Sombra de la perilla
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);

    // Cuerpo de la perilla negra
    juce::ColourGradient knobGrad (juce::Colour (0xff3a3a3a), centre.x, centre.y - radius,
                                   juce::Colour (0xff0e0e0e), centre.x, centre.y + radius, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff555555));
    g.drawEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

    // Indicador blanco
    juce::Path indicator;
    indicator.addRoundedRectangle (-1.8f, -radius + 6.0f, 3.6f, radius * 0.55f, 1.5f);
    indicator.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colours::white);
    g.fillPath (indicator);
}

LostChorusAudioProcessorEditor::LostChorusAudioProcessorEditor (LostChorusAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (320, 520);
    setLookAndFeel (&pedalLookAndFeel);

    // Perilla RATE
    rateSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    rateSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (rateSlider);
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "rate", rateSlider);

    // Switch DEPTH invisible (se dibuja en paint)
    depthToggle.setAlpha (0.0f);
    addAndMakeVisible (depthToggle);
    depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "depth", depthToggle);

    // Footswitch Bypass invisible (se dibuja en paint)
    bypassButton.setAlpha (0.0f);
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "active", bypassButton);

    startTimerHz (20);
}

LostChorusAudioProcessorEditor::~LostChorusAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void LostChorusAudioProcessorEditor::timerCallback()
{
    repaint();
}

void LostChorusAudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colour (0xff2b2b2b));
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    g.setColour (juce::Colour (0xff666666));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawLine (cx - r * 0.55f, cy, cx + r * 0.55f, cy, 1.6f);
    g.drawLine (cx, cy - r * 0.55f, cx, cy + r * 0.55f, 1.6f);
}

void LostChorusAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Chasis metálico plateado
    juce::ColourGradient chassisGrad (juce::Colour (0xffd8d5ce), 0, 0,
                                      juce::Colour (0xffb5b1a8), bounds.getWidth(), bounds.getHeight(), false);
    g.setGradientFill (chassisGrad);
    g.fillAll();

    // Panel superior negro
    auto topPanel = juce::Rectangle<float> (10, 10, bounds.getWidth() - 20, 175);
    g.setColour (juce::Colour (0xff161616));
    g.fillRoundedRectangle (topPanel, 12.0f);

    // Panel central negro + placa morada (estilo Small Clone)
    auto midPanel = juce::Rectangle<float> (10, 200, bounds.getWidth() - 20, 215);
    g.setColour (juce::Colour (0xff161616));
    g.fillRoundedRectangle (midPanel, 12.0f);

    auto purplePlate = midPanel.reduced (8.0f);
    g.setColour (juce::Colour (0xff4b3388)); // Morado clásico Small Clone
    g.fillRoundedRectangle (purplePlate, 8.0f);

    // Panel inferior negro
    auto botPanel = juce::Rectangle<float> (10, 430, bounds.getWidth() - 20, 80);
    g.setColour (juce::Colour (0xff161616));
    g.fillRoundedRectangle (botPanel, 12.0f);

    // Tornillos
    drawScrew (g, 24, 24, 6);
    drawScrew (g, 296, 24, 6);
    drawScrew (g, 24, 170, 6);
    drawScrew (g, 296, 170, 6);
    drawScrew (g, 24, 400, 6);
    drawScrew (g, 296, 400, 6);

    // Textos superiores
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("OUTPUT", 22, 16, 70, 18, juce::Justification::centredLeft);
    g.drawText ("9V", 125, 16, 70, 18, juce::Justification::centred);
    g.drawText ("INPUT", 228, 16, 70, 18, juce::Justification::centredRight);

    // Switch vertical DEPTH
    bool highDepth = audioProcessor.apvts.getRawParameterValue ("depth")->load() > 0.5f;
    auto swRect = juce::Rectangle<float> (48, 66, 24, 52);
    g.setColour (juce::Colour (0xff0a0a0a));
    g.fillRoundedRectangle (swRect, 3.0f);
    g.setColour (juce::Colour (0xff777777));
    g.drawRoundedRectangle (swRect, 3.0f, 1.0f);
    float thumbY = highDepth ? swRect.getY() + 3.0f : swRect.getBottom() - 23.0f;
    g.setColour (juce::Colour (0xff2c2c2c));
    g.fillRoundedRectangle (swRect.getX() + 3.0f, thumbY, 18.0f, 20.0f, 2.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText ("DEPTH", 25, 126, 70, 18, juce::Justification::centred);

    // Etiqueta RATE
    g.setFont (juce::Font (14.0f, juce::Font::bold));
    g.drawText ("RATE", 110, 152, 100, 20, juce::Justification::centred);

    // LED STATUS
    bool isActive = audioProcessor.apvts.getRawParameterValue ("active")->load() > 0.5f;
    float ledX = 258.0f, ledY = 90.0f, ledR = 11.0f;
    if (isActive)
    {
        g.setColour (juce::Colour (0x88ff1e1e));
        g.fillEllipse (ledX - ledR * 1.6f, ledY - ledR * 1.6f, ledR * 3.2f, ledR * 3.2f);
        g.setColour (juce::Colour (0xffff2a2a));
    }
    else
    {
        g.setColour (juce::Colour (0xff4a0d0d));
    }
    g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
    g.setColour (juce::Colour (0xff888888));
    g.drawEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f, 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText ("STATUS", 224, 126, 70, 18, juce::Justification::centred);

    // Logo central LOST CHORUS
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (44.0f, juce::Font::bold));
    g.drawText ("LOST", 20, 224, 280, 44, juce::Justification::centred);
    g.drawText ("CHORUS", 20, 266, 280, 44, juce::Justification::centred);
    g.setFont (juce::Font (13.0f, juce::Font::bold));
    g.drawText ("ANALOG FULL-CHORUS", 20, 314, 280, 18, juce::Justification::centred);

    // Footswitch metálico
    float fx = 160.0f, fy = 370.0f;
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (fx - 26, fy - 24, 52, 52);
    g.setColour (juce::Colour (0xffd0d0d0));
    g.fillEllipse (fx - 24, fy - 24, 48, 48);
    g.setColour (juce::Colour (0xff8a8a8a));
    g.fillEllipse (fx - 17, fy - 17, 34, 34);
    g.setColour (juce::Colour (0xffe8e8e8));
    g.fillEllipse (fx - 13, fy - 13, 26, 26);

    // Branding inferior
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (16.0f, juce::Font::bold));
    g.drawText ("LOST AUDIO", 20, 448, 280, 22, juce::Justification::centred);
    g.setFont (juce::Font (11.0f, juce::Font::plain));
    g.drawText ("WINDOWS VST3", 20, 474, 280, 16, juce::Justification::centred);
}

void LostChorusAudioProcessorEditor::resized()
{
    rateSlider.setBounds (100, 42, 120, 115);
    depthToggle.setBounds (40, 60, 40, 65);
    bypassButton.setBounds (130, 340, 60, 60);
}
