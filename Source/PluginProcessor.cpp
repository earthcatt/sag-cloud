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
constexpr const char* kParamSagPitch     = "sagPitch";
constexpr const char* kParamSagChoke     = "sagChoke";
constexpr const char* kParamSagMix        = "sagMix";
constexpr const char* kParamSagPowerMode  = "sagPowerMode";
constexpr const char* kParamSagSplitHz    = "sagSplitHz";
constexpr const char* kParamSagCrossStarve= "sagCrossStarve";

// CLOUD drawer params
constexpr const char* kParamCloudSize       = "cloudSize";
constexpr const char* kParamCloudDensity    = "cloudDensity";
constexpr const char* kParamCloudInterval   = "cloudInterval";
constexpr const char* kParamCloudSpread     = "cloudSpread";
constexpr const char* kParamCloudFreeze     = "cloudFreeze";
constexpr const char* kParamCloudScatter    = "cloudScatter";
constexpr const char* kParamCloudSmear      = "cloudSmear";
constexpr const char* kParamCloudSkip       = "cloudSkip";
constexpr const char* kParamCloudMix        = "cloudMix";
constexpr const char* kParamCloudEngineMode = "cloudEngineMode";
constexpr const char* kParamCloudBitDepth   = "cloudBitDepth";
constexpr const char* kParamCloudMidiLock   = "cloudMidiLock";

// DRIFT drawer params
constexpr const char* kParamDriftWowRate      = "driftWowRate";
constexpr const char* kParamDriftWowDepth     = "driftWowDepth";
constexpr const char* kParamDriftFlutterRate  = "driftFlutterRate";
constexpr const char* kParamDriftFlutterDepth = "driftFlutterDepth";
constexpr const char* kParamDriftPhase        = "driftPhase";
constexpr const char* kParamDriftMix          = "driftMix";
constexpr const char* kParamDriftDimMode      = "driftDimMode";

// MURK drawer params
constexpr const char* kParamMurkCutoff    = "murkCutoff";
constexpr const char* kParamMurkResonance = "murkResonance";
constexpr const char* kParamMurkDrive     = "murkDrive";
constexpr const char* kParamMurkGrit      = "murkGrit";
constexpr const char* kParamMurkLrOffset  = "murkLrOffset";
constexpr const char* kParamMurkMix       = "murkMix";
constexpr const char* kParamMurkTapeBias    = "murkTapeBias";
constexpr const char* kParamMurkTapeWear    = "murkTapeWear";
constexpr const char* kParamMurkFilterSlope = "murkFilterSlope";

// HALF-TIME & SCRATCH drawer params
constexpr const char* kParamHalfTimeRatio   = "halfTimeRatio";
constexpr const char* kParamHalfTimeWindow  = "halfTimeWindow";
constexpr const char* kParamHalfTimeReverse = "halfTimeReverse";
constexpr const char* kParamGlideTime       = "glideTime";
constexpr const char* kParamHalfTimeMix     = "halfTimeMix";
constexpr const char* kParamReelBrake       = "reelBrake";
constexpr const char* kParamReelMass        = "reelMass";

constexpr const char* kParamScratchTrigger  = "scratchTrigger";
constexpr const char* kParamScratchPosition = "scratchPosition";
constexpr const char* kParamScratchPattern  = "scratchPattern";
constexpr const char* kParamScratchSync     = "scratchSync";
constexpr const char* kParamScratchRate     = "scratchRate";
constexpr const char* kParamScratchDepth    = "scratchDepth";
constexpr const char* kParamScratchMix      = "scratchMix";

// Tempo / BPM params
constexpr const char* kParamManualBpm       = "manualBpm";
constexpr const char* kParamHostBpmSync     = "hostBpmSync";

// FEEDBACK drawer params
constexpr const char* kParamFbDelay = "fbDelay";
constexpr const char* kParamFbHpf   = "fbHpf";
constexpr const char* kParamFbLpf         = "fbLpf";
constexpr const char* kParamFbMix         = "fbMix";
constexpr const char* kParamFbPingPong    = "fbPingPong";
constexpr const char* kParamLatencyMode   = "latencyMode";
constexpr const char* kParamPreEchoBleed  = "preEchoBleed";
constexpr const char* kParamPreEchoTime   = "preEchoTime";
} // namespace

const std::array<VoltageBloomPreset, VoltageBloomAudioProcessor::kNumPresets>& VoltageBloomAudioProcessor::getFactoryPresets() noexcept
{
    static const std::array<VoltageBloomPreset, kNumPresets> presets = {{
        // Category            Name                SAG    CLD    DRF    MRK    MIX    FBK    OUT   HALF | IN    ATK   REL   PTC   CHK   SMX | SIZ   DN IN SPRD  FRZ   SCT   SMR   SKP   CMX | WRT   WDP   FRT   FDP   PHS   DMX | CUT      Q     DRV   GRT   LRO   MMX | HR HWIN  HREV  GLD   HMX   SP SRAT  SDEP  SCRM | FBDL  FBHP  FBLP   FBMX
        // --- Tape & Keys ---
        { "Tape & Keys",      "Init",             0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0.00f, 0.0f, false, 0.0f, 12.f, 240.f, 65.f, 0.50f, 1.0f, 260.f, 6, 3, 0.65f, false, 0.25f, 0.85f, 0.00f, 1.0f, 0.34f, 0.75f, 3.15f, 0.30f,  45.f, 1.0f, 12000.f, 0.75f, 0.30f, 0.15f, 0.50f, 1.0f, 0, 380.f, false, 180.f, 1.0f, 0, 1.5f, 110.f, 1.0f,  180.f, 140.f, 4500.f, 1.0f },
        { "Tape & Keys",      "Dying 4-Track",    0.68f, 0.22f, 0.58f, 0.62f, 0.85f, 0.24f, 0.5f, false, 1.5f, 10.f, 280.f, 85.f, 0.62f, 1.0f, 240.f, 5, 3, 0.60f, false, 0.30f, 0.80f, 0.08f, 1.0f, 0.32f, 0.82f, 3.40f, 0.36f,  60.f, 1.0f, 10500.f, 0.90f, 0.62f, 0.38f, 0.55f, 1.0f, 0, 400.f, false, 240.f, 1.0f, 0, 1.4f, 120.f, 1.0f,  210.f, 180.f, 3800.f, 1.0f },
        { "Tape & Keys",      "Bedroom Guitar",   0.42f, 0.34f, 0.38f, 0.52f, 0.68f, 0.18f, 0.5f, false, 1.0f, 14.f, 220.f, 55.f, 0.45f, 1.0f, 280.f, 5, 1, 0.72f, false, 0.22f, 0.88f, 0.05f, 1.0f, 0.28f, 0.68f, 2.80f, 0.25f,  75.f, 1.0f, 11500.f, 0.85f, 0.48f, 0.24f, 0.50f, 1.0f, 0, 380.f, false, 200.f, 1.0f, 1, 1.8f,  95.f, 1.0f,  190.f, 160.f, 4200.f, 1.0f },
        { "Tape & Keys",      "Worn Rhodes",      0.36f, 0.26f, 0.48f, 0.44f, 0.74f, 0.16f, 0.5f, false, 0.5f, 16.f, 310.f, 50.f, 0.40f, 1.0f, 310.f, 4, 0, 0.55f, false, 0.18f, 0.92f, 0.00f, 1.0f, 0.24f, 0.78f, 2.40f, 0.22f,  90.f, 1.0f, 10800.f, 0.80f, 0.44f, 0.18f, 0.58f, 1.0f, 1, 420.f, false, 260.f, 1.0f, 2, 1.0f, 150.f, 1.0f,  240.f, 150.f, 4600.f, 1.0f },
        { "Tape & Keys",      "Cassette Piano",   0.54f, 0.18f, 0.64f, 0.58f, 0.80f, 0.14f, 0.5f, false, 0.0f, 11.f, 260.f, 72.f, 0.55f, 1.0f, 220.f, 4, 1, 0.50f, false, 0.28f, 0.78f, 0.06f, 1.0f, 0.42f, 0.85f, 4.10f, 0.42f,  65.f, 1.0f,  9600.f, 0.92f, 0.56f, 0.34f, 0.62f, 1.0f, 0, 360.f, false, 220.f, 1.0f, 0, 1.5f, 110.f, 1.0f,  175.f, 200.f, 3400.f, 1.0f },

        // --- Ambient & Cloud ---
        { "Ambient & Cloud",  "Amber Cloud",      0.35f, 0.72f, 0.45f, 0.48f, 0.80f, 0.46f, 0.0f, false, 0.0f, 12.f, 250.f, 60.f, 0.48f, 1.0f, 320.f, 6, 3, 0.85f, false, 0.58f, 0.72f, 0.32f, 1.0f, 0.30f, 0.72f, 3.10f, 0.28f, 110.f, 1.0f, 11200.f, 0.95f, 0.45f, 0.28f, 0.55f, 1.0f, 0, 420.f, false, 320.f, 1.0f, 1, 1.6f, 100.f, 1.0f,  260.f, 220.f, 3900.f, 1.0f },
        { "Ambient & Cloud",  "Submerged Hall",   0.48f, 0.88f, 0.52f, 0.86f, 0.88f, 0.64f, 0.5f, false, 0.0f, 18.f, 380.f, 70.f, 0.52f, 1.0f, 420.f, 6, 1, 0.92f, false, 0.44f, 0.96f, 0.14f, 1.0f, 0.22f, 0.76f, 2.20f, 0.20f, 135.f, 1.0f,  7800.f, 1.15f, 0.60f, 0.30f, 0.65f, 1.0f, 0, 480.f, false, 400.f, 1.0f, 2, 0.9f, 180.f, 1.0f,  340.f, 240.f, 2800.f, 1.0f },
        { "Ambient & Cloud",  "Octave Halo",      0.24f, 0.78f, 0.32f, 0.34f, 0.72f, 0.38f, 0.0f, false, 0.0f, 15.f, 240.f, 40.f, 0.35f, 1.0f, 340.f, 6, 1, 0.90f, false, 0.35f, 0.90f, 0.18f, 1.0f, 0.26f, 0.60f, 2.90f, 0.20f,  95.f, 1.0f, 13200.f, 0.82f, 0.32f, 0.16f, 0.48f, 1.0f, 1, 400.f, false, 280.f, 1.0f, 0, 1.5f, 110.f, 1.0f,  290.f, 180.f, 5200.f, 1.0f },
        { "Ambient & Cloud",  "Melted Loop",      0.62f, 0.66f, 0.72f, 0.64f, 0.86f, 0.52f, 0.0f, false, 1.0f,  9.f, 320.f, 95.f, 0.66f, 1.0f, 290.f, 6, 2, 0.80f, false, 0.72f, 0.48f, 0.46f, 1.0f, 0.38f, 0.92f, 3.80f, 0.44f, 145.f, 1.0f,  9200.f, 1.05f, 0.64f, 0.42f, 0.70f, 1.0f, 0, 340.f, false, 360.f, 1.0f, 1, 2.2f,  85.f, 1.0f,  220.f, 260.f, 3200.f, 1.0f },
        { "Ambient & Cloud",  "Half-Time Fog",    0.46f, 0.64f, 0.44f, 0.72f, 0.84f, 0.44f, 0.5f, true,  0.5f, 14.f, 340.f, 78.f, 0.54f, 1.0f, 380.f, 5, 3, 0.86f, false, 0.50f, 0.88f, 0.22f, 1.0f, 0.20f, 0.74f, 2.50f, 0.24f, 120.f, 1.0f,  8600.f, 1.00f, 0.54f, 0.32f, 0.60f, 1.0f, 0, 440.f, false, 450.f, 1.0f, 2, 1.1f, 160.f, 1.0f,  310.f, 200.f, 3100.f, 1.0f },

        // --- Heavy & Textural ---
        { "Heavy & Textural", "Heavy Sag",        0.92f, 0.28f, 0.76f, 0.74f, 0.90f, 0.32f, 1.0f, true,  3.0f,  6.f, 360.f,130.f, 0.88f, 1.0f, 250.f, 5, 1, 0.70f, false, 0.38f, 0.76f, 0.12f, 1.0f, 0.36f, 0.90f, 4.20f, 0.48f,  85.f, 1.0f,  8400.f, 1.15f, 0.78f, 0.52f, 0.68f, 1.0f, 0, 380.f, false, 380.f, 1.0f, 2, 0.8f, 190.f, 1.0f,  200.f, 220.f, 2900.f, 1.0f },
        { "Heavy & Textural", "Broken Preamp",    0.82f, 0.14f, 0.42f, 0.78f, 0.88f, 0.22f, 0.5f, false, 4.5f,  4.f, 190.f, 90.f, 0.92f, 1.0f, 180.f, 3, 0, 0.40f, false, 0.45f, 0.35f, 0.15f, 1.0f, 0.48f, 0.65f, 5.80f, 0.55f,  55.f, 1.0f,  7600.f, 1.25f, 0.94f, 0.68f, 0.72f, 1.0f, 0, 300.f, false, 140.f, 1.0f, 0, 2.0f,  80.f, 1.0f,  130.f, 280.f, 2600.f, 1.0f },
        { "Heavy & Textural", "Seasick Pad",      0.58f, 0.58f, 0.92f, 0.54f, 0.92f, 0.40f, 0.0f, false, 0.0f, 16.f, 420.f,115.f, 0.55f, 1.0f, 390.f, 6, 3, 0.95f, false, 0.54f, 0.94f, 0.20f, 1.0f, 0.62f, 1.00f, 4.60f, 0.62f, 170.f, 1.0f, 10200.f, 0.95f, 0.50f, 0.28f, 0.85f, 1.0f, 1, 460.f, false, 520.f, 1.0f, 2, 0.7f, 200.f, 1.0f,  360.f, 160.f, 3600.f, 1.0f },
        { "Heavy & Textural", "Dusty Drum Bus",   0.76f, 0.10f, 0.34f, 0.66f, 0.62f, 0.12f, 1.0f, false, 2.5f,  5.f, 140.f, 68.f, 0.84f, 0.8f, 140.f, 3, 0, 0.45f, false, 0.30f, 0.30f, 0.20f, 1.0f, 0.30f, 0.52f, 3.60f, 0.32f,  40.f, 0.8f,  9000.f, 1.05f, 0.82f, 0.58f, 0.52f, 0.85f,0, 260.f, false, 120.f, 1.0f, 1, 2.5f,  65.f, 1.0f,  125.f, 240.f, 3300.f, 0.8f },
        { "Heavy & Textural", "Dark Radio",       0.44f, 0.24f, 0.52f, 0.94f, 0.94f, 0.36f, 1.5f, false, 2.0f,  8.f, 210.f, 62.f, 0.70f, 1.0f, 210.f, 4, 2, 0.35f, false, 0.40f, 0.60f, 0.15f, 1.0f, 0.40f, 0.72f, 6.40f, 0.58f,  30.f, 1.0f,  5200.f, 1.65f, 0.76f, 0.74f, 0.60f, 1.0f, 0, 320.f, false, 200.f, 1.0f, 0, 1.8f, 110.f, 1.0f,  195.f, 420.f, 2200.f, 1.0f },
        { "Heavy & Textural", "Glass Static",     0.30f, 0.82f, 0.48f, 0.42f, 0.78f, 0.56f, 0.0f, false, 0.5f, 10.f, 260.f, 48.f, 0.42f, 1.0f, 160.f, 6, 3, 1.00f, false, 0.84f, 0.22f, 0.62f, 1.0f, 0.54f, 0.66f, 7.20f, 0.70f, 155.f, 1.0f, 13800.f, 1.35f, 0.58f, 0.86f, 0.78f, 1.0f, 2, 240.f, true,  160.f, 1.0f, 1, 2.8f,  75.f, 1.0f,  165.f, 320.f, 6200.f, 1.0f }
    }};
    return presets;
}

VoltageBloomAudioProcessor::VoltageBloomAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMETERS", createParameterLayout())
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
    sagPitchParam     = apvts.getRawParameterValue (kParamSagPitch);
    sagChokeParam     = apvts.getRawParameterValue (kParamSagChoke);
    sagMixParam         = apvts.getRawParameterValue (kParamSagMix);
    sagPowerModeParam   = apvts.getRawParameterValue (kParamSagPowerMode);
    sagSplitHzParam     = apvts.getRawParameterValue (kParamSagSplitHz);
    sagCrossStarveParam = apvts.getRawParameterValue (kParamSagCrossStarve);

    cloudSizeParam       = apvts.getRawParameterValue (kParamCloudSize);
    cloudDensityParam    = apvts.getRawParameterValue (kParamCloudDensity);
    cloudIntervalParam   = apvts.getRawParameterValue (kParamCloudInterval);
    cloudSpreadParam     = apvts.getRawParameterValue (kParamCloudSpread);
    cloudFreezeParam     = apvts.getRawParameterValue (kParamCloudFreeze);
    cloudScatterParam    = apvts.getRawParameterValue (kParamCloudScatter);
    cloudSmearParam      = apvts.getRawParameterValue (kParamCloudSmear);
    cloudSkipParam       = apvts.getRawParameterValue (kParamCloudSkip);
    cloudMixParam        = apvts.getRawParameterValue (kParamCloudMix);
    cloudEngineModeParam = apvts.getRawParameterValue (kParamCloudEngineMode);
    cloudBitDepthParam   = apvts.getRawParameterValue (kParamCloudBitDepth);
    cloudMidiLockParam   = apvts.getRawParameterValue (kParamCloudMidiLock);

    driftWowRateParam      = apvts.getRawParameterValue (kParamDriftWowRate);
    driftWowDepthParam     = apvts.getRawParameterValue (kParamDriftWowDepth);
    driftFlutterRateParam  = apvts.getRawParameterValue (kParamDriftFlutterRate);
    driftFlutterDepthParam = apvts.getRawParameterValue (kParamDriftFlutterDepth);
    driftPhaseParam        = apvts.getRawParameterValue (kParamDriftPhase);
    driftMixParam          = apvts.getRawParameterValue (kParamDriftMix);
    driftDimModeParam      = apvts.getRawParameterValue (kParamDriftDimMode);

    murkCutoffParam    = apvts.getRawParameterValue (kParamMurkCutoff);
    murkResonanceParam = apvts.getRawParameterValue (kParamMurkResonance);
    murkDriveParam     = apvts.getRawParameterValue (kParamMurkDrive);
    murkGritParam      = apvts.getRawParameterValue (kParamMurkGrit);
    murkLrOffsetParam  = apvts.getRawParameterValue (kParamMurkLrOffset);
    murkMixParam       = apvts.getRawParameterValue (kParamMurkMix);
    murkTapeBiasParam    = apvts.getRawParameterValue (kParamMurkTapeBias);
    murkTapeWearParam    = apvts.getRawParameterValue (kParamMurkTapeWear);
    murkFilterSlopeParam = apvts.getRawParameterValue (kParamMurkFilterSlope);

    halfTimeRatioParam   = apvts.getRawParameterValue (kParamHalfTimeRatio);
    halfTimeWindowParam  = apvts.getRawParameterValue (kParamHalfTimeWindow);
    halfTimeReverseParam = apvts.getRawParameterValue (kParamHalfTimeReverse);
    glideTimeParam       = apvts.getRawParameterValue (kParamGlideTime);
    halfTimeMixParam     = apvts.getRawParameterValue (kParamHalfTimeMix);
    reelBrakeParam       = apvts.getRawParameterValue (kParamReelBrake);
    reelMassParam        = apvts.getRawParameterValue (kParamReelMass);

    scratchTriggerParam  = apvts.getRawParameterValue (kParamScratchTrigger);
    scratchPositionParam = apvts.getRawParameterValue (kParamScratchPosition);
    scratchPatternParam  = apvts.getRawParameterValue (kParamScratchPattern);
    scratchSyncParam     = apvts.getRawParameterValue (kParamScratchSync);
    scratchRateParam     = apvts.getRawParameterValue (kParamScratchRate);
    scratchDepthParam    = apvts.getRawParameterValue (kParamScratchDepth);
    scratchMixParam      = apvts.getRawParameterValue (kParamScratchMix);

    manualBpmParam       = apvts.getRawParameterValue (kParamManualBpm);
    hostBpmSyncParam     = apvts.getRawParameterValue (kParamHostBpmSync);

    fbDelayParam = apvts.getRawParameterValue (kParamFbDelay);
    fbHpfParam   = apvts.getRawParameterValue (kParamFbHpf);
    fbLpfParam        = apvts.getRawParameterValue (kParamFbLpf);
    fbMixParam        = apvts.getRawParameterValue (kParamFbMix);
    fbPingPongParam   = apvts.getRawParameterValue (kParamFbPingPong);
    latencyModeParam  = apvts.getRawParameterValue (kParamLatencyMode);
    preEchoBleedParam = apvts.getRawParameterValue (kParamPreEchoBleed);
    preEchoTimeParam  = apvts.getRawParameterValue (kParamPreEchoTime);

    applyPreset (1); // Start on Dying 4-Track
}

juce::AudioProcessorValueTreeState::ParameterLayout VoltageBloomAudioProcessor::createParameterLayout()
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

    auto degAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + "deg"; });

    auto hzAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) {
            if (v >= 1000.0f)
                return juce::String (v / 1000.0f, 1) + "k";
            if (v >= 100.0f)
                return juce::String (juce::roundToInt (v)) + "Hz";
            return juce::String (v, 2) + "Hz";
        });

    auto qAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + "Q"; });

    auto rateAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + "x"; });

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
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagMix, 1 }, "Sag Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamSagPowerMode, 1 }, "Power Mode",
        juce::StringArray { "CLASSIC BATTERY", "DIODE GLUE", "TUBE BLOOM" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagSplitHz, 1 }, "Rail Split", juce::NormalisableRange<float> (80.0f, 500.0f, 1.0f, 0.55f), 180.0f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamSagCrossStarve, 1 }, "Cross-Band Starve", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pctAttrs));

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
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudScatter, 1 }, "Cloud Scatter", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.30f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudSmear, 1 }, "Cloud Smear", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.80f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudSkip, 1 }, "Cloud Skip Chance", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.08f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamCloudMix, 1 }, "Cloud Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamCloudEngineMode, 1 }, "Cloud Engine",
        juce::StringArray { "CLASSIC CLOUD", "REVERSE SWELL", "RESONATE" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamCloudBitDepth, 1 }, "Cloud Tone",
        juce::StringArray { "CLEAN 24", "VINTAGE 10" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamCloudMidiLock, 1 }, "MIDI Lock", false));

    // DRIFT Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftWowRate, 1 }, "Wow Rate", juce::NormalisableRange<float> (0.05f, 2.0f, 0.01f, 0.6f), 0.34f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftWowDepth, 1 }, "Wow Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.75f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftFlutterRate, 1 }, "Flutter Rate", juce::NormalisableRange<float> (1.5f, 10.0f, 0.05f, 0.7f), 3.15f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftFlutterDepth, 1 }, "Flutter Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.30f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftPhase, 1 }, "Drift Phase Offset", juce::NormalisableRange<float> (0.0f, 180.0f, 1.0f), 60.0f, degAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamDriftMix, 1 }, "Drift Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamDriftDimMode, 1 }, "DIM Mode",
        juce::StringArray { "OFF", "I", "II" }, 0));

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
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkMix, 1 }, "Murk Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkTapeBias, 1 }, "Tape Bias", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamMurkTapeWear, 1 }, "Tape Wear", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.00f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamMurkFilterSlope, 1 }, "Filter Slope",
        juce::StringArray { "12 dB", "24 dB" }, 0));

    // HALF-TIME & SCRATCH Drawer
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamHalfTimeRatio, 1 }, "Half-Time Ratio",
        juce::StringArray { "0.5x", "0.75x", "0.25x" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamHalfTimeWindow, 1 }, "Half-Time Window", juce::NormalisableRange<float> (80.0f, 600.0f, 1.0f), 400.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamHalfTimeReverse, 1 }, "Half-Time Reverse", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamGlideTime, 1 }, "Glide Time", juce::NormalisableRange<float> (10.0f, 800.0f, 1.0f, 0.55f), 240.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamHalfTimeMix, 1 }, "Half-Time Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamReelBrake, 1 }, "Reel Brake", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamReelMass, 1 }, "Reel Mass", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.00f, pctAttrs));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamScratchTrigger, 1 }, "Scratch Trigger", false));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamScratchPosition, 1 }, "Scratch Position", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamScratchPattern, 1 }, "Scratch Pattern",
        juce::StringArray { "Rewind Dip", "Baby Scratch", "Drag Stop" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamScratchSync, 1 }, "Scratch Sync",
        juce::StringArray { "Free (Hz)", "1/2", "1/4", "1/8", "1/16", "1/8T" }, 3));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamScratchRate, 1 }, "Scratch Rate", juce::NormalisableRange<float> (0.25f, 4.0f, 0.01f, 0.7f), 1.5f, rateAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamScratchDepth, 1 }, "Scratch Depth", juce::NormalisableRange<float> (20.0f, 250.0f, 1.0f), 120.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamScratchMix, 1 }, "Scratch Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));

    auto bpmAttrs = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " BPM"; });

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamManualBpm, 1 }, "BPM", juce::NormalisableRange<float> (40.0f, 240.0f, 0.1f), 120.0f, bpmAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamHostBpmSync, 1 }, "Host BPM Sync", false));

    // FEEDBACK Drawer
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamFbDelay, 1 }, "Feedback Delay", juce::NormalisableRange<float> (10.0f, 800.0f, 1.0f, 0.55f), 210.0f, msAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamFbHpf, 1 }, "Feedback HPF", juce::NormalisableRange<float> (60.0f, 800.0f, 1.0f, 0.5f), 180.0f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamFbLpf, 1 }, "Feedback LPF", juce::NormalisableRange<float> (1200.0f, 12000.0f, 10.0f, 0.5f), 3800.0f, hzAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamFbMix, 1 }, "Feedback Mix", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { kParamFbPingPong, 1 }, "Ping-Pong", false));
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { kParamLatencyMode, 1 }, "Latency Mode",
        juce::StringArray { "TRACK (0ms)", "MIX (120ms)" }, 0));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamPreEchoBleed, 1 }, "Pre-Echo Bleed", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, pctAttrs));
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { kParamPreEchoTime, 1 }, "Pre-Echo Time", juce::NormalisableRange<float> (30.0f, 120.0f, 1.0f), 75.0f, msAttrs));

    return { params.begin(), params.end() };
}

inline float VoltageBloomAudioProcessor::softLimitOutput (float x, bool& engaged) noexcept
{
    constexpr float kCeiling   = 0.944060876f; // -0.5 dBFS
    constexpr float kThreshold = 0.78f;
    constexpr float kHeadroom  = kCeiling - kThreshold;

    const float ax = std::abs (x);
    if (ax <= kThreshold)
        return x;

    engaged = true;
    const float excess = (ax - kThreshold) / kHeadroom;
    const float limited = kThreshold + kHeadroom * std::tanh (excess);
    return std::clamp (std::copysign (limited, x), -kCeiling, kCeiling);
}

void VoltageBloomAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    const double sr = std::max (8000.0, sampleRate);

    // Pre-allocate all circular buffers here (zero allocations on audio thread)
    printThrough.prepare (sr);
    sagEngine.prepare (sr);
    varispeedBuffer.prepare (sr);
    feedbackDelay.prepare (sr);
    cloudGranular.prepare (sr);
    driftModulator.prepare (sr);
    murkProcessor.prepare (sr);
    scopeBuffer.reset();

    constexpr double kSmoothSec = 0.025;
    auto initSmooth = [sr] (juce::SmoothedValue<float>& sv, float initialVal)
    {
        sv.reset (sr, kSmoothSec);
        sv.setCurrentAndTargetValue (initialVal);
    };

    initSmooth (inputGainSmooth,      juce::Decibels::decibelsToGain (inputGainParam->load()));
    initSmooth (sagSmooth,            sagParam->load());
    initSmooth (sagPitchSmooth,       sagPitchParam->load());
    initSmooth (sagChokeSmooth,       sagChokeParam->load());
    initSmooth (sagMixSmooth,         sagMixParam->load());
    initSmooth (sagSplitSmooth,       sagSplitHzParam->load());
    initSmooth (sagStarveSmooth,      sagCrossStarveParam->load());
    initSmooth (cloudSmooth,          cloudParam->load());
    initSmooth (cloudSizeSmooth,      cloudSizeParam->load());
    initSmooth (cloudSpreadSmooth,    cloudSpreadParam->load());
    initSmooth (cloudScatterSmooth,   cloudScatterParam->load());
    initSmooth (cloudSmearSmooth,     cloudSmearParam->load());
    initSmooth (cloudSkipSmooth,      cloudSkipParam->load());
    initSmooth (cloudMixSmooth,       cloudMixParam->load());
    initSmooth (driftSmooth,          driftParam->load());
    initSmooth (wowRateSmooth,        driftWowRateParam->load());
    initSmooth (wowDepthSmooth,       driftWowDepthParam->load());
    initSmooth (flutterRateSmooth,    driftFlutterRateParam->load());
    initSmooth (flutterDepthSmooth,   driftFlutterDepthParam->load());
    initSmooth (driftPhaseSmooth,     driftPhaseParam->load());
    initSmooth (driftMixSmooth,       driftMixParam->load());
    initSmooth (murkSmooth,           murkParam->load());
    initSmooth (murkCutoffSmooth,     murkCutoffParam->load());
    initSmooth (murkResSmooth,        murkResonanceParam->load());
    initSmooth (murkDriveSmooth,      murkDriveParam->load());
    initSmooth (murkGritSmooth,       murkGritParam->load());
    initSmooth (murkLrOffsetSmooth,   murkLrOffsetParam->load());
    initSmooth (murkMixSmooth,        murkMixParam->load());
    initSmooth (murkBiasSmooth,       murkTapeBiasParam->load());
    initSmooth (murkWearSmooth,       murkTapeWearParam->load());
    initSmooth (halfTimeWindowSmooth, halfTimeWindowParam->load());
    initSmooth (glideTimeSmooth,      glideTimeParam->load());
    initSmooth (halfTimeMixSmooth,    halfTimeMixParam->load());
    initSmooth (reelMassSmooth,       reelMassParam->load());
    initSmooth (scratchPosSmooth,     scratchPositionParam->load());
    initSmooth (scratchRateSmooth,    scratchRateParam->load());
    initSmooth (scratchDepthSmooth,   scratchDepthParam->load());
    initSmooth (scratchMixSmooth,     scratchMixParam->load());
    initSmooth (bpmSmooth,            manualBpmParam->load());
    initSmooth (fbDelaySmooth,        fbDelayParam->load());
    initSmooth (fbHpfSmooth,          fbHpfParam->load());
    initSmooth (fbLpfSmooth,          fbLpfParam->load());
    initSmooth (fbMixSmooth,          fbMixParam->load());
    initSmooth (preEchoBleedSmooth,   preEchoBleedParam->load());
    initSmooth (preEchoTimeSmooth,    preEchoTimeParam->load());
    initSmooth (mixSmooth,            mixParam->load());
    initSmooth (feedbackSmooth,       feedbackParam->load());
    initSmooth (outputGainSmooth,     juce::Decibels::decibelsToGain (outputParam->load()));

    sagEngine.updateTimeConstants (sagAttackParam->load(), sagReleaseParam->load());

    const bool mixMode = juce::roundToInt (latencyModeParam->load()) == 1;
    reportedLatencySamples = mixMode ? printThrough.getLookaheadSamples() : 0;
    setLatencySamples (reportedLatencySamples);
}

void VoltageBloomAudioProcessor::releaseResources()
{
}

bool VoltageBloomAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    const auto inSet = layouts.getMainInputChannelSet();

    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    if (inSet != outSet)
        return false;

    return true;
}

void VoltageBloomAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numInputChannels = getTotalNumInputChannels();
    const int numOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = numInputChannels; ch < numOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples == 0 || numOutputChannels == 0)
        return;

    // Update smoothed target values once per block
    inputGainSmooth.setTargetValue      (juce::Decibels::decibelsToGain (inputGainParam->load (std::memory_order_relaxed)));
    sagSmooth.setTargetValue            (sagParam->load (std::memory_order_relaxed));
    sagPitchSmooth.setTargetValue       (sagPitchParam->load (std::memory_order_relaxed));
    sagChokeSmooth.setTargetValue       (sagChokeParam->load (std::memory_order_relaxed));
    sagMixSmooth.setTargetValue         (sagMixParam->load (std::memory_order_relaxed));
    sagSplitSmooth.setTargetValue       (sagSplitHzParam->load (std::memory_order_relaxed));
    sagStarveSmooth.setTargetValue      (sagCrossStarveParam->load (std::memory_order_relaxed));
    cloudSmooth.setTargetValue          (cloudParam->load (std::memory_order_relaxed));
    cloudSizeSmooth.setTargetValue      (cloudSizeParam->load (std::memory_order_relaxed));
    cloudSpreadSmooth.setTargetValue    (cloudSpreadParam->load (std::memory_order_relaxed));
    cloudScatterSmooth.setTargetValue   (cloudScatterParam->load (std::memory_order_relaxed));
    cloudSmearSmooth.setTargetValue     (cloudSmearParam->load (std::memory_order_relaxed));
    cloudSkipSmooth.setTargetValue      (cloudSkipParam->load (std::memory_order_relaxed));
    cloudMixSmooth.setTargetValue       (cloudMixParam->load (std::memory_order_relaxed));
    driftSmooth.setTargetValue          (driftParam->load (std::memory_order_relaxed));
    wowRateSmooth.setTargetValue        (driftWowRateParam->load (std::memory_order_relaxed));
    wowDepthSmooth.setTargetValue       (driftWowDepthParam->load (std::memory_order_relaxed));
    flutterRateSmooth.setTargetValue    (driftFlutterRateParam->load (std::memory_order_relaxed));
    flutterDepthSmooth.setTargetValue   (driftFlutterDepthParam->load (std::memory_order_relaxed));
    driftPhaseSmooth.setTargetValue     (driftPhaseParam->load (std::memory_order_relaxed));
    driftMixSmooth.setTargetValue       (driftMixParam->load (std::memory_order_relaxed));
    murkSmooth.setTargetValue           (murkParam->load (std::memory_order_relaxed));
    murkCutoffSmooth.setTargetValue     (murkCutoffParam->load (std::memory_order_relaxed));
    murkResSmooth.setTargetValue        (murkResonanceParam->load (std::memory_order_relaxed));
    murkDriveSmooth.setTargetValue      (murkDriveParam->load (std::memory_order_relaxed));
    murkGritSmooth.setTargetValue       (murkGritParam->load (std::memory_order_relaxed));
    murkLrOffsetSmooth.setTargetValue   (murkLrOffsetParam->load (std::memory_order_relaxed));
    murkMixSmooth.setTargetValue        (murkMixParam->load (std::memory_order_relaxed));
    murkBiasSmooth.setTargetValue       (murkTapeBiasParam->load (std::memory_order_relaxed));
    murkWearSmooth.setTargetValue       (murkTapeWearParam->load (std::memory_order_relaxed));
    halfTimeWindowSmooth.setTargetValue (halfTimeWindowParam->load (std::memory_order_relaxed));
    glideTimeSmooth.setTargetValue      (glideTimeParam->load (std::memory_order_relaxed));
    halfTimeMixSmooth.setTargetValue    (halfTimeMixParam->load (std::memory_order_relaxed));
    reelMassSmooth.setTargetValue       (reelMassParam->load (std::memory_order_relaxed));
    scratchPosSmooth.setTargetValue     (scratchPositionParam->load (std::memory_order_relaxed));
    scratchRateSmooth.setTargetValue    (scratchRateParam->load (std::memory_order_relaxed));
    scratchDepthSmooth.setTargetValue   (scratchDepthParam->load (std::memory_order_relaxed));
    scratchMixSmooth.setTargetValue     (scratchMixParam->load (std::memory_order_relaxed));
    fbDelaySmooth.setTargetValue        (fbDelayParam->load (std::memory_order_relaxed));
    fbHpfSmooth.setTargetValue          (fbHpfParam->load (std::memory_order_relaxed));
    fbLpfSmooth.setTargetValue          (fbLpfParam->load (std::memory_order_relaxed));
    fbMixSmooth.setTargetValue          (fbMixParam->load (std::memory_order_relaxed));
    preEchoBleedSmooth.setTargetValue   (preEchoBleedParam->load (std::memory_order_relaxed));
    preEchoTimeSmooth.setTargetValue    (preEchoTimeParam->load (std::memory_order_relaxed));
    mixSmooth.setTargetValue            (mixParam->load (std::memory_order_relaxed));
    feedbackSmooth.setTargetValue       (feedbackParam->load (std::memory_order_relaxed));
    outputGainSmooth.setTargetValue     (juce::Decibels::decibelsToGain (outputParam->load (std::memory_order_relaxed)));

    sagEngine.updateTimeConstants (sagAttackParam->load (std::memory_order_relaxed),
                                   sagReleaseParam->load (std::memory_order_relaxed));

    const int  sagPowerMode    = juce::roundToInt (sagPowerModeParam->load (std::memory_order_relaxed));
    const bool halfTimeEnabled = halfTimeParam->load (std::memory_order_relaxed) > 0.5f;
    const int  halfTimeRatio   = juce::roundToInt (halfTimeRatioParam->load (std::memory_order_relaxed));
    const bool halfTimeReverse = halfTimeReverseParam->load (std::memory_order_relaxed) > 0.5f;
    const bool reelBrakeOn     = reelBrakeParam->load (std::memory_order_relaxed) > 0.5f;
    const bool scratchTrigger  = scratchTriggerParam->load (std::memory_order_relaxed) > 0.5f;
    const int  scratchPattern  = juce::roundToInt (scratchPatternParam->load (std::memory_order_relaxed));
    const int  scratchSyncMode = juce::roundToInt (scratchSyncParam->load (std::memory_order_relaxed));
    const bool useHostBpm      = hostBpmSyncParam->load (std::memory_order_relaxed) > 0.5f;
    const int  cloudEngineMode = juce::roundToInt (cloudEngineModeParam->load (std::memory_order_relaxed));
    const bool vintage10Bit    = juce::roundToInt (cloudBitDepthParam->load (std::memory_order_relaxed)) == 1;
    const bool cloudMidiLock   = cloudMidiLockParam->load (std::memory_order_relaxed) > 0.5f;
    const int  driftDimMode    = juce::roundToInt (driftDimModeParam->load (std::memory_order_relaxed));
    const bool murkSlope24dB   = juce::roundToInt (murkFilterSlopeParam->load (std::memory_order_relaxed)) == 1;
    const bool fbPingPong      = fbPingPongParam->load (std::memory_order_relaxed) > 0.5f;
    const bool mixLookahead    = juce::roundToInt (latencyModeParam->load (std::memory_order_relaxed)) == 1;

    const int desiredLatency = mixLookahead ? printThrough.getLookaheadSamples() : 0;
    if (desiredLatency != reportedLatencySamples)
    {
        reportedLatencySamples = desiredLatency;
        setLatencySamples (reportedLatencySamples);
    }

    float targetBpm = manualBpmParam->load (std::memory_order_relaxed);
    if (useHostBpm)
    {
        if (auto* ph = getPlayHead())
        {
            if (const auto pos = ph->getPosition())
            {
                if (const auto hostBpm = pos->getBpm())
                    targetBpm = static_cast<float> (std::clamp (*hostBpm, 40.0, 240.0));
            }
        }
    }
    bpmSmooth.setTargetValue (targetBpm);

    // Note-division multipliers (cycles per beat): Free=0, 1/2=0.5, 1/4=1.0, 1/8=2.0, 1/16=4.0, 1/8T=3.0
    static constexpr float kSyncMults[6] = { 0.0f, 0.5f, 1.0f, 2.0f, 4.0f, 3.0f };
    const float syncMult = kSyncMults[std::clamp (scratchSyncMode, 0, 5)];
    const bool freezeEnabled   = cloudFreezeParam->load (std::memory_order_relaxed) > 0.5f;
    const int  cloudDensity    = juce::roundToInt (cloudDensityParam->load (std::memory_order_relaxed));
    const int  cloudInterval   = juce::roundToInt (cloudIntervalParam->load (std::memory_order_relaxed));

    const bool isStereo = (numOutputChannels >= 2);
    float* chanL = buffer.getWritePointer (0);
    float* chanR = isStereo ? buffer.getWritePointer (1) : nullptr;

    float blockMaxSag = 0.0f;
    float blockMaxRail = 0.0f;
    bool  blockLimited = false;

    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    for (int i = 0; i < numSamples; ++i)
    {
        // Sample-accurate lock-free MIDI note pool update
        while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
        {
            const auto msg = (*midiIt).getMessage();
            if (msg.isNoteOn())
                cloudGranular.noteOn (msg.getNoteNumber());
            else if (msg.isNoteOff())
                cloudGranular.noteOff (msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
                cloudGranular.clearMidiNotes();
            ++midiIt;
        }

        const float inGain      = inputGainSmooth.getNextValue();
        const float sagVal      = sagSmooth.getNextValue();
        const float sagPitch    = sagPitchSmooth.getNextValue();
        const float sagChoke    = sagChokeSmooth.getNextValue();
        const float sagMix      = sagMixSmooth.getNextValue();
        const float sagSplit    = sagSplitSmooth.getNextValue();
        const float sagStarve   = sagStarveSmooth.getNextValue();
        const float cloudVal    = cloudSmooth.getNextValue();
        const float cloudSize   = cloudSizeSmooth.getNextValue();
        const float cloudSpread = cloudSpreadSmooth.getNextValue();
        const float cloudScat   = cloudScatterSmooth.getNextValue();
        const float cloudSmear  = cloudSmearSmooth.getNextValue();
        const float cloudSkip   = cloudSkipSmooth.getNextValue();
        const float cloudMix    = cloudMixSmooth.getNextValue();
        const float driftVal    = driftSmooth.getNextValue();
        const float wowRate     = wowRateSmooth.getNextValue();
        const float wowDepth    = wowDepthSmooth.getNextValue();
        const float fltRate     = flutterRateSmooth.getNextValue();
        const float fltDepth    = flutterDepthSmooth.getNextValue();
        const float driftPhase  = driftPhaseSmooth.getNextValue();
        const float driftMix    = driftMixSmooth.getNextValue();
        const float murkVal     = murkSmooth.getNextValue();
        const float murkCutoff  = murkCutoffSmooth.getNextValue();
        const float murkRes     = murkResSmooth.getNextValue();
        const float murkDrive   = murkDriveSmooth.getNextValue();
        const float murkGrit    = murkGritSmooth.getNextValue();
        const float lrOffset    = murkLrOffsetSmooth.getNextValue();
        const float murkMix     = murkMixSmooth.getNextValue();
        const float murkBias    = murkBiasSmooth.getNextValue();
        const float murkWear    = murkWearSmooth.getNextValue();
        const float htWin       = halfTimeWindowSmooth.getNextValue();
        const float glideMs     = glideTimeSmooth.getNextValue();
        const float htMix       = halfTimeMixSmooth.getNextValue();
        const float rMass       = reelMassSmooth.getNextValue();
        const float scrPos      = scratchPosSmooth.getNextValue();
        const float activeBpm   = bpmSmooth.getNextValue();
        const float freeRate    = scratchRateSmooth.getNextValue();
        const float scrRate     = (syncMult > 0.0f) ? ((activeBpm / 60.0f) * syncMult) : freeRate;
        const float scrDepth    = scratchDepthSmooth.getNextValue();
        const float scrMix      = scratchMixSmooth.getNextValue();
        const float fbDelayMs   = fbDelaySmooth.getNextValue();
        const float fbHpfHz     = fbHpfSmooth.getNextValue();
        const float fbLpfHz     = fbLpfSmooth.getNextValue();
        const float fbMix       = fbMixSmooth.getNextValue();
        const float preBleed    = preEchoBleedSmooth.getNextValue();
        const float preTimeMs   = preEchoTimeSmooth.getNextValue();
        const float mixVal      = mixSmooth.getNextValue();
        const float fbAmt       = feedbackSmooth.getNextValue() * 0.72f;
        const float outGain     = outputGainSmooth.getNextValue();

        float dryL = chanL[i];
        float dryR = isStereo ? chanR[i] : dryL;

        // 0. Dual-Mode Magnetic Print-Through Lookahead Pre-Echo (active in MIX 120ms mode)
        printThrough.processSample (dryL, dryR, mixLookahead, preBleed, preTimeMs);

        float L = dryL * inGain;
        float R = dryR * inGain;

        // 1. Shared "Sag" Engine with LR4 Coupled Power-Rail Starvation
        float railStarve = 0.0f;
        {
            const float preL = L, preR = R;
            sagEngine.processSample (L, R, sagVal, sagPitch, sagChoke, sagPowerMode, sagSplit, sagStarve);
            L = preL * (1.0f - sagMix) + L * sagMix;
            R = preR * (1.0f - sagMix) + R * sagMix;
            railStarve = sagEngine.getRailStarveAmount();
            blockMaxSag  = std::max (blockMaxSag,  sagEngine.getCurrentSagIntensity());
            blockMaxRail = std::max (blockMaxRail, railStarve);
        }

        // 2. Varispeed / Half-Time + Reel Inertia Brake + Automation-Driven Vinyl Scratch
        varispeedBuffer.processSample (L, R,
                                       halfTimeEnabled, halfTimeRatio, htWin,
                                       halfTimeReverse, glideMs, htMix,
                                       reelBrakeOn, rMass,
                                       scratchTrigger, scrPos, scratchPattern,
                                       scrRate, scrDepth, scrMix);

        // 3. Controlled Feedback / Resampling return (with dedicated HPF/LPF midrange haze loop)
        {
            float fbTapL = 0.0f, fbTapR = 0.0f;
            feedbackDelay.readFeedbackTap (fbTapL, fbTapR, fbDelayMs);
            const float fbReturnGain = fbAmt * fbMix;
            L += fbTapL * fbReturnGain;
            R += fbTapR * fbReturnGain;
        }

        driftModulator.advanceModulators (driftVal, wowRate, wowDepth, fltRate, fltDepth, driftPhase, lrOffset);

        // 4. Cloud (MIDI-Locked Sympathetic Cloud / Thiran Comb Resonator / Reverse / Vintage 10)
        cloudGranular.processSample (L, R, cloudVal, cloudMix,
                                     driftModulator.getGrainPitchRatioL(),
                                     driftModulator.getGrainPitchRatioR(),
                                     cloudSize, cloudDensity, cloudInterval,
                                     cloudSpread, freezeEnabled,
                                     cloudScat, cloudSmear, cloudSkip, glideMs, activeBpm,
                                     cloudEngineMode, vintage10Bit, cloudMidiLock);

        // 5. Drift (Slow Random Pitch Wobble + Dimension-D BBD Stereo Widening)
        driftModulator.processDelay (L, R, driftVal, driftMix, driftDimMode);

        // 6. Murk (Tape Bias + Wear + 12/24 dB Resonant LPF + Coupled V_rail Harmonic Bloom)
        {
            const float preL = L, preR = R;
            murkProcessor.processSample (L, R, murkVal, murkCutoff, murkRes, murkDrive, murkGrit, lrOffset, murkBias, murkWear, railStarve, murkSlope24dB);
            L = preL * (1.0f - murkMix) + L * murkMix;
            R = preR * (1.0f - murkMix) + R * murkMix;
        }

        feedbackDelay.writeFeedbackSample (L, R, fbHpfHz, fbLpfHz, fbPingPong);

        const float outL = softLimitOutput ((dryL * (1.0f - mixVal) + L * mixVal) * outGain, blockLimited);
        const float outR = softLimitOutput ((dryR * (1.0f - mixVal) + R * mixVal) * outGain, blockLimited);

        chanL[i] = outL;
        if (isStereo)
            chanR[i] = outR;

        scopeBuffer.pushSample (0.5f * (outL + outR));
    }

    telemetry.sagLevel.store (blockMaxSag, std::memory_order_relaxed);
    telemetry.railStarve.store (blockMaxRail, std::memory_order_relaxed);
    telemetry.driftX.store (driftModulator.getVisualModX(), std::memory_order_relaxed);
    telemetry.driftY.store (driftModulator.getVisualModY(), std::memory_order_relaxed);
    telemetry.glideRatio.store (varispeedBuffer.getCurrentGlideRate(), std::memory_order_relaxed);
    telemetry.scratchActive.store (varispeedBuffer.isScratchActive(), std::memory_order_relaxed);
    telemetry.scratchVelocity.store (varispeedBuffer.getScratchVelocity(), std::memory_order_relaxed);
    telemetry.limiterEngaged.store (blockLimited, std::memory_order_relaxed);

    for (int g = 0; g < voltagebloom::ScopeTelemetry::kNumGrains; ++g)
    {
        telemetry.grainPos[static_cast<size_t> (g)].store (cloudGranular.getGrainVisualX (g), std::memory_order_relaxed);
        telemetry.grainAmp[static_cast<size_t> (g)].store (cloudGranular.getGrainVisualAmp (g), std::memory_order_relaxed);
    }
}

void VoltageBloomAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String VoltageBloomAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < kNumPresets)
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void VoltageBloomAudioProcessor::applyPreset (int index)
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
    if (! lockMix.load (std::memory_order_relaxed))
        setParam (kParamMix,  p.mix);
    setParam (kParamFeedback, p.feedback);
    if (! lockOut.load (std::memory_order_relaxed))
        setParam (kParamOutput, p.outputDb);
    setParam (kParamHalfTime, p.halfTime ? 1.0f : 0.0f);

    setParam (kParamInputGain,  p.inputGainDb);
    setParam (kParamSagAttack,  p.sagAttackMs);
    setParam (kParamSagRelease, p.sagReleaseMs);
    setParam (kParamSagPitch,   p.sagPitchCents);
    setParam (kParamSagChoke,   p.sagChoke);
    setParam (kParamSagMix,     p.sagMix);

    setParam (kParamCloudSize,     p.cloudSizeMs);
    setParam (kParamCloudDensity,  static_cast<float> (p.cloudDensity));
    setParam (kParamCloudInterval, static_cast<float> (p.cloudInterval));
    setParam (kParamCloudSpread,   p.cloudSpread);
    setParam (kParamCloudFreeze,   p.cloudFreeze ? 1.0f : 0.0f);
    setParam (kParamCloudScatter,  p.cloudScatter);
    setParam (kParamCloudSmear,    p.cloudSmear);
    setParam (kParamCloudSkip,     p.cloudSkip);
    setParam (kParamCloudMix,      p.cloudMix);

    setParam (kParamDriftWowRate,      p.wowRateHz);
    setParam (kParamDriftWowDepth,     p.wowDepth);
    setParam (kParamDriftFlutterRate,  p.flutterRateHz);
    setParam (kParamDriftFlutterDepth, p.flutterDepth);
    setParam (kParamDriftPhase,        p.driftPhaseDeg);
    setParam (kParamDriftMix,          p.driftMix);

    setParam (kParamMurkCutoff,    p.murkCutoffHz);
    setParam (kParamMurkResonance, p.murkResonance);
    setParam (kParamMurkDrive,     p.murkDrive);
    setParam (kParamMurkGrit,      p.murkGrit);
    setParam (kParamMurkLrOffset,  p.murkLrOffset);
    setParam (kParamMurkMix,       p.murkMix);

    setParam (kParamHalfTimeRatio,   static_cast<float> (p.halfTimeRatio));
    setParam (kParamHalfTimeWindow,  p.halfTimeWindowMs);
    setParam (kParamHalfTimeReverse, p.halfTimeReverse ? 1.0f : 0.0f);
    setParam (kParamGlideTime,       p.glideTimeMs);
    setParam (kParamHalfTimeMix,     p.halfTimeMix);

    setParam (kParamScratchTrigger,  0.0f);
    setParam (kParamScratchPosition, 0.0f);
    setParam (kParamScratchPattern,  static_cast<float> (p.scratchPattern));
    setParam (kParamScratchRate,     p.scratchRate);
    setParam (kParamScratchDepth,    p.scratchDepthMs);
    setParam (kParamScratchMix,      p.scratchMix);

    setParam (kParamFbDelay, p.fbDelayMs);
    setParam (kParamFbHpf,   p.fbHpfHz);
    setParam (kParamFbLpf,   p.fbLpfHz);
    setParam (kParamFbMix,   p.fbMix);
}

bool VoltageBloomAudioProcessor::savePresetToFile (const juce::File& file)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex, nullptr);
    if (auto xml = state.createXml())
        return xml->writeTo (file);
    return false;
}

bool VoltageBloomAudioProcessor::loadPresetFromFile (const juce::File& file)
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

void VoltageBloomAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VoltageBloomAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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

juce::AudioProcessorEditor* VoltageBloomAudioProcessor::createEditor()
{
    return new VoltageBloomAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoltageBloomAudioProcessor();
}
