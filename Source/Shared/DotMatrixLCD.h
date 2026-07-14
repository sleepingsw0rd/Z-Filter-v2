#pragma once

#include <cstdint>

#include <juce_gui_basics/juce_gui_basics.h>

class DotMatrixLCD : public juce::Component
{
public:
    explicit DotMatrixLCD(int columns);

    void setText(int row, const juce::String& text);
    void paint(juce::Graphics& g) override;

private:
    static constexpr int kRows = 4;
    static constexpr int kCharW = 5;
    static constexpr int kCharH = 7;

    juce::String rows[kRows];
    int cols;
    bool dirty = true;

    static const uint8_t font5x7[];
    void drawChar(juce::Graphics& g, char ch, float x, float y, float dotSize, float dotPitch) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DotMatrixLCD)
};
