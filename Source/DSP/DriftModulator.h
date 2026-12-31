#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sagcloud
{

// Drift (Slow Random Pitch Wobble):
// - Combines slow sine wow LFO + subtle flutter + low-frequency filtered random noise
// - Modulates both the main stereo tape delay line AND exposes pitch-ratio wobble for Cloud grains
// - Hardcodes ±3.1% L/R analog component rate mismatch for organic stereo width
class DriftModulator
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        // 45 ms power-of-2 stereo delay line for tape wow/flutter
        const int minSize = static_cast<int> (std::ceil (sampleRate * 0.045)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        delayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        delayR.assign (static_cast<size_t> (bufferSize), 0.0f);

        // Two-pole smoothing for lazy random walk (~0.7 Hz cutoff)
        noiseFilterCoeffL = std::exp (-6.2831853f * 0.68f / static_cast<float> (sampleRate));
        // Hardcoded +3.1% analog component mismatch on Right channel
        noiseFilterCoeffR = std::exp (-6.2831853f * (0.68f * 1.031f) / static_cast<float> (sampleRate));

        wowIncL = 6.2831853f * 0.34f / static_cast<float> (sampleRate);
        wowIncR = 6.2831853f * (0.34f * 1.031f) / static_cast<float> (sampleRate);

        flutterIncL = 6.2831853f * 3.15f / static_cast<float> (sampleRate);
        flutterIncR = 6.2831853f * (3.15f * 0.972f) / static_cast<float> (sampleRate);

        reset();
    }

    void reset() noexcept
    {
        std::fill (delayL.begin(), delayL.end(), 0.0f);
        std::fill (delayR.begin(), delayR.end(), 0.0f);
        writePos = 0;

        wowPhaseL = 0.0f;
        wowPhaseR = 1.17f; // slight organic phase offset
        flutterPhaseL = 0.0f;
        flutterPhaseR = 2.09f;

        rngL = 0x13579BDFu;
        rngR = 0x2468ACE1u;

        noiseLp1L = noiseLp2L = 0.0f;
        noiseLp1R = noiseLp2R = 0.0f;
        modL = modR = 0.0f;
        prevModL = prevModR = 0.0f;
        pitchRatioL = pitchRatioR = 1.0f;
    }

    // Advances internal LFOs/filtered noise once per sample.
    // Call before CloudGranular so Cloud grains can read getGrainPitchRatioL/R().
    inline void advanceModulators (float driftAmount) noexcept
    {
        constexpr float kTwoPi = 6.28318530717958647692f;

        wowPhaseL += wowIncL;
        if (wowPhaseL >= kTwoPi) wowPhaseL -= kTwoPi;
        wowPhaseR += wowIncR;
        if (wowPhaseR >= kTwoPi) wowPhaseR -= kTwoPi;

        flutterPhaseL += flutterIncL;
        if (flutterPhaseL >= kTwoPi) flutterPhaseL -= kTwoPi;
        flutterPhaseR += flutterIncR;
        if (flutterPhaseR >= kTwoPi) flutterPhaseR -= kTwoPi;

        // Low-frequency filtered random noise (scaled up to compensate for narrow bandwidth)
        const float whiteL = nextWhite (rngL) * 18.0f;
        const float whiteR = nextWhite (rngR) * 18.0f;

        noiseLp1L = noiseFilterCoeffL * noiseLp1L + (1.0f - noiseFilterCoeffL) * whiteL;
        noiseLp2L = noiseFilterCoeffL * noiseLp2L + (1.0f - noiseFilterCoeffL) * noiseLp1L;

        noiseLp1R = noiseFilterCoeffR * noiseLp1R + (1.0f - noiseFilterCoeffR) * whiteR;
        noiseLp2R = noiseFilterCoeffR * noiseLp2R + (1.0f - noiseFilterCoeffR) * noiseLp1R;

        const float rawL = 0.55f * std::sin (wowPhaseL)
                         + 0.12f * std::sin (flutterPhaseL)
                         + 0.55f * std::clamp (noiseLp2L, -1.2f, 1.2f);

        const float rawR = 0.55f * std::sin (wowPhaseR)
                         + 0.12f * std::sin (flutterPhaseR)
                         + 0.55f * std::clamp (noiseLp2R, -1.2f, 1.2f);

        prevModL = modL;
        prevModR = modR;
        modL = std::clamp (rawL, -1.0f, 1.0f);
        modR = std::clamp (rawR, -1.0f, 1.0f);

        // Gentle pitch wobble ratio for Cloud grain read heads (±2.5% max at full drift)
        const float depth = std::clamp (driftAmount, 0.0f, 1.0f);
        pitchRatioL = 1.0f + modL * depth * 0.025f;
        pitchRatioR = 1.0f + modR * depth * 0.025f;
    }

    // Applies main tape wow/flutter delay modulation to stereo audio
    inline void processDelay (float& left, float& right, float driftAmount) noexcept
    {
        delayL[static_cast<size_t> (writePos)] = left;
        delayR[static_cast<size_t> (writePos)] = right;

        const float depth = std::clamp (driftAmount, 0.0f, 1.0f);
        const float baseDelayMs = 11.0f;
        const float excursionMs = 8.5f * depth;

        const float delaySamplesL = (baseDelayMs + modL * excursionMs) * 0.001f * static_cast<float> (sampleRate);
        const float delaySamplesR = (baseDelayMs + modR * excursionMs) * 0.001f * static_cast<float> (sampleRate);

        left = readCubic (delayL, std::max (2.0f, delaySamplesL));
        right = readCubic (delayR, std::max (2.0f, delaySamplesR));

        writePos = (writePos + 1) & bufferMask;
    }

    float getGrainPitchRatioL() const noexcept { return pitchRatioL; }
    float getGrainPitchRatioR() const noexcept { return pitchRatioR; }
    float getVisualModX() const noexcept { return modL; }
    float getVisualModY() const noexcept { return modR; }

private:
    inline float nextWhite (uint32_t& state) noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (static_cast<float> (state & 0x00FFFFFFu) / static_cast<float> (0x00800000u)) - 1.0f;
    }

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

    float wowPhaseL = 0.0f, wowPhaseR = 1.17f;
    float flutterPhaseL = 0.0f, flutterPhaseR = 2.09f;
    float wowIncL = 0.0f, wowIncR = 0.0f;
    float flutterIncL = 0.0f, flutterIncR = 0.0f;

    float noiseFilterCoeffL = 0.999f;
    float noiseFilterCoeffR = 0.999f;
    float noiseLp1L = 0.0f, noiseLp2L = 0.0f;
    float noiseLp1R = 0.0f, noiseLp2R = 0.0f;

    uint32_t rngL = 0x13579BDFu;
    uint32_t rngR = 0x2468ACE1u;

    float modL = 0.0f, modR = 0.0f;
    float prevModL = 0.0f, prevModR = 0.0f;
    float pitchRatioL = 1.0f, pitchRatioR = 1.0f;
};

} // namespace sagcloud
