#include "PluginEditor.h"

void PedalLookAndFeelV2::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Marcas de escala radiales estilo EHX
    const int numTicks = 15;
    g.setColour (juce::Colour (0xffe5e5e5));
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float rIn  = radius + 5.0f;
        const float rOut = radius + 14.0f;
        g.drawLine (centre.x + std::sin (a) * rIn,  centre.y - std::cos (a) * rIn,
                    centre.x + std::sin (a) * rOut, centre.y - std::cos (a) * rOut, 2.2f);
    }

    // Sombra proyectada por la perilla
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 3.0f, centre.y - radius + 5.0f, radius * 2.0f, radius * 2.0f);

    // Cuerpo exterior de la perilla
    g.setColour (juce::Colour (0xff111111));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Estrías laterales
    g.setColour (juce::Colour (0xff252525));
    for (int i = 0; i < 32; ++i)
    {
        const float a = (static_cast<float> (i) / 32.0f) * juce::MathConstants<float>::twoPi;
        g.drawLine (centre.x + std::sin (a) * (radius - 4.0f), centre.y - std::cos (a) * (radius - 4.0f),
                    centre.x + std::sin (a) * radius, centre.y - std::cos (a) * radius, 1.8f);
    }

    // Centro circular con relieve
    const float innerRadius = radius * 0.85f;
    juce::ColourGradient knobGrad (juce::Colour (0xff323232), centre.x, centre.y - innerRadius,
                                   juce::Colour (0xff141414), centre.x, centre.y + innerRadius, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);

    g.setColour (juce::Colour (0xff444444));
    g.drawEllipse (centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.5f);

    // Indicador blanco
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.0f, -radius + 4.0f, 4.0f, radius * 0.65f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (juce::Colour (0xffffffff));
    g.fillPath (pointer);
}

LostChorusAudioProcessorEditor::LostChorusAudioProcessorEditor (LostChorusAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (360, 560);
    setLookAndFeel (&pedalLookAndFeel);

    rateSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    rateSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (rateSlider);
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, "rate", rateSlider);

    depthToggle.setAlpha (0.0f);
    addAndMakeVisible (depthToggle);
    depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, "depth", depthToggle);

    bypassButton.setAlpha (0.0f);
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, "active", bypassButton);

    startTimerHz (25);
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
    g.setColour (juce::Colour (0xff151515));
    g.fillEllipse (cx - r + 0.5f, cy - r + 1.0f, r * 2.0f, r * 2.0f);

    juce::ColourGradient screwGrad (juce::Colour (0xff555555), cx, cy - r,
                                    juce::Colour (0xff222222), cx, cy + r, false);
    g.setGradientFill (screwGrad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xff7a7a7a));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

    g.setColour (juce::Colour (0xff111111));
    g.drawLine (cx - r * 0.55f, cy, cx + r * 0.55f, cy, 1.8f);
    g.drawLine (cx, cy - r * 0.55f, cx, cy + r * 0.55f, 1.8f);
}

void LostChorusAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const int widthInt  = getWidth();
    const int heightInt = getHeight();

    // 1. Chasis metálico cepillado
    juce::ColourGradient steelGrad (juce::Colour (0xffdad7d0), 0.0f, 0.0f,
                                    juce::Colour (0xffb2aea6), bounds.getWidth(), bounds.getHeight(), false);
    g.setGradientFill (steelGrad);
    g.fillAll();

    g.setColour (juce::Colours::white.withAlpha (0.15f));
    for (int y = 0; y < heightInt; y += 2)
        g.drawHorizontalLine (y, 0.0f, bounds.getWidth());

    // 2. Panel superior oscuro
    const auto topPanel = juce::Rectangle<float> (12.0f, 14.0f, bounds.getWidth() - 24.0f, 185.0f);
    g.setColour (juce::Colour (0xff1b1b1b));
    g.fillRoundedRectangle (topPanel, 14.0f);
    g.setColour (juce::Colour (0xff333333));
    g.drawRoundedRectangle (topPanel, 14.0f, 1.5f);

    // Etiquetas superiores
    g.setColour (juce::Colour (0xffe5e5e5));
    g.setFont (juce::Font ("Arial", 15.0f, juce::Font::bold));
    g.drawText ("OUTPUT", 26, 22, 90, 20, juce::Justification::centredLeft);
    g.drawText ("9V", 135, 22, 90, 20, juce::Justification::centred);
    g.drawText ("INPUT", 244, 22, 90, 20, juce::Justification::centredRight);

    // Switch DEPTH (SHALLOW / DEEP)
    const bool isDeep = audioProcessor.apvts.getRawParameterValue ("depth")->load() > 0.5f;
    g.setColour (juce::Colour (0xffcccccc));
    g.setFont (juce::Font ("Arial", 10.0f, juce::Font::bold));
    g.drawText ("SHALLOW", 24, 62, 58, 16, juce::Justification::centredRight);
    g.drawText ("DEEP", 24, 104, 58, 16, juce::Justification::centredRight);

    const auto swSlot = juce::Rectangle<float> (88.0f, 64.0f, 22.0f, 54.0f);
    g.setColour (juce::Colour (0xff0a0a0a));
    g.fillRoundedRectangle (swSlot, 4.0f);
    g.setColour (juce::Colour (0xff444444));
    g.drawRoundedRectangle (swSlot, 4.0f, 1.2f);

    const float thumbY = isDeep ? swSlot.getY() + 28.0f : swSlot.getY() + 3.0f;
    const auto thumbRect = juce::Rectangle<float> (swSlot.getX() + 2.0f, thumbY, 18.0f, 23.0f);
    juce::ColourGradient thumbGrad (juce::Colour (0xff3a3a3a), thumbRect.getX(), thumbRect.getY(),
                                    juce::Colour (0xff111111), thumbRect.getX(), thumbRect.getBottom(), false);
    g.setGradientFill (thumbGrad);
    g.fillRoundedRectangle (thumbRect, 3.0f);
    g.setColour (juce::Colour (0xff666666));
    g.drawRoundedRectangle (thumbRect, 3.0f, 1.0f);

    g.setColour (juce::Colour (0xff222222));
    for (int ty = 4; ty < 20; ty += 4)
        g.drawHorizontalLine (juce::roundToInt (thumbY) + ty, swSlot.getX() + 5.0f, swSlot.getX() + 17.0f);

    g.setColour (juce::Colour (0xffffffff));
    g.setFont (juce::Font ("Arial", 14.0f, juce::Font::bold));
    g.drawText ("DEPTH", 45, 128, 70, 18, juce::Justification::centred);

    // Etiqueta RATE
    g.setFont (juce::Font ("Arial", 15.0f, juce::Font::bold));
    g.drawText ("RATE", 130, 164, 100, 20, juce::Justification::centred);

    // LED STATUS
    const bool isActive = audioProcessor.apvts.getRawParameterValue ("active")->load() > 0.5f;
    const float ledX = 285.0f, ledY = 90.0f, ledR = 12.0f;
    if (isActive)
    {
        juce::ColourGradient glow (juce::Colour (0xaaff2222), ledX, ledY,
                                   juce::Colour (0x00ff2222), ledX + ledR * 2.8f, ledY, true);
        g.setGradientFill (glow);
        g.fillEllipse (ledX - ledR * 2.8f, ledY - ledR * 2.8f, ledR * 5.6f, ledR * 5.6f);
        g.setColour (juce::Colour (0xffff3333));
    }
    else
    {
        g.setColour (juce::Colour (0xff3d0505));
    }
    g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
    g.setColour (juce::Colour (0xff888888));
    g.drawEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f, 1.8f);

    g.setColour (juce::Colour (0xffe5e5e5));
    g.setFont (juce::Font ("Arial", 14.0f, juce::Font::bold));
    g.drawText ("STATUS", 250, 128, 70, 18, juce::Justification::centred);

    // Tornillos panel superior
    drawScrew (g, 72.0f, 42.0f, 5.5f);
    drawScrew (g, 34.0f, 114.0f, 5.5f);
    drawScrew (g, 88.0f, 146.0f, 5.5f);
    drawScrew (g, 326.0f, 114.0f, 5.5f);

    // 3. Panel central oscuro
    const auto midPanel = juce::Rectangle<float> (12.0f, 212.0f, bounds.getWidth() - 24.0f, 245.0f);
    g.setColour (juce::Colour (0xff111111));
    g.fillRoundedRectangle (midPanel, 14.0f);
    g.setColour (juce::Colour (0xff2b2b2b));
    g.drawRoundedRectangle (midPanel, 14.0f, 1.5f);

    const int textWidth = widthInt - 40;
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Arial Black", 40.0f, juce::Font::bold));
    g.drawText ("LOST", 20, 242, textWidth, 44, juce::Justification::centred);

    g.setFont (juce::Font ("Arial Black", 42.0f, juce::Font::bold));
    g.drawText ("CHORUS", 20, 286, textWidth, 46, juce::Justification::centred);

    g.setFont (juce::Font ("Arial", 13.0f, juce::Font::bold));
    g.drawText ("LA 4600 FULL-CHORUS", 20, 336, textWidth, 18, juce::Justification::centred);

    drawScrew (g, 22.0f, 222.0f, 5.0f);
    drawScrew (g, 338.0f, 222.0f, 5.0f);
    drawScrew (g, 22.0f, 446.0f, 5.0f);
    drawScrew (g, 338.0f, 446.0f, 5.0f);

    // Footswitch
    const float fx = bounds.getWidth() * 0.5f;
    const float fy = 398.0f;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (fx - 27.0f, fy - 25.0f, 54.0f, 54.0f);

    g.setColour (juce::Colour (0xffc5c5c5));
    g.fillEllipse (fx - 24.0f, fy - 24.0f, 48.0f, 48.0f);

    g.setColour (juce::Colour (0xff828282));
    g.fillEllipse (fx - 17.0f, fy - 17.0f, 34.0f, 34.0f);

    g.setColour (juce::Colour (0xffe2e2e2));
    g.fillEllipse (fx - 13.0f, fy - 13.0f, 26.0f, 26.0f);

    // 4. Panel inferior
    const auto botPanel = juce::Rectangle<float> (12.0f, 470.0f, bounds.getWidth() - 24.0f, 76.0f);
    g.setColour (juce::Colour (0xff111111));
    g.fillRoundedRectangle (botPanel, 14.0f);
    g.setColour (juce::Colour (0xff2b2b2b));
    g.drawRoundedRectangle (botPanel, 14.0f, 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Arial Black", 17.0f, juce::Font::bold));
    g.drawText ("LOST [LA] AUDIO", 20, 488, textWidth, 24, juce::Justification::centred);

    g.setFont (juce::Font ("Arial", 11.0f, juce::Font::bold));
    g.drawText ("VEN", 20, 514, textWidth, 16, juce::Justification::centred);
}

void LostChorusAudioProcessorEditor::resized()
{
    rateSlider.setBounds (120, 48, 120, 115);
    depthToggle.setBounds (80, 64, 34, 54);
    bypassButton.setBounds (150, 368, 60, 60);
}
