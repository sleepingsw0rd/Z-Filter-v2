#pragma once

#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace zfilter::dsp
{
inline void initialiseNoiseSource(std::uint32_t& noiseSource) noexcept
{
    noiseSource = 1;
    while (noiseSource < 16386)
        noiseSource = static_cast<std::uint32_t>(rand()) * static_cast<std::uint32_t>(UINT32_MAX);
}

inline double suppressDenormal(double inputSample, std::uint32_t noiseSource) noexcept
{
    if (fabs(inputSample) < 1.18e-23)
        inputSample = noiseSource * 1.18e-17;

    return inputSample;
}

inline double applyFloatDither(double inputSample, std::uint32_t& noiseSource) noexcept
{
    int exponent;
    frexpf(static_cast<float>(inputSample), &exponent);

    noiseSource ^= noiseSource << 13;
    noiseSource ^= noiseSource >> 17;
    noiseSource ^= noiseSource << 5;

    return static_cast<double>(static_cast<long double>(inputSample)
        + ((double(noiseSource) - std::uint32_t(0x7fffffff))
            * 5.5e-36L * pow(2, exponent + 62)));
}
}
