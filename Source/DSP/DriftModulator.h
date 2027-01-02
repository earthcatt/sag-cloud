#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace voltagebloom
{

// Drift (Slow Random Pitch Wobble + Stereo Phase Drift + Dimension-D / Juno BBD Chorus):
// - DIM Mode: OFF (0), I (1 = gentle 2-4.5 ms BBD shimmer), II (2 = deeper 2.5-6 ms opposite-phase widening)
class DriftModulator
{
public:
    enum DimMode
    {
        kDimOff = 0,
        kDimI = 1,
        kDimII = 2
    };

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        const int minSize = static_cast<int> (std::ceil (sampleRate * 0.05)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        delayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        delayR.assign (static_cast<size_t> (bufferSize), 0.0f);

        const int dimMin = static_cast<int> (std::ceil (sampleRate * 0.015)) + 16;
        dimBufSize = 1;
        while (dimBufSize < dimMin)
            dimBufSize <<= 1;
        dimBufMask = dimBufSize - 1;
        dimL.assign (static_cast<size_t> (dimBufSize), 0.0f);
        dimR.assign (static_cast<size_t> (dimBufSize), 0.0f);

        noiseFilterCoeffL = std::exp (-6.2831853f * 0.68f / static_cast<float> (sampleRate));
        noiseFilterCoeffR = std::exp (-6.2831853f * (0.68f * 1.031f) / static_cast<float> (sampleRate));

        reset();
    }

    void reset() noexcept
    {
        std::fill (delayL.begin(), delayL.end(), 0.0f);
        std::fill (delayR.begin(), delayR.end(), 0.0f);
        std::fill (dimL.begin(), dimL.end(), 0.0f);
        std::fill (dimR.begin(), dimR.end(), 0.0f);
        writePos = 0;
        dimWritePos = 0;

        wowPhaseL = wowPhaseR = 0.0f;
        flutterPhaseL = flutterPhaseR = 0.0f;
        dimPhase = 0.0f;

        rngL = 0x13579BDFu;
        rngR = 0x2468ACE1u;

        noiseLp1L = noiseLp2L = 0.0f;
        noiseLp1R = noiseLp2R = 0.0f;
        modL = modR = 0.0f;
        pitchRatioL = pitchRatioR = 1.0f;
    }

    inline void advanceModulators (float driftAmount,
                                   float wowRateHz,
                                   float wowDepth,
                                   float flutterRateHz,
                                   float flutterDepth,
                                   float phaseOffsetDeg,
                                   float lrOffsetNorm) noexcept
    {
        constexpr float kTwoPi = 6.28318530717958647692f;
        constexpr float kDegToRad = 0.01745329251994329577f;
        const float invSr = kTwoPi / static_cast<float> (sampleRate);

        const float mismatch = std::clamp (lrOffsetNorm, 0.0f, 1.0f) * 0.062f;
        const float phaseOffRad = std::clamp (phaseOffsetDeg, 0.0f, 180.0f) * kDegToRad;

        const float wowIncL = std::clamp (wowRateHz, 0.05f, 3.0f) * invSr;
        const float wowIncR = wowIncL * (1.0f + mismatch);

        const float fltIncL = std::clamp (flutterRateHz, 1.0f, 12.0f) * invSr;
        const float fltIncR = fltIncL * (1.0f - mismatch * 0.9f);

        wowPhaseL += wowIncL; if (wowPhaseL >= kTwoPi) wowPhaseL -= kTwoPi;
        wowPhaseR += wowIncR; if (wowPhaseR >= kTwoPi) wowPhaseR -= kTwoPi;

        flutterPhaseL += fltIncL; if (flutterPhaseL >= kTwoPi) flutterPhaseL -= kTwoPi;
        flutterPhaseR += fltIncR; if (flutterPhaseR >= kTwoPi) flutterPhaseR -= kTwoPi;

        const float whiteL = nextWhite (rngL) * 18.0f;
        const float whiteR = nextWhite (rngR) * 18.0f;

        noiseLp1L = noiseFilterCoeffL * noiseLp1L + (1.0f - noiseFilterCoeffL) * whiteL;
        noiseLp2L = noiseFilterCoeffL * noiseLp2L + (1.0f - noiseFilterCoeffL) * noiseLp1L;

        noiseLp1R = noiseFilterCoeffR * noiseLp1R + (1.0f - noiseFilterCoeffR) * whiteR;
        noiseLp2R = noiseFilterCoeffR * noiseLp2R + (1.0f - noiseFilterCoeffR) * noiseLp1R;

        const float wD = std::clamp (wowDepth, 0.0f, 1.0f);
        const float fD = std::clamp (flutterDepth, 0.0f, 1.0f);

        const float rawL = (0.65f * std::sin (wowPhaseL) + 0.45f * std::clamp (noiseLp2L, -1.2f, 1.2f)) * wD
                         + 0.25f * std::sin (flutterPhaseL) * fD;

        const float rawR = (0.65f * std::sin (wowPhaseR + phaseOffRad) + 0.45f * std::clamp (noiseLp2R, -1.2f, 1.2f)) * wD
                         + 0.25f * std::sin (flutterPhaseR + phaseOffRad) * fD;

        modL = std::clamp (rawL, -1.0f, 1.0f);
        modR = std::clamp (rawR, -1.0f, 1.0f);

        const float depth = std::clamp (driftAmount, 0.0f, 1.0f);
        pitchRatioL = 1.0f + modL * depth * 0.025f;
        pitchRatioR = 1.0f + modR * depth * 0.025f;
    }

    inline void processDelay (float& left,
                              float& right,
                              float driftAmount,
                              float driftStageMix,
                              int dimMode = kDimOff) noexcept
    {
        delayL[static_cast<size_t> (writePos)] = left;
        delayR[static_cast<size_t> (writePos)] = right;

        const float depth = std::clamp (driftAmount, 0.0f, 1.0f);
        const float baseDelayMs = 12.0f;
        const float excursionMs = 9.5f * depth;

        const float delaySamplesL = (baseDelayMs + modL * excursionMs) * 0.001f * static_cast<float> (sampleRate);
        const float delaySamplesR = (baseDelayMs + modR * excursionMs) * 0.001f * static_cast<float> (sampleRate);

        const float maxD = static_cast<float> (bufferSize - 6);
        float wetL = readCubic (delayL, writePos, bufferMask, std::clamp (delaySamplesL, 2.0f, maxD));
        float wetR = readCubic (delayR, writePos, bufferMask, std::clamp (delaySamplesR, 2.0f, maxD));
        writePos = (writePos + 1) & bufferMask;

        // Dimension-D / Juno-style BBD dual opposite-phase ultra-short delay lines (2-6 ms)
        dimL[static_cast<size_t> (dimWritePos)] = wetL;
        dimR[static_cast<size_t> (dimWritePos)] = wetR;

        if (dimMode != kDimOff)
        {
            constexpr float kTwoPi = 6.28318530717958647692f;
            const float rateHz = (dimMode == kDimII) ? 0.85f : 0.48f;
            dimPhase += kTwoPi * rateHz / static_cast<float> (sampleRate);
            if (dimPhase >= kTwoPi) dimPhase -= kTwoPi;

            // Smooth triangle-like LFO for classic BBD chorus glide
            const float lfo = std::sin (dimPhase);
            const float centerMs = (dimMode == kDimII) ? 4.2f : 3.4f;
            const float depthMs  = (dimMode == kDimII) ? 1.8f : 1.15f;

            const float dL = (centerMs + lfo * depthMs) * 0.001f * static_cast<float> (sampleRate);
            const float dR = (centerMs - lfo * depthMs) * 0.001f * static_cast<float> (sampleRate);

            const float dimMax = static_cast<float> (dimBufSize - 6);
            const float bbdL = readCubic (dimL, dimWritePos, dimBufMask, std::clamp (dL, 2.0f, dimMax));
            const float bbdR = readCubic (dimR, dimWritePos, dimBufMask, std::clamp (dR, 2.0f, dimMax));

            const float bbdMix = (dimMode == kDimII) ? 0.48f : 0.34f;
            // Cross-blend slightly for iconic Dimension-D spatial bloom
            wetL = wetL * (1.0f - bbdMix) + (bbdL * 0.78f + bbdR * 0.22f) * bbdMix;
            wetR = wetR * (1.0f - bbdMix) + (bbdR * 0.78f + bbdL * 0.22f) * bbdMix;
        }
        dimWritePos = (dimWritePos + 1) & dimBufMask;

        const float m = std::clamp (driftStageMix, 0.0f, 1.0f);
        left  = left  * (1.0f - m) + wetL * m;
        right = right * (1.0f - m) + wetR * m;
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

    inline float readCubic (const std::vector<float>& buf, int wPos, int mask, float delaySamples) const noexcept
    {
        const float readIdx = static_cast<float> (wPos) - delaySamples;
        const int i1 = static_cast<int> (std::floor (readIdx));
        const float frac = readIdx - static_cast<float> (i1);

        const float y0 = buf[static_cast<size_t> ((i1 - 1) & mask)];
        const float y1 = buf[static_cast<size_t> (i1 & mask)];
        const float y2 = buf[static_cast<size_t> ((i1 + 1) & mask)];
        const float y3 = buf[static_cast<size_t> ((i1 + 2) & mask)];

        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    double sampleRate = 44100.0;
    std::vector<float> delayL, delayR;
    int bufferSize = 0, bufferMask = 0, writePos = 0;

    std::vector<float> dimL, dimR;
    int dimBufSize = 0, dimBufMask = 0, dimWritePos = 0;
    float dimPhase = 0.0f;

    float wowPhaseL = 0.0f, wowPhaseR = 0.0f;
    float flutterPhaseL = 0.0f, flutterPhaseR = 0.0f;

    float noiseFilterCoeffL = 0.999f, noiseFilterCoeffR = 0.999f;
    float noiseLp1L = 0.0f, noiseLp2L = 0.0f;
    float noiseLp1R = 0.0f, noiseLp2R = 0.0f;

    uint32_t rngL = 0x13579BDFu, rngR = 0x2468ACE1u;

    float modL = 0.0f, modR = 0.0f;
    float pitchRatioL = 1.0f, pitchRatioR = 1.0f;
};

} // namespace voltagebloom
