#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace sagcloud
{

// Shared "Sag" Engine with 3 Power Supply Modes (Zero Noise Floor):
// - BATTERY (0): Slow, syrupy pitch sag and soft-knee compression
// - DIODE GLUE (1): Faster harmonic leveling + subtle transformer low-mid bump (60-120 Hz)
// - BROWNOUT AC (2): Heavy voltage droop with asymmetric power-starved sag
class SagEngine
{
public:
    enum PowerMode
    {
        kBattery = 0,
        kDiodeGlue = 1,
        kBrownoutAC = 2
    };

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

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

        // Low-mid transformer bump filter (~90 Hz band) for DIODE GLUE
        xformLpCoeff = std::exp (-6.2831853f * 125.0f / static_cast<float> (sampleRate));
        xformHpCoeff = std::exp (-6.2831853f * 55.0f / static_cast<float> (sampleRate));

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
        xformLpL = xformLpR = 0.0f;
        xformHpL = xformHpR = 0.0f;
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
                               float chokeRatio,
                               int powerMode = kBattery) noexcept
    {
        const float peak = std::max (std::abs (left), std::abs (right));
        const float sq = 0.5f * (left * left + right * right);

        rmsSq = rmsCoeff * rmsSq + (1.0f - rmsCoeff) * sq;
        const float rms = std::sqrt (std::max (0.0f, rmsSq));
        const float detector = (powerMode == kDiodeGlue) ? (0.45f * rms + 0.55f * peak) : (0.65f * rms + 0.35f * peak);

        // DIODE GLUE reacts faster; BROWNOUT AC droops deeper and recovers lazily
        float atk = attackCoeff;
        float rel = releaseCoeff;
        if (powerMode == kDiodeGlue)
        {
            atk = atk * atk;
            rel = std::pow (rel, 1.6f);
        }
        else if (powerMode == kBrownoutAC)
        {
            rel = std::sqrt (rel);
        }

        if (detector > envState)
            envState = atk * envState + (1.0f - atk) * detector;
        else
            envState = rel * envState + (1.0f - rel) * detector;

        const float threshold = (powerMode == kBrownoutAC) ? 0.045f : 0.06f;
        const float over = std::max (0.0f, envState - threshold);
        const float knee = over / (over + 0.22f);
        const float modeGain = (powerMode == kBrownoutAC) ? 1.65f : 1.45f;
        const float sagIntensity = std::clamp (knee * sagAmount * modeGain, 0.0f, 1.0f);
        currentSagDisplay = sagIntensity;

        delayL[static_cast<size_t> (writePos)] = left;
        delayR[static_cast<size_t> (writePos)] = right;

        // DIODE GLUE keeps pitch subtler (0.35x); BROWNOUT AC exaggerates droop (1.25x)
        const float pitchModeScale = (powerMode == kDiodeGlue) ? 0.35f : (powerMode == kBrownoutAC ? 1.25f : 1.0f);
        const float centsNorm = std::clamp (pitchDepthCents, 0.0f, 150.0f) / 100.0f;
        const float maxDelayMs = 42.0f * centsNorm * pitchModeScale;
        const float targetDelaySamples = 4.0f + sagIntensity * (maxDelayMs * 0.001f * static_cast<float> (sampleRate));
        smoothedDelaySamples = delaySmoothCoeff * smoothedDelaySamples + (1.0f - delaySmoothCoeff) * targetDelaySamples;

        const float maxAllowedDelay = static_cast<float> (bufferSize - 6);
        const float clampedDelay = std::clamp (smoothedDelaySamples, 2.0f, maxAllowedDelay);

        float outL = readCubic (delayL, clampedDelay);
        float outR = readCubic (delayR, clampedDelay);
        writePos = (writePos + 1) & bufferMask;

        const float chokeStrength = 0.25f + std::clamp (chokeRatio, 0.0f, 1.0f) * (powerMode == kDiodeGlue ? 1.75f : 1.45f);
        const float chokeGain = 1.0f / (1.0f + sagIntensity * chokeStrength);
        const float makeup = 1.0f + sagAmount * (0.14f + chokeRatio * 0.16f);
        const float finalGain = chokeGain * makeup;

        const float drive = 1.0f + sagIntensity * (0.35f + chokeRatio * (powerMode == kBrownoutAC ? 0.95f : 0.65f));
        const float norm = 1.0f / std::tanh (drive);

        if (powerMode == kBrownoutAC)
        {
            const float asym = sagIntensity * 0.12f;
            outL = (std::tanh ((outL * finalGain + asym) * drive) - std::tanh (asym * drive)) * norm;
            outR = (std::tanh ((outR * finalGain + asym) * drive) - std::tanh (asym * drive)) * norm;
        }
        else
        {
            outL = std::tanh (outL * finalGain * drive) * norm;
            outR = std::tanh (outR * finalGain * drive) * norm;
        }

        // DIODE GLUE: subtle transformer low-mid bump (60-120 Hz)
        if (powerMode == kDiodeGlue && sagAmount > 0.005f)
        {
            xformLpL = xformLpCoeff * xformLpL + (1.0f - xformLpCoeff) * outL;
            xformHpL = xformHpCoeff * xformHpL + (1.0f - xformHpCoeff) * xformLpL;
            const float bandL = xformLpL - xformHpL;

            xformLpR = xformLpCoeff * xformLpR + (1.0f - xformLpCoeff) * outR;
            xformHpR = xformHpCoeff * xformHpR + (1.0f - xformHpCoeff) * xformLpR;
            const float bandR = xformLpR - xformHpR;

            const float bump = 0.28f * sagAmount;
            outL += bandL * bump;
            outR += bandR * bump;
        }

        left = outL;
        right = outR;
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

    float xformLpCoeff = 0.98f;
    float xformHpCoeff = 0.99f;
    float xformLpL = 0.0f, xformLpR = 0.0f;
    float xformHpL = 0.0f, xformHpR = 0.0f;

    float rmsSq = 0.0f;
    float envState = 0.0f;
    float smoothedDelaySamples = 4.0f;
    float currentSagDisplay = 0.0f;
};

} // namespace sagcloud
