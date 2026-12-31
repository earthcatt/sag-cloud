#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sagcloud
{

// Cloud (Tonal Granular Halo):
// - Maintains a ~1.0-second stereo circular RAM buffer continuously recording incoming signal
// - Supports FREEZE latch (halts recording so captured buffer loops as an ambient bed)
// - Spawns up to 6 overlapping Hann-windowed grains with configurable size, density, stereo spread,
//   and musical interval lock mode: Unison, Octaves ±12, Fifth +7, or Oct + Fifth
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

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        // ~1.0+ second power-of-2 stereo circular RAM buffer
        const int minSize = static_cast<int> (std::ceil (sampleRate * 1.15)) + 64;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        recordLength = static_cast<float> (sampleRate * 1.0);
        bufL.assign (static_cast<size_t> (bufferSize), 0.0f);
        bufR.assign (static_cast<size_t> (bufferSize), 0.0f);

        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        rngState = 0x5A9C10D3u;

        for (int i = 0; i < kNumGrains; ++i)
        {
            spawnGrain (grains[static_cast<size_t> (i)], i, 260.0f, kOctPlusFifth, 0.65f);
            grains[static_cast<size_t> (i)].phase = static_cast<float> (i) / static_cast<float> (kNumGrains);
        }
    }

    inline void processSample (float& left,
                               float& right,
                               float cloudMix,
                               float driftPitchRatioL,
                               float driftPitchRatioR,
                               float grainSizeMs,
                               int activeGrains,
                               int intervalMode,
                               float stereoSpread,
                               bool freezeEnabled) noexcept
    {
        // Continuously record into the 1.0s circular RAM buffer unless FREEZE is latched
        if (! freezeEnabled)
        {
            bufL[static_cast<size_t> (writePos)] = left;
            bufR[static_cast<size_t> (writePos)] = right;
        }

        const int count = std::clamp (activeGrains, 1, kNumGrains);
        float wetL = 0.0f;
        float wetR = 0.0f;

        constexpr float kTwoPi = 6.28318530717958647692f;

        for (int i = 0; i < kNumGrains; ++i)
        {
            auto& g = grains[static_cast<size_t> (i)];

            g.phase += g.phaseInc;
            if (g.phase >= 1.0f)
                spawnGrain (g, i, grainSizeMs, intervalMode, stereoSpread);

            if (i >= count)
            {
                g.currentAmp = 0.0f;
                continue;
            }

            const float win = 0.5f * (1.0f - std::cos (kTwoPi * g.phase));
            g.currentAmp = win;

            const float rateMod = (i % 2 == 0) ? driftPitchRatioL : driftPitchRatioR;
            g.readPos += static_cast<double> (g.rate * rateMod);

            while (g.readPos < 0.0)
                g.readPos += static_cast<double> (bufferSize);
            while (g.readPos >= static_cast<double> (bufferSize))
                g.readPos -= static_cast<double> (bufferSize);

            const float sL = readLinear (bufL, g.readPos);
            const float sR = readLinear (bufR, g.readPos);

            wetL += sL * win * g.panL;
            wetR += sR * win * g.panR;
        }

        // Normalize smoothly by active grain count
        const float norm = 1.05f / std::sqrt (static_cast<float> (count) + 0.6f);
        wetL *= norm;
        wetR *= norm;

        const float mix = std::clamp (cloudMix, 0.0f, 1.0f);
        left = left * (1.0f - mix * 0.45f) + wetL * mix;
        right = right * (1.0f - mix * 0.45f) + wetR * mix;

        if (! freezeEnabled)
            writePos = (writePos + 1) & bufferMask;
    }

    float getGrainVisualX (int index) const noexcept
    {
        return grains[static_cast<size_t> (index)].visualX;
    }

    float getGrainVisualAmp (int index) const noexcept
    {
        return grains[static_cast<size_t> (index)].currentAmp;
    }

private:
    struct Grain
    {
        double readPos = 0.0;
        float rate = 1.0f;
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
        constexpr float kFifthRatio = 1.4983070768766815f; // +7 semitones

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

    void spawnGrain (Grain& g, int index, float grainSizeMs, int intervalMode, float stereoSpread) noexcept
    {
        g.rate = pickMusicalRate (intervalMode);

        // Grain duration centered around grainSizeMs (±20% organic variation)
        const float baseMs = std::clamp (grainSizeMs, 60.0f, 500.0f);
        const float durationSec = (baseMs * (0.82f + nextRand01() * 0.36f)) * 0.001f;
        const float durationSamples = std::max (64.0f, durationSec * static_cast<float> (sampleRate));
        g.phase = 0.0f;
        g.phaseInc = 1.0f / durationSamples;

        const float extraAdvance = std::max (0.0f, (g.rate - 1.0f) * durationSamples) + 64.0f;
        const float maxStartDelay = std::max (extraAdvance + 32.0f, recordLength * 0.92f);
        const float startDelay = extraAdvance + nextRand01() * (maxStartDelay - extraAdvance);

        double startIdx = static_cast<double> (writePos) - static_cast<double> (startDelay);
        while (startIdx < 0.0)
            startIdx += static_cast<double> (bufferSize);
        g.readPos = startIdx;

        // Stereo spread: 0.0 = centered mono, 1.0 = wide stereo field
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

    std::array<Grain, kNumGrains> grains {};
    uint32_t rngState = 0x5A9C10D3u;
};

} // namespace sagcloud
