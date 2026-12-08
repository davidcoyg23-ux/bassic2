#pragma once
#include <array>
#include <juce_audio_utils/juce_audio_utils.h>
#include "BassEngine.h"

class BassicsProcessor : public juce::AudioProcessor
{
public:
    BassicsProcessor();
    ~BassicsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Bassics"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi (const juce::MidiMessage&, const BassParams&);

    static constexpr int numVoices = 6;
    std::array<BassVoice, numVoices> voices;
    uint32_t voiceCounter = 0;
    int currentProgram = 0;
    juce::SmoothedValue<float> volumeSmooth;

    std::atomic<float> *pTone, *pDecay, *pPick, *pSlap, *pSub, *pMute, *pDrive, *pVolume;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassicsProcessor)
};
