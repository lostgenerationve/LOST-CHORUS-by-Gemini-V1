#include "PluginEditor.h"

void PedalLookAndFeelV2::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (8.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Marcas de escala radiales blancas/crema (15 marcas estilo EHX)
    const int numTicks = 15;
    g.setColour (juce::Colour (0xffe5e5e5));
    for (int i = 0; i < numTicks; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        float rIn  = radius + 5.0f;
        float rOut = radius + 14.0f;
        g.drawLine (centre.x + std::sin (a) * rIn,  centre.y - std::cos (a) * rIn,
                    centre.x + std::sin (a) * rOut, centre.y - std::cos (a) * rOut, 2.2f);
    }

    // Sombra proyectada por la perilla
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - radius + 3.0f, centre.y - radius + 5.0f, radius * 2.0f, radius * 2.0f);

    // Borde de agarre estriado exterior (Cuerpo de la perilla)
    g.setColour (juce::Colour (0xff111111));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    // Ribetes/estrías (simulación 3D de bordes estriados)
    g.setColour (juce::Colour (0xff252525));
    for (int i = 0; i < 32; ++i)
    {
        float a = (static_cast<float>(i) / 32.0f) * juce::MathConstants<float>::twoPi;
        g.drawLine (centre.x + std::sin (a) * (radius - 4.0f), centre.y - std::cos (a) * (radius - 4.0f),
                    centre.x + std::sin (a) * radius, centre.y - std::cos (a) * radius, 1.8f);
    }

    // Centro circular con gradiente y relieve
    float innerRadius = radius * 0.85f;
    juce::ColourGradient knobGrad (juce::Colour (0xff323232), centre.x, centre.y - innerRadius,
                                   juce::Colour (0xff141414), centre.x, centre.y + innerRadius, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);

    // Anillo de metal interior
    g.setColour (juce::Colour (0xff444444));
    g.drawEllipse (centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.5f);

    // Indicador de línea blanca clásica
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

    // Perilla RATE
    rateSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    rateSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (rateSlider);
    rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "rate", rateSlider);

    // Toggle para DEPTH (Maneja Shallow vs Deep)
    depthToggle.setAlpha (0.0f);
    addAndMakeVisible (depthToggle);
    depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "depth", depthToggle);

    // Footswitch para Bypass
    bypassButton.setAlpha (0.0f);
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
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
    g.fillEllipse (cx - r + 0.5f, cy - r + 1.0f, r * 2.0f, r * 2.0f); // Sombra del tornillo
    
    juce::ColourGradient screwGrad (juce::Colour (0xff555555), cx, cy - r, juce::Colour (0xff222222), cx, cy + r, false);
    g.setGradientFill (screwGrad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    
    g.setColour (juce::Colour (0xff7a7a7a));
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    
    // Cruz Philips
    g.setColour (juce::Colour (0xff111111));
    g.drawLine (cx - r * 0.55f, cy, cx + r * 0.55f, cy, 1.8f);
    g.drawLine (cx, cy - r * 0.55f, cx, cy + r * 0.55f, 1.8f);
}

void LostChorusAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // 1. Chasis Metálico de Acero Cepillado
    juce::ColourGradient steelGrad (juce::Colour (0xffdad7d0), 0, 0,
                                    juce::Colour (0xffb2aea6), bounds.getWidth(), bounds.getHeight(), false);
    g.setGradientFill (steelGrad);
    g.fillAll();

    // Grano fino de acero cepillado
    g.setColour (juce::Colours::white.withAlpha (0.15f));
    for (int y = 0; y < (int)bounds.getHeight(); y += 2)
        g.drawHorizontalLine (y, 0.0f, bounds.getWidth());

    // 2. Panel Superior Oscuro (Mate profundo)
    auto topPanel = juce::Rectangle<float> (12, 14, bounds.getWidth() - 24, 185);
    g.setColour (juce::Colour (0xff1b1b1b));
    g.fillRoundedRectangle (topPanel, 14.0f);
    g.setColour (juce::Colour (0xff333333));
    g.drawRoundedRectangle (topPanel, 14.0f, 1.5f);

    // Textos superiores
    g.setColour (juce::Colour (0xffe5e5e5));
    g.setFont (juce::Font ("Arial", juce::Font::bold, 15.0f));
    g.drawText ("OUTPUT", 26, 22, 90, 20, juce::Justification::centredLeft);
    g.drawText ("9V", 135, 22, 90, 20, juce::Justification::centred);
    g.drawText ("INPUT", 244, 22, 90, 20, juce::Justification::centredRight);

    // Switch DEPTH (SHALLOW / DEEP)
    bool isDeep = audioProcessor.apvts.getRawParameterValue ("depth")->load() > 0.5f;
    g.setColour (juce::Colour (0xffcccccc));
    g.setFont (juce::Font ("Arial", juce::Font::bold, 10.0f));
    g.drawText ("SHALLOW", 24, 62, 58, 16, juce::Justification::centredRight);
    g.drawText ("DEEP", 24, 104, 58, 16, juce::Justification::centredRight);

    auto swSlot = juce::Rectangle<float> (88, 64, 22, 54);
    g.setColour (juce::Colour (0xff0a0a0a));
    g.fillRoundedRectangle (swSlot, 4.0f);
    g.setColour (juce::Colour (0xff444444));
    g.drawRoundedRectangle (swSlot, 4.0f, 1.2f);

    float thumbY = isDeep ? swSlot.getY() + 28.0f : swSlot.getY() + 3.0f;
    juce::ColourGradient thumbGrad (juce::Colour (0xff3a3a3a), swSlot.getX(), thumbY,
                                    juce::Colour (0xff111111), swSlot.getX(), thumbY + 23.0f, false);
    g.setGradientFill (thumbGrad);
    g.fillRoundedRectangle (swSlot.getX() + 2.0f, thumbY, 18.0f, 23.0f, 3.0f);
    g.setColour (juce::Colour (0xff666666));
    g.drawRoundedRectangle (swSlot.getX() + 2.0f, thumbY, 18.0f, 23.0f, 1.0f);
    g.setColour (juce::Colour (0xff222222));
    for (int ty = 4; ty < 20; ty += 4)
        g.drawHorizontalLine (thumbY + ty, swSlot.getX() + 5.0f, swSlot.getX() + 17.0f);

    g.setColour (juce::Colour (0xffffffff));
    g.setFont (juce::Font ("Arial", juce::Font::bold, 14.0f));
    g.drawText ("DEPTH", 45, 128, 70, 18, juce::Justification::centred);

    // Etiqueta RATE
    g.setFont (juce::Font ("Arial", juce::Font::bold, 15.0f));
    g.drawText ("RATE", 130, 164, 100, 20, juce::Justification::centred);

    // LED STATUS con Glow Realista
    bool isActive = audioProcessor.apvts.getRawParameterValue ("active")->load() > 0.5f;
    float ledX = 285.0f, ledY = 90.0f, ledR = 12.0f;
    if (isActive)
    {
        // Resplandor difuso analógico
        juce::ColourGradient glow (juce::Colour (0xaaff2222), ledX, ledY, juce::Colour (0x00ff2222), ledX + ledR * 2.8f, ledY, true);
        g.setGradientFill (glow);
        g.fillEllipse (ledX - ledR * 2.8f, ledY - ledR * 2.8f, ledR * 5.6f, ledR * 5.6f);
        
        g.setColour (juce::Colour (0xffff3333));
    }
    else
    {
        g.setColour (juce::Colour (0xff3d0505));
    }
    g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
    
    // Bisel metálico del LED
    g.setColour (juce::Colour (0xff888888));
    g.drawEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f, 1.8f);

    g.setColour (juce::Colour (0xffe5e5e5));
    g.setFont (juce::Font ("Arial", juce::Font::bold, 14.0f));
    g.drawText ("STATUS", 250, 128, 70, 18, juce::Justification::centred);

    // Tornillos del panel superior
    drawScrew (g, 72, 42, 5.5f);
    drawScrew (g, 34, 114, 5.5f);
    drawScrew (g, 88, 146, 5.5f);
    drawScrew (g, 326, 114, 5.5f);

    // 3. Panel Central Oscuro Metálico (Placa LØST CHORUS)
    auto midPanel = juce::Rectangle<float> (12, 212, bounds.getWidth() - 24, 245);
    g.setColour (juce::Colour (0xff111111));
    g.fillRoundedRectangle (midPanel, 14.0f);
    g.setColour (juce::Colour (0xff2b2b2b));
    g.drawRoundedRectangle (midPanel, 14.0f, 1.5f);

    // Texto: LØST CHORUS
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Arial Black", juce::Font::bold, 40.0f));
    g.drawText ("LØST", 20, 242, bounds.getWidth() - 40, 44, juce::Justification::centred);
    
    g.setFont (juce::Font ("Arial Black", juce::Font::bold, 42.0f));
    g.drawText ("CHORUS", 20, 286, bounds.getWidth() - 40, 46, juce::Justification::centred);

    // Subtítulo: LA 4600 FULL-CHORUS
    g.setFont (juce::Font ("Arial", juce::Font::bold, 13.0f));
    g.drawText ("LA 4600 FULL-CHORUS", 20, 336, bounds.getWidth() - 40, 18, juce::Justification::centred);

    // Tornillos del panel central
    drawScrew (g, 22, 222, 5.0f);
    drawScrew (g, 338, 222, 5.0f);
    drawScrew (g, 22, 446, 5.0f);
    drawScrew (g, 338, 446, 5.0f);

    // Footswitch Metálico
    float fx = bounds.getWidth() * 0.5f, fy = 398.0f;
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (fx - 27, fy - 25, 54, 54);
    
    g.setColour (juce::Colour (0xffc5c5c5));
    g.fillEllipse (fx - 24, fy - 24, 48, 48);
    
    g.setColour (juce::Colour (0xff828282));
    g.fillEllipse (fx - 17, fy - 17, 34, 34);
    
    g.setColour (juce::Colour (0xffe2e2e2));
    g.fillEllipse (fx - 13, fy - 13, 26, 26);

    // 4. Panel Inferior Oscuro (LOST AUDIO)
    auto botPanel = juce::Rectangle<float> (12, 470, bounds.getWidth() - 24, 76);
    g.setColour (juce::Colour (0xff111111));
    g.fillRoundedRectangle (botPanel, 14.0f);
    g.setColour (juce::Colour (0xff2b2b2b));
    g.drawRoundedRectangle (botPanel, 14.0f, 1.5f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font ("Arial Black", juce::Font::bold, 17.0f));
    g.drawText ("LOST [LA] AUDIO", 20, 488, bounds.getWidth() - 40, 24, juce::Justification::centred);
    
    g.setFont (juce::Font ("Arial", juce::Font::bold, 11.0f));
    g.drawText ("VEN", 20, 514, bounds.getWidth() - 40, 16, juce::Justification::centred);
}

void LostChorusAudioProcessorEditor::resized()
{
    rateSlider.setBounds (120, 48, 120, 115);
    depthToggle.setBounds (80, 64, 34, 54);
    bypassButton.setBounds (150, 368, 60, 60);
}
