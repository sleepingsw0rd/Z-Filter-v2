#pragma once

#include <array>
#include <cmath>

#include <juce_audio_processors/juce_audio_processors.h>

namespace zfilter::dsp
{
inline double bpmOrDefault(juce::AudioPlayHead* playHead) noexcept
{
    double bpm = 120.0;

    if (playHead != nullptr)
    {
        if (auto position = playHead->getPosition())
        {
            if (position->getBpm().hasValue())
                bpm = *position->getBpm();
        }
    }

    return bpm;
}

inline double syncedLfoFrequencyHz(float speedParameter, double bpm) noexcept
{
    static constexpr std::array<double, 27> beatsPerCycle {
        16.0, 24.0, 10.667,
        8.0, 12.0, 5.333,
        4.0, 6.0, 2.667,
        2.0, 3.0, 1.333,
        1.0, 1.5, 0.667,
        0.5, 0.75, 0.333,
        0.25, 0.375, 0.167,
        0.125, 0.1875, 0.0833,
        0.0625, 0.09375, 0.04167
    };

    constexpr int numDivisions = static_cast<int>(beatsPerCycle.size());
    const int divisionIndex = juce::jlimit(
        0,
        numDivisions - 1,
        static_cast<int>(speedParameter * (numDivisions - 1) + 0.5f));
    const double secondsPerBeat = 60.0 / bpm;
    const double cyclePeriod = beatsPerCycle[static_cast<std::size_t>(divisionIndex)] * secondsPerBeat;
    return 1.0 / cyclePeriod;
}

inline double freeLfoFrequencyHz(float speedParameter) noexcept
{
    return 0.01 * pow(2000.0, static_cast<double>(speedParameter));
}
}
