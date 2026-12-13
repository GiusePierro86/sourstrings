#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Effects.h"

class SourstringsProcessor : public juce::AudioProcessor
{
public:
    SourstringsProcessor();
    ~SourstringsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Sourstrings"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::String effectDisplayName (int index);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputLevel { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    sour::Engine engine;
    std::atomic<float>* pEffect = nullptr, *pWeird = nullptr, *pRate = nullptr, *pDepth = nullptr, *pSpace = nullptr,
                      *pFeedback = nullptr, *pDrive = nullptr, *pPitch = nullptr, *pChaos = nullptr, *pTone = nullptr,
                      *pMix = nullptr, *pOutput = nullptr, *pFreeze = nullptr;
    juce::SmoothedValue<float> mixSm, gainSm, toneSm;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SourstringsProcessor)
};
