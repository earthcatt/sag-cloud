#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace sagcloud
{

// Shared "Sag" Engine:
// - Smooth RMS/peak hybrid envelope follower on stereo input
// - Dynamically modulates a short cubic-interpolated stereo delay line to dip global pitch
//   when loudness increases (dying 4-track battery/power supply sag)
// - Applies gentle soft-knee voltage compression/choking
class SagEngine
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        // 120 ms max sag delay buffer (power of 2 for fast bitmasking)
        const int minSize = static_cast<int> (std::ceil (sampleRate * 0.12)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        delayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        delayR.assign (static_cast<size_t> (bufferSize), 0.0f);
        writePos = 0;

        rmsCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.035));
        delaySmoothCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.042));

        updateTimeConstants (12.0f, 240.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (delayL.begin(), delayL.end(), 0.0f);
        std::fill (delayR.begin(), delayR.end(), 0.0f);
        writePos = 0;
        rmsSq = 0.0f;
        envState = 0.0f;
        smoothedDelaySamples = 4.0f;
        currentSagDisplay = 0.0f;
    }

    inline void updateTimeConstants (float attackMs, float releaseMs) noexcept
    {
        const float atkSec = std::clamp (attackMs, 1.0f, 200.0f) * 0.001f;
        const float relSec = std::clamp (releaseMs, 20.0f, 1500.0f) * 0.001f;
        attackCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (atkSec)));
        releaseCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (relSec)));
    }

    inline void processSample (float& left,
                               float& right,
                               float sagAmount,
                               float pitchDepthCents,
                               float chokeRatio) noexcept
    {
        // Hybrid stereo peak + RMS detector
        const float peak = std::max (std::abs (left), std::abs (right));
        const float sq = 0.5f * (left * left + right * right);

        rmsSq = rmsCoeff * rmsSq + (1.0f - rmsCoeff) * sq;
        const float rms = std::sqrt (std::max (0.0f, rmsSq));
        const float detector = 0.65f * rms + 0.35f * peak;

        // Smooth attack/release envelope
        if (detector > envState)
            envState = attackCoeff * envState + (1.0f - attackCoeff) * detector;
        else
            envState = releaseCoeff * envState + (1.0f - releaseCoeff) * detector;

        // Soft-knee sag drive curve (engages gently above ~-24 dB)
        const float threshold = 0.06f;
        const float over = std::max (0.0f, envState - threshold);
        const float knee = over / (over + 0.22f);
        const float sagIntensity = std::clamp (knee * sagAmount * 1.45f, 0.0f, 1.0f);
        currentSagDisplay = sagIntensity;

        // Write input into circular delay buffer
        delayL[static_cast<size_t> (writePos)] = left;
        delayR[static_cast<size_t> (writePos)] = right;

        // Pitch depth (cents) scales max delay excursion smoothly (up to ~65 ms at 150 cents)
        const float centsNorm = std::clamp (pitchDepthCents, 0.0f, 150.0f) / 100.0f;
        const float maxDelayMs = 42.0f * centsNorm;
        const float targetDelaySamples = 4.0f + sagIntensity * (maxDelayMs * 0.001f * static_cast<float> (sampleRate));
        smoothedDelaySamples = delaySmoothCoeff * smoothedDelaySamples + (1.0f - delaySmoothCoeff) * targetDelaySamples;

        const float maxAllowedDelay = static_cast<float> (bufferSize - 6);
        const float clampedDelay = std::clamp (smoothedDelaySamples, 2.0f, maxAllowedDelay);

        const float delayedL = readCubic (delayL, clampedDelay);
        const float delayedR = readCubic (delayR, clampedDelay);

        writePos = (writePos + 1) & bufferMask;

        // Soft-knee voltage choking / compression scaled by chokeRatio
        const float chokeStrength = 0.25f + std::clamp (chokeRatio, 0.0f, 1.0f) * 1.45f;
        const float chokeGain = 1.0f / (1.0f + sagIntensity * chokeStrength);
        const float makeup = 1.0f + sagAmount * (0.14f + chokeRatio * 0.16f);
        const float finalGain = chokeGain * makeup;

        // Subtle power-starved soft saturation when sagging hard
        const float drive = 1.0f + sagIntensity * (0.35f + chokeRatio * 0.65f);
        const float norm = 1.0f / std::tanh (drive);
        left = std::tanh (delayedL * finalGain * drive) * norm;
        right = std::tanh (delayedR * finalGain * drive) * norm;
    }

    float getCurrentSagIntensity() const noexcept { return currentSagDisplay; }

private:
    inline float readCubic (const std::vector<float>& buf, float delaySamples) const noexcept
    {
        const float readIdx = static_cast<float> (writePos) - delaySamples;
        const int i1 = static_cast<int> (std::floor (readIdx));
        const float frac = readIdx - static_cast<float> (i1);

        const float y0 = buf[static_cast<size_t> ((i1 - 1) & bufferMask)];
        const float y1 = buf[static_cast<size_t> (i1 & bufferMask)];
        const float y2 = buf[static_cast<size_t> ((i1 + 1) & bufferMask)];
        const float y3 = buf[static_cast<size_t> ((i1 + 2) & bufferMask)];

        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    double sampleRate = 44100.0;
    std::vector<float> delayL;
    std::vector<float> delayR;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;

    float attackCoeff = 0.99f;
    float releaseCoeff = 0.999f;
    float rmsCoeff = 0.99f;
    float delaySmoothCoeff = 0.995f;

    float rmsSq = 0.0f;
    float envState = 0.0f;
    float smoothedDelaySamples = 4.0f;
    float currentSagDisplay = 0.0f;
};

} // namespace sagcloud
