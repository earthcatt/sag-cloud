#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace voltagebloom
{

// Dedicated Feedback Loop Delay + Midrange Haze Shaping Filters:
// - Pre-allocated 1.0s stereo circular buffer for tap offset (10 ms - 800 ms)
// - Dedicated High-Pass (60 Hz - 800 Hz) and Low-Pass (1.2 kHz - 12 kHz) TPT SVF filters
//   solely inside the feedback loop so repeats dissolve into warm midrange haze
// - Soft tanh saturation ceiling inside loop to prevent runaway oscillation
class FeedbackDelay
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        const int minSize = static_cast<int> (std::ceil (sampleRate * 1.05)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        bufL.assign (static_cast<size_t> (bufferSize), 0.0f);
        bufR.assign (static_cast<size_t> (bufferSize), 0.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        hp1L = hp2L = hp1R = hp2R = 0.0f;
        lp1L = lp2L = lp1R = lp2R = 0.0f;
    }

    inline void readFeedbackTap (float& outL, float& outR, float delayMs) const noexcept
    {
        const float maxD = static_cast<float> (bufferSize - 4);
        const float delaySamples = std::clamp (delayMs * 0.001f * static_cast<float> (sampleRate), 2.0f, maxD);
        outL = readLinear (bufL, delaySamples);
        outR = readLinear (bufR, delaySamples);
    }

    inline void writeFeedbackSample (float inL, float inR, float hpfHz, float lpfHz, bool pingPong = false) noexcept
    {
        const float maxFreq = static_cast<float> (sampleRate) * 0.44f;
        const float hpFreq = std::clamp (hpfHz, 40.0f, std::min (1000.0f, maxFreq));
        const float lpFreq = std::clamp (lpfHz, std::max (hpFreq + 200.0f, 800.0f), std::min (14000.0f, maxFreq));

        // Band-limit feedback loop (HPF -> LPF -> gentle tanh saturation)
        const float hiL = processTptHighPass (inL, hpFreq, hp1L, hp2L);
        const float hiR = processTptHighPass (inR, hpFreq, hp1R, hp2R);

        const float bandL = processTptLowPass (hiL, lpFreq, lp1L, lp2L);
        const float bandR = processTptLowPass (hiR, lpFreq, lp1R, lp2R);

        const float satL = std::tanh (bandL * 0.88f);
        const float satR = std::tanh (bandR * 0.88f);

        // Ping-Pong alternates feedback taps L <-> R for wide tape echoes
        bufL[static_cast<size_t> (writePos)] = pingPong ? satR : satL;
        bufR[static_cast<size_t> (writePos)] = pingPong ? satL : satR;

        writePos = (writePos + 1) & bufferMask;
    }

private:
    inline float readLinear (const std::vector<float>& buf, float delaySamples) const noexcept
    {
        const float readIdx = static_cast<float> (writePos) - delaySamples;
        const int i0 = static_cast<int> (std::floor (readIdx));
        const float frac = readIdx - static_cast<float> (i0);
        const float y0 = buf[static_cast<size_t> (i0 & bufferMask)];
        const float y1 = buf[static_cast<size_t> ((i0 + 1) & bufferMask)];
        return y0 + frac * (y1 - y0);
    }

    inline float processTptHighPass (float x, float cutoffHz, float& ic1eq, float& ic2eq) const noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float k = 1.41421356f; // Butterworth Q = 0.707
        const float g = std::tan (kPi * cutoffHz / static_cast<float> (sampleRate));
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;

        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;

        return x - k * v1 - v2;
    }

    inline float processTptLowPass (float x, float cutoffHz, float& ic1eq, float& ic2eq) const noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float k = 1.41421356f;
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
    std::vector<float> bufL;
    std::vector<float> bufR;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;

    float hp1L = 0.0f, hp2L = 0.0f, hp1R = 0.0f, hp2R = 0.0f;
    float lp1L = 0.0f, lp2L = 0.0f, lp1R = 0.0f, lp2R = 0.0f;
};

} // namespace voltagebloom
