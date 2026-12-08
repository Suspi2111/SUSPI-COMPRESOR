#pragma once
#include "PluginProcessor.h"

// Aspecto personalizado: las perillas son "palancas" de dibujo cómico
class SuspiLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class CompressorEditor : public juce::AudioProcessorEditor
{
public:
    explicit CompressorEditor (CompressorProcessor&);
    ~CompressorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    SuspiLookAndFeel lnf;
    juce::OwnedArray<Knob> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompressorEditor)
};
