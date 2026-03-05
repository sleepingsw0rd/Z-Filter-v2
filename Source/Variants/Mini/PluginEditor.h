#pragma once

#include "PluginProcessor.h"
#include "Shared/UiPrimitives.h"

class DotMatrixLCD : public juce::Component
{
public:
    DotMatrixLCD();

    void setText(int row, const juce::String& text);
    void paint(juce::Graphics& g) override;

private:
    static constexpr int kRows = 4;
    static constexpr int kCols = 16;
    static constexpr int kCharW = 5;
    static constexpr int kCharH = 7;

    juce::String rows[kRows];
    bool dirty = true;

    static const uint8_t font5x7[];
    void drawChar(juce::Graphics& g, char ch, float x, float y, float dotSize, float dotPitch) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DotMatrixLCD)
};

class ZFilterMiniEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit ZFilterMiniEditor(ZFilterMiniProcessor&);
    ~ZFilterMiniEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    ZFilterMiniProcessor& processorRef;

    juce::Image backgroundImage;
    DotMatrixLCD lcd;

    KnobComponent frequencyKnob { KnobComponent::Large };
    KnobComponent polesKnob { KnobComponent::Small };
    KnobComponent outputKnob { KnobComponent::Small };
    KnobComponent inputKnob { KnobComponent::Small };
    KnobComponent mixKnob { KnobComponent::Small };

    RoundButtonComponent lpBtn;
    RoundButtonComponent hpBtn;
    RoundButtonComponent bpBtn;
    RoundButtonComponent ntBtn;
    RoundButtonComponent freqSmoothBtn;

    LEDComponent lpLED;
    LEDComponent hpLED;
    LEDComponent bpLED;
    LEDComponent ntLED;
    LEDComponent freqSmoothLED;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> polesAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    void updateDisplay();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZFilterMiniEditor)
};
