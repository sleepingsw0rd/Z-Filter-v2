#pragma once

#include "DenormalGuard.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#ifndef AW_ENABLE_DITHER
 #define AW_ENABLE_DITHER 0
#endif

namespace aw
{
struct ZStaging
{
    void prepare(double sampleRate)
    {
        sampleRate_ = sampleRate > 1.0 ? sampleRate : 44100.0;
        overallScale_ = sampleRate_ / 44100.0;
        iirAmountA_ = 0.00069 / overallScale_;
        setupFixedFilters();
        reset();
    }

    void reset()
    {
        fixAS1_ = fixAS2_ = 0.0;
        fixBS1_ = fixBS2_ = 0.0;
        iirSampleA_ = 0.0;
    }

    inline double processPre(double x, double drive)
    {
        if (drive <= 1.0e-6)
            return x;

        x = denormal::injectIfNeeded(x, fpd_);
        const auto cfg = makeDriveConfig(drive);

        x *= cfg.inTrim;
        x = std::clamp(x, -1.0, 1.0);
        x *= cfg.trim;
        x /= cfg.clipFactor;
        return std::clamp(x, -1.0, 1.0);
    }

    inline double processPost(double y, double drive)
    {
        if (drive <= 1.0e-6)
            return y;

        y = denormal::injectIfNeeded(y, fpd_);
        const auto cfg = makeDriveConfig(drive);

        y /= cfg.clipFactor;

        iirSampleA_ = denormal::zapIfNeeded(iirSampleA_);
        iirSampleA_ = (iirSampleA_ * (1.0 - iirAmountA_)) + (y * iirAmountA_);
        y -= iirSampleA_;

        y = processFixA(y);
        y = softClipOpamp(y, drive);
        y = processFixB(y);
        y *= cfg.outTrim;

#if AW_ENABLE_DITHER
        y += ditherNoise(y);
#endif
        return y;
    }

private:
    struct DriveConfig
    {
        double driveFrequency = 0.0;
        double clipFactor = 1.0;
        double trim = 1.0;
        double inTrim = 1.0;
        double outTrim = 1.0;
    };

    static constexpr double pi_ = 3.1415926535897932384626433832795;

    inline DriveConfig makeDriveConfig(double drive) const
    {
        const auto d = std::clamp(drive, 0.0, 1.0);

        // Adapted from ZLowpass2 parameter staging: A/B/C derived behavior.
        const auto awA = 0.10 + (0.20 * d);
        const auto awB = 0.15 + (0.75 * d);

        DriveConfig cfg;
        cfg.driveFrequency = ((std::pow(awB, 3.0) * 18930.0) / sampleRate_) + 0.00162;
        cfg.clipFactor = 1.212 - ((1.0 - awB) * 0.496);
        cfg.trim = 0.1 + (3.712 * cfg.driveFrequency);

        auto inTrim = awA * 10.0;
        inTrim *= inTrim;
        inTrim *= inTrim;
        cfg.inTrim = inTrim;
        cfg.outTrim = 0.35 + ((1.0 - d) * 0.65);
        return cfg;
    }

    inline void setupFixedFilters()
    {
        constexpr double fixReso = 0.935;
        const auto fixFrequency = std::clamp(15500.0 / sampleRate_, 20.0 / sampleRate_, 0.45);
        const auto K = std::tan(pi_ * fixFrequency);
        const auto norm = 1.0 / (1.0 + (K / fixReso) + (K * K));

        fixA0_ = K * K * norm;
        fixA1_ = 2.0 * fixA0_;
        fixA2_ = fixA0_;
        fixB1_ = 2.0 * ((K * K) - 1.0) * norm;
        fixB2_ = (1.0 - (K / fixReso) + (K * K)) * norm;
    }

    inline double processFixA(double x)
    {
        const auto y = (x * fixA0_) + fixAS1_;
        fixAS1_ = (x * fixA1_) - (y * fixB1_) + fixAS2_;
        fixAS2_ = (x * fixA2_) - (y * fixB2_);
        return y;
    }

    inline double processFixB(double x)
    {
        const auto y = (x * fixA0_) + fixBS1_;
        fixBS1_ = (x * fixA1_) - (y * fixB1_) + fixBS2_;
        fixBS2_ = (x * fixA2_) - (y * fixB2_);
        return y;
    }

    static inline double softClipOpamp(double x, double drive)
    {
        x = std::clamp(x, -1.0, 1.0);
        const auto x2 = x * x;
        const auto x4 = x2 * x2;
        const auto amount = 0.1768 * std::clamp(drive, 0.0, 1.0);
        return x - ((x4 * x) * amount);
    }

    inline double ditherNoise(double sample)
    {
        int exponent = 0;
        std::frexp(sample, &exponent);
        fpd_ ^= fpd_ << 13;
        fpd_ ^= fpd_ >> 17;
        fpd_ ^= fpd_ << 5;
        return ((static_cast<double>(fpd_) - static_cast<double>(0x7fffffffU))
                * 1.1e-44 * std::pow(2.0, exponent + 62));
    }

    double sampleRate_ = 44100.0;
    double overallScale_ = 1.0;
    double iirAmountA_ = 0.00069;

    double fixA0_ = 0.0;
    double fixA1_ = 0.0;
    double fixA2_ = 0.0;
    double fixB1_ = 0.0;
    double fixB2_ = 0.0;
    double fixAS1_ = 0.0;
    double fixAS2_ = 0.0;
    double fixBS1_ = 0.0;
    double fixBS2_ = 0.0;

    double iirSampleA_ = 0.0;
    uint32_t fpd_ = 17U;
};
} // namespace aw
