#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sagcloud
{

// Cloud (Tonal Granular Halo + Reverse Swells + Tuned Comb Resonator + Vintage 10-bit Mode):
// - Engine Mode: CLOUD (0), REVERSE (1), RESONATE (2)
// - Tone / Bit-Depth: CLEAN 24 (0) vs VINTAGE 10 (1, subtle H910-style 10-bit quantization/aliasing)
class CloudGranular
{
public:
    static constexpr int kNumGrains = 6;

    enum IntervalMode
    {
        kUnison = 0,
        kOctaves = 1,
        kFifth = 2,
        kOctPlusFifth = 3
    };

    enum EngineMode
    {
        kCloud = 0,
        kReverse = 1,
        kResonate = 2
    };

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        const int minSize = static_cast<int> (std::ceil (sampleRate * 1.15)) + 64;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        recordLength = static_cast<float> (sampleRate * 1.0);
        bufL.assign (static_cast<size_t> (bufferSize), 0.0f);
        bufR.assign (static_cast<size_t> (bufferSize), 0.0f);

        // Pre-allocate 4 tuned comb-filter resonator lines (C2/G2/C3/E3 warm chordal body)
        static constexpr float kResFreqs[4] = { 130.81f, 196.00f, 261.63f, 329.63f };
        for (int c = 0; c < 4; ++c)
        {
            const int len = std::max (32, static_cast<int> (std::round (sampleRate / static_cast<double> (kResFreqs[c]))));
            combL[static_cast<size_t> (c)].assign (static_cast<size_t> (len), 0.0f);
            combR[static_cast<size_t> (c)].assign (static_cast<size_t> (len), 0.0f);
            combPos[static_cast<size_t> (c)] = 0;
        }

        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        for (int c = 0; c < 4; ++c)
        {
            std::fill (combL[static_cast<size_t> (c)].begin(), combL[static_cast<size_t> (c)].end(), 0.0f);
            std::fill (combR[static_cast<size_t> (c)].begin(), combR[static_cast<size_t> (c)].end(), 0.0f);
            combPos[static_cast<size_t> (c)] = 0;
            combLpL[static_cast<size_t> (c)] = 0.0f;
            combLpR[static_cast<size_t> (c)] = 0.0f;
        }

        writePos = 0;
        rngState = 0x5A9C10D3u;
        lastIntervalMode = kOctPlusFifth;
        vintageHoldPhase = 0.0f;
        vintageHoldL = vintageHoldR = 0.0f;

        for (int i = 0; i < kNumGrains; ++i)
        {
            spawnGrain (grains[static_cast<size_t> (i)], i, 260.0f, kOctPlusFifth, 0.65f, 0.0f, 0.0f);
            grains[static_cast<size_t> (i)].currentRate = grains[static_cast<size_t> (i)].targetRate;
            grains[static_cast<size_t> (i)].phase = static_cast<float> (i) / static_cast<float> (kNumGrains);
        }
    }

    inline void processSample (float& left,
                               float& right,
                               float cloudAmount,
                               float cloudStageMix,
                               float driftPitchRatioL,
                               float driftPitchRatioR,
                               float grainSizeMs,
                               int activeGrains,
                               int intervalMode,
                               float stereoSpread,
                               bool freezeEnabled,
                               float scatter,
                               float smear,
                               float skipChance,
                               float glideTimeMs,
                               float activeBpm,
                               int engineMode = kCloud,
                               bool vintage10Bit = false) noexcept
    {
        currentBpm = std::clamp (activeBpm, 40.0f, 240.0f);

        if (! freezeEnabled)
        {
            float recL = left;
            float recR = right;

            // VINTAGE 10: subtle H910-style 10-bit quantization + mild sample-rate hold on pitch buffer
            if (vintage10Bit)
            {
                vintageHoldPhase += 0.62f;
                if (vintageHoldPhase >= 1.0f)
                {
                    vintageHoldPhase -= 1.0f;
                    constexpr float kLevels = 512.0f; // 10-bit signed (-512..+512)
                    vintageHoldL = std::round (recL * kLevels) / kLevels;
                    vintageHoldR = std::round (recR * kLevels) / kLevels;
                }
                recL = vintageHoldL;
                recR = vintageHoldR;
            }

            bufL[static_cast<size_t> (writePos)] = recL;
            bufR[static_cast<size_t> (writePos)] = recR;
        }

        if (intervalMode != lastIntervalMode)
        {
            lastIntervalMode = intervalMode;
            for (int i = 0; i < kNumGrains; ++i)
                grains[static_cast<size_t> (i)].targetRate = pickMusicalRate (intervalMode);
        }

        const float glideSec = std::clamp (glideTimeMs, 10.0f, 800.0f) * 0.001f;
        const float glideCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (glideSec)));

        const int count = std::clamp (activeGrains, 1, kNumGrains);
        float wetL = 0.0f;
        float wetR = 0.0f;

        constexpr float kTwoPi = 6.28318530717958647692f;
        const float smearNorm = std::clamp (smear, 0.0f, 1.0f);
        const float dirSign = (engineMode == kReverse) ? -1.0f : 1.0f;

        for (int i = 0; i < kNumGrains; ++i)
        {
            auto& g = grains[static_cast<size_t> (i)];

            g.phase += g.phaseInc;
            if (g.phase >= 1.0f)
                spawnGrain (g, i, grainSizeMs, intervalMode, stereoSpread, scatter, skipChance);

            if (i >= count)
            {
                g.currentAmp = 0.0f;
                continue;
            }

            g.currentRate = glideCoeff * g.currentRate + (1.0f - glideCoeff) * g.targetRate;

            const float hannWin = 0.5f * (1.0f - std::cos (kTwoPi * g.phase));
            float chopWin = 1.0f;
            if (g.phase < 0.06f)
                chopWin = g.phase / 0.06f;
            else if (g.phase > 0.94f)
                chopWin = (1.0f - g.phase) / 0.06f;

            const float win = chopWin * (1.0f - smearNorm) + hannWin * smearNorm;
            g.currentAmp = win;

            const float rateMod = (i % 2 == 0) ? driftPitchRatioL : driftPitchRatioR;
            g.readPos += static_cast<double> (g.currentRate * rateMod * dirSign);

            while (g.readPos < 0.0)
                g.readPos += static_cast<double> (bufferSize);
            while (g.readPos >= static_cast<double> (bufferSize))
                g.readPos -= static_cast<double> (bufferSize);

            const float sL = readLinear (bufL, g.readPos);
            const float sR = readLinear (bufR, g.readPos);

            wetL += sL * win * g.panL;
            wetR += sR * win * g.panR;
        }

        const float norm = 1.05f / std::sqrt (static_cast<float> (count) + 0.6f);
        wetL *= norm;
        wetR *= norm;

        // RESONATE mode: feed granular halo through subtle tuned 4-comb chordal resonator body
        if (engineMode == kResonate)
        {
            float resL = 0.0f;
            float resR = 0.0f;
            const float fb = 0.72f + smearNorm * 0.16f;
            const float damp = 0.35f;

            for (int c = 0; c < 4; ++c)
            {
                const size_t ci = static_cast<size_t> (c);
                auto& lineL = combL[ci];
                auto& lineR = combR[ci];
                int pos = combPos[ci];

                const float dL = lineL[static_cast<size_t> (pos)];
                const float dR = lineR[static_cast<size_t> (pos)];

                combLpL[ci] = damp * combLpL[ci] + (1.0f - damp) * dL;
                combLpR[ci] = damp * combLpR[ci] + (1.0f - damp) * dR;

                lineL[static_cast<size_t> (pos)] = std::tanh (wetL * 0.35f + combLpL[ci] * fb);
                lineR[static_cast<size_t> (pos)] = std::tanh (wetR * 0.35f + combLpR[ci] * fb);

                if (++pos >= static_cast<int> (lineL.size()))
                    pos = 0;
                combPos[ci] = pos;

                resL += dL * (c % 2 == 0 ? 0.32f : 0.22f);
                resR += dR * (c % 2 == 1 ? 0.32f : 0.22f);
            }

            wetL = wetL * 0.45f + resL * 0.75f;
            wetR = wetR * 0.45f + resR * 0.75f;
        }

        const float effMix = std::clamp (cloudAmount * cloudStageMix, 0.0f, 1.0f);
        left  = left  * (1.0f - effMix * 0.45f) + wetL * effMix;
        right = right * (1.0f - effMix * 0.45f) + wetR * effMix;

        if (! freezeEnabled)
            writePos = (writePos + 1) & bufferMask;
    }

    float getGrainVisualX (int index) const noexcept   { return grains[static_cast<size_t> (index)].visualX; }
    float getGrainVisualAmp (int index) const noexcept { return grains[static_cast<size_t> (index)].currentAmp; }

private:
    struct Grain
    {
        double readPos = 0.0;
        float targetRate = 1.0f;
        float currentRate = 1.0f;
        float phase = 0.0f;
        float phaseInc = 0.0001f;
        float panL = 0.707f;
        float panR = 0.707f;
        float visualX = 0.5f;
        float currentAmp = 0.0f;
    };

    inline float nextRand01() noexcept
    {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return static_cast<float> (rngState & 0x00FFFFFFu) / static_cast<float> (0x01000000u);
    }

    float pickMusicalRate (int intervalMode) noexcept
    {
        const int r = static_cast<int> (nextRand01() * 8.0f) & 7;
        constexpr float kFifthRatio = 1.4983070768766815f;

        switch (intervalMode)
        {
            case kUnison:
                return 1.0f;
            case kOctaves:
            {
                static constexpr float kTable[8] = { 1.0f, 1.0f, 0.5f, 0.5f, 2.0f, 2.0f, 0.5f, 1.0f };
                return kTable[r];
            }
            case kFifth:
            {
                static constexpr float kTable[8] = { 1.0f, 1.0f, kFifthRatio, kFifthRatio, 1.0f, kFifthRatio, 1.0f, kFifthRatio };
                return kTable[r];
            }
            case kOctPlusFifth:
            default:
            {
                static constexpr float kTable[8] = { 1.0f, 1.0f, 0.5f, 0.5f, kFifthRatio, kFifthRatio, 2.0f, 1.0f };
                return kTable[r];
            }
        }
    }

    void spawnGrain (Grain& g,
                     int index,
                     float grainSizeMs,
                     int intervalMode,
                     float stereoSpread,
                     float scatter,
                     float skipChance) noexcept
    {
        g.targetRate = pickMusicalRate (intervalMode);
        if (g.currentRate <= 0.01f)
            g.currentRate = g.targetRate;

        const float scat = std::clamp (scatter, 0.0f, 1.0f);
        const float baseMs = std::clamp (grainSizeMs, 60.0f, 500.0f);

        const float jitterSpan = 0.16f + scat * 0.58f;
        const float durationSec = (baseMs * (1.0f - jitterSpan * 0.45f + nextRand01() * jitterSpan)) * 0.001f;
        const float durationSamples = std::max (64.0f, durationSec * static_cast<float> (sampleRate));
        g.phase = 0.0f;
        g.phaseInc = 1.0f / durationSamples;

        const float extraAdvance = std::max (0.0f, (g.targetRate - 1.0f) * durationSamples) + 64.0f;
        const float maxStartDelay = std::max (extraAdvance + 32.0f, recordLength * 0.92f);

        const float evenNorm = (static_cast<float> (index) + 0.5f) / static_cast<float> (kNumGrains);
        const float posNorm = evenNorm * (1.0f - scat) + nextRand01() * scat;
        float startDelay = extraAdvance + posNorm * (maxStartDelay - extraAdvance);

        if (nextRand01() < std::clamp (skipChance, 0.0f, 1.0f))
        {
            const float sixteenthMs = 15000.0f / std::max (40.0f, currentBpm);
            const float slipMs = (nextRand01() < 0.5f) ? sixteenthMs : (sixteenthMs * 2.0f);
            const float dir = (nextRand01() < 0.5f) ? 1.0f : -1.0f;
            startDelay = std::clamp (startDelay + dir * slipMs * 0.001f * static_cast<float> (sampleRate),
                                     extraAdvance, maxStartDelay);
        }

        double startIdx = static_cast<double> (writePos) - static_cast<double> (startDelay);
        while (startIdx < 0.0)
            startIdx += static_cast<double> (bufferSize);
        g.readPos = startIdx;

        const float spread = std::clamp (stereoSpread, 0.0f, 1.0f);
        const float rawPos = ((static_cast<float> (index) + nextRand01()) / static_cast<float> (kNumGrains)) - 0.5f;
        const float pan = std::clamp (0.5f + rawPos * spread, 0.05f, 0.95f);

        constexpr float kHalfPi = 1.57079632679489661923f;
        g.panL = std::cos (pan * kHalfPi);
        g.panR = std::sin (pan * kHalfPi);

        g.visualX = std::clamp (startDelay / recordLength, 0.05f, 0.95f);
        g.currentAmp = 0.0f;
    }

    inline float readLinear (const std::vector<float>& buf, double pos) const noexcept
    {
        const int i0 = static_cast<int> (std::floor (pos));
        const float frac = static_cast<float> (pos - static_cast<double> (i0));
        const float y0 = buf[static_cast<size_t> (i0 & bufferMask)];
        const float y1 = buf[static_cast<size_t> ((i0 + 1) & bufferMask)];
        return y0 + frac * (y1 - y0);
    }

    double sampleRate = 44100.0;
    std::vector<float> bufL;
    std::vector<float> bufR;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;
    float recordLength = 44100.0f;

    std::array<std::vector<float>, 4> combL;
    std::array<std::vector<float>, 4> combR;
    std::array<int, 4> combPos {};
    std::array<float, 4> combLpL {};
    std::array<float, 4> combLpR {};

    int lastIntervalMode = kOctPlusFifth;
    float currentBpm = 120.0f;
    float vintageHoldPhase = 0.0f;
    float vintageHoldL = 0.0f, vintageHoldR = 0.0f;
    std::array<Grain, kNumGrains> grains {};
    uint32_t rngState = 0x5A9C10D3u;
};

} // namespace sagcloud
