#pragma once

#include <algorithm>
#include <cmath>

namespace sagcloud
{

// Murk (Dark Low-Pass Filter + Warm Tape Saturation + Subtle High-Shelf Grit):
// - Asymmetric tanh tape saturation scaled by Murk + Drive
// - Resonant 2-pole TPT State Variable Low-Pass Filter with configurable Cutoff, Q, and L/R analog offset
// - Subtle frequency-dependent upper-band grit/aliasing crush
class MurkProcessor
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);
        dcBlockCoeff = std::exp (-6.2831853f * 18.0f / static_cast<float> (sampleRate));
        highSplitCoeff = std::exp (-6.2831853f * 2600.0f / static_cast<float> (sampleRate));
        reset();
    }

    void reset() noexcept
    {
        ic1L = ic2L = 0.0f;
        ic1R = ic2R = 0.0f;
        dcInL = dcOutL = 0.0f;
        dcInR = dcOutR = 0.0f;
        lpSplitL = lpSplitR = 0.0f;
        holdL = holdR = 0.0f;
        holdPhase = 0.0f;
    }

    inline void processSample (float& left,
                               float& right,
                               float murkAmount,
                               float cutoffCeilingHz,
                               float resonanceQ,
                               float driveParam,
                               float gritParam,
                               float lrOffsetNorm) noexcept
    {
        const float murk = std::clamp (murkAmount, 0.0f, 1.0f);
        const float drv  = std::clamp (driveParam, 0.0f, 1.0f);
        const float grit = std::clamp (gritParam, 0.0f, 1.0f);

        // 1. Warm asymmetric tape soft clipping (even + odd harmonics)
        const float effectiveDrive = 1.0f + (murk * 0.65f + drv * 0.55f) * 3.6f;
        const float bias = (murk * 0.6f + drv * 0.4f) * 0.14f;
        const float norm = 1.0f / std::tanh (effectiveDrive);

        const float satL = (std::tanh ((left + bias) * effectiveDrive) - std::tanh (bias * effectiveDrive)) * norm;
        const float satR = (std::tanh ((right + bias) * effectiveDrive) - std::tanh (bias * effectiveDrive)) * norm;

        // Gentle DC blocker after asymmetric tape bias
        const float cleanL = satL - dcInL + dcBlockCoeff * dcOutL;
        dcInL = satL;
        dcOutL = cleanL;

        const float cleanR = satR - dcInR + dcBlockCoeff * dcOutR;
        dcInR = satR;
        dcOutR = cleanR;

        // 2. Subtle high-frequency grit / aliasing crush (upper band > 2.6 kHz only)
        lpSplitL = highSplitCoeff * lpSplitL + (1.0f - highSplitCoeff) * cleanL;
        lpSplitR = highSplitCoeff * lpSplitR + (1.0f - highSplitCoeff) * cleanR;
        const float highL = cleanL - lpSplitL;
        const float highR = cleanR - lpSplitR;

        const float gritIntensity = std::clamp (grit * (0.25f + 0.75f * murk), 0.0f, 1.0f);
        const float holdStep = 1.0f / (1.0f + gritIntensity * 4.5f);
        holdPhase += holdStep;
        if (holdPhase >= 1.0f)
        {
            holdPhase -= 1.0f;
            holdL = highL;
            holdR = highR;
        }

        const float gritMix = gritIntensity * 0.28f;
        const float preFilterL = lpSplitL + highL * (1.0f - gritMix) + holdL * gritMix;
        const float preFilterR = lpSplitR + highR * (1.0f - gritMix) + holdR * gritMix;

        // 3. Dark resonant TPT SVF low-pass filter
        // Cutoff ceiling modulated smoothly downward by Murk macro
        const float baseCutoff = std::clamp (cutoffCeilingHz, 800.0f, 16000.0f) * std::pow (0.24f, murk);

        // Configurable L/R analog component mismatch (0.5 -> ±2.9%, 1.0 -> ±5.8%)
        const float offset = std::clamp (lrOffsetNorm, 0.0f, 1.0f) * 0.058f;
        const float maxFreq = static_cast<float> (sampleRate) * 0.45f;
        const float cutoffL = std::clamp (baseCutoff * (1.0f - offset), 220.0f, maxFreq);
        const float cutoffR = std::clamp (baseCutoff * (1.0f + offset), 220.0f, maxFreq);

        const float q = std::clamp (resonanceQ + murk * 0.25f, 0.5f, 4.0f);
        const float k = 1.0f / q;

        left = processTptLowPass (preFilterL, cutoffL, k, ic1L, ic2L);
        right = processTptLowPass (preFilterR, cutoffR, k, ic1R, ic2R);
    }

private:
    inline float processTptLowPass (float x, float cutoffHz, float k, float& ic1eq, float& ic2eq) const noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        const float g = std::tan (kPi * cutoffHz / static_cast<float> (sampleRate));
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;

        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;

        return v2;
    }

    double sampleRate = 44100.0;
    float dcBlockCoeff = 0.997f;
    float highSplitCoeff = 0.75f;

    float ic1L = 0.0f, ic2L = 0.0f;
    float ic1R = 0.0f, ic2R = 0.0f;
    float dcInL = 0.0f, dcOutL = 0.0f;
    float dcInR = 0.0f, dcOutR = 0.0f;
    float lpSplitL = 0.0f, lpSplitR = 0.0f;
    float holdL = 0.0f, holdR = 0.0f;
    float holdPhase = 0.0f;
};

} // namespace sagcloud
