/*
    Minimal extracted/adapted math blocks from Airwindows:
    - plugins/LinuxVST/src/Biquad2/Biquad2Proc.cpp
      (frequency/resonance mapping + K/norm kernel style)
    - plugins/LinuxVST/src/ZLowpass2/ZLowpass2Proc.cpp
      (drive constants for staging context)

    Airwindows is MIT licensed.
*/

#pragma once

#include <algorithm>
#include <cmath>

namespace aw::extract
{
constexpr double kPi = 3.1415926535897932384626433832795;

inline void biquadKernelFromResonance(double frequencyHz, double sampleRate, double resonance, double& K, double& norm)
{
    const auto clampedFrequency = std::clamp(frequencyHz, 20.0, sampleRate * 0.45);
    const auto normalizedFrequency = clampedFrequency / sampleRate;

    K = std::tan(kPi * normalizedFrequency);
    norm = 1.0 / (1.0 + (K / resonance) + (K * K));
}

inline double biquad2ResonanceFromNormalized(double normalizedControl)
{
    auto resonance = (normalizedControl * normalizedControl * 49.99) + 0.01;
    if (resonance < 1.0)
        resonance = 1.0;
    return resonance;
}

inline double zLowpass2ClipFactorFromB(double b)
{
    return 1.212 - ((1.0 - b) * 0.496);
}
} // namespace aw::extract
