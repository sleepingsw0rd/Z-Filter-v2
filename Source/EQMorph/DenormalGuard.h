#pragma once

#include <cmath>
#include <cstdint>

namespace aw::denormal
{
inline double tinyNoise(uint32_t& state) noexcept
{
    if (state == 0)
        state = 17U;

    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;

    const auto centered = static_cast<double>(state) / static_cast<double>(0xFFFFFFFFu);
    return (centered - 0.5) * 1.18e-17;
}

inline double injectIfNeeded(double sample, uint32_t& state) noexcept
{
    if (std::abs(sample) < 1.18e-23)
        return tinyNoise(state);
    return sample;
}

inline double zapIfNeeded(double sample) noexcept
{
    return (std::abs(sample) < 1.0e-30) ? 0.0 : sample;
}
} // namespace aw::denormal
