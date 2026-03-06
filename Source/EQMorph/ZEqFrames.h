#pragma once

#include "AirwindowsKernel.h"
#include "BiquadCore.h"

#include <algorithm>
#include <cmath>

namespace aw::zeq
{
enum class ZEqFrameType
{
    ZPeak = 0,
    ZLowPeak,
    ZHighPeak,
    ZLowShelf,
    ZHighShelf
};

struct BiquadCoeffs
{
    double b0 = 1.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a1 = 0.0;
    double a2 = 0.0;
};

inline const char* toString(ZEqFrameType type)
{
    switch (type)
    {
        case ZEqFrameType::ZPeak: return "ZPeak";
        case ZEqFrameType::ZLowPeak: return "ZLowPeak";
        case ZEqFrameType::ZHighPeak: return "ZHighPeak";
        case ZEqFrameType::ZLowShelf: return "ZLowShelf";
        case ZEqFrameType::ZHighShelf: return "ZHighShelf";
    }

    return "ZPeak";
}

inline BiquadCoeffs lerp(const BiquadCoeffs& a, const BiquadCoeffs& b, double m)
{
    const auto t = std::clamp(m, 0.0, 1.0);

    BiquadCoeffs c;
    c.b0 = a.b0 + ((b.b0 - a.b0) * t);
    c.b1 = a.b1 + ((b.b1 - a.b1) * t);
    c.b2 = a.b2 + ((b.b2 - a.b2) * t);
    c.a1 = a.a1 + ((b.a1 - a.a1) * t);
    c.a2 = a.a2 + ((b.a2 - a.a2) * t);
    return c;
}

inline bool areFinite(const BiquadCoeffs& c)
{
    return std::isfinite(c.b0) && std::isfinite(c.b1) && std::isfinite(c.b2)
        && std::isfinite(c.a1) && std::isfinite(c.a2);
}

inline aw::BiquadCoefficients toCore(const BiquadCoeffs& c)
{
    aw::BiquadCoefficients out;
    out.b0 = c.b0;
    out.b1 = c.b1;
    out.b2 = c.b2;
    out.a1 = c.a1;
    out.a2 = c.a2;
    return out;
}

inline BiquadCoeffs fromCore(const aw::BiquadCoefficients& c)
{
    BiquadCoeffs out;
    out.b0 = c.b0;
    out.b1 = c.b1;
    out.b2 = c.b2;
    out.a1 = c.a1;
    out.a2 = c.a2;
    return out;
}

inline aw::BiquadCoefficients makePeaking(double sampleRate, double frequencyHz, double gainDb, double q)
{
    const auto gainClamped = std::clamp(gainDb, -18.0, 18.0);
    const auto qClamped = std::clamp(q, 0.3, 8.0);
    const auto V = std::pow(10.0, std::abs(gainClamped) / 20.0);

    double K = 0.0;
    double norm = 1.0;
    aw::extract::biquadKernelFromResonance(frequencyHz, sampleRate, qClamped, K, norm);

    aw::BiquadCoefficients c;
    if (gainClamped >= 0.0)
    {
        const auto boostNorm = 1.0 / (1.0 + ((1.0 / qClamped) * K) + (K * K));
        c.b0 = (1.0 + ((V / qClamped) * K) + (K * K)) * boostNorm;
        c.b1 = (2.0 * ((K * K) - 1.0)) * boostNorm;
        c.b2 = (1.0 - ((V / qClamped) * K) + (K * K)) * boostNorm;
        c.a1 = c.b1;
        c.a2 = (1.0 - ((1.0 / qClamped) * K) + (K * K)) * boostNorm;
    }
    else
    {
        const auto cutNorm = 1.0 / (1.0 + ((V / qClamped) * K) + (K * K));
        c.b0 = (1.0 + ((1.0 / qClamped) * K) + (K * K)) * cutNorm;
        c.b1 = (2.0 * ((K * K) - 1.0)) * cutNorm;
        c.b2 = (1.0 - ((1.0 / qClamped) * K) + (K * K)) * cutNorm;
        c.a1 = c.b1;
        c.a2 = (1.0 - ((V / qClamped) * K) + (K * K)) * cutNorm;
    }

    return c;
}

template <typename Builder>
inline aw::BiquadCoefficients makeWithPoleSafety(Builder&& builder,
                                                 double sampleRate,
                                                 double frequencyHz,
                                                 double gainDb,
                                                 double resonance)
{
    auto localResonance = std::clamp(resonance, 0.3, 8.0);
    auto coeffs = builder(sampleRate, frequencyHz, gainDb, localResonance);

    for (int i = 0; i < 6; ++i)
    {
        if (!aw::BiquadCore::areFinite(coeffs))
            return coeffs;

        if (aw::BiquadCore::maxPoleRadius(coeffs) <= 0.999)
            break;

        localResonance = std::max(0.3, localResonance * 0.9);
        coeffs = builder(sampleRate, frequencyHz, gainDb, localResonance);
    }

    return coeffs;
}

inline aw::BiquadCoefficients makePeakingWithPoleSafety(double sampleRate, double frequencyHz, double gainDb, double q)
{
    return makeWithPoleSafety(
        [](double sr, double hz, double db, double resonance)
        {
            return makePeaking(sr, hz, db, resonance);
        },
        sampleRate,
        frequencyHz,
        gainDb,
        q);
}

inline aw::BiquadCoefficients makeLowShelf(double sampleRate, double frequencyHz, double gainDb, double resonance)
{
    const auto gainClamped = std::clamp(gainDb, -18.0, 18.0);
    const auto V = std::pow(10.0, std::abs(gainClamped) / 20.0);
    const auto resonanceClamped = std::clamp(resonance, 0.3, 8.0);

    double K = 0.0;
    double norm = 1.0;
    aw::extract::biquadKernelFromResonance(frequencyHz, sampleRate, resonanceClamped, K, norm);

    const auto sqrtRes = std::sqrt(resonanceClamped);
    const auto sqrtResV = std::sqrt(resonanceClamped * V);
    aw::BiquadCoefficients c;

    if (gainClamped >= 0.0)
    {
        const auto boostNorm = 1.0 / (1.0 + (sqrtRes * K) + (K * K));
        c.b0 = (1.0 + (sqrtResV * K) + (V * K * K)) * boostNorm;
        c.b1 = (2.0 * ((V * K * K) - 1.0)) * boostNorm;
        c.b2 = (1.0 - (sqrtResV * K) + (V * K * K)) * boostNorm;
        c.a1 = (2.0 * ((K * K) - 1.0)) * boostNorm;
        c.a2 = (1.0 - (sqrtRes * K) + (K * K)) * boostNorm;
    }
    else
    {
        const auto cutNorm = 1.0 / (1.0 + (sqrtResV * K) + (V * K * K));
        c.b0 = (1.0 + (sqrtRes * K) + (K * K)) * cutNorm;
        c.b1 = (2.0 * ((K * K) - 1.0)) * cutNorm;
        c.b2 = (1.0 - (sqrtRes * K) + (K * K)) * cutNorm;
        c.a1 = (2.0 * ((V * K * K) - 1.0)) * cutNorm;
        c.a2 = (1.0 - (sqrtResV * K) + (V * K * K)) * cutNorm;
    }

    return c;
}

inline aw::BiquadCoefficients makeLowShelfWithPoleSafety(double sampleRate, double frequencyHz, double gainDb, double resonance)
{
    return makeWithPoleSafety(
        [](double sr, double hz, double db, double localResonance)
        {
            return makeLowShelf(sr, hz, db, localResonance);
        },
        sampleRate,
        frequencyHz,
        gainDb,
        resonance);
}

inline aw::BiquadCoefficients makeHighShelf(double sampleRate, double frequencyHz, double gainDb, double resonance)
{
    const auto gainClamped = std::clamp(gainDb, -18.0, 18.0);
    const auto V = std::pow(10.0, std::abs(gainClamped) / 20.0);
    const auto resonanceClamped = std::clamp(resonance, 0.3, 8.0);

    double K = 0.0;
    double norm = 1.0;
    aw::extract::biquadKernelFromResonance(frequencyHz, sampleRate, resonanceClamped, K, norm);

    const auto sqrtRes = std::sqrt(resonanceClamped);
    const auto sqrtResV = std::sqrt(resonanceClamped * V);
    aw::BiquadCoefficients c;

    if (gainClamped >= 0.0)
    {
        const auto boostNorm = 1.0 / (1.0 + (sqrtRes * K) + (K * K));
        c.b0 = (V + (sqrtResV * K) + (K * K)) * boostNorm;
        c.b1 = (2.0 * ((K * K) - V)) * boostNorm;
        c.b2 = (V - (sqrtResV * K) + (K * K)) * boostNorm;
        c.a1 = (2.0 * ((K * K) - 1.0)) * boostNorm;
        c.a2 = (1.0 - (sqrtRes * K) + (K * K)) * boostNorm;
    }
    else
    {
        const auto cutNorm = 1.0 / (V + (sqrtResV * K) + (K * K));
        c.b0 = (1.0 + (sqrtRes * K) + (K * K)) * cutNorm;
        c.b1 = (2.0 * ((K * K) - 1.0)) * cutNorm;
        c.b2 = (1.0 - (sqrtRes * K) + (K * K)) * cutNorm;
        c.a1 = (2.0 * ((K * K) - V)) * cutNorm;
        c.a2 = (V - (sqrtResV * K) + (K * K)) * cutNorm;
    }

    return c;
}

inline aw::BiquadCoefficients makeHighShelfWithPoleSafety(double sampleRate, double frequencyHz, double gainDb, double resonance)
{
    return makeWithPoleSafety(
        [](double sr, double hz, double db, double localResonance)
        {
            return makeHighShelf(sr, hz, db, localResonance);
        },
        sampleRate,
        frequencyHz,
        gainDb,
        resonance);
}

inline BiquadCoeffs buildFrameCoeffs(ZEqFrameType type,
                                     double freqHz,
                                     double sampleRate,
                                     double gainDb,
                                     double reso,
                                     double splitHz)
{
    const auto maxHz = sampleRate * 0.45;
    const auto clampedFreq = std::clamp(freqHz, 20.0, maxHz);
    const auto gainClamped = std::clamp(gainDb, -18.0, 18.0);
    const auto resonanceClamped = std::clamp(reso, 0.3, 8.0);
    const auto splitClamped = std::clamp(splitHz, 200.0, 12000.0);

    switch (type)
    {
        case ZEqFrameType::ZPeak:
            return fromCore(makePeakingWithPoleSafety(sampleRate, clampedFreq, gainClamped, resonanceClamped));

        case ZEqFrameType::ZLowPeak:
        {
            const auto lowFreq = std::clamp(clampedFreq, 20.0, std::min(splitClamped, maxHz));
            return fromCore(makePeakingWithPoleSafety(sampleRate, lowFreq, gainClamped, resonanceClamped));
        }

        case ZEqFrameType::ZHighPeak:
        {
            const auto minHigh = std::min(splitClamped, maxHz);
            const auto highFreq = std::clamp(clampedFreq, minHigh, maxHz);
            return fromCore(makePeakingWithPoleSafety(sampleRate, highFreq, gainClamped, resonanceClamped));
        }

        case ZEqFrameType::ZLowShelf:
            return fromCore(makeLowShelfWithPoleSafety(sampleRate, clampedFreq, gainClamped, resonanceClamped));

        case ZEqFrameType::ZHighShelf:
            return fromCore(makeHighShelfWithPoleSafety(sampleRate, clampedFreq, gainClamped, resonanceClamped));
    }

    return {};
}
} // namespace aw::zeq
