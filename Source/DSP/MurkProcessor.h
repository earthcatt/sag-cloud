#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace voltagebloom
{

// Murk (Dark Low-Pass Filter + Tape Bias Pre/De-Emphasis Saturation + Dynamic Tape Wear):
// - Tape Bias (0..1): under-biased crispy/thin -> over-biased thick/dark pre/de-emphasis around saturation
// - Wear (0..1): dynamic HF roll-off + subtle oxide dropout instability (ZERO noise floor)
class MurkProcessor
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);
        dcBlockCoeff = std::exp (-6.2831853f * 18.0f / static_cast<float> (sampleRate));
        highSplitCoeff = std::exp (-6.2831853f * 2600.0f / static_cast<float> (sampleRate));
        biasShelfCoeff = std::exp (-6.2831853f * 1400.0f / static_cast<float> (sampleRate));
        wearSmoothCoeff = std::exp (-6.2831853f * 6.5f / static_cast<float> (sampleRate));
        reset();
    }

    void reset() noexcept
    {
        ic1L = ic2L = ic1R = ic2R = 0.0f;
        ic1bL = ic2bL = ic1bR = ic2bR = 0.0f;
        dcInL = dcOutL = dcInR = dcOutR = 0.0f;
        lpSplitL = lpSplitR = 0.0f;
        biasLpL = biasLpR = 0.0f;
        holdL = holdR = 0.0f;
        holdPhase = 0.0f;
        wearRng = 0x7A9E1234u;
        wearEnvL = wearEnvR = 1.0f;
        wearTargetL = wearTargetR = 1.0f;
        wearCountdown = 0;
    }

    inline void processSample (float& left,
                               float& right,
                               float murkAmount,
                               float cutoffCeilingHz,
                               float resonanceQ,
                               float driveParam,
                               float gritParam,
                               float lrOffsetNorm,
                               float tapeBias = 0.5f,
                               float tapeWear = 0.0f,
                               float coupledRailStarve = 0.0f,
                               bool  slope24dB = false) noexcept
    {
        const float murk = std::clamp (murkAmount, 0.0f, 1.0f);
        const float drv  = std::clamp (driveParam, 0.0f, 1.0f);
        const float grit = std::clamp (gritParam, 0.0f, 1.0f);
        const float biasNorm = std::clamp (tapeBias, 0.0f, 1.0f); // 0=under-biased crispy, 0.5=nominal, 1=over-biased thick/dark
        const float wear = std::clamp (tapeWear, 0.0f, 1.0f);

        // 1. Tape Bias Pre-Emphasis (under-biased pushes highs into tape; over-biased pushes warm lows)
        biasLpL = biasShelfCoeff * biasLpL + (1.0f - biasShelfCoeff) * left;
        biasLpR = biasShelfCoeff * biasLpR + (1.0f - biasShelfCoeff) * right;
        const float biasHiL = left - biasLpL;
        const float biasHiR = right - biasLpR;

        const float tilt = (biasNorm - 0.5f) * 2.0f; // [-1, +1]
        const float preL = left + biasLpL * (tilt * 0.45f) - biasHiL * (tilt * 0.35f);
        const float preR = right + biasLpR * (tilt * 0.45f) - biasHiR * (tilt * 0.35f);

        // 2. Warm asymmetric tape soft clipping (coupled V_rail starvation shifts DC bias for even-order bloom)
        const float railBloom = std::clamp (coupledRailStarve, 0.0f, 1.0f);
        const float effectiveDrive = 1.0f + (murk * 0.65f + drv * 0.55f) * (3.2f + biasNorm * 1.1f) + railBloom * 0.85f;
        const float asymBias = (murk * 0.55f + drv * 0.45f) * (0.08f + (1.0f - biasNorm) * 0.14f) + railBloom * 0.28f;
        const float norm = 1.0f / std::tanh (effectiveDrive);

        const float satL = (std::tanh ((preL + asymBias) * effectiveDrive) - std::tanh (asymBias * effectiveDrive)) * norm;
        const float satR = (std::tanh ((preR + asymBias) * effectiveDrive) - std::tanh (asymBias * effectiveDrive)) * norm;

        const float cleanL = satL - dcInL + dcBlockCoeff * dcOutL;
        dcInL = satL; dcOutL = cleanL;

        const float cleanR = satR - dcInR + dcBlockCoeff * dcOutR;
        dcInR = satR; dcOutR = cleanR;

        // 3. Subtle high-frequency grit / aliasing crush (upper band > 2.6 kHz only)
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
        float preFilterL = lpSplitL + highL * (1.0f - gritMix) + holdL * gritMix;
        float preFilterR = lpSplitR + highR * (1.0f - gritMix) + holdR * gritMix;

        // 4. Tape Wear: subtle oxide dropout & dynamic HF roll-off (strictly multiplicative, zero noise floor!)
        if (wear > 0.005f)
        {
            if (--wearCountdown <= 0)
            {
                wearCountdown = static_cast<int> (sampleRate * (0.045 + nextRand01() * 0.14));
                const bool dropL = (nextRand01() < wear * 0.26f);
                const bool dropR = (nextRand01() < wear * 0.26f);
                wearTargetL = dropL ? (1.0f - wear * (0.22f + nextRand01() * 0.35f)) : 1.0f;
                wearTargetR = dropR ? (1.0f - wear * (0.22f + nextRand01() * 0.35f)) : 1.0f;
            }
            wearEnvL = wearSmoothCoeff * wearEnvL + (1.0f - wearSmoothCoeff) * wearTargetL;
            wearEnvR = wearSmoothCoeff * wearEnvR + (1.0f - wearSmoothCoeff) * wearTargetR;

            preFilterL *= wearEnvL;
            preFilterR *= wearEnvR;
        }
        else
        {
            wearEnvL = wearEnvR = 1.0f;
        }

        // 5. Dark resonant TPT SVF low-pass filter (also subtly darkened by over-bias & wear dropouts)
        const float wearDropMod = std::clamp (0.5f * (wearEnvL + wearEnvR), 0.45f, 1.0f);
        const float biasDarkMod = 1.0f - std::max (0.0f, tilt) * 0.22f;
        const float baseCutoff = std::clamp (cutoffCeilingHz, 800.0f, 16000.0f)
                               * std::pow (0.24f, murk)
                               * (1.0f - wear * 0.28f)
                               * wearDropMod
                               * biasDarkMod;

        const float offset = std::clamp (lrOffsetNorm, 0.0f, 1.0f) * 0.058f;
        const float maxFreq = static_cast<float> (sampleRate) * 0.45f;
        const float cutoffL = std::clamp (baseCutoff * (1.0f - offset), 220.0f, maxFreq);
        const float cutoffR = std::clamp (baseCutoff * (1.0f + offset), 220.0f, maxFreq);

        const float q = std::clamp (resonanceQ + murk * 0.25f, 0.5f, 4.0f);
        const float k = 1.0f / q;

        float filtL = processTptLowPass (preFilterL, cutoffL, k, ic1L, ic2L);
        float filtR = processTptLowPass (preFilterR, cutoffR, k, ic1R, ic2R);

        // Optional 24 dB/oct resonant ladder-style cascaded 4-pole stage
        if (slope24dB)
        {
            const float k2 = 1.0f / std::clamp (q * 0.85f, 0.55f, 3.2f);
            filtL = processTptLowPass (std::tanh (filtL * 1.15f) / 1.15f, cutoffL, k2, ic1bL, ic2bL);
            filtR = processTptLowPass (std::tanh (filtR * 1.15f) / 1.15f, cutoffR, k2, ic1bR, ic2bR);
        }

        left  = filtL;
        right = filtR;
    }

private:
    inline float nextRand01() noexcept
    {
        wearRng ^= wearRng << 13;
        wearRng ^= wearRng >> 17;
        wearRng ^= wearRng << 5;
        return static_cast<float> (wearRng & 0x00FFFFFFu) / static_cast<float> (0x01000000u);
    }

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
    float biasShelfCoeff = 0.85f;
    float wearSmoothCoeff = 0.999f;

    float ic1L = 0.0f, ic2L = 0.0f, ic1R = 0.0f, ic2R = 0.0f;
    float ic1bL = 0.0f, ic2bL = 0.0f, ic1bR = 0.0f, ic2bR = 0.0f;
    float dcInL = 0.0f, dcOutL = 0.0f, dcInR = 0.0f, dcOutR = 0.0f;
    float lpSplitL = 0.0f, lpSplitR = 0.0f;
    float biasLpL = 0.0f, biasLpR = 0.0f;
    float holdL = 0.0f, holdR = 0.0f;
    float holdPhase = 0.0f;

    uint32_t wearRng = 0x7A9E1234u;
    float wearEnvL = 1.0f, wearEnvR = 1.0f;
    float wearTargetL = 1.0f, wearTargetR = 1.0f;
    int wearCountdown = 0;
};

} // namespace voltagebloom
