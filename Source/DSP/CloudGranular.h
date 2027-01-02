#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace voltagebloom
{

// Cloud (MIDI-Locked Sympathetic Cloud + Thiran Allpass Comb Resonator + Reverse + Vintage 10-bit):
// - Lock-free 6-voice MIDI note pool updated sample-accurately from MidiBuffer in processBlock()
// - MIDI Lock in RESONATE mode: tunes up to 6 damped feedback comb filters (D = fs / f_midi)
//   using Thiran 1st-order allpass fractional interpolation for click-free sympathetic chord ringing
// - MIDI Lock in CLOUD mode: maps active MIDI notes relative to C3 (r = 2^((note - 60)/12))
class CloudGranular
{
public:
    static constexpr int kNumGrains = 6;
    static constexpr int kMaxVoices = 6;

    enum IntervalMode { kUnison = 0, kOctaves = 1, kFifth = 2, kOctPlusFifth = 3 };
    enum EngineMode   { kCloud = 0, kReverse = 1, kResonate = 2 };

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

        // Pre-allocate 6 comb delay lines large enough for MIDI note 24 (~32.7 Hz)
        const int maxCombMin = static_cast<int> (std::ceil (sampleRate / 28.0)) + 32;
        combBufSize = 1;
        while (combBufSize < maxCombMin)
            combBufSize <<= 1;
        combBufMask = combBufSize - 1;

        for (int c = 0; c < kMaxVoices; ++c)
        {
            combL[static_cast<size_t> (c)].assign (static_cast<size_t> (combBufSize), 0.0f);
            combR[static_cast<size_t> (c)].assign (static_cast<size_t> (combBufSize), 0.0f);
            combWrite[static_cast<size_t> (c)] = 0;
        }

        reset();
    }

    void reset() noexcept
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        for (int c = 0; c < kMaxVoices; ++c)
        {
            const size_t ci = static_cast<size_t> (c);
            std::fill (combL[ci].begin(), combL[ci].end(), 0.0f);
            std::fill (combR[ci].begin(), combR[ci].end(), 0.0f);
            combWrite[ci] = 0;
            combLpL[ci] = combLpR[ci] = 0.0f;
            thiranX1L[ci] = thiranY1L[ci] = 0.0f;
            thiranX1R[ci] = thiranY1R[ci] = 0.0f;
        }

        clearMidiNotes();
        writePos = 0;
        rngState = 0x5A9C10D3u;
        lastIntervalMode = kOctPlusFifth;
        vintageHoldPhase = 0.0f;
        vintageHoldL = vintageHoldR = 0.0f;

        for (int i = 0; i < kNumGrains; ++i)
        {
            spawnGrain (grains[static_cast<size_t> (i)], i, 260.0f, kOctPlusFifth, 0.65f, 0.0f, 0.0f, false);
            grains[static_cast<size_t> (i)].currentRate = grains[static_cast<size_t> (i)].targetRate;
            grains[static_cast<size_t> (i)].phase = static_cast<float> (i) / static_cast<float> (kNumGrains);
        }
    }

    // Lock-free 6-voice MIDI note pool (called sample-accurately on audio thread)
    void noteOn (int midiNote) noexcept
    {
        const int note = std::clamp (midiNote, 24, 108);
        for (int i = 0; i < numActiveNotes; ++i)
            if (activeNotes[static_cast<size_t> (i)] == note)
                return;

        if (numActiveNotes < kMaxVoices)
        {
            activeNotes[static_cast<size_t> (numActiveNotes++)] = note;
        }
        else
        {
            // Voice steal oldest note (FIFO shift)
            for (int i = 1; i < kMaxVoices; ++i)
                activeNotes[static_cast<size_t> (i - 1)] = activeNotes[static_cast<size_t> (i)];
            activeNotes[kMaxVoices - 1] = note;
        }
    }

    void noteOff (int midiNote) noexcept
    {
        for (int i = 0; i < numActiveNotes; ++i)
        {
            if (activeNotes[static_cast<size_t> (i)] == midiNote)
            {
                for (int j = i + 1; j < numActiveNotes; ++j)
                    activeNotes[static_cast<size_t> (j - 1)] = activeNotes[static_cast<size_t> (j)];
                --numActiveNotes;
                return;
            }
        }
    }

    void clearMidiNotes() noexcept
    {
        numActiveNotes = 0;
        activeNotes.fill (60);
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
                               bool vintage10Bit = false,
                               bool midiLockEnabled = false) noexcept
    {
        currentBpm = std::clamp (activeBpm, 40.0f, 240.0f);

        if (! freezeEnabled)
        {
            float recL = left;
            float recR = right;
            if (vintage10Bit)
            {
                vintageHoldPhase += 0.62f;
                if (vintageHoldPhase >= 1.0f)
                {
                    vintageHoldPhase -= 1.0f;
                    constexpr float kLevels = 512.0f;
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
                grains[static_cast<size_t> (i)].targetRate = pickRate (intervalMode, midiLockEnabled, i);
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
                spawnGrain (g, i, grainSizeMs, intervalMode, stereoSpread, scatter, skipChance, midiLockEnabled);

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

        // RESONATE mode: Thiran 1st-order allpass interpolated comb resonator bank
        // (Tuned to held MIDI chord when midiLockEnabled && numActiveNotes > 0, else default C-major chord)
        if (engineMode == kResonate)
        {
            static constexpr float kDefaultFreqs[4] = { 130.81f, 196.00f, 261.63f, 329.63f };
            const bool useMidi = (midiLockEnabled && numActiveNotes > 0);
            const int numVoices = useMidi ? numActiveNotes : 4;

            float resL = 0.0f;
            float resR = 0.0f;
            const float fb = 0.78f + smearNorm * 0.14f;
            const float damp = 0.32f;

            for (int c = 0; c < numVoices; ++c)
            {
                const size_t ci = static_cast<size_t> (c);
                const float freq = useMidi
                    ? (440.0f * std::pow (2.0f, (static_cast<float> (activeNotes[ci]) - 69.0f) / 12.0f))
                    : kDefaultFreqs[c];

                const float exactDelay = std::clamp (static_cast<float> (sampleRate) / std::max (30.0f, freq),
                                                     4.0f, static_cast<float> (combBufSize - 8));
                // Thiran 1st-order allpass fractional delay (valid & stable for frac in [0.5, 1.5])
                int intDelay = static_cast<int> (std::floor (exactDelay - 0.5f));
                float frac = exactDelay - static_cast<float> (intDelay);
                const float apCoeff = (1.0f - frac) / (1.0f + frac);

                const int w = combWrite[ci];
                const int rIdx = (w - intDelay) & combBufMask;
                const float rawL = combL[ci][static_cast<size_t> (rIdx)];
                const float rawR = combR[ci][static_cast<size_t> (rIdx)];

                // Thiran allpass: y[n] = a*(x[n] - y[n-1]) + x[n-1]
                const float dL = apCoeff * (rawL - thiranY1L[ci]) + thiranX1L[ci];
                thiranX1L[ci] = rawL; thiranY1L[ci] = dL;

                const float dR = apCoeff * (rawR - thiranY1R[ci]) + thiranX1R[ci];
                thiranX1R[ci] = rawR; thiranY1R[ci] = dR;

                combLpL[ci] = damp * combLpL[ci] + (1.0f - damp) * dL;
                combLpR[ci] = damp * combLpR[ci] + (1.0f - damp) * dR;

                const float excL = (left * 0.25f + wetL * 0.25f);
                const float excR = (right * 0.25f + wetR * 0.25f);
                combL[ci][static_cast<size_t> (w)] = std::tanh (excL + combLpL[ci] * fb);
                combR[ci][static_cast<size_t> (w)] = std::tanh (excR + combLpR[ci] * fb);

                combWrite[ci] = (w + 1) & combBufMask;

                const float panScaleL = (c % 2 == 0) ? 0.34f : 0.22f;
                const float panScaleR = (c % 2 == 1) ? 0.34f : 0.22f;
                resL += dL * panScaleL;
                resR += dR * panScaleR;
            }

            const float voiceNorm = 1.6f / std::sqrt (static_cast<float> (numVoices));
            wetL = wetL * 0.35f + resL * voiceNorm;
            wetR = wetR * 0.35f + resR * voiceNorm;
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

    float pickRate (int intervalMode, bool midiLockEnabled, int grainIndex) noexcept
    {
        if (midiLockEnabled && numActiveNotes > 0)
        {
            const int note = activeNotes[static_cast<size_t> (grainIndex % numActiveNotes)];
            return std::clamp (std::pow (2.0f, static_cast<float> (note - 60) / 12.0f), 0.25f, 4.0f);
        }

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
                     float skipChance,
                     bool midiLockEnabled) noexcept
    {
        g.targetRate = pickRate (intervalMode, midiLockEnabled, index);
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
    std::vector<float> bufL, bufR;
    int bufferSize = 0, bufferMask = 0, writePos = 0;
    float recordLength = 44100.0f;

    std::array<std::vector<float>, kMaxVoices> combL, combR;
    int combBufSize = 0, combBufMask = 0;
    std::array<int, kMaxVoices> combWrite {};
    std::array<float, kMaxVoices> combLpL {}, combLpR {};
    std::array<float, kMaxVoices> thiranX1L {}, thiranY1L {}, thiranX1R {}, thiranY1R {};

    std::array<int, kMaxVoices> activeNotes {};
    int numActiveNotes = 0;

    int lastIntervalMode = kOctPlusFifth;
    float currentBpm = 120.0f;
    float vintageHoldPhase = 0.0f;
    float vintageHoldL = 0.0f, vintageHoldR = 0.0f;
    std::array<Grain, kNumGrains> grains {};
    uint32_t rngState = 0x5A9C10D3u;
};

} // namespace voltagebloom
