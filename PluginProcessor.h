#pragma once
#include <JuceHeader.h>
#include "DspModules.h"
#include <atomic>

class MK86AudioProcessor : public juce::AudioProcessor
{
public:
    MK86AudioProcessor();
    ~MK86AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MK86 Vocal Chain"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 4; }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram(int index) override { loadStylePreset(index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void loadStylePreset(int index);
    void startAutoMix();

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> inputLevelDb { -60.0f };
    std::atomic<float> outputLevelDb { -60.0f };
    std::atomic<float> compGrDb { 0.0f };

    // 0 = Idle, 1 = Analyzing, 2 = Done
    std::atomic<int> autoMixState { 0 };
    std::atomic<float> autoMixProgress { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateToneEq(int mode);

    double currentSampleRate = 44100.0;
    int currentPresetIndex = 0;
    int lastToneMode = -1;

    // DSP modules
    mk86::NoiseGate gate;
    mk86::StereoBiquad hpf1, hpf2;
    mk86::StereoBiquad eqLowMid, eqPresence, eqAir;
    mk86::VocalCompressor compressor;
    mk86::DeEsser deEsser;
    mk86::StereoBiquad dcBlocker;
    mk86::HyperOTT hyperOtt;
    mk86::StereoBiquad drivePreBp;
    mk86::StereoWidener widener;
    mk86::DuckingDelay delay;

    juce::Reverb reverb;
    mk86::StereoBiquad revHp, revLp;
    float revDuckEnv = 0.0f, revDuckAtk = 0.99f, revDuckRel = 0.999f;
    juce::AudioBuffer<float> reverbBuffer;

    // Bitcrusher state
    float crushHoldL = 0.0f, crushHoldR = 0.0f;
    float crushCounter = 0.0f;

    // Auto-Mix analyzer state
    int autoMixSamplesLeft = 0;
    int autoMixTotalSamples = 1;
    double autoMixSumSq = 0.0;
    double autoMixNoiseFloor = 1.0;
    int autoMixCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MK86AudioProcessor)
};
