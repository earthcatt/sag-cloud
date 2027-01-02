#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/CloudGranular.h"
#include "DSP/DriftModulator.h"
#include "DSP/FeedbackDelay.h"
#include "DSP/LockFreeScopeBuffer.h"
#include "DSP/MurkProcessor.h"
#include "DSP/PrintThroughPreEcho.h"
#include "DSP/SagEngine.h"
#include "DSP/VarispeedBuffer.h"

#include <array>

struct VoltageBloomPreset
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
    bool  halfTime;

    // SAG drawer
    float inputGainDb;
    float sagAttackMs;
    float sagReleaseMs;
    float sagPitchCents;
    float sagChoke;
    float sagMix;

    // CLOUD drawer
    float cloudSizeMs;
    int   cloudDensity;
    int   cloudInterval; // 0=Unison, 1=Octaves ±12, 2=Fifth +7, 3=Oct + Fifth
    float cloudSpread;
    bool  cloudFreeze;
    float cloudScatter;
    float cloudSmear;
    float cloudSkip;
    float cloudMix;

    // DRIFT drawer
    float wowRateHz;
    float wowDepth;
    float flutterRateHz;
    float flutterDepth;
    float driftPhaseDeg;
    float driftMix;

    // MURK drawer
    float murkCutoffHz;
    float murkResonance;
    float murkDrive;
    float murkGrit;
    float murkLrOffset;
    float murkMix;

    // HALF-TIME & SCRATCH drawer
    int   halfTimeRatio; // 0=0.5x, 1=0.75x, 2=0.25x
    float halfTimeWindowMs;
    bool  halfTimeReverse;
    float glideTimeMs;
    float halfTimeMix;
    int   scratchPattern; // 0=Rewind Dip, 1=Baby Scratch, 2=Drag Stop
    float scratchRate;
    float scratchDepthMs;
    float scratchMix;

    // FEEDBACK drawer
    float fbDelayMs;
    float fbHpfHz;
    float fbLpfHz;
    float fbMix;
};

class VoltageBloomAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int kNumPresets = 16;

    VoltageBloomAudioProcessor();
    ~VoltageBloomAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VOLTAGE BLOOM"; }
    bool acceptsMidi() const override { return true; }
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
    juce::UndoManager& getUndoManager() noexcept { return undoManager; }
    const voltagebloom::LockFreeScopeBuffer& getScopeBuffer() const noexcept { return scopeBuffer; }
    const voltagebloom::ScopeTelemetry& getTelemetry() const noexcept { return telemetry; }

    void setLockMix (bool shouldLock) noexcept { lockMix.store (shouldLock, std::memory_order_relaxed); }
    void setLockOut (bool shouldLock) noexcept { lockOut.store (shouldLock, std::memory_order_relaxed); }
    bool isMixLocked() const noexcept { return lockMix.load (std::memory_order_relaxed); }
    bool isOutLocked() const noexcept { return lockOut.load (std::memory_order_relaxed); }

    static const std::array<VoltageBloomPreset, kNumPresets>& getFactoryPresets() noexcept;
    void applyPreset (int index);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static inline float softLimitOutput (float x, bool& engaged) noexcept;

    juce::UndoManager undoManager;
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
    std::atomic<float>* sagMixParam = nullptr;
    std::atomic<float>* sagPowerModeParam = nullptr;
    std::atomic<float>* sagSplitHzParam = nullptr;
    std::atomic<float>* sagCrossStarveParam = nullptr;

    // CLOUD drawer raw parameter pointers
    std::atomic<float>* cloudSizeParam = nullptr;
    std::atomic<float>* cloudDensityParam = nullptr;
    std::atomic<float>* cloudIntervalParam = nullptr;
    std::atomic<float>* cloudSpreadParam = nullptr;
    std::atomic<float>* cloudFreezeParam = nullptr;
    std::atomic<float>* cloudScatterParam = nullptr;
    std::atomic<float>* cloudSmearParam = nullptr;
    std::atomic<float>* cloudSkipParam = nullptr;
    std::atomic<float>* cloudMixParam = nullptr;
    std::atomic<float>* cloudEngineModeParam = nullptr;
    std::atomic<float>* cloudBitDepthParam = nullptr;
    std::atomic<float>* cloudMidiLockParam = nullptr;

    // DRIFT drawer raw parameter pointers
    std::atomic<float>* driftWowRateParam = nullptr;
    std::atomic<float>* driftWowDepthParam = nullptr;
    std::atomic<float>* driftFlutterRateParam = nullptr;
    std::atomic<float>* driftFlutterDepthParam = nullptr;
    std::atomic<float>* driftPhaseParam = nullptr;
    std::atomic<float>* driftMixParam = nullptr;
    std::atomic<float>* driftDimModeParam = nullptr;

    // MURK drawer raw parameter pointers
    std::atomic<float>* murkCutoffParam = nullptr;
    std::atomic<float>* murkResonanceParam = nullptr;
    std::atomic<float>* murkDriveParam = nullptr;
    std::atomic<float>* murkGritParam = nullptr;
    std::atomic<float>* murkLrOffsetParam = nullptr;
    std::atomic<float>* murkMixParam = nullptr;
    std::atomic<float>* murkTapeBiasParam = nullptr;
    std::atomic<float>* murkTapeWearParam = nullptr;
    std::atomic<float>* murkFilterSlopeParam = nullptr;

    // HALF-TIME & SCRATCH raw parameter pointers
    std::atomic<float>* halfTimeRatioParam = nullptr;
    std::atomic<float>* halfTimeWindowParam = nullptr;
    std::atomic<float>* halfTimeReverseParam = nullptr;
    std::atomic<float>* glideTimeParam = nullptr;
    std::atomic<float>* halfTimeMixParam = nullptr;
    std::atomic<float>* reelBrakeParam = nullptr;
    std::atomic<float>* reelMassParam = nullptr;

    std::atomic<float>* scratchTriggerParam = nullptr;
    std::atomic<float>* scratchPositionParam = nullptr;
    std::atomic<float>* scratchPatternParam = nullptr;
    std::atomic<float>* scratchSyncParam = nullptr;
    std::atomic<float>* scratchRateParam = nullptr;
    std::atomic<float>* scratchDepthParam = nullptr;
    std::atomic<float>* scratchMixParam = nullptr;

    // Tempo / BPM raw parameter pointers
    std::atomic<float>* manualBpmParam = nullptr;
    std::atomic<float>* hostBpmSyncParam = nullptr;

    // FEEDBACK drawer raw parameter pointers
    std::atomic<float>* fbDelayParam = nullptr;
    std::atomic<float>* fbHpfParam = nullptr;
    std::atomic<float>* fbLpfParam = nullptr;
    std::atomic<float>* fbMixParam = nullptr;
    std::atomic<float>* fbPingPongParam = nullptr;
    std::atomic<float>* latencyModeParam = nullptr;
    std::atomic<float>* preEchoBleedParam = nullptr;
    std::atomic<float>* preEchoTimeParam = nullptr;

    // Zipper-free parameter smoothers
    juce::SmoothedValue<float> inputGainSmooth;
    juce::SmoothedValue<float> sagSmooth, sagPitchSmooth, sagChokeSmooth, sagMixSmooth, sagSplitSmooth, sagStarveSmooth;
    juce::SmoothedValue<float> cloudSmooth, cloudSizeSmooth, cloudSpreadSmooth;
    juce::SmoothedValue<float> cloudScatterSmooth, cloudSmearSmooth, cloudSkipSmooth, cloudMixSmooth;
    juce::SmoothedValue<float> driftSmooth, wowRateSmooth, wowDepthSmooth, flutterRateSmooth, flutterDepthSmooth;
    juce::SmoothedValue<float> driftPhaseSmooth, driftMixSmooth;
    juce::SmoothedValue<float> murkSmooth, murkCutoffSmooth, murkResSmooth, murkDriveSmooth, murkGritSmooth;
    juce::SmoothedValue<float> murkLrOffsetSmooth, murkMixSmooth, murkBiasSmooth, murkWearSmooth;
    juce::SmoothedValue<float> halfTimeWindowSmooth, glideTimeSmooth, halfTimeMixSmooth, reelMassSmooth;
    juce::SmoothedValue<float> scratchPosSmooth, scratchRateSmooth, scratchDepthSmooth, scratchMixSmooth;
    juce::SmoothedValue<float> bpmSmooth;
    juce::SmoothedValue<float> fbDelaySmooth, fbHpfSmooth, fbLpfSmooth, fbMixSmooth;
    juce::SmoothedValue<float> preEchoBleedSmooth, preEchoTimeSmooth;
    juce::SmoothedValue<float> mixSmooth, feedbackSmooth, outputGainSmooth;

    // DSP Signal Chain
    voltagebloom::PrintThroughPreEcho printThrough;
    voltagebloom::SagEngine sagEngine;
    voltagebloom::VarispeedBuffer varispeedBuffer;
    voltagebloom::FeedbackDelay feedbackDelay;
    voltagebloom::CloudGranular cloudGranular;
    voltagebloom::DriftModulator driftModulator;
    voltagebloom::MurkProcessor murkProcessor;

    // Lock-free UI communication & preset lock state
    voltagebloom::LockFreeScopeBuffer scopeBuffer;
    voltagebloom::ScopeTelemetry telemetry;
    std::atomic<bool> lockMix { false };
    std::atomic<bool> lockOut { false };
    int reportedLatencySamples = 0;

    int currentPresetIndex = 1; // Default to Dying 4-Track

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoltageBloomAudioProcessor)
};
