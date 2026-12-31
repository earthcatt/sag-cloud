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
// - Spawns 6 overlapping Hann-windowed grains reading from the buffer
// - Playback rates locked strictly to musical intervals: 0, -12, +12, or +7 semitones
// - Supports slow pitch wobble modulation from DriftModulator
class CloudGranular
{
public:
    static constexpr int kNumGrains = 6;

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

        // Stagger initial grain phases so all 6 grains overlap continuously
        for (int i = 0; i < kNumGrains; ++i)
        {
            spawnGrain (grains[static_cast<size_t> (i)], i);
            grains[static_cast<size_t> (i)].phase = static_cast<float> (i) / static_cast<float> (kNumGrains);
        }
    }

    inline void processSample (float& left,
                               float& right,
                               float cloudMix,
                               float driftPitchRatioL,
                               float driftPitchRatioR) noexcept
    {
        // Continuously record incoming stereo signal into the 1.0s circular buffer
        bufL[static_cast<size_t> (writePos)] = left;
        bufR[static_cast<size_t> (writePos)] = right;

        float wetL = 0.0f;
        float wetR = 0.0f;

        constexpr float kTwoPi = 6.28318530717958647692f;

        for (int i = 0; i < kNumGrains; ++i)
        {
            auto& g = grains[static_cast<size_t> (i)];

            g.phase += g.phaseInc;
            if (g.phase >= 1.0f)
                spawnGrain (g, i);

            // Hann window for smooth, click-free overlap
            const float win = 0.5f * (1.0f - std::cos (kTwoPi * g.phase));
            g.currentAmp = win;

            // Advance read position with musical interval rate + gentle drift wobble
            const float rateMod = (i % 2 == 0) ? driftPitchRatioL : driftPitchRatioR;
            g.readPos += static_cast<double> (g.rate * rateMod);

            // Keep read position wrapped safely inside the circular buffer
            while (g.readPos < 0.0)
                g.readPos += static_cast<double> (bufferSize);
            while (g.readPos >= static_cast<double> (bufferSize))
                g.readPos -= static_cast<double> (bufferSize);

            const float sL = readLinear (bufL, g.readPos);
            const float sR = readLinear (bufR, g.readPos);

            wetL += sL * win * g.panL;
            wetR += sR * win * g.panR;
        }

        // Normalize 6 overlapping Hann grains (~sum of windows ~ 3.0)
        constexpr float kNorm = 0.42f;
        wetL *= kNorm;
        wetR *= kNorm;

        // Blend dry and tonal cloud halo
        const float mix = std::clamp (cloudMix, 0.0f, 1.0f);
        left = left * (1.0f - mix * 0.45f) + wetL * mix;
        right = right * (1.0f - mix * 0.45f) + wetR * mix;

        writePos = (writePos + 1) & bufferMask;
    }

    // Normalized visual telemetry for CRT grain particles
    float getGrainVisualX (int index) const noexcept
    {
        const auto& g = grains[static_cast<size_t> (index)];
        return g.visualX;
    }

    float getGrainVisualAmp (int index) const noexcept
    {
        const auto& g = grains[static_cast<size_t> (index)];
        return g.currentAmp;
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

    void spawnGrain (Grain& g, int index) noexcept
    {
        // Strictly musical intervals: 0, -12, +12, +7 semitones
        // Weighted toward warm unison/octave-down with sparkling fifths and octave-up shimmer
        static constexpr float kMusicalRates[8] = {
            1.0f,               // 0 st
            1.0f,               // 0 st
            0.5f,               // -12 st
            0.5f,               // -12 st
            1.4983070768766815f,// +7 st (perfect 5th)
            1.4983070768766815f,// +7 st
            2.0f,               // +12 st
            1.0f                // 0 st
        };

        const int pick = static_cast<int> (nextRand01() * 8.0f) & 7;
        g.rate = kMusicalRates[pick];

        // Grain duration between 190 ms and 380 ms for lush ambient halo
        const float durationSec = 0.19f + nextRand01() * 0.19f;
        const float durationSamples = std::max (64.0f, durationSec * static_cast<float> (sampleRate));
        g.phase = 0.0f;
        g.phaseInc = 1.0f / durationSamples;

        // Ensure fast grains (+7 / +12 st) start far enough behind writePos so they never overtake it
        const float extraAdvance = std::max (0.0f, (g.rate - 1.0f) * durationSamples) + 64.0f;
        const float maxStartDelay = std::max (extraAdvance + 32.0f, recordLength * 0.92f);
        const float startDelay = extraAdvance + nextRand01() * (maxStartDelay - extraAdvance);

        double startIdx = static_cast<double> (writePos) - static_cast<double> (startDelay);
        while (startIdx < 0.0)
            startIdx += static_cast<double> (bufferSize);
        g.readPos = startIdx;

        // Gentle organic stereo pan placement
        const float pan = 0.2f + 0.6f * ((static_cast<float> (index) + nextRand01()) / static_cast<float> (kNumGrains));
        constexpr float kHalfPi = 1.57079632679489661923f;
        g.panL = std::cos (pan * kHalfPi);
        g.panR = std::sin (pan * kHalfPi);

        // Normalized position for CRT grain particle rendering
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
