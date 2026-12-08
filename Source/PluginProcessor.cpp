#include "PluginProcessor.h"
#include "PluginEditor.h"

CompressorProcessor::CompressorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout CompressorProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "threshold", 1 }, "Threshold",
        NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "ratio", 1 }, "Ratio",
        NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 4.0f,
        AudioParameterFloatAttributes().withLabel (":1")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "attack", 1 }, "Attack",
        NormalisableRange<float> (0.1f, 200.0f, 0.1f, 0.4f), 10.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "release", 1 }, "Release",
        NormalisableRange<float> (10.0f, 1000.0f, 1.0f, 0.4f), 120.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "knee", 1 }, "Knee",
        NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "makeup", 1 }, "Makeup Gain",
        NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "mix", 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return { params.begin(), params.end() };
}

void CompressorProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    envelopeDb = 0.0f;
}

bool CompressorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return in == out;
}

void CompressorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    const float thresholdDb = apvts.getRawParameterValue ("threshold")->load();
    const float ratio       = apvts.getRawParameterValue ("ratio")->load();
    const float attackMs    = apvts.getRawParameterValue ("attack")->load();
    const float releaseMs   = apvts.getRawParameterValue ("release")->load();
    const float kneeDb      = apvts.getRawParameterValue ("knee")->load();
    const float makeupDb    = apvts.getRawParameterValue ("makeup")->load();
    const float mix         = apvts.getRawParameterValue ("mix")->load() * 0.01f;

    const float sr = (float) currentSampleRate;
    const float attackCoeff  = std::exp (-1.0f / (0.001f * attackMs  * sr));
    const float releaseCoeff = std::exp (-1.0f / (0.001f * releaseMs * sr));

    float* const* data = buffer.getArrayOfWritePointers();

    for (int i = 0; i < numSamples; ++i)
    {
        // 1) Detector: pico de todos los canales (enlazado estereo)
        float peak = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            peak = juce::jmax (peak, std::abs (data[ch][i]));

        const float levelDb = juce::Decibels::gainToDecibels (peak, -100.0f);

        // 2) Calculo de ganancia con rodilla suave (soft knee)
        const float over = levelDb - thresholdDb;
        float outDb;

        if (2.0f * over < -kneeDb)
            outDb = levelDb;
        else if (kneeDb > 0.0f && 2.0f * std::abs (over) <= kneeDb)
        {
            const float x = over + kneeDb * 0.5f;
            outDb = levelDb + (1.0f / ratio - 1.0f) * x * x / (2.0f * kneeDb);
        }
        else
            outDb = thresholdDb + over / ratio;

        const float reductionDb = levelDb - outDb; // >= 0

        // 3) Suavizado con attack / release
        const float coeff = reductionDb > envelopeDb ? attackCoeff : releaseCoeff;
        envelopeDb = coeff * envelopeDb + (1.0f - coeff) * reductionDb;

        // 4) Aplicar ganancia + makeup + mezcla dry/wet
        const float gain = juce::Decibels::decibelsToGain (-envelopeDb + makeupDb);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = data[ch][i];
            data[ch][i] = dry * (1.0f - mix) + dry * gain * mix;
        }
    }
}

juce::AudioProcessorEditor* CompressorProcessor::createEditor()
{
    return new CompressorEditor (*this);
}

void CompressorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void CompressorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Punto de entrada que JUCE necesita para crear el plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CompressorProcessor();
}
