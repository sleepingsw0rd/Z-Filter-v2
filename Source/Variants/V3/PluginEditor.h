#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Variants/Main/PluginProcessor.h"

class ZFilterEditor final : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit ZFilterEditor(ZFilterProcessor&);
    ~ZFilterEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class ModernLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        ModernLookAndFeel();

        void drawRotarySlider(juce::Graphics&, int, int, int, int, float,
                              float, float, juce::Slider&) override;
        void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                                  bool, bool) override;
        void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
        void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int,
                          juce::ComboBox&) override;
        void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
        void drawLabel(juce::Graphics&, juce::Label&) override;
    };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void configureSlider(juce::Slider&, const juce::String&, bool large = false);
    void configureToggle(juce::ToggleButton&, const juce::String&);
    void configureCombo(juce::ComboBox&, const juce::StringArray&);
    void drawCard(juce::Graphics&, juce::Rectangle<int>, const juce::String&,
                  juce::Colour accent = {});
    void drawControlLabel(juce::Graphics&, const juce::Component&) const;
    void drawStatusPanel(juce::Graphics&);
    float read(const char*) const;
    void updateControlAvailability();

    ZFilterProcessor& processorRef;
    ModernLookAndFeel lookAndFeel;

    std::unique_ptr<juce::Component> responseGraph;

    juce::ToggleButton filterAEnabled;
    juce::ComboBox filterAType;
    juce::Slider filterAQ;
    juce::ToggleButton filterBEnabled;
    juce::ComboBox filterBType;
    juce::Slider filterBQ;

    juce::Slider frequency;
    juce::ToggleButton frequencySmooth;
    juce::Slider resonance;
    juce::Slider input;
    juce::Slider output;
    juce::Slider mix;

    juce::ToggleButton morphEnabled;
    juce::Slider morph;
    juce::ToggleButton morphSmooth2;
    juce::ToggleButton morphSmooth3;

    juce::ComboBox envelopeMode;
    juce::Slider envelopeAmount;
    juce::Slider envelopeAttack;
    juce::Slider envelopeRelease;
    juce::Slider envelopeSensitivity;
    juce::Slider envelopeShape;

    juce::ComboBox lfoTarget;
    juce::Slider lfoSpeed;
    juce::Slider lfoDepth;
    juce::ToggleButton lfoSync;

    juce::ToggleButton bypass;
    juce::ToggleButton zOutput;

    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZFilterEditor)
};
