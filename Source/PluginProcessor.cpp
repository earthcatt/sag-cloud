#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
// Main params
constexpr const char* kParamSag      = "sag";
constexpr const char* kParamCloud    = "cloud";
constexpr const char* kParamDrift    = "drift";
constexpr const char* kParamMurk     = "murk";
constexpr const char* kParamMix      = "mix";
constexpr const char* kParamFeedback = "feedback";
constexpr const char* kParamOutput   = "output";
constexpr const char* kParamHalfTime = "halftime";

// SAG drawer params
constexpr const char* kParamInputGain  = "inputGain";
constexpr const char* kParamSagAttack  = "sagAttack";
constexpr const char* kParamSagRelease = "sagRelease";
constexpr const char* kParamSagPitch   = "sagPitch";
constexpr const char* kParamSagChoke   = "sagChoke";

// CLOUD drawer params
constexpr const char* kParamCloudSize     = "cloudSize";
constexpr const char* kParamCloudDensity  = "cloudDensity";
constexpr const char* kParamCloudInterval = "cloudInterval";
constexpr const char* kParamCloudSpread   = "cloudSpread";
constexpr const char* kParamCloudFreeze   = "cloudFreeze";

// DRIFT drawer params
constexpr const char* kParamDriftWowRate     = "driftWowRate";
constexpr const char* kParamDriftWowDepth    = "driftWowDepth";
constexpr const char* kParamDriftFlutterRate = "driftFlutterRate";
constexpr const char* kParamDriftFlutterDepth= "driftFlutterDepth";

// MURK drawer params
constexpr const char* kParamMurkCutoff    = "murkCutoff";
constexpr const char* kParamMurkResonance = "murkResonance";
constexpr const char* kParamMurkDrive     = "murkDrive";
constexpr const char* kParamMurkGrit      = "murkGrit";
constexpr const char* kParamMurkLrOffset  = "murkLrOffset";
} // namespace

const std::array<SagCloudPreset, SagCloudAudioProcessor::kNumPresets>& SagCloudAudioProcessor::getFactoryPresets() noexcept
{
    static const std::array<SagCloudPreset, kNumPresets> presets = {{
        // Category            Name                 SAG    CLD    DRF    MRK    MIX    FBK    OUT    HALF | IN     ATK   REL   PTC   CHK | SIZ   DN IN SPRD  FRZ  | WRT   WDP   FRT   FDP  | CUT      Q     DRV   GRT   LRO
        // --- Tape & Keys ---
        { "Tape & Keys",      "Init",              0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0.00f,  0.0f, false,  0.0f, 12.f, 240.f,  65.f, 0.50f, 260.f, 6, 3, 0.65f, false, 0.34f, 0.75f, 3.15f, 0.30f, 12000.f, 0.75f, 0.30f, 0.15f, 0.50f },
        { "Tape & Keys",      "Dying 4-Track",     0.68f, 0.22f, 0.58f, 0.62f, 0.85f, 0.24f,  0.5f, false,  1.5f, 10.f, 280.f,  85.f, 0.62f, 240.f, 5, 3, 0.60f, false, 0.32f, 0.82f, 3.40f, 0.36f, 10500.f, 0.90f, 0.62f, 0.38f, 0.55f },
        { "Tape & Keys",      "Bedroom Guitar",    0.42f, 0.34f, 0.38f, 0.52f, 0.68f, 0.18f,  0.5f, false,  1.0f, 14.f, 220.f,  55.f, 0.45f, 280.f, 5, 1, 0.72f, false, 0.28f, 0.68f, 2.80f, 0.25f, 11500.f, 0.85f, 0.48f, 0.24f, 0.50f },
        { "Tape & Keys",      "Worn Rhodes",       0.36f, 0.26f, 0.48f, 0.44f, 0.74f, 0.16f,  0.5f, false,  0.5f, 16.f, 310.f,  50.f, 0.40f, 310.f, 4, 0, 0.55f, false, 0.24f, 0.78f, 2.40f, 0.22f, 10800.f, 0.80f, 0.44f, 0.18f, 0.58f },
        { "Tape & Keys",      "Cassette Piano",    0.54f, 0.18f, 0.64f, 0.58f, 0.80f, 0.14f,  0.5f, false,  0.0f, 11.f, 260.f,  72.f, 0.55f, 220.f, 4, 1, 0.50f, false, 0.42f, 0.85f, 4.10f, 0.42f,  9600.f, 0.92f, 0.56f, 0.34f, 0.62f },

        // --- Vegyn & Cloud ---
        { "Vegyn & Cloud",    "Vegyn Cloud",       0.35f, 0.72f, 0.45f, 0.48f, 0.80f, 0.46f,  0.0f, false,  0.0f, 12.f, 250.f,  60.f, 0.48f, 320.f, 6, 3, 0.85f, false, 0.30f, 0.72f, 3.10f, 0.28f, 11200.f, 0.95f, 0.45f, 0.28f, 0.55f },
        { "Vegyn & Cloud",    "Submerged Hall",    0.48f, 0.88f, 0.52f, 0.86f, 0.88f, 0.64f,  0.5f, false,  0.0f, 18.f, 380.f,  70.f, 0.52f, 420.f, 6, 1, 0.92f, false, 0.22f, 0.76f, 2.20f, 0.20f,  7800.f, 1.15f, 0.60f, 0.30f, 0.65f },
        { "Vegyn & Cloud",    "Octave Halo",       0.24f, 0.78f, 0.32f, 0.34f, 0.72f, 0.38f,  0.0f, false,  0.0f, 15.f, 240.f,  40.f, 0.35f, 340.f, 6, 1, 0.90f, false, 0.26f, 0.60f, 2.90f, 0.20f, 13200.f, 0.82f, 0.32f, 0.16f, 0.48f },
        { "Vegyn & Cloud",    "Melted Loop",       0.62f, 0.66f, 0.72f, 0.64f, 0.86f, 0.52f,  0.0f, false,  1.0f,  9.f, 320.f,  95.f, 0.66f, 290.f, 6, 2, 0.80f, false, 0.38f, 0.92f, 3.80f, 0.44f,  9200.f, 1.05f, 0.64f, 0.42f, 0.70f },
        { "Vegyn & Cloud",    "Half-Time Fog",     0.46f, 0.64f, 0.44f, 0.72f, 0.84f, 0.44f,  0.5f, true,   0.5f, 14.f, 340.f,  78.f, 0.54f, 380.f, 5, 3, 0.86f, false, 0.20f, 0.74f, 2.50f, 0.24f,  8600.f, 1.00f, 0.54f, 0.32f, 0.60f },

        // --- Heavy & Textural ---
        { "Heavy & Textural", "Heavy Sag",         0.92f, 0.28f, 0.76f, 0.74f, 0.90f, 0.32f,  1.0f, true,   3.0f,  6.f, 360.f, 130.f, 0.88f, 250.f, 5, 1, 0.70f, false, 0.36f, 0.90f, 4.20f, 0.48f,  8400.f, 1.15f, 0.78f, 0.52f, 0.68f },
        { "Heavy & Textural", "Broken Preamp",     0.82f, 0.14f, 0.42f, 0.78f, 0.88f, 0.22f,  0.5f, false,  4.5f,  4.f, 190.f,  90.f, 0.92f, 180.f, 3, 0, 0.40f, false, 0.48f, 0.65f, 5.80f, 0.55f,  7600.f, 1.25f, 0.94f, 0.68f, 0.72f },
        { "Heavy & Textural", "Seasick Pad",       0.58f, 0.58f, 0.92f, 0.54f, 0.92f, 0.40f,  0.0f, false,  0.0f, 16.f, 420.f, 115.f, 0.55f, 390.f, 6, 3, 0.95f, false, 0.62f, 1.00f, 4.60f, 0.62f, 10200.f, 0.95f, 0.50f, 0.28f, 0.85f },
        { "Heavy & Textural", "Dusty Drum Bus",    0.76f, 0.10f, 0.34f, 0.66f, 0.62f, 0.12f,  1.0f, false,  2.5f,  5.f, 140.f,  68.f, 0.84f, 140.f, 3, 0, 0.45f, false, 0.30f, 0.52f, 3.60f, 0.32f,  9000.f, 1.05f, 0.82f, 0.58f, 0.52f },
        { "Heavy & Textural", "Dark Radio",        0.44f, 0.24f, 0.52f, 0.94f, 0.94f, 0.36f,  1.5f, false,  2.0f,  8.f, 210.f,  62.f, 0.70f, 210.f, 4, 2, 0.35f, false, 0.40f, 0.72f, 6.40f, 0.58f,  5200.f, 1.65f, 0.76f, 0.74f, 0.60f },
        { "Heavy & Textural", "Glass Static",      0.30f, 0.82f, 0.48f, 0.42f, 0.78f, 0.56f,  0.0f, false,  0.5f, 10.f, 260.f,  48.f, 0.42f, 160.f, 6, 3, 1.00f, false, 0.54f, 0.66f, 7.20f, 0.70f, 13800.f, 1.35f, 0.58f, 0.86f, 0.78f }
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

    inputGainParam  = apvts.getRawParameterValue (kParamInputGain);
    sagAttackParam  = apvts.getRawParameterValue (kParamSagAttack);
    sagReleaseParam = apvts.getRawParameterValue (kParamSagRelease);
    sagPitchParam   = apvts.getRawParameterValue (kParamSagPitch);
    sagChokeParam   = apvts.getRawParameterValue (kParamSagChoke);

    cloudSizeParam     = apvts.getRawParameterValue (kParamCloudSize);
    cloudDensityParam  = apvts.getRawParameterValue (kParamCloudDensity);
    cloudIntervalParam = apvts.getRawParameterValue (kParamCloudInterval);
    cloudSpreadParam   = apvts.getRawParameterValue (kParamCloudSpread);
    cloudFreezeParam   = apvts.getRawParameterValue (kParamCloudFreeze);

    driftWowRateParam      = apvts.getRawParameterValue (kParamDriftWowRate);
    driftWowDepthParam     = apvts.getRawParameterValue (kParamDriftWowDepth);
    driftFlutterRateParam  = apvts.getRawParameterValue (kParamDriftFlutterRate);
    driftFlutterDepthParam = apvts.getRawParameterValue (kParamDriftFlutterDepth);

    murkCutoffParam    = apvts.getRawParameterValue (kParamMurkCutoff);
    murkResonanceParam = apvts.getRawParameterValue (kParamMurkResonance);
    murkDriveParam     = apvts.getRawParameterValue (kParamMurkDrive);
    murkGritParam      = apvts.getRawParameterValue (kParamMurkGrit);
    murkLrOffsetParam  = apvts.getRawParameterValue (kParamMurkLrOffset);

    applyPreset (1); // Start on Dying 4-Track
}

juce::AudioProcessorValueTreeState::ParameterLayout SagCloudAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto pctAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });

    auto dbAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) {
            return (v >= 0.0f ? "+" : "") + juce::String (v, 1) + "dB";
        });

    auto msAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + "ms"; });

    auto centsAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + "ct"; });

    auto hzAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) {
            if (v >= 1000.0f)
                return juce::String (v / 1000.0f, 1) + "k";
            return juce::String (v, 2) + "Hz";
        });

    auto qAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + "Q"; });

    // Main controls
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

    // SAG Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamInputGain, 1 }, "Input Gain", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagAttack, 1 }, "Sag Attack", juce::NormalisableRange<float> (2.0f, 80.0f, 0.5f, 0.6f), 12.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagRelease, 1 }, "Sag Release", juce::NormalisableRange<float> (40.0f, 800.0f, 1.0f, 0.55f), 240.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagPitch, 1 }, "Sag Pitch Depth", juce::NormalisableRange<float> (0.0f, 150.0f, 1.0f), 65.0f, centsAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagChoke, 1 }, "Sag Choke", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f, pctAttrs));

    // CLOUD Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudSize, 1 }, "Grain Size", juce::NormalisableRange<float> (60.0f, 500.0f, 1.0f), 260.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { kParamCloudDensity, 1 }, "Grain Density", 1, 6, 6));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamCloudInterval, 1 }, "Interval Lock",
        juce::StringArray { "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 3));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudSpread, 1 }, "Stereo Spread", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.65f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamCloudFreeze, 1 }, "Cloud Freeze", false));

    // DRIFT Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftWowRate, 1 }, "Wow Rate", juce::NormalisableRange<float> (0.05f, 2.0f, 0.01f, 0.6f), 0.34f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftWowDepth, 1 }, "Wow Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.75f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftFlutterRate, 1 }, "Flutter Rate", juce::NormalisableRange<float> (1.5f, 10.0f, 0.05f, 0.7f), 3.15f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftFlutterDepth, 1 }, "Flutter Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.30f, pctAttrs));

    // MURK Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkCutoff, 1 }, "Murk Cutoff", juce::NormalisableRange<float> (1200.0f, 16000.0f, 10.0f, 0.45f), 12000.0f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkResonance, 1 }, "Murk Resonance", juce::NormalisableRange<float> (0.5f, 3.5f, 0.01f, 0.65f), 0.85f, qAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkDrive, 1 }, "Murk Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.55f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkGrit, 1 }, "High-Shelf Grit", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkLrOffset, 1 }, "L/R Analog Offset", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f, pctAttrs));

    return { params.begin(), params.end() };
}

inline float SagCloudAudioProcessor::softLimitOutput (float x) noexcept
{
    // Lightweight soft safety limiter with hard ceiling at -0.5 dBFS (~0.94406)
    constexpr float kCeiling   = 0.944060876f; // 10^(-0.5 / 20)
    constexpr float kThreshold = 0.78f;
    constexpr float kHeadroom  = kCeiling - kThreshold;

    const float ax = std::abs (x);
    if (ax <= kThreshold)
        return x;

    const float excess = (ax - kThreshold) / kHeadroom;
    const float limited = kThreshold + kHeadroom * std::tanh (excess);
    return std::clamp (std::copysign (limited, x), -kCeiling, kCeiling);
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

    // Smooth all continuous parameter transitions (25 ms ramp)
    constexpr double kSmoothSec = 0.025;
    auto initSmooth = [sr] (juce::SmoothedValue<float>& sv, float initialVal)
    {
        sv.reset (sr, kSmoothSec);
        sv.setCurrentAndTargetValue (initialVal);
    };

    initSmooth (inputGainSmooth,    juce::Decibels::decibelsToGain (inputGainParam->load()));
    initSmooth (sagSmooth,          sagParam->load());
    initSmooth (sagPitchSmooth,     sagPitchParam->load());
    initSmooth (sagChokeSmooth,     sagChokeParam->load());
    initSmooth (cloudSmooth,        cloudParam->load());
    initSmooth (cloudSizeSmooth,    cloudSizeParam->load());
    initSmooth (cloudSpreadSmooth,  cloudSpreadParam->load());
    initSmooth (driftSmooth,        driftParam->load());
    initSmooth (wowRateSmooth,      driftWowRateParam->load());
    initSmooth (wowDepthSmooth,     driftWowDepthParam->load());
    initSmooth (flutterRateSmooth,  driftFlutterRateParam->load());
    initSmooth (flutterDepthSmooth, driftFlutterDepthParam->load());
    initSmooth (murkSmooth,         murkParam->load());
    initSmooth (murkCutoffSmooth,   murkCutoffParam->load());
    initSmooth (murkResSmooth,      murkResonanceParam->load());
    initSmooth (murkDriveSmooth,    murkDriveParam->load());
    initSmooth (murkGritSmooth,     murkGritParam->load());
    initSmooth (murkLrOffsetSmooth, murkLrOffsetParam->load());
    initSmooth (mixSmooth,          mixParam->load());
    initSmooth (feedbackSmooth,     feedbackParam->load());
    initSmooth (outputGainSmooth,   juce::Decibels::decibelsToGain (outputParam->load()));

    sagEngine.updateTimeConstants (sagAttackParam->load(), sagReleaseParam->load());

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
    inputGainSmooth.setTargetValue    (juce::Decibels::decibelsToGain (inputGainParam->load (std::memory_order_relaxed)));
    sagSmooth.setTargetValue          (sagParam->load (std::memory_order_relaxed));
    sagPitchSmooth.setTargetValue     (sagPitchParam->load (std::memory_order_relaxed));
    sagChokeSmooth.setTargetValue     (sagChokeParam->load (std::memory_order_relaxed));
    cloudSmooth.setTargetValue        (cloudParam->load (std::memory_order_relaxed));
    cloudSizeSmooth.setTargetValue    (cloudSizeParam->load (std::memory_order_relaxed));
    cloudSpreadSmooth.setTargetValue  (cloudSpreadParam->load (std::memory_order_relaxed));
    driftSmooth.setTargetValue        (driftParam->load (std::memory_order_relaxed));
    wowRateSmooth.setTargetValue      (driftWowRateParam->load (std::memory_order_relaxed));
    wowDepthSmooth.setTargetValue     (driftWowDepthParam->load (std::memory_order_relaxed));
    flutterRateSmooth.setTargetValue  (driftFlutterRateParam->load (std::memory_order_relaxed));
    flutterDepthSmooth.setTargetValue (driftFlutterDepthParam->load (std::memory_order_relaxed));
    murkSmooth.setTargetValue         (murkParam->load (std::memory_order_relaxed));
    murkCutoffSmooth.setTargetValue   (murkCutoffParam->load (std::memory_order_relaxed));
    murkResSmooth.setTargetValue      (murkResonanceParam->load (std::memory_order_relaxed));
    murkDriveSmooth.setTargetValue    (murkDriveParam->load (std::memory_order_relaxed));
    murkGritSmooth.setTargetValue     (murkGritParam->load (std::memory_order_relaxed));
    murkLrOffsetSmooth.setTargetValue (murkLrOffsetParam->load (std::memory_order_relaxed));
    mixSmooth.setTargetValue          (mixParam->load (std::memory_order_relaxed));
    feedbackSmooth.setTargetValue     (feedbackParam->load (std::memory_order_relaxed));
    outputGainSmooth.setTargetValue   (juce::Decibels::decibelsToGain (outputParam->load (std::memory_order_relaxed)));

    sagEngine.updateTimeConstants (sagAttackParam->load (std::memory_order_relaxed),
                                   sagReleaseParam->load (std::memory_order_relaxed));

    const bool halfTimeEnabled = halfTimeParam->load (std::memory_order_relaxed) > 0.5f;
    const bool freezeEnabled   = cloudFreezeParam->load (std::memory_order_relaxed) > 0.5f;
    const int  cloudDensity    = juce::roundToInt (cloudDensityParam->load (std::memory_order_relaxed));
    const int  cloudInterval   = juce::roundToInt (cloudIntervalParam->load (std::memory_order_relaxed));

    const bool isStereo = (numOutputChannels >= 2);
    float* chanL = buffer.getWritePointer (0);
    float* chanR = isStereo ? buffer.getWritePointer (1) : nullptr;

    float blockMaxSag = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inGain      = inputGainSmooth.getNextValue();
        const float sagVal      = sagSmooth.getNextValue();
        const float sagPitch    = sagPitchSmooth.getNextValue();
        const float sagChoke    = sagChokeSmooth.getNextValue();
        const float cloudVal    = cloudSmooth.getNextValue();
        const float cloudSize   = cloudSizeSmooth.getNextValue();
        const float cloudSpread = cloudSpreadSmooth.getNextValue();
        const float driftVal    = driftSmooth.getNextValue();
        const float wowRate     = wowRateSmooth.getNextValue();
        const float wowDepth    = wowDepthSmooth.getNextValue();
        const float fltRate     = flutterRateSmooth.getNextValue();
        const float fltDepth    = flutterDepthSmooth.getNextValue();
        const float murkVal     = murkSmooth.getNextValue();
        const float murkCutoff  = murkCutoffSmooth.getNextValue();
        const float murkRes     = murkResSmooth.getNextValue();
        const float murkDrive   = murkDriveSmooth.getNextValue();
        const float murkGrit    = murkGritSmooth.getNextValue();
        const float lrOffset    = murkLrOffsetSmooth.getNextValue();
        const float mixVal      = mixSmooth.getNextValue();
        const float fbVal       = feedbackSmooth.getNextValue() * 0.68f;
        const float outGain     = outputGainSmooth.getNextValue();

        const float dryL = chanL[i];
        const float dryR = isStereo ? chanR[i] : dryL;

        float L = dryL * inGain;
        float R = dryR * inGain;

        // 1. Shared "Sag" Engine
        sagEngine.processSample (L, R, sagVal, sagPitch, sagChoke);
        blockMaxSag = std::max (blockMaxSag, sagEngine.getCurrentSagIntensity());

        // 2. Varispeed / Half-Time Buffer
        varispeedBuffer.processSample (L, R, halfTimeEnabled);

        // Controlled Feedback / Resampling return injected before Cloud & Murk
        L += fbStateL * fbVal;
        R += fbStateR * fbVal;

        // Advance Drift modulators so Cloud grains and main tape delay share wobble
        driftModulator.advanceModulators (driftVal, wowRate, wowDepth, fltRate, fltDepth, lrOffset);

        // 3. Cloud (Tonal Granular Halo + FREEZE latch)
        cloudGranular.processSample (L, R, cloudVal,
                                     driftModulator.getGrainPitchRatioL(),
                                     driftModulator.getGrainPitchRatioR(),
                                     cloudSize, cloudDensity, cloudInterval,
                                     cloudSpread, freezeEnabled);

        // 4. Drift (Slow Random Pitch Wobble)
        driftModulator.processDelay (L, R, driftVal);

        // 5. Murk (Tape Sat + Dark Resonant LPF + High-Shelf Grit + L/R Offset)
        murkProcessor.processSample (L, R, murkVal, murkCutoff, murkRes, murkDrive, murkGrit, lrOffset);

        // Update controlled feedback resampling state (high-pass DC guard + soft ceiling)
        const float hpL = L - fbHpInL + fbHpCoeff * fbHpOutL;
        fbHpInL = L;
        fbHpOutL = hpL;

        const float hpR = R - fbHpInR + fbHpCoeff * fbHpOutR;
        fbHpInR = R;
        fbHpOutR = hpR;

        fbStateL = std::tanh (hpL * 0.85f);
        fbStateR = std::tanh (hpR * 0.85f);

        // Wet / Dry mix + Output gain + Soft Safety Limiter (-0.5 dBFS ceiling)
        const float outL = softLimitOutput ((dryL * (1.0f - mixVal) + L * mixVal) * outGain);
        const float outR = softLimitOutput ((dryR * (1.0f - mixVal) + R * mixVal) * outGain);

        chanL[i] = outL;
        if (isStereo)
            chanR[i] = outR;

        // Push stereo-summed output sample into lock-free scope ring buffer
        scopeBuffer.pushSample (0.5f * (outL + outR));
    }

    // Publish lock-free telemetry for the radar console UI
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

    setParam (kParamInputGain,  p.inputGainDb);
    setParam (kParamSagAttack,  p.sagAttackMs);
    setParam (kParamSagRelease, p.sagReleaseMs);
    setParam (kParamSagPitch,   p.sagPitchCents);
    setParam (kParamSagChoke,   p.sagChoke);

    setParam (kParamCloudSize,     p.cloudSizeMs);
    setParam (kParamCloudDensity,  static_cast<float> (p.cloudDensity));
    setParam (kParamCloudInterval, static_cast<float> (p.cloudInterval));
    setParam (kParamCloudSpread,   p.cloudSpread);
    setParam (kParamCloudFreeze,   p.cloudFreeze ? 1.0f : 0.0f);

    setParam (kParamDriftWowRate,      p.wowRateHz);
    setParam (kParamDriftWowDepth,     p.wowDepth);
    setParam (kParamDriftFlutterRate,  p.flutterRateHz);
    setParam (kParamDriftFlutterDepth, p.flutterDepth);

    setParam (kParamMurkCutoff,    p.murkCutoffHz);
    setParam (kParamMurkResonance, p.murkResonance);
    setParam (kParamMurkDrive,     p.murkDrive);
    setParam (kParamMurkGrit,      p.murkGrit);
    setParam (kParamMurkLrOffset,  p.murkLrOffset);
}

bool SagCloudAudioProcessor::savePresetToFile (const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex, nullptr);
    if (auto xml = state.createXml())
        return xml->writeTo (file);
    return false;
}

bool SagCloudAudioProcessor::loadPresetFromFile (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPresetIndex = static_cast<int> (tree.getProperty ("presetIndex", currentPresetIndex));
            apvts.replaceState (tree);
            return true;
        }
    }
    return false;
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
