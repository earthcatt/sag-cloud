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
    const char* category;
    const char* name;

    // Main controls
    float sag;
    float cloud;
    float drift;
    float murk;
    float mix;
    float feedback;
    float outputDb;
    bool halfTime;

    // SAG drawer
    float inputGainDb;
    float sagAttackMs;
    float sagReleaseMs;
    float sagPitchCents;
    float sagChoke;

    // CLOUD drawer
    float cloudSizeMs;
    int   cloudDensity;
    int   cloudInterval; // 0=Unison, 1=Octaves ±12, 2=Fifth +7, 3=Oct + Fifth
    float cloudSpread;
    bool  cloudFreeze;

    // DRIFT drawer
    float wowRateHz;
    float wowDepth;
    float flutterRateHz;
    float flutterDepth;

    // MURK drawer
    float murkCutoffHz;
    float murkResonance;
    float murkDrive;
    float murkGrit;
    float murkLrOffset;
};

class SagCloudAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kNumPresets = 16;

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

    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const sagcloud::LockFreeScopeBuffer& getScopeBuffer() const noexcept { return scopeBuffer; }
    const sagcloud::ScopeTelemetry& getTelemetry() const noexcept { return telemetry; }

    static const std::array<SagCloudPreset, kNumPresets>& getFactoryPresets() noexcept;
    void applyPreset (int index);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static inline float softLimitOutput (float x) noexcept;

    juce::AudioProcessorValueTreeState apvts;

    // Main raw parameter pointers
    std::atomic<float>* sagParam = nullptr;
    std::atomic<float>* cloudParam = nullptr;
    std::atomic<float>* driftParam = nullptr;
    std::atomic<float>* murkParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* halfTimeParam = nullptr;

    // SAG drawer raw parameter pointers
    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* sagAttackParam = nullptr;
    std::atomic<float>* sagReleaseParam = nullptr;
    std::atomic<float>* sagPitchParam = nullptr;
    std::atomic<float>* sagChokeParam = nullptr;

    // CLOUD drawer raw parameter pointers
    std::atomic<float>* cloudSizeParam = nullptr;
    std::atomic<float>* cloudDensityParam = nullptr;
    std::atomic<float>* cloudIntervalParam = nullptr;
    std::atomic<float>* cloudSpreadParam = nullptr;
    std::atomic<float>* cloudFreezeParam = nullptr;

    // DRIFT drawer raw parameter pointers
    std::atomic<float>* driftWowRateParam = nullptr;
    std::atomic<float>* driftWowDepthParam = nullptr;
    std::atomic<float>* driftFlutterRateParam = nullptr;
    std::atomic<float>* driftFlutterDepthParam = nullptr;

    // MURK drawer raw parameter pointers
    std::atomic<float>* murkCutoffParam = nullptr;
    std::atomic<float>* murkResonanceParam = nullptr;
    std::atomic<float>* murkDriveParam = nullptr;
    std::atomic<float>* murkGritParam = nullptr;
    std::atomic<float>* murkLrOffsetParam = nullptr;

    // Zipper-free parameter smoothers
    juce::SmoothedValue<float> inputGainSmooth;
    juce::SmoothedValue<float> sagSmooth;
    juce::SmoothedValue<float> sagPitchSmooth;
    juce::SmoothedValue<float> sagChokeSmooth;
    juce::SmoothedValue<float> cloudSmooth;
    juce::SmoothedValue<float> cloudSizeSmooth;
    juce::SmoothedValue<float> cloudSpreadSmooth;
    juce::SmoothedValue<float> driftSmooth;
    juce::SmoothedValue<float> wowRateSmooth;
    juce::SmoothedValue<float> wowDepthSmooth;
    juce::SmoothedValue<float> flutterRateSmooth;
    juce::SmoothedValue<float> flutterDepthSmooth;
    juce::SmoothedValue<float> murkSmooth;
    juce::SmoothedValue<float> murkCutoffSmooth;
    juce::SmoothedValue<float> murkResSmooth;
    juce::SmoothedValue<float> murkDriveSmooth;
    juce::SmoothedValue<float> murkGritSmooth;
    juce::SmoothedValue<float> murkLrOffsetSmooth;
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
