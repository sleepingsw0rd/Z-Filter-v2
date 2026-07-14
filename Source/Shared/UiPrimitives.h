#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class KnobComponent : public juce::Slider
{
public:
    enum Size { Large, Small };

    explicit KnobComponent(Size size) : knobSize(size)
    {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colours::transparentBlack);
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
        auto cx = bounds.getCentreX();
        auto cy = bounds.getCentreY();

        float sliderPos = (float) valueToProportionOfLength(getValue());
        float startAngle = juce::MathConstants<float>::pi * 1.2f;
        float endAngle = juce::MathConstants<float>::pi * 2.8f;
        float angle = startAngle + sliderPos * (endAngle - startAngle);

        if (knobSize == Large)
        {
            juce::ColourGradient grad(juce::Colour(0xff555555), cx, cy - radius,
                                      juce::Colour(0xff1a1a1a), cx, cy + radius, false);
            g.setGradientFill(grad);
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

            g.setColour(juce::Colour(0xff333333));
            g.drawEllipse(cx - radius + 1, cy - radius + 1, (radius - 1) * 2.0f, (radius - 1) * 2.0f, 1.5f);

            float pointerLen = radius * 0.75f;
            float px = cx + std::sin(angle) * pointerLen;
            float py = cy - std::cos(angle) * pointerLen;
            float ix = cx + std::sin(angle) * (radius * 0.25f);
            float iy = cy - std::cos(angle) * (radius * 0.25f);
            g.setColour(juce::Colours::white);
            g.drawLine(ix, iy, px, py, 3.0f);
        }
        else
        {
            g.setColour(juce::Colour(0xff2a2a2a));
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

            g.setColour(juce::Colour(0xff444444));
            g.drawEllipse(cx - radius + 0.5f, cy - radius + 0.5f, (radius - 0.5f) * 2.0f, (radius - 0.5f) * 2.0f, 1.0f);

            float pointerLen = radius * 0.7f;
            float px = cx + std::sin(angle) * pointerLen;
            float py = cy - std::cos(angle) * pointerLen;
            float ix = cx + std::sin(angle) * (radius * 0.2f);
            float iy = cy - std::cos(angle) * (radius * 0.2f);
            g.setColour(juce::Colours::white);
            g.drawLine(ix, iy, px, py, 1.5f);
        }
    }

private:
    Size knobSize;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KnobComponent)
};

class LEDComponent : public juce::Component
{
public:
    LEDComponent() = default;

    void setActive(bool active)
    {
        if (isActive != active)
        {
            isActive = active;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(1.0f);
        auto cx = bounds.getCentreX();
        auto cy = bounds.getCentreY();
        auto r = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;

        if (isActive)
        {
            g.setColour(juce::Colour(0x40ff2020));
            g.fillEllipse(cx - r * 1.5f, cy - r * 1.5f, r * 3.0f, r * 3.0f);
            g.setColour(juce::Colour(0xffff3030));
            g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
            g.setColour(juce::Colour(0x60ffffff));
            g.fillEllipse(cx - r * 0.4f, cy - r * 0.5f, r * 0.6f, r * 0.5f);
        }
        else
        {
            g.setColour(juce::Colour(0xff401010));
            g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
    }

private:
    bool isActive = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LEDComponent)
};

class RoundButtonComponent : public juce::Component
{
public:
    RoundButtonComponent() = default;

    std::function<void()> onClick;

    void setText(const juce::String& newText)
    {
        if (buttonText != newText)
        {
            buttonText = newText;
            repaint();
        }
    }

    void setActive(bool shouldBeActive)
    {
        if (active != shouldBeActive)
        {
            active = shouldBeActive;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced(1.0f);
        float cornerSize = bounds.getHeight() * 0.42f;

        g.setColour(juce::Colour(0x50000000));
        g.fillRoundedRectangle(bounds.translated(0.0f, 1.5f), cornerSize);

        if (pressed)
        {
            g.setColour(juce::Colour(0xff282828));
            g.fillRoundedRectangle(bounds.translated(0.0f, 1.0f), cornerSize);
        }
        else if (active)
        {
            juce::ColourGradient grad(juce::Colour(0xff7a7a7a), bounds.getCentreX(), bounds.getY(),
                                      juce::Colour(0xff3a3a3a), bounds.getCentreX(), bounds.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(bounds, cornerSize);
            g.setColour(juce::Colour(0x35ffffff));
            g.drawRoundedRectangle(bounds.reduced(0.5f), cornerSize, 1.0f);
        }
        else
        {
            juce::ColourGradient grad(juce::Colour(0xff555555), bounds.getCentreX(), bounds.getY(),
                                      juce::Colour(0xff2a2a2a), bounds.getCentreX(), bounds.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(bounds, cornerSize);
            g.setColour(juce::Colour(0x18ffffff));
            g.drawRoundedRectangle(bounds.reduced(0.5f), cornerSize, 1.0f);
        }

        if (buttonText.isNotEmpty())
        {
            const auto alpha = isEnabled() ? (active ? 1.0f : 0.92f) : 0.45f;
            g.setColour(juce::Colours::white.withAlpha(alpha));
            g.setFont(juce::Font(bounds.getHeight() * 0.42f, juce::Font::bold));
            g.drawFittedText(buttonText, getLocalBounds().reduced(4, 2), juce::Justification::centred, 1);
        }
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        pressed = true;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        pressed = false;
        repaint();
        if (getLocalBounds().contains(e.getPosition()) && onClick)
            onClick();
    }

private:
    bool active = false;
    bool pressed = false;
    juce::String buttonText;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoundButtonComponent)
};

class CircleButtonComponent : public juce::Component
{
public:
    CircleButtonComponent() = default;

    std::function<void()> onClick;

    void paint(juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        float diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
        float radius = diameter * 0.5f;
        auto centre = bounds.getCentre();

        g.setColour(juce::Colour(0x40000000));
        g.fillEllipse(centre.x - radius, centre.y - radius + 1.5f, diameter, diameter);
        g.setColour(juce::Colour(0xff1a1a1a));
        g.fillEllipse(centre.x - radius, centre.y - radius, diameter, diameter);
        g.setColour(juce::Colour(0xff3a3a3a));
        g.drawEllipse(centre.x - radius + 0.5f, centre.y - radius + 0.5f, diameter - 1.0f, diameter - 1.0f, 1.0f);

        if (active)
        {
            float glowR = radius * 0.45f;
            g.setColour(juce::Colour(0x40ff2020));
            g.fillEllipse(centre.x - glowR * 1.5f, centre.y - glowR * 1.5f, glowR * 3.0f, glowR * 3.0f);
            g.setColour(juce::Colour(0xffff3030));
            g.fillEllipse(centre.x - glowR, centre.y - glowR, glowR * 2.0f, glowR * 2.0f);
        }
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        pressed = true;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        pressed = false;
        repaint();
        if (onClick && getLocalBounds().contains(e.getPosition()))
            onClick();
    }

    void setActive(bool shouldBeActive)
    {
        if (active != shouldBeActive)
        {
            active = shouldBeActive;
            repaint();
        }
    }

    bool isActive() const { return active; }

private:
    bool active = false;
    bool pressed = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircleButtonComponent)
};
