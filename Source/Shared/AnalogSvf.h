#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace zfilter::analog
{
enum class Mode
{
    lowpass = 0,
    highpass,
    bandpass,
    notch
};

struct StageState
{
    double ic1eq = 0.0;
    double ic2eq = 0.0;

    void reset() noexcept
    {
        ic1eq = 0.0;
        ic2eq = 0.0;
    }
};

inline double cutoffNormToHz(double normalized, double sampleRate) noexcept
{
    const auto t = std::clamp(normalized, 0.0, 1.0);
    const auto hz = 20.0 * std::pow(1000.0, t);
    return std::clamp(hz, 20.0, sampleRate * 0.45);
}

inline double resonanceFromNormalized(double normalized) noexcept
{
    const auto t = std::clamp(normalized, 0.0, 1.0);
    return std::clamp(std::pow(64.0, t - 0.5), 0.125, 8.0);
}

inline double gFromCutoffHz(double cutoffHz, double sampleRate) noexcept
{
    const auto clampedHz = std::clamp(cutoffHz, 20.0, sampleRate * 0.45);
    return std::tan(3.1415926535897932384626433832795 * (clampedHz / sampleRate));
}

inline double dampingFromResonance(double resonance) noexcept
{
    return 1.0 / std::clamp(resonance, 0.125, 8.0);
}

class Cascade
{
public:
    static constexpr int stageCount = 4;

    void reset() noexcept
    {
        for (auto& state : leftStates_)
            state.reset();

        for (auto& state : rightStates_)
            state.reset();
    }

    void process(double& left, double& right, Mode mode, double g, double k, double poles) noexcept
    {
        left = processChannel(left, leftStates_, mode, g, k, poles);
        right = processChannel(right, rightStates_, mode, g, k, poles);
    }

private:
    static double sanitize(double value) noexcept
    {
        if (!std::isfinite(value) || std::abs(value) < 1.0e-30)
            return 0.0;

        return value;
    }

    static double renderMode(double input, double v1, double v2, Mode mode, double k) noexcept
    {
        const auto hp = input - (k * v1) - v2;

        switch (mode)
        {
            case Mode::lowpass:  return v2;
            case Mode::highpass: return hp;
            case Mode::bandpass: return v1 * std::clamp(k, 0.0, 8.0);
            case Mode::notch:    return hp + v2;
        }

        return v2;
    }

    static double processStage(double input, StageState& state, Mode mode, double g, double k) noexcept
    {
        state.ic1eq = sanitize(state.ic1eq);
        state.ic2eq = sanitize(state.ic2eq);

        const auto a1 = 1.0 / (1.0 + (g * (g + k)));
        const auto v3 = input - state.ic2eq;
        const auto v1 = (state.ic1eq + (g * v3)) * a1;
        const auto v2 = state.ic2eq + (g * v1);

        state.ic1eq = sanitize((2.0 * v1) - state.ic1eq);
        state.ic2eq = sanitize((2.0 * v2) - state.ic2eq);

        const auto output = renderMode(input, v1, v2, mode, k);
        if (!std::isfinite(output))
        {
            state.reset();
            return 0.0;
        }

        return output;
    }

    static double processChannel(double input,
                                 std::array<StageState, stageCount>& states,
                                 Mode mode,
                                 double g,
                                 double k,
                                 double poles) noexcept
    {
        double bWet = 1.0;
        double cWet = 1.0;
        double dWet = std::clamp(poles, 0.0, 1.0) * 4.0;

        if (dWet < 1.0)
        {
            bWet = 0.0;
            cWet = 0.0;
            dWet = 0.0;
        }
        else if (dWet < 2.0)
        {
            bWet = dWet - 1.0;
            cWet = 0.0;
            dWet = 0.0;
        }
        else if (dWet < 3.0)
        {
            cWet = dWet - 2.0;
            dWet = 0.0;
        }
        else
        {
            dWet -= 3.0;
        }

        auto output = processStage(input, states[0], mode, g, k);
        auto dry = output;

        if (bWet > 0.0)
        {
            const auto stage = processStage(output, states[1], mode, g, k);
            dry = output = (stage * bWet) + (dry * (1.0 - bWet));
        }

        if (cWet > 0.0)
        {
            const auto stage = processStage(output, states[2], mode, g, k);
            dry = output = (stage * cWet) + (dry * (1.0 - cWet));
        }

        if (dWet > 0.0)
        {
            const auto stage = processStage(output, states[3], mode, g, k);
            output = (stage * dWet) + (dry * (1.0 - dWet));
        }

        return sanitize(output);
    }

    std::array<StageState, stageCount> leftStates_ {};
    std::array<StageState, stageCount> rightStates_ {};
};
} // namespace zfilter::analog
