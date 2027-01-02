#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace voltagebloom
{

// Dual-Mode Magnetic Print-Through (Lookahead Pre-Echo):
// - TRACK mode (0 ms latency): clean bypass
// - MIX mode (120 ms lookahead): delays main stereo signal by lookaheadSamples while extracting
//   sharp transients (max(0, envFast - envSlow)), filtering them through a dark ~1.8 kHz LPF and
//   3 chained allpass diffusers, and injecting the smeared ghost `preEchoTime` ms BEFORE the main signal.
// - Zero heap allocations in processSample(), zero noise floor.
class PrintThroughPreEcho
{
public:
    static constexpr float kLookaheadSeconds = 0.120f; // 120 ms

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);
        lookaheadSamples = static_cast<int> (std::round (sampleRate * static_cast<double> (kLookaheadSeconds)));

        const int minSize = lookaheadSamples + static_cast<int> (std::ceil (sampleRate * 0.04)) + 32;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        mainDelayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        mainDelayR.assign (static_cast<size_t> (bufferSize), 0.0f);
        ghostDelayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        ghostDelayR.assign (static_cast<size_t> (bufferSize), 0.0f);

        // Pre-allocate 3 chained Schroeder allpass diffusers (~11 ms, 17 ms, 23 ms)
        static constexpr float kApMs[3] = { 11.3f, 17.1f, 23.7f };
        for (int i = 0; i < 3; ++i)
        {
            const int len = std::max (16, static_cast<int> (std::round (sampleRate * (kApMs[i] * 0.001))));
            apL[static_cast<size_t> (i)].assign (static_cast<size_t> (len), 0.0f);
            apR[static_cast<size_t> (i)].assign (static_cast<size_t> (len), 0.0f);
            apPos[static_cast<size_t> (i)] = 0;
        }

        fastEnvCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.003)); // 3 ms fast transient
        slowEnvCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.045)); // 45 ms slow body
        reset();
    }

    void reset() noexcept
    {
        std::fill (mainDelayL.begin(), mainDelayL.end(), 0.0f);
        std::fill (mainDelayR.begin(), mainDelayR.end(), 0.0f);
        std::fill (ghostDelayL.begin(), ghostDelayL.end(), 0.0f);
        std::fill (ghostDelayR.begin(), ghostDelayR.end(), 0.0f);
        for (int i = 0; i < 3; ++i)
        {
            std::fill (apL[static_cast<size_t> (i)].begin(), apL[static_cast<size_t> (i)].end(), 0.0f);
            std::fill (apR[static_cast<size_t> (i)].begin(), apR[static_cast<size_t> (i)].end(), 0.0f);
            apPos[static_cast<size_t> (i)] = 0;
        }
        writePos = 0;
        envFast = envSlow = 0.0f;
        lp1L = lp2L = lp1R = lp2R = 0.0f;
    }

    int getLookaheadSamples() const noexcept { return lookaheadSamples; }

    inline void processSample (float& left,
                               float& right,
                               bool mixLookaheadMode,
                               float preEchoBleed,
                               float preEchoTimeMs) noexcept
    {
        if (! mixLookaheadMode)
            return;

        // Store incoming dry-side audio in lookahead buffer
        mainDelayL[static_cast<size_t> (writePos)] = left;
        mainDelayR[static_cast<size_t> (writePos)] = right;

        // 1. Sharp transient extractor: max(0, envFast - envSlow)
        const float peak = std::max (std::abs (left), std::abs (right));
        envFast = fastEnvCoeff * envFast + (1.0f - fastEnvCoeff) * peak;
        envSlow = slowEnvCoeff * envSlow + (1.0f - slowEnvCoeff) * peak;
        const float transGate = std::clamp ((envFast - envSlow) * 6.5f, 0.0f, 1.0f);

        float gL = left  * transGate;
        float gR = right * transGate;

        // 2. Dark low-pass filter (~1.8 kHz)
        gL = processDarkLpf (gL, 1800.0f, lp1L, lp2L);
        gR = processDarkLpf (gR, 1800.0f, lp1R, lp2R);

        // 3. 3 chained allpass diffusers for smeared magnetic tape print-through
        constexpr float kApGain = 0.56f;
        for (int i = 0; i < 3; ++i)
        {
            const size_t idx = static_cast<size_t> (i);
            auto& bufL = apL[idx];
            auto& bufR = apR[idx];
            int pos = apPos[idx];

            const float dL = bufL[static_cast<size_t> (pos)];
            const float vL = gL + dL * kApGain;
            bufL[static_cast<size_t> (pos)] = vL;
            gL = dL - vL * kApGain;

            const float dR = bufR[static_cast<size_t> (pos)];
            const float vR = gR + dR * kApGain;
            bufR[static_cast<size_t> (pos)] = vR;
            gR = dR - vR * kApGain;

            if (++pos >= static_cast<int> (bufL.size()))
                pos = 0;
            apPos[idx] = pos;
        }

        ghostDelayL[static_cast<size_t> (writePos)] = gL;
        ghostDelayR[static_cast<size_t> (writePos)] = gR;

        // 4. Read main signal delayed by full lookaheadSamples, and ghost at (delay_main - preEchoTime)
        const float mainL = mainDelayL[static_cast<size_t> ((writePos - lookaheadSamples) & bufferMask)];
        const float mainR = mainDelayR[static_cast<size_t> ((writePos - lookaheadSamples) & bufferMask)];

        const float preSamples = std::clamp (preEchoTimeMs, 30.0f, 120.0f) * 0.001f * static_cast<float> (sampleRate);
        const int ghostDelaySamples = std::clamp (lookaheadSamples - static_cast<int> (std::round (preSamples)), 1, lookaheadSamples);

        const float preL = ghostDelayL[static_cast<size_t> ((writePos - ghostDelaySamples) & bufferMask)];
        const float preR = ghostDelayR[static_cast<size_t> ((writePos - ghostDelaySamples) & bufferMask)];

        const float bleed = std::clamp (preEchoBleed, 0.0f, 1.0f) * 0.72f;
        left  = mainL + preL * bleed;
        right = mainR + preR * bleed;

        writePos = (writePos + 1) & bufferMask;
    }

private:
    inline float processDarkLpf (float x, float cutoffHz, float& ic1eq, float& ic2eq) const noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float k = 1.41421356f;
        const float g = std::tan (kPi * std::min (cutoffHz, static_cast<float> (sampleRate) * 0.44f) / static_cast<float> (sampleRate));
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
    int lookaheadSamples = 5292;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;

    std::vector<float> mainDelayL, mainDelayR;
    std::vector<float> ghostDelayL, ghostDelayR;

    std::array<std::vector<float>, 3> apL, apR;
    std::array<int, 3> apPos {};

    float fastEnvCoeff = 0.99f;
    float slowEnvCoeff = 0.999f;
    float envFast = 0.0f, envSlow = 0.0f;
    float lp1L = 0.0f, lp2L = 0.0f, lp1R = 0.0f, lp2R = 0.0f;
};

} // namespace voltagebloom
