#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
constexpr const char* kParamSag      = "sag";
constexpr const char* kParamCloud    = "cloud";
constexpr const char* kParamDrift    = "drift";
constexpr const char* kParamMurk     = "murk";
constexpr const char* kParamMix      = "mix";
constexpr const char* kParamFeedback = "feedback";
constexpr const char* kParamOutput   = "output";
constexpr const char* kParamHalfTime = "halftime";
} // namespace

const std::array<SagCloudPreset, SagCloudAudioProcessor::kNumPresets>& SagCloudAudioProcessor::getFactoryPresets() noexcept
{
    static const std::array<SagCloudPreset, kNumPresets> presets = {{
        // Name               SAG    CLD    DRF    MRK    MIX    FBK    OUT    HALF
        { "Init",            0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0.00f,  0.0f, false },
        { "Dying 4-Track",   0.68f, 0.22f, 0.58f, 0.62f, 0.85f, 0.24f,  0.5f, false },
        { "Vegyn Cloud",     0.35f, 0.72f, 0.45f, 0.48f, 0.80f, 0.46f,  0.0f, false },
        { "Bedroom Guitar",  0.42f, 0.34f, 0.38f, 0.52f, 0.68f, 0.18f,  0.5f, false },
        { "Heavy Sag",       0.92f, 0.28f, 0.76f, 0.74f, 0.90f, 0.32f,  1.0f, true  },
        { "Submerged Hall",  0.48f, 0.88f, 0.52f, 0.86f, 0.88f, 0.64f,  0.5f, false }
    }};
    return presets;
}

SagCloudAudioProcessor::SagCloudAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    sagParam      = apvts.getRawParameterValue (kParamSag);
    cloudParam    = apvts.getRawParameterValue (kParamCloud);
    driftParam    = apvts.getRawParameterValue (kParamDrift);
    murkParam     = apvts.getRawParameterValue (kParamMurk);
    mixParam      = apvts.getRawParameterValue (kParamMix);
    feedbackParam = apvts.getRawParameterValue (kParamFeedback);
    outputParam   = apvts.getRawParameterValue (kParamOutput);
    halfTimeParam = apvts.getRawParameterValue (kParamHalfTime);

    applyPreset (1); // Start on Dying 4-Track
}

juce::AudioProcessorValueTreeState::ParameterLayout SagCloudAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });

    auto dbAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) {
            return (v >= 0.0f ? "+" : "") + juce::String (v, 1) + " dB";
        });

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSag, 1 }, "Sag", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.68f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloud, 1 }, "Cloud", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.22f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDrift, 1 }, "Drift", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.58f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurk, 1 }, "Murk", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.62f, pctAttrs));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMix, 1 }, "Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamFeedback, 1 }, "Feedback", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.24f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamOutput, 1 }, "Output", juce::NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.5f, dbAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamHalfTime, 1 }, "Half-Time", false));

    return { params.begin(), params.end() };
}

void SagCloudAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    const double sr = std::max (8000.0, sampleRate);

    // Pre-allocate all circular buffers here (zero allocations on audio thread)
    sagEngine.prepare (sr);
    varispeedBuffer.prepare (sr);
    cloudGranular.prepare (sr);
    driftModulator.prepare (sr);
    murkProcessor.prepare (sr);
    scopeBuffer.reset();

    // Smooth all parameter transitions (25 ms ramp eliminates zipper noise)
    constexpr double kSmoothSec = 0.025;
    sagSmooth.reset (sr, kSmoothSec);
    cloudSmooth.reset (sr, kSmoothSec);
    driftSmooth.reset (sr, kSmoothSec);
    murkSmooth.reset (sr, kSmoothSec);
    mixSmooth.reset (sr, kSmoothSec);
    feedbackSmooth.reset (sr, kSmoothSec);
    outputGainSmooth.reset (sr, kSmoothSec);

    sagSmooth.setCurrentAndTargetValue (sagParam->load());
    cloudSmooth.setCurrentAndTargetValue (cloudParam->load());
    driftSmooth.setCurrentAndTargetValue (driftParam->load());
    murkSmooth.setCurrentAndTargetValue (murkParam->load());
    mixSmooth.setCurrentAndTargetValue (mixParam->load());
    feedbackSmooth.setCurrentAndTargetValue (feedbackParam->load());
    outputGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    fbHpCoeff = std::exp (-6.2831853f * 45.0f / static_cast<float> (sr));
    fbStateL = fbStateR = 0.0f;
    fbHpInL = fbHpOutL = 0.0f;
    fbHpInR = fbHpOutR = 0.0f;
}

void SagCloudAudioProcessor::releaseResources()
{
}

bool SagCloudAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    const auto inSet = layouts.getMainInputChannelSet();

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (inSet != outSet)
        return false;

    return true;
}

void SagCloudAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    const int numInputChannels = getTotalNumInputChannels();
    const int numOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numInputChannels; ch < numOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples == 0 || numOutputChannels == 0)
        return;

    // Update target values once per block
    sagSmooth.setTargetValue (sagParam->load (std::memory_order_relaxed));
    cloudSmooth.setTargetValue (cloudParam->load (std::memory_order_relaxed));
    driftSmooth.setTargetValue (driftParam->load (std::memory_order_relaxed));
    murkSmooth.setTargetValue (murkParam->load (std::memory_order_relaxed));
    mixSmooth.setTargetValue (mixParam->load (std::memory_order_relaxed));
    feedbackSmooth.setTargetValue (feedbackParam->load (std::memory_order_relaxed));
    outputGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load (std::memory_order_relaxed)));

    const bool halfTimeEnabled = halfTimeParam->load (std::memory_order_relaxed) > 0.5f;
    const bool isStereo = (numOutputChannels >= 2);

    float* chanL = buffer.getWritePointer (0);
    float* chanR = isStereo ? buffer.getWritePointer (1) : nullptr;

    float blockMaxSag = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float sagVal   = sagSmooth.getNextValue();
        const float cloudVal = cloudSmooth.getNextValue();
        const float driftVal = driftSmooth.getNextValue();
        const float murkVal  = murkSmooth.getNextValue();
        const float mixVal   = mixSmooth.getNextValue();
        const float fbVal    = feedbackSmooth.getNextValue() * 0.68f; // safe max feedback ceiling
        const float outGain  = outputGainSmooth.getNextValue();

        const float dryL = chanL[i];
        const float dryR = isStereo ? chanR[i] : dryL;

        float L = dryL;
        float R = dryR;

        // 1. Shared "Sag" Engine (envelope-driven pitch dip + soft-knee choke)
        sagEngine.processSample (L, R, sagVal);
        blockMaxSag = std::max (blockMaxSag, sagEngine.getCurrentSagIntensity());

        // 2. Varispeed / Half-Time Buffer (0.5x playback with dual-head Hann crossfade)
        varispeedBuffer.processSample (L, R, halfTimeEnabled);

        // Feedback / Resampling return injected before Cloud & Murk stages
        L += fbStateL * fbVal;
        R += fbStateR * fbVal;

        // Advance Drift modulators so both Cloud grains and main tape delay share wobble
        driftModulator.advanceModulators (driftVal);

        // 3. Cloud (Tonal Granular Halo locked to 0, -12, +12, +7 semitones)
        cloudGranular.processSample (L, R, cloudVal,
                                     driftModulator.getGrainPitchRatioL(),
                                     driftModulator.getGrainPitchRatioR());

        // 4. Drift (Slow Random Pitch Wobble on main stereo delay line)
        driftModulator.processDelay (L, R, driftVal);

        // 5. Murk (Warm Tape Saturation + Dark Resonant LPF + Subtle High-Shelf Grit)
        murkProcessor.processSample (L, R, murkVal);

        // Update controlled feedback resampling state (high-pass DC guard + soft tanh ceiling)
        const float hpL = L - fbHpInL + fbHpCoeff * fbHpOutL;
        fbHpInL = L;
        fbHpOutL = hpL;

        const float hpR = R - fbHpInR + fbHpCoeff * fbHpOutR;
        fbHpInR = R;
        fbHpOutR = hpR;

        fbStateL = std::tanh (hpL * 0.85f);
        fbStateR = std::tanh (hpR * 0.85f);

        // Wet / Dry mix + Output gain + soft safety ceiling
        float outL = (dryL * (1.0f - mixVal) + L * mixVal) * outGain;
        float outR = (dryR * (1.0f - mixVal) + R * mixVal) * outGain;

        outL = std::clamp (outL, -2.0f, 2.0f);
        outR = std::clamp (outR, -2.0f, 2.0f);

        chanL[i] = outL;
        if (isStereo)
            chanR[i] = outR;

        // Push stereo-summed output sample into lock-free CRT oscilloscope ring buffer
        scopeBuffer.pushSample (0.5f * (outL + outR));
    }

    // Publish lock-free telemetry for the CRT UI
    telemetry.sagLevel.store (blockMaxSag, std::memory_order_relaxed);
    telemetry.driftX.store (driftModulator.getVisualModX(), std::memory_order_relaxed);
    telemetry.driftY.store (driftModulator.getVisualModY(), std::memory_order_relaxed);

    for (int g = 0; g < sagcloud::ScopeTelemetry::kNumGrains; ++g)
    {
        telemetry.grainPos[static_cast<size_t> (g)].store (cloudGranular.getGrainVisualX (g), std::memory_order_relaxed);
        telemetry.grainAmp[static_cast<size_t> (g)].store (cloudGranular.getGrainVisualAmp (g), std::memory_order_relaxed);
    }
}

void SagCloudAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String SagCloudAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < kNumPresets)
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void SagCloudAudioProcessor::applyPreset (int index)
{
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= kNumPresets)
        return;

    currentPresetIndex = index;
    const auto& p = presets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    setParam (kParamSag,      p.sag);
    setParam (kParamCloud,    p.cloud);
    setParam (kParamDrift,    p.drift);
    setParam (kParamMurk,     p.murk);
    setParam (kParamMix,      p.mix);
    setParam (kParamFeedback, p.feedback);
    setParam (kParamOutput,   p.outputDb);
    setParam (kParamHalfTime, p.halfTime ? 1.0f : 0.0f);
}

void SagCloudAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SagCloudAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPresetIndex = static_cast<int> (tree.getProperty ("presetIndex", 1));
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* SagCloudAudioProcessor::createEditor()
{
    return new SagCloudAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SagCloudAudioProcessor();
}
