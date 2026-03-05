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
    static constexpr int kCols = 29;
    static constexpr int kCharW = 5;
    static constexpr int kCharH = 7;

    juce::String rows[kRows];
    bool dirty = true;

    static const uint8_t font5x7[];
    void drawChar(juce::Graphics& g, char ch, float x, float y, float dotSize, float dotPitch) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DotMatrixLCD)
};

class ZFilterEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit ZFilterEditor(ZFilterProcessor&);
    ~ZFilterEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    ZFilterProcessor& processorRef;

    juce::Image backgroundImage;
    DotMatrixLCD lcd;

    KnobComponent frequencyKnob { KnobComponent::Large };

    RoundButtonComponent filterAEnableBtn;
    LEDComponent filterAEnableLED;
    RoundButtonComponent lpABtn, hpABtn, bpABtn, ntABtn;
    LEDComponent lpALED, hpALED, bpALED, ntALED;
    RoundButtonComponent eqA1Btn, eqA2Btn, eqA3Btn, eqA4Btn, eqA5Btn, eqA6Btn, eqA7Btn, eqA8Btn;
    LEDComponent eqA1LED, eqA2LED, eqA3LED, eqA4LED, eqA5LED, eqA6LED, eqA7LED, eqA8LED;
    KnobComponent polesAKnob { KnobComponent::Small };

    RoundButtonComponent filterBEnableBtn;
    LEDComponent filterBEnableLED;
    RoundButtonComponent lpBBtn, hpBBtn, bpBBtn, ntBBtn;
    LEDComponent lpBLED, hpBLED, bpBLED, ntBLED;
    RoundButtonComponent eqB1Btn, eqB2Btn, eqB3Btn, eqB4Btn, eqB5Btn, eqB6Btn, eqB7Btn, eqB8Btn;
    LEDComponent eqB1LED, eqB2LED, eqB3LED, eqB4LED, eqB5LED, eqB6LED, eqB7LED, eqB8LED;
    KnobComponent polesBKnob { KnobComponent::Small };

    RoundButtonComponent routingBtn;
    LEDComponent routingLED;

    KnobComponent lfoASpeedKnob { KnobComponent::Small };
    KnobComponent lfoADepthKnob { KnobComponent::Small };
    RoundButtonComponent lfoASyncBtn;
    LEDComponent lfoASyncLED;

    KnobComponent lfoBSpeedKnob { KnobComponent::Small };
    KnobComponent lfoBDepthKnob { KnobComponent::Small };
    RoundButtonComponent lfoBSyncBtn;
    LEDComponent lfoBSyncLED;

    RoundButtonComponent lfoLinkBtn;
    LEDComponent lfoLinkLED;

    RoundButtonComponent morphEnableBtn;
    LEDComponent morphEnableLED;
    KnobComponent morphKnob { KnobComponent::Small };
    KnobComponent morphLfoSpeedKnob { KnobComponent::Small };
    KnobComponent morphLfoDepthKnob { KnobComponent::Small };
    RoundButtonComponent morphLfoSyncBtn;
    LEDComponent morphLfoSyncLED;

    KnobComponent inputKnob { KnobComponent::Small };
    KnobComponent outputKnob { KnobComponent::Small };
    KnobComponent mixKnob { KnobComponent::Small };
    RoundButtonComponent zOutBtn;
    LEDComponent zOutLED;
    RoundButtonComponent bypassBtn;
    LEDComponent bypassLED;
    CircleButtonComponent smooth1Btn;
    CircleButtonComponent smooth2Btn;
    CircleButtonComponent smooth3Btn;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> polesAAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> polesBAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoASpeedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoADepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoBSpeedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoBDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphLfoSpeedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphLfoDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    void updateDisplay();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZFilterEditor)
};
