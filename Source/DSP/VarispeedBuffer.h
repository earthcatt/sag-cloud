#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace voltagebloom
{

// Varispeed / Half-Time Buffer + Reel Inertia Brake + Automation-Driven Vinyl Scratch:
// - Shared pre-allocated stereo circular buffer (~2.5s)
// - Reel Inertia / Brake: physical motor stop/start coasting governed by Mass (0-1)
// - Varispeed: 0.5x / 0.75x / 0.25x, Reverse, Hann Window (ms), exponential Glide Time
// - Vinyl Scratch: Ableton scratchTrigger + scratchPosition, 3 patterns, BPM/free rate, cosine edge
class VarispeedBuffer
{
public:
    enum SpeedRatio
    {
        kHalf = 0,
        kThreeQuarter = 1,
        kQuarter = 2
    };

    enum ScratchPattern
    {
        kRewindDip = 0,
        kBabyScratch = 1,
        kDragStop = 2
    };

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        const int minSize = static_cast<int> (std::ceil (sampleRate * 2.5)) + 64;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        bufL.assign (static_cast<size_t> (bufferSize), 0.0f);
        bufR.assign (static_cast<size_t> (bufferSize), 0.0f);

        mixSmoothCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.025));
        scratchEnvCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.008));
        scratchPosSmoothCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.006));

        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        phaseA = 0.0f;
        phaseB = 0.5f;
        currentRate = 1.0f;
        currentHalfMix = 0.0f;

        prevTrigger = false;
        scratchPhase = 0.0f;
        scratchEnv = 0.0f;
        smoothedScratchDelay = 4.0f;
        prevScratchDelay = 4.0f;
        currentScratchVelocity = 0.0f;
        scratchEngagedFlag = false;
    }

    inline void processSample (float& left,
                               float& right,
                               bool halfTimeEnabled,
                               int speedRatioChoice,
                               float windowMs,
                               bool reverseEnabled,
                               float glideTimeMs,
                               float halfTimeMix,
                               bool brakeEnabled,
                               float reelMass,
                               bool scratchTrigger,
                               float scratchPosition,
                               int scratchPattern,
                               float scratchRate,
                               float scratchDepthMs,
                               float scratchMix) noexcept
    {
        bufL[static_cast<size_t> (writePos)] = left;
        bufR[static_cast<size_t> (writePos)] = right;

        // --- 1. Varispeed / Half-Time + Reel Inertia / Brake ---
        float targetRatio = 1.0f;
        if (brakeEnabled)
        {
            targetRatio = 0.0f; // physical tape brake coasts to a dead stop
        }
        else if (halfTimeEnabled)
        {
            if (speedRatioChoice == kThreeQuarter)
                targetRatio = 0.75f;
            else if (speedRatioChoice == kQuarter)
                targetRatio = 0.25f;
            else
                targetRatio = 0.5f;
        }

        // Reel Mass scales physical coasting time (up to ~1.4s heavy flywheel inertia)
        const float massNorm = std::clamp (reelMass, 0.0f, 1.0f);
        const float baseGlideSec = std::clamp (glideTimeMs, 10.0f, 800.0f) * 0.001f;
        const float effectiveCoastSec = brakeEnabled
            ? (0.08f + massNorm * 1.25f)
            : std::max (baseGlideSec, 0.03f + massNorm * 0.65f);

        const float glideCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (effectiveCoastSec)));
        currentRate = glideCoeff * currentRate + (1.0f - glideCoeff) * targetRatio;

        const bool motorSlowed = (halfTimeEnabled || brakeEnabled || std::abs (currentRate - 1.0f) > 0.002f);
        currentHalfMix = mixSmoothCoeff * currentHalfMix + (1.0f - mixSmoothCoeff) * (motorSlowed ? 1.0f : 0.0f);

        const float winSamples = std::clamp (windowMs, 60.0f, 700.0f) * 0.001f * static_cast<float> (sampleRate);

        const float signedRate = reverseEnabled ? -currentRate : currentRate;
        const float phaseInc = (1.0f - signedRate) / std::max (64.0f, winSamples);
        phaseA += phaseInc;
        while (phaseA >= 1.0f) phaseA -= 1.0f;
        while (phaseA < 0.0f)  phaseA += 1.0f;

        phaseB = phaseA + 0.5f;
        if (phaseB >= 1.0f) phaseB -= 1.0f;

        float varispeedL = left;
        float varispeedR = right;

        if (currentHalfMix > 0.0005f)
        {
            const float delayA = 4.0f + phaseA * winSamples;
            const float delayB = 4.0f + phaseB * winSamples;

            constexpr float kPi = 3.14159265358979323846f;
            const float sA = std::sin (kPi * phaseA);
            const float sB = std::sin (kPi * phaseB);
            const float winA = sA * sA;
            const float winB = sB * sB;

            // Tape motor fades smoothly to silence as speed approaches 0.0 during a full Brake stop
            const float brakeMute = std::clamp (currentRate * 12.0f, 0.0f, 1.0f);
            const float outL = (winA * readCubic (bufL, delayA) + winB * readCubic (bufL, delayB)) * brakeMute;
            const float outR = (winA * readCubic (bufR, delayA) + winB * readCubic (bufR, delayB)) * brakeMute;

            const float effMix = currentHalfMix * (brakeEnabled ? 1.0f : std::clamp (halfTimeMix, 0.0f, 1.0f));
            varispeedL = left * (1.0f - effMix) + outL * effMix;
            varispeedR = right * (1.0f - effMix) + outR * effMix;
        }

        // --- 2. Automation-Driven Vinyl Scratch (Click-Free Cosine Window) ---
        if (scratchTrigger && ! prevTrigger)
            scratchPhase = 0.0f;
        prevTrigger = scratchTrigger;

        const bool manualScrub = (std::abs (scratchPosition) > 0.004f);
        const bool wantScratch = (scratchTrigger || manualScrub);
        scratchEngagedFlag = wantScratch;

        const float targetEnv = wantScratch ? 1.0f : 0.0f;
        scratchEnv = scratchEnvCoeff * scratchEnv + (1.0f - scratchEnvCoeff) * targetEnv;

        if (scratchEnv > 0.0005f)
        {
            const float depthSamples = std::clamp (scratchDepthMs, 20.0f, 250.0f) * 0.001f * static_cast<float> (sampleRate);
            const float rateHz = std::clamp (scratchRate, 0.25f, 4.0f);

            float patternNorm = 0.0f;
            if (scratchTrigger)
            {
                scratchPhase += rateHz / static_cast<float> (sampleRate);
                constexpr float kTwoPi = 6.28318530717958647692f;

                switch (scratchPattern)
                {
                    case kRewindDip:
                    {
                        const float t = std::fmod (scratchPhase, 1.0f);
                        if (t < 0.35f)
                            patternNorm = (t / 0.35f);
                        else if (t < 0.60f)
                            patternNorm = 1.0f;
                        else
                            patternNorm = 1.0f - ((t - 0.60f) / 0.40f);
                        break;
                    }

                    case kBabyScratch:
                    {
                        patternNorm = 0.5f - 0.5f * std::cos (kTwoPi * scratchPhase);
                        break;
                    }

                    case kDragStop:
                    default:
                    {
                        const float t = std::clamp (scratchPhase, 0.0f, 1.0f);
                        patternNorm = 1.0f - (1.0f - t) * (1.0f - t);
                        break;
                    }
                }
            }

            const float posNorm = std::clamp (0.5f - scratchPosition * 0.5f, 0.0f, 1.0f);
            const float combinedNorm = scratchTrigger
                ? std::clamp (patternNorm + scratchPosition * 0.35f, 0.0f, 1.0f)
                : posNorm;

            const float targetDelay = 4.0f + combinedNorm * depthSamples;
            prevScratchDelay = smoothedScratchDelay;
            smoothedScratchDelay = scratchPosSmoothCoeff * smoothedScratchDelay + (1.0f - scratchPosSmoothCoeff) * targetDelay;

            const float deltaDelay = smoothedScratchDelay - prevScratchDelay;
            currentScratchVelocity = std::clamp (-deltaDelay * 1.4f, -1.0f, 1.0f);

            const float maxAllowed = static_cast<float> (bufferSize - 6);
            const float clampedDelay = std::clamp (smoothedScratchDelay, 2.0f, maxAllowed);

            const float scrL = readCubic (bufL, clampedDelay);
            const float scrR = readCubic (bufR, clampedDelay);

            constexpr float kHalfPi = 1.57079632679489661923f;
            const float cosEnv = std::sin (scratchEnv * kHalfPi);
            const float effScrMix = cosEnv * std::clamp (scratchMix, 0.0f, 1.0f);

            left  = varispeedL * (1.0f - effScrMix) + scrL * effScrMix;
            right = varispeedR * (1.0f - effScrMix) + scrR * effScrMix;
        }
        else
        {
            currentScratchVelocity = 0.0f;
            left  = varispeedL;
            right = varispeedR;
        }

        writePos = (writePos + 1) & bufferMask;
    }

    float getCurrentGlideRate() const noexcept { return currentRate; }
    bool  isScratchActive() const noexcept     { return scratchEngagedFlag || scratchEnv > 0.02f; }
    float getScratchVelocity() const noexcept  { return currentScratchVelocity; }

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
    std::vector<float> bufL;
    std::vector<float> bufR;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;

    float phaseA = 0.0f;
    float phaseB = 0.5f;
    float currentRate = 1.0f;
    float mixSmoothCoeff = 0.998f;
    float currentHalfMix = 0.0f;

    bool  prevTrigger = false;
    float scratchPhase = 0.0f;
    float scratchEnv = 0.0f;
    float scratchEnvCoeff = 0.997f;
    float scratchPosSmoothCoeff = 0.996f;
    float smoothedScratchDelay = 4.0f;
    float prevScratchDelay = 4.0f;
    float currentScratchVelocity = 0.0f;
    bool  scratchEngagedFlag = false;
};

} // namespace voltagebloom
