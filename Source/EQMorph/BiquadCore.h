#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

namespace aw
{
struct BiquadCoefficients
{
    double b0 = 1.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a1 = 0.0;
    double a2 = 0.0;
};

class BiquadCore
{
public:
    void reset() noexcept
    {
        x1_ = x2_ = 0.0;
        y1_ = y2_ = 0.0;
    }

    void setCoefficients(const BiquadCoefficients& c) noexcept
    {
        coeffs_ = c;
    }

    [[nodiscard]] double processSample(double x) noexcept
    {
        const auto y = (coeffs_.b0 * x) + (coeffs_.b1 * x1_) + (coeffs_.b2 * x2_)
                     - (coeffs_.a1 * y1_) - (coeffs_.a2 * y2_);

        x2_ = x1_;
        x1_ = x;
        y2_ = y1_;
        y1_ = y;
        return y;
    }

    static bool areFinite(const BiquadCoefficients& c) noexcept
    {
        return std::isfinite(c.b0) && std::isfinite(c.b1) && std::isfinite(c.b2)
            && std::isfinite(c.a1) && std::isfinite(c.a2);
    }

    static double maxPoleRadius(const BiquadCoefficients& c) noexcept
    {
        // Denominator: 1 + a1 z^-1 + a2 z^-2 -> z^2 + a1 z + a2.
        const auto disc = (c.a1 * c.a1) - (4.0 * c.a2);
        if (disc >= 0.0)
        {
            const auto rootDisc = std::sqrt(disc);
            const auto p1 = (-c.a1 + rootDisc) * 0.5;
            const auto p2 = (-c.a1 - rootDisc) * 0.5;
            return std::max(std::abs(p1), std::abs(p2));
        }

        if (c.a2 <= 0.0)
            return std::numeric_limits<double>::infinity();

        return std::sqrt(c.a2);
    }

private:
    BiquadCoefficients coeffs_{};
    double x1_ = 0.0;
    double x2_ = 0.0;
    double y1_ = 0.0;
    double y2_ = 0.0;
};
} // namespace aw
