#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace sagcloud
{

// Shared "Sag" Engine with 3 Power Supply Modes + Coupled Power-Rail Starvation (LR4 Crossover):
// - Phase-coherent 4th-order Linkwitz-Riley (LR4) crossover (80 Hz - 500 Hz, default 180 Hz)
// - Measures Low-Band RMS current draw into an asymmetric RC capacitor discharge/recharge envelope (V_rail)
// - Starves ONLY the Upper Band's fractional delay read head (sagging upper harmonics without detuning sub-bass)
// - Exposes getRailStarveAmount() to shift Murk's asymmetric waveshaper DC bias for even-order harmonic bloom
class SagEngine
{
public:
    enum PowerMode
    {
        kBattery = 0,
        kDiodeGlue = 1,
        kBrownoutAC = 2
    };

    void prepare (double newSampleRate)
    {
        sampleRate = std::max (8000.0, newSampleRate);

        const int minSize = static_cast<int> (std::ceil (sampleRate * 0.12)) + 16;
        bufferSize = 1;
        while (bufferSize < minSize)
            bufferSize <<= 1;
        bufferMask = bufferSize - 1;

        delayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        delayR.assign (static_cast<size_t> (bufferSize), 0.0f);
        upperDelayL.assign (static_cast<size_t> (bufferSize), 0.0f);
        upperDelayR.assign (static_cast<size_t> (bufferSize), 0.0f);
        writePos = 0;

        rmsCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.035));
        delaySmoothCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.042));

        // Asymmetric RC power rail capacitor: fast discharge (~6 ms), slow syrupy recharge (~280 ms)
        railDischargeCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * 0.006));
        railRechargeCoeff  = std::exp (-1.0f / static_cast<float> (sampleRate * 0.280));

        xformLpCoeff = std::exp (-6.2831853f * 125.0f / static_cast<float> (sampleRate));
        xformHpCoeff = std::exp (-6.2831853f * 55.0f / static_cast<float> (sampleRate));

        updateTimeConstants (12.0f, 240.0f);
        reset();
    }

    void reset() noexcept
    {
        std::fill (delayL.begin(), delayL.end(), 0.0f);
        std::fill (delayR.begin(), delayR.end(), 0.0f);
        std::fill (upperDelayL.begin(), upperDelayL.end(), 0.0f);
        std::fill (upperDelayR.begin(), upperDelayR.end(), 0.0f);
        writePos = 0;
        rmsSq = 0.0f;
        lowRmsSq = 0.0f;
        envState = 0.0f;
        vRailDroop = 0.0f;
        smoothedDelaySamples = 4.0f;
        smoothedUpperDelaySamples = 4.0f;
        currentSagDisplay = 0.0f;
        xformLpL = xformLpR = xformHpL = xformHpR = 0.0f;

        lp1aL = lp2aL = lp1bL = lp2bL = 0.0f;
        lp1aR = lp2aR = lp1bR = lp2bR = 0.0f;
        hp1aL = hp2aL = hp1bL = hp2bL = 0.0f;
        hp1aR = hp2aR = hp1bR = hp2bR = 0.0f;
    }

    inline void updateTimeConstants (float attackMs, float releaseMs) noexcept
    {
        const float atkSec = std::clamp (attackMs, 1.0f, 200.0f) * 0.001f;
        const float relSec = std::clamp (releaseMs, 20.0f, 1500.0f) * 0.001f;
        attackCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (atkSec)));
        releaseCoeff = std::exp (-1.0f / static_cast<float> (sampleRate * static_cast<double> (relSec)));
    }

    inline void processSample (float& left,
                               float& right,
                               float sagAmount,
                               float pitchDepthCents,
                               float chokeRatio,
                               int powerMode = kBattery,
                               float splitHz = 180.0f,
                               float crossBandStarve = 0.0f) noexcept
    {
        const float starve = std::clamp (crossBandStarve, 0.0f, 1.0f);

        // --- LR4 Phase-Coherent Crossover (cascaded 2nd-order Butterworth LPF + HPF) ---
        const float fc = std::clamp (splitHz, 80.0f, 500.0f);
        const float lowL = processButterLp (processButterLp (left,  fc, lp1aL, lp2aL), fc, lp1bL, lp2bL);
        const float lowR = processButterLp (processButterLp (right, fc, lp1aR, lp2aR), fc, lp1bR, lp2bR);
        const float hiL  = processButterHp (processButterHp (left,  fc, hp1aL, hp2aL), fc, hp1bL, hp2bL);
        const float hiR  = processButterHp (processButterHp (right, fc, hp1aR, hp2aR), fc, hp1bR, hp2bR);

        // Measure Low-Band RMS current draw -> Asymmetric RC power-rail capacitor droop (V_rail)
        const float lowSq = 0.5f * (lowL * lowL + lowR * lowR);
        lowRmsSq = rmsCoeff * lowRmsSq + (1.0f - rmsCoeff) * lowSq;
        const float lowCurrent = std::sqrt (std::max (0.0f, lowRmsSq));

        if (lowCurrent > vRailDroop)
            vRailDroop = railDischargeCoeff * vRailDroop + (1.0f - railDischargeCoeff) * lowCurrent;
        else
            vRailDroop = railRechargeCoeff * vRailDroop + (1.0f - railRechargeCoeff) * lowCurrent;

        const float railOver = std::max (0.0f, vRailDroop - 0.035f);
        const float railKnee = railOver / (railOver + 0.18f);
        const float railStarveLevel = std::clamp (railKnee * sagAmount * starve * 1.65f, 0.0f, 1.0f);
        currentRailStarve = railStarveLevel;

        // --- Full-Band Envelope Detector ---
        const float peak = std::max (std::abs (left), std::abs (right));
        const float sq = 0.5f * (left * left + right * right);
        rmsSq = rmsCoeff * rmsSq + (1.0f - rmsCoeff) * sq;
        const float rms = std::sqrt (std::max (0.0f, rmsSq));
        const float detector = (powerMode == kDiodeGlue) ? (0.45f * rms + 0.55f * peak) : (0.65f * rms + 0.35f * peak);

        float atk = attackCoeff;
        float rel = releaseCoeff;
        if (powerMode == kDiodeGlue)
        {
            atk = atk * atk;
            rel = std::pow (rel, 1.6f);
        }
        else if (powerMode == kBrownoutAC)
        {
            rel = std::sqrt (rel);
        }

        if (detector > envState)
            envState = atk * envState + (1.0f - atk) * detector;
        else
            envState = rel * envState + (1.0f - rel) * detector;

        const float threshold = (powerMode == kBrownoutAC) ? 0.045f : 0.06f;
        const float over = std::max (0.0f, envState - threshold);
        const float knee = over / (over + 0.22f);
        const float modeGain = (powerMode == kBrownoutAC) ? 1.65f : 1.45f;
        const float sagIntensity = std::clamp (knee * sagAmount * modeGain, 0.0f, 1.0f);
        currentSagDisplay = std::max (sagIntensity, railStarveLevel);

        // Write full-band and upper-band into their respective circular delay lines
        delayL[static_cast<size_t> (writePos)] = left;
        delayR[static_cast<size_t> (writePos)] = right;
        upperDelayL[static_cast<size_t> (writePos)] = hiL;
        upperDelayR[static_cast<size_t> (writePos)] = hiR;

        const float pitchModeScale = (powerMode == kDiodeGlue) ? 0.35f : (powerMode == kBrownoutAC ? 1.25f : 1.0f);
        const float centsNorm = std::clamp (pitchDepthCents, 0.0f, 150.0f) / 100.0f;
        const float maxDelayMs = 42.0f * centsNorm * pitchModeScale;
        const float maxAllowedDelay = static_cast<float> (bufferSize - 6);

        // Full-band sag delay
        const float targetDelaySamples = 4.0f + sagIntensity * (maxDelayMs * 0.001f * static_cast<float> (sampleRate));
        smoothedDelaySamples = delaySmoothCoeff * smoothedDelaySamples + (1.0f - delaySmoothCoeff) * targetDelaySamples;
        const float fullL = readCubic (delayL, std::clamp (smoothedDelaySamples, 2.0f, maxAllowedDelay));
        const float fullR = readCubic (delayR, std::clamp (smoothedDelaySamples, 2.0f, maxAllowedDelay));

        // Coupled Upper-Band-Only Starved delay (keeps sub-bass tight & phase-locked!)
        const float targetUpperDelay = 4.0f + railStarveLevel * (maxDelayMs * 1.15f * 0.001f * static_cast<float> (sampleRate));
        smoothedUpperDelaySamples = delaySmoothCoeff * smoothedUpperDelaySamples + (1.0f - delaySmoothCoeff) * targetUpperDelay;
        const float starvedHiL = readCubic (upperDelayL, std::clamp (smoothedUpperDelaySamples, 2.0f, maxAllowedDelay));
        const float starvedHiR = readCubic (upperDelayR, std::clamp (smoothedUpperDelaySamples, 2.0f, maxAllowedDelay));

        writePos = (writePos + 1) & bufferMask;

        // Blend full-band sag and frequency-selective coupled cross-band sag
        const float coupledL = lowL + starvedHiL;
        const float coupledR = lowR + starvedHiR;
        float outL = fullL * (1.0f - starve) + coupledL * starve;
        float outR = fullR * (1.0f - starve) + coupledR * starve;

        const float effSag = std::max (sagIntensity, railStarveLevel);
        const float chokeStrength = 0.25f + std::clamp (chokeRatio, 0.0f, 1.0f) * (powerMode == kDiodeGlue ? 1.75f : 1.45f);
        const float chokeGain = 1.0f / (1.0f + effSag * chokeStrength);
        const float makeup = 1.0f + sagAmount * (0.14f + chokeRatio * 0.16f);
        const float finalGain = chokeGain * makeup;

        const float drive = 1.0f + effSag * (0.35f + chokeRatio * (powerMode == kBrownoutAC ? 0.95f : 0.65f));
        const float norm = 1.0f / std::tanh (drive);

        if (powerMode == kBrownoutAC)
        {
            const float asym = effSag * 0.12f;
            outL = (std::tanh ((outL * finalGain + asym) * drive) - std::tanh (asym * drive)) * norm;
            outR = (std::tanh ((outR * finalGain + asym) * drive) - std::tanh (asym * drive)) * norm;
        }
        else
        {
            outL = std::tanh (outL * finalGain * drive) * norm;
            outR = std::tanh (outR * finalGain * drive) * norm;
        }

        if (powerMode == kDiodeGlue && sagAmount > 0.005f)
        {
            xformLpL = xformLpCoeff * xformLpL + (1.0f - xformLpCoeff) * outL;
            xformHpL = xformHpCoeff * xformHpL + (1.0f - xformHpCoeff) * xformLpL;
            xformLpR = xformLpCoeff * xformLpR + (1.0f - xformLpCoeff) * outR;
            xformHpR = xformHpCoeff * xformHpR + (1.0f - xformHpCoeff) * xformLpR;

            const float bump = 0.28f * sagAmount;
            outL += (xformLpL - xformHpL) * bump;
            outR += (xformLpR - xformHpR) * bump;
        }

        left = outL;
        right = outR;
    }

    float getCurrentSagIntensity() const noexcept { return currentSagDisplay; }
    float getRailStarveAmount() const noexcept    { return currentRailStarve; }

private:
    inline float processButterLp (float x, float cutoffHz, float& ic1eq, float& ic2eq) const noexcept
    {
        constexpr float kPi = 3.14159265358979323846f;
        constexpr float k = 1.41421356f; // 2nd-order Butterworth Q = 0.7071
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

    inline float processButterHp (float x, float cutoffHz, float& ic1eq, float& ic2eq) const noexcept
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
        return x - k * v1 - v2;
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
    std::vector<float> delayL, delayR;
    std::vector<float> upperDelayL, upperDelayR;
    int bufferSize = 0, bufferMask = 0, writePos = 0;

    float attackCoeff = 0.99f, releaseCoeff = 0.999f;
    float rmsCoeff = 0.99f, delaySmoothCoeff = 0.995f;
    float railDischargeCoeff = 0.99f, railRechargeCoeff = 0.999f;

    float xformLpCoeff = 0.98f, xformHpCoeff = 0.99f;
    float xformLpL = 0.0f, xformLpR = 0.0f, xformHpL = 0.0f, xformHpR = 0.0f;

    // LR4 crossover states (2 cascaded Butterworth stages per band per channel)
    float lp1aL = 0.0f, lp2aL = 0.0f, lp1bL = 0.0f, lp2bL = 0.0f;
    float lp1aR = 0.0f, lp2aR = 0.0f, lp1bR = 0.0f, lp2bR = 0.0f;
    float hp1aL = 0.0f, hp2aL = 0.0f, hp1bL = 0.0f, hp2bL = 0.0f;
    float hp1aR = 0.0f, hp2aR = 0.0f, hp1bR = 0.0f, hp2bR = 0.0f;

    float rmsSq = 0.0f, lowRmsSq = 0.0f;
    float envState = 0.0f, vRailDroop = 0.0f;
    float smoothedDelaySamples = 4.0f, smoothedUpperDelaySamples = 4.0f;
    float currentSagDisplay = 0.0f, currentRailStarve = 0.0f;
};

} // namespace sagcloud
