#pragma once

#include <array>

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
    static constexpr int kCols = 31;
    static constexpr int kCharW = 5;
    static constexpr int kCharH = 7;

    juce::String rows[kRows];
    bool dirty = true;

    static const uint8_t font5x7[];
    void drawChar(juce::Graphics& g, char ch, float x, float y, float dotSize, float dotPitch) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DotMatrixLCD)
};

class InfoOverlayComponent : public juce::Component
{
public:
    InfoOverlayComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

    std::function<void()> onClose;

private:
    static constexpr int tabCount = 6;

    void setActiveTab(int newTab);
    void refreshTabState();

    juce::TextEditor body;
    std::array<RoundButtonComponent, tabCount> tabButtons;
    RoundButtonComponent closeButton;
    juce::Rectangle<int> panelBounds;
    int activeTab = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(InfoOverlayComponent)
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
    KnobComponent filterAKnob { KnobComponent::Small };
    KnobComponent resonanceKnob { KnobComponent::Small };
    KnobComponent eqQAKnob { KnobComponent::Small };
    KnobComponent filterBKnob { KnobComponent::Small };
    KnobComponent eqQBKnob { KnobComponent::Small };
    KnobComponent outputKnob { KnobComponent::Small };
    KnobComponent mixKnob { KnobComponent::Small };
    KnobComponent inputKnob { KnobComponent::Small };
    KnobComponent envAmountKnob { KnobComponent::Small };
    KnobComponent envAttackKnob { KnobComponent::Small };
    KnobComponent envReleaseKnob { KnobComponent::Small };
    KnobComponent envSensitivityKnob { KnobComponent::Small };
    KnobComponent envShapeKnob { KnobComponent::Small };
    KnobComponent lfoSpeedKnob { KnobComponent::Small };
    KnobComponent lfoDepthKnob { KnobComponent::Small };

    RoundButtonComponent bypassBtn;
    RoundButtonComponent infoBtn;
    RoundButtonComponent lfoSyncBtn;
    RoundButtonComponent zOutBtn;

    RoundButtonComponent morphEnableBtn;
    KnobComponent morphKnob { KnobComponent::Small };
    RoundButtonComponent envModeBtn;
    RoundButtonComponent lfoTargetBtn;
    CircleButtonComponent smooth1Btn;
    CircleButtonComponent smooth2Btn;
    CircleButtonComponent smooth3Btn;

    LEDComponent bypassLED;
    LEDComponent lfoSyncLED;
    LEDComponent zOutLED;
    LEDComponent morphEnableLED;
    LEDComponent filterALED;
    LEDComponent filterBLED;
    LEDComponent lfoTargetLED;

    InfoOverlayComponent infoOverlay;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resonanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> eqQAAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> eqQBAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> envAmountAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> envAttackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> envReleaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> envSensitivityAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> envShapeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoSpeedAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphAttachment;

    void applyFilterSelectorChange(bool isA, double knobValue);
    double getFilterSelectorValue(bool enabled, int typeIndex) const;
    void setInfoOverlayVisible(bool shouldBeVisible);
    void updateDisplay();

    bool syncingFilterSelectors = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZFilterEditor)
};
