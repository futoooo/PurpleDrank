#include "PluginProcessor.h"
#include "PluginEditor.h"

DrankProcessor::DrankProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    amountParam = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter ("drank"));
}

juce::AudioProcessorValueTreeState::ParameterLayout DrankProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "drank", 1 }, "Drank",
                                                             juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    return layout;
}

bool DrankProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void DrankProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (1, samplesPerBlock);

    oversampling.initProcessing ((size_t) maxBlock);
    oversampling.reset();
    setLatencySamples ((int) std::ceil (oversampling.getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 2 };
    tone.prepare (spec);
    tone.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    tone.reset();

    smoothAmount.reset (sampleRate, 0.03);
    smoothAmount.setCurrentAndTargetValue (amountParam->get());

    aBuf.assign ((size_t) maxBlock, 0.0f);
}

void DrankProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int total = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || total == 0)
        return;

    smoothAmount.setTargetValue (amountParam->get());

    juce::dsp::AudioBlock<float> full (buffer);
    int pos = 0;

    while (pos < total)
    {
        const int n = juce::jmin (maxBlock, total - pos);
        auto block = full.getSubBlock ((size_t) pos, (size_t) n);

        // 1) bemeneti erősítés (0..40 dB), mintánként simítva
        for (int i = 0; i < n; ++i)
        {
            const float a = smoothAmount.getNextValue();
            aBuf[(size_t) i] = a;
            const float drive = juce::Decibels::decibelsToGain (a * 40.0f);
            for (size_t ch = 0; ch < 2; ++ch)
                block.getChannelPointer (ch)[i] *= drive;
        }

        const float aEnd = smoothAmount.getCurrentValue();
        const float h = aEnd * aEnd;                 // puha -> kemény vágás arány
        const float k = 0.2f + 0.8f * aEnd;          // telítés élessége

        // 2) torzítás 4x túlmintavételezéssel
        auto up = oversampling.processSamplesUp (block);
        for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
        {
            auto* d = up.getChannelPointer (ch);
            for (size_t i = 0; i < up.getNumSamples(); ++i)
            {
                const float x = d[i];
                const float soft = std::tanh (x * k) / k;
                const float hard = juce::jlimit (-1.0f, 1.0f, x);
                d[i] = (1.0f - h) * soft + h * hard;
            }
        }
        oversampling.processSamplesDown (block);

        // 3) kimeneti szint kompenzáció
        for (int i = 0; i < n; ++i)
        {
            const float g = juce::Decibels::decibelsToGain (-aBuf[(size_t) i] * 17.0f);
            for (size_t ch = 0; ch < 2; ++ch)
                block.getChannelPointer (ch)[i] *= g;
        }

        // 4) a magas egyre tompább
        const float cutoff = juce::jmin (18000.0f * std::pow (0.4f, aEnd), 0.45f * (float) sr);
        tone.setCutoffFrequency (cutoff);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        tone.process (ctx);

        pos += n;
    }
}

juce::AudioProcessorEditor* DrankProcessor::createEditor()
{
    return new DrankEditor (*this);
}

void DrankProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DrankProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrankProcessor();
}
