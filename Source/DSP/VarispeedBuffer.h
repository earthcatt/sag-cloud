#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace sagcloud
{

// Varispeed / Half-Time Buffer (Toggle):
// Plays incoming stereo audio back at 0.5x speed using two overlapping
// Hann-windowed read heads offset by half a window for click-free syrupy transients.
class VarispeedBuffer
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        // ~2.0 seconds power-of-2 circular buffer
        const int minSize = static_cast<int> (std::ceil (sampleRate * 2.0)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        bufL.assign (static_cast<size_t> (bufferSize), 0.0f);
        bufR.assign (static_cast<size_t> (bufferSize), 0.0f);

        // ~420 ms window length: long enough for sluggish, syrupy phrases without metallic ringing
        windowSamples = static_cast<float> (sampleRate * 0.42);
        mixSmoothCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.035));

        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        writePos = 0;
        phaseA = 0.0f;
        phaseB = 0.5f;
        currentMix = 0.0f;
    }

    inline void processSample (float& left, float& right, bool halfTimeEnabled) noexcept
    {
        // Always record into the circular buffer so engaging half-time is instant and seamless
        bufL[static_cast<size_t> (writePos)] = left;
        bufR[static_cast<size_t> (writePos)] = right;

        const float targetMix = halfTimeEnabled ? 1.0f : 0.0f;
        currentMix = mixSmoothCoeff * currentMix + (1.0f - mixSmoothCoeff) * targetMix;

        // Advance dual-head window phases at 0.5x relative drift rate:
        // Delay grows by 0.5 samples per input sample (i.e. reading at 0.5x speed).
        const float phaseInc = 0.5f / windowSamples;
        phaseA += phaseInc;
        if (phaseA >= 1.0f)
            phaseA -= 1.0f;

        phaseB = phaseA + 0.5f;
        if (phaseB >= 1.0f)
            phaseB -= 1.0f;

        if (currentMix > 0.0001f)
        {
            const float delayA = 4.0f + phaseA * windowSamples;
            const float delayB = 4.0f + phaseB * windowSamples;

            // Complementary sine-squared (Hann) windows: winA + winB == 1.0 everywhere
            constexpr float kPi = 3.14159265358979323846f;
            const float sA = std::sin (kPi * phaseA);
            const float sB = std::sin (kPi * phaseB);
            const float winA = sA * sA;
            const float winB = sB * sB;

            const float outL = winA * readLinear (bufL, delayA) + winB * readLinear (bufL, delayB);
            const float outR = winA * readLinear (bufR, delayA) + winB * readLinear (bufR, delayB);

            left = left * (1.0f - currentMix) + outL * currentMix;
            right = right * (1.0f - currentMix) + outR * currentMix;
        }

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

    double sampleRate = 44100.0;
    std::vector<float> bufL;
    std::vector<float> bufR;
    int bufferSize = 0;
    int bufferMask = 0;
    int writePos = 0;

    float windowSamples = 18522.0f;
    float phaseA = 0.0f;
    float phaseB = 0.5f;
    float mixSmoothCoeff = 0.999f;
    float currentMix = 0.0f;
};

} // namespace sagcloud
