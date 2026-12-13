#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::String SourstringsProcessor::effectDisplayName (int index)
{
    return juce::String (index + 1).paddedLeft ('0', 3) + "  " + sour::effectBaseName (index);
}

juce::AudioProcessorValueTreeState::ParameterLayout SourstringsProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray names;
    for (int i = 0; i < sour::kNumEffects; ++i)
        names.add (effectDisplayName (i));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "effect", 1 }, "Effect", names, 0));

    auto pct = [] (const String& id, const String& name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100)) + "%"; }));
    };
    layout.add (pct ("weird", "Weird", 0.5f));
    layout.add (pct ("rate", "Rate", 0.5f));
    layout.add (pct ("depth", "Depth", 0.5f));
    layout.add (pct ("space", "Space", 0.5f));
    layout.add (pct ("feedback", "Feedback", 0.5f));
    layout.add (pct ("drive", "Drive", 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "pitch", 1 }, "Pitch", NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v)) + " st"; })));
    layout.add (pct ("chaos", "Chaos", 0.0f));
    layout.add (pct ("tone", "Tone", 0.85f));
    layout.add (pct ("mix", "Mix", 0.5f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output", NormalisableRange<float> (-24.0f, 12.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, "Freeze", false));
    return layout;
}

SourstringsProcessor::SourstringsProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SOURSTRINGS", createLayout())
{
    pEffect   = apvts.getRawParameterValue ("effect");
    pWeird    = apvts.getRawParameterValue ("weird");
    pRate     = apvts.getRawParameterValue ("rate");
    pDepth    = apvts.getRawParameterValue ("depth");
    pSpace    = apvts.getRawParameterValue ("space");
    pFeedback = apvts.getRawParameterValue ("feedback");
    pDrive    = apvts.getRawParameterValue ("drive");
    pPitch    = apvts.getRawParameterValue ("pitch");
    pChaos    = apvts.getRawParameterValue ("chaos");
    pTone     = apvts.getRawParameterValue ("tone");
    pMix      = apvts.getRawParameterValue ("mix");
    pOutput   = apvts.getRawParameterValue ("output");
    pFreeze   = apvts.getRawParameterValue ("freeze");
}

bool SourstringsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void SourstringsProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    mixSm.reset (sampleRate, 0.03); mixSm.setCurrentAndTargetValue (pMix->load());
    gainSm.reset (sampleRate, 0.03); gainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    toneSm.reset (sampleRate, 0.05); toneSm.setCurrentAndTargetValue (pTone->load());
}

void SourstringsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (n == 0 || numOut == 0) return;

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, n); // mono guitar in -> both sides

    sour::Knobs k;
    k.weird = pWeird->load(); k.rate = pRate->load(); k.depth = pDepth->load(); k.space = pSpace->load();
    k.feedback = pFeedback->load(); k.drive = pDrive->load(); k.pitch = pPitch->load(); k.chaos = pChaos->load();
    const int idx = juce::jlimit (0, sour::kNumEffects - 1, (int) pEffect->load());
    engine.setTarget (sour::applyKnobs (sour::makeRecipe (idx), k), idx, pFreeze->load() > 0.5f);

    mixSm.setTargetValue (pMix->load());
    gainSm.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    toneSm.setTargetValue (pTone->load());

    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    float monoR[64];

    float peak = 0;
    for (int start = 0; start < n; start += 64)
    {
        const int len = std::min (64, n - start);
        const float mix = mixSm.skip (len), gain = gainSm.skip (len), tone = toneSm.skip (len);
        float* r = R ? R + start : monoR;
        if (! R) std::copy (L + start, L + start + len, monoR);
        engine.process (L + start, r, len, mix, gain, tone);
        if (! R) for (int i = 0; i < len; ++i) L[start + i] = 0.5f * (L[start + i] + monoR[i]);
        for (int i = 0; i < len; ++i) peak = std::max (peak, std::abs (L[start + i]));
    }
    outputLevel.store (std::max (peak, outputLevel.load() * 0.85f));
}

void SourstringsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SourstringsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SourstringsProcessor::createEditor() { return new SourstringsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SourstringsProcessor(); }
