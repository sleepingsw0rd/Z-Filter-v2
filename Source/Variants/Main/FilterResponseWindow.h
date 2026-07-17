#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ZFilterProcessor;

std::unique_ptr<juce::Component> createFilterResponseComponent(ZFilterProcessor& processor);

class FilterResponseWindow final : public juce::DocumentWindow
{
public:
    explicit FilterResponseWindow(ZFilterProcessor& processor);
    ~FilterResponseWindow() override;

    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterResponseWindow)
};
