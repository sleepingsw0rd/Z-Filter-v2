#pragma once

#include "PluginProcessor.h"
#include "Shared/DotMatrixLCD.h"
#include "Shared/UiPrimitives.h"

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
    DotMatrixLCD lcd { 16 };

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
