#pragma once

#include <cmath>
#include <limits>

#include <juce_core/juce_core.h>

#include "EQMorph/ZEqFrames.h"
#include "EQMorph/ZFilter_EQMorphPresetTable.h"

struct ZEqMorphRuntime
{
    aw::zeq::BiquadCoeffs coeffs;
    double trimLinear = 1.0;
    double drive = 0.0;
    double normalizedFreq = 0.001;
};

inline double zEqCutoffNormToHz(double normalized)
{
    const auto t = juce::jlimit(0.0, 1.0, normalized);
    return 20.0 * std::pow(1000.0, t);
}

inline double zEqHighCutoffHotness(double cutoffNorm)
{
    const auto x = juce::jlimit(0.0, 1.0, (cutoffNorm - 0.70) / 0.30);
    return x * x * (3.0 - (2.0 * x));
}

inline double zEqFrameResonanceScale(aw::zeq::ZEqFrameType type, double userScale)
{
    const auto scale = juce::jlimit(0.125, 8.0, userScale);

    switch (type)
    {
        case aw::zeq::ZEqFrameType::ZPeak:
        case aw::zeq::ZEqFrameType::ZLowPeak:
        case aw::zeq::ZEqFrameType::ZHighPeak:
            return std::pow(scale, 1.5);

        case aw::zeq::ZEqFrameType::ZLowShelf:
        case aw::zeq::ZEqFrameType::ZHighShelf:
            return std::pow(scale, 0.5);
    }

    return scale;
}

inline double zEqFrameGainDbForShape(aw::zeq::ZEqFrameType type,
                                     double gainDb,
                                     double userScale,
                                     double hotCutoff)
{
    const auto scale = juce::jlimit(0.125, 8.0, userScale);

    switch (type)
    {
        case aw::zeq::ZEqFrameType::ZLowShelf:
        case aw::zeq::ZEqFrameType::ZHighShelf:
            return juce::jlimit(-18.0, 18.0,
                                gainDb * std::pow(scale, 0.35) * (1.0 - (0.45 * hotCutoff)));

        case aw::zeq::ZEqFrameType::ZPeak:
        case aw::zeq::ZEqFrameType::ZLowPeak:
        case aw::zeq::ZEqFrameType::ZHighPeak:
            break;
    }

    return juce::jlimit(-18.0, 18.0, gainDb);
}

inline ZEqMorphRuntime buildZEqMorphRuntime(const ZEqMorphPreset& preset,
                                            double cutoffNorm,
                                            double sampleRate,
                                            double morphOverride = std::numeric_limits<double>::quiet_NaN(),
                                            double resonanceScale = 1.0)
{
    ZEqMorphRuntime runtime;

    const auto freqHz = juce::jlimit(20.0, sampleRate * 0.45, zEqCutoffNormToHz(cutoffNorm));
    const auto morph = std::isfinite(morphOverride)
        ? juce::jlimit(0.0, 1.0, morphOverride)
        : juce::jlimit(0.0, 1.0, static_cast<double>(preset.bakedMorph));
    const auto hotCutoff = zEqHighCutoffHotness(cutoffNorm);
    const auto resoScale = juce::jlimit(0.125, 8.0, resonanceScale);
    const auto protectedResoScale = resoScale * (1.0 - (0.30 * hotCutoff));
    const auto frameAResoScale = zEqFrameResonanceScale(preset.frameA, protectedResoScale);
    const auto frameBResoScale = zEqFrameResonanceScale(preset.frameB, protectedResoScale);
    const auto frameAGainDb = zEqFrameGainDbForShape(preset.frameA,
                                                     static_cast<double>(preset.frameAGainDb),
                                                     resoScale,
                                                     hotCutoff);
    const auto frameBGainDb = zEqFrameGainDbForShape(preset.frameB,
                                                     static_cast<double>(preset.frameBGainDb),
                                                     resoScale,
                                                     hotCutoff);

    const auto coeffA = aw::zeq::buildFrameCoeffs(preset.frameA,
                                                   freqHz,
                                                   sampleRate,
                                                   frameAGainDb,
                                                   static_cast<double>(preset.frameAReso) * frameAResoScale,
                                                   static_cast<double>(preset.bakedSplitHz));
    const auto coeffB = aw::zeq::buildFrameCoeffs(preset.frameB,
                                                   freqHz,
                                                   sampleRate,
                                                   frameBGainDb,
                                                   static_cast<double>(preset.frameBReso) * frameBResoScale,
                                                   static_cast<double>(preset.bakedSplitHz));

    runtime.coeffs = aw::zeq::lerp(coeffA, coeffB, morph);
    if (!aw::zeq::areFinite(runtime.coeffs))
        runtime.coeffs = coeffA;
    if (!aw::zeq::areFinite(runtime.coeffs))
        runtime.coeffs = {};

    runtime.trimLinear = std::pow(10.0, static_cast<double>(preset.bakedTrimDb) / 20.0);
    runtime.drive = juce::jlimit(0.0, 1.0, static_cast<double>(preset.bakedDrive) * (1.0 - (0.75 * hotCutoff)));
    runtime.normalizedFreq = freqHz / sampleRate;
    return runtime;
}
