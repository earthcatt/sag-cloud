#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/CloudGranular.h"
#include "DSP/DriftModulator.h"
#include "DSP/LockFreeScopeBuffer.h"
#include "DSP/MurkProcessor.h"
#include "DSP/SagEngine.h"
#include "DSP/VarispeedBuffer.h"

#include <array>

struct SagCloudPreset
{
    const char* name;
    float sag;
    float cloud;
    float drift;
    float murk;
    float mix;
    float feedback;
    float outputDb;
    bool halfTime;
};

class SagCloudAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kNumPresets = 6;

    SagCloudAudioProcessor();
    ~SagCloudAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SAG // CLOUD"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return kNumPresets; }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const sagcloud::LockFreeScopeBuffer& getScopeBuffer() const noexcept { return scopeBuffer; }
    const sagcloud::ScopeTelemetry& getTelemetry() const noexcept { return telemetry; }

    static const std::array<SagCloudPreset, kNumPresets>& getFactoryPresets() noexcept;
    void applyPreset (int index);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Raw parameter pointers (safe atomic reads on audio thread)
    std::atomic<float>* sagParam = nullptr;
    std::atomic<float>* cloudParam = nullptr;
    std::atomic<float>* driftParam = nullptr;
    std::atomic<float>* murkParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* halfTimeParam = nullptr;

    // Zipper-free parameter smoothers
    juce::SmoothedValue<float> sagSmooth;
    juce::SmoothedValue<float> cloudSmooth;
    juce::SmoothedValue<float> driftSmooth;
    juce::SmoothedValue<float> murkSmooth;
    juce::SmoothedValue<float> mixSmooth;
    juce::SmoothedValue<float> feedbackSmooth;
    juce::SmoothedValue<float> outputGainSmooth;

    // DSP Signal Chain (in exact processing order)
    sagcloud::SagEngine sagEngine;
    sagcloud::VarispeedBuffer varispeedBuffer;
    sagcloud::CloudGranular cloudGranular;
    sagcloud::DriftModulator driftModulator;
    sagcloud::MurkProcessor murkProcessor;

    // Feedback resampling state & gentle high-pass DC guard
    float fbStateL = 0.0f;
    float fbStateR = 0.0f;
    float fbHpInL = 0.0f, fbHpOutL = 0.0f;
    float fbHpInR = 0.0f, fbHpOutR = 0.0f;
    float fbHpCoeff = 0.995f;

    // Lock-free UI communication
    sagcloud::LockFreeScopeBuffer scopeBuffer;
    sagcloud::ScopeTelemetry telemetry;

    int currentPresetIndex = 1; // Default to Dying 4-Track

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessor)
};
