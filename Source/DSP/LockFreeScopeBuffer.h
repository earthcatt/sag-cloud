#pragma once

#include <array>
#include <atomic>
#include <cstdint>

namespace voltagebloom
{

struct ScopeTelemetry
{
    static constexpr int kNumGrains = 6;

    std::atomic<float> sagLevel { 0.0f };
    std::atomic<float> railStarve { 0.0f };
    std::atomic<float> driftX { 0.0f };
    std::atomic<float> driftY { 0.0f };
    std::atomic<float> glideRatio { 1.0f };
    std::atomic<bool>  scratchActive { false };
    std::atomic<float> scratchVelocity { 0.0f };
    std::atomic<bool>  limiterEngaged { false };
    std::array<std::atomic<float>, kNumGrains> grainPos {};
    std::array<std::atomic<float>, kNumGrains> grainAmp {};
};

// Lock-free single-producer / single-consumer ring buffer for oscilloscope display.
class LockFreeScopeBuffer
{
public:
    static constexpr uint32_t kCapacity = 2048;
    static constexpr uint32_t kMask = kCapacity - 1;

    LockFreeScopeBuffer()
    {
        buffer.fill (0.0f);
    }

    void reset() noexcept
    {
        buffer.fill (0.0f);
        writeIndex.store (0, std::memory_order_release);
    }

    inline void pushSample (float sample) noexcept
    {
        const uint32_t idx = writeIndex.load (std::memory_order_relaxed);
        buffer[idx & kMask] = sample;
        writeIndex.store (idx + 1, std::memory_order_release);
    }

    void copyLatestSamples (float* dest, uint32_t count) const noexcept
    {
        if (count == 0 || dest == nullptr)
            return;

        if (count > kCapacity)
            count = kCapacity;

        const uint32_t end = writeIndex.load (std::memory_order_acquire);
        const uint32_t start = end - count;

        for (uint32_t i = 0; i < count; ++i)
            dest[i] = buffer[(start + i) & kMask];
    }

private:
    std::array<float, kCapacity> buffer {};
    std::atomic<uint32_t> writeIndex { 0 };
};

} // namespace voltagebloom
