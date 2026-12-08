#include "PluginEditor.h"

//==============================================================================
void SuspiLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                         juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Pista de recorrido
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, r * 0.96f, r * 0.96f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0x40ffffff));
    g.strokePath (track, juce::PathStrokeType (2.0f));

    // Parte que se mueve (tronco y punta), girada según el valor
    const float shaftW = r * 0.36f;
    const float shaftLen = r * 0.60f;
    const float headW = r * 0.46f;
    const float headH = r * 0.42f;

    const juce::Colour skin (0xffffb8a8), skinDark (0xffd9776b), head (0xffff8f93);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

        juce::Rectangle<float> shaft (-shaftW * 0.5f, -shaftLen, shaftW, shaftLen);
        g.setColour (skin);
        g.fillRoundedRectangle (shaft, shaftW * 0.3f);
        g.setColour (skinDark);
        g.drawRoundedRectangle (shaft, shaftW * 0.3f, 1.5f);

        juce::Rectangle<float> tip (-headW * 0.5f, -shaftLen - headH * 0.75f, headW, headH);
        g.setColour (head);
        g.fillEllipse (tip);
        g.setColour (skinDark);
        g.drawEllipse (tip, 1.5f);

        // brillito en la punta
        g.setColour (juce::Colour (0x66ffffff));
        g.fillEllipse (tip.getX() + headW * 0.2f, tip.getY() + headH * 0.15f, headW * 0.18f, headH * 0.25f);
    }

    // Base fija
    const float ballR = r * 0.27f;
    for (int side = -1; side <= 1; side += 2)
    {
        juce::Rectangle<float> ball (centre.x + (float) side * ballR * 0.85f - ballR,
                                     centre.y + ballR * 0.1f - ballR,
                                     ballR * 2.0f, ballR * 2.0f);
        g.setColour (skin);
        g.fillEllipse (ball);
        g.setColour (skinDark);
        g.drawEllipse (ball, 1.5f);
    }
}

//==============================================================================
CompressorEditor::CompressorEditor (CompressorProcessor& p)
    : AudioProcessorEditor (&p)
{
    static const char* ids[]   = { "threshold", "ratio", "attack", "release", "knee", "makeup", "mix" };
    static const char* names[] = { "Threshold", "Ratio", "Attack", "Release", "Knee", "Makeup", "Mix" };

    for (int i = 0; i < 7; ++i)
    {
        auto* k = knobs.add (new Knob());

        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
        k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                       juce::MathConstants<float>::pi * 2.8f, true);
        k->slider.setLookAndFeel (&lnf);
        k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k->slider);

        k->label.setText (names[i], juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setColour (juce::Label::textColourId, juce::Colour (0xffffc7d0));
        k->label.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        addAndMakeVisible (k->label);

        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            p.apvts, ids[i], k->slider);
    }

    setSize (720, 330);
}

CompressorEditor::~CompressorEditor()
{
    for (auto* k : knobs)
        k->slider.setLookAndFeel (nullptr);
}

void CompressorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a1c4d), 0.0f, 0.0f,
                                             juce::Colour (0xff12081c), 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (juce::Colour (0xffff8fa3));
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("SUSPI COMPRESOR", getLocalBounds().removeFromTop (70), juce::Justification::centred);
}

void CompressorEditor::resized()
{
    auto area = getLocalBounds().reduced (16).withTrimmedTop (62);
    const int w = area.getWidth() / knobs.size();

    for (auto* k : knobs)
    {
        auto col = area.removeFromLeft (w);
        k->label.setBounds (col.removeFromTop (22));
        k->slider.setBounds (col);
    }
}
