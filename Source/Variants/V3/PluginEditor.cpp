#include "PluginEditor.h"

#include "Shared/LfoTiming.h"
#include "Variants/Main/FilterResponseWindow.h"

#include <cmath>

namespace
{
const juce::Colour pageColour      { 0xff090c10 };
const juce::Colour panelColour     { 0xff14191f };
const juce::Colour panelEdge       { 0xff2b333c };
const juce::Colour mintColour      { 0xffa9d9bf };
const juce::Colour limeColour      { 0xffd8ff72 };
const juce::Colour filterAColour   { 0xffff795f };
const juce::Colour filterBColour   { 0xff54a8ff };
const juce::Colour textColour      { 0xffe8edf1 };
const juce::Colour mutedTextColour { 0xff89939d };

juce::String percent(double value, int decimals = 0)
{
    return juce::String(value * 100.0, decimals) + "%";
}

juce::String signedPercent(double value)
{
    const auto amount = value * 100.0;
    return (amount > 0.0 ? "+" : juce::String()) + juce::String(amount, 0) + "%";
}

double qScale(double normalized)
{
    return std::pow(64.0, juce::jlimit(0.0, 1.0, normalized) - 0.5);
}

double attackMs(double normalized)
{
    return 2.0 * std::pow(500.0, juce::jlimit(0.0, 1.0, normalized));
}

double releaseMs(double normalized)
{
    return 20.0 * std::pow(300.0, juce::jlimit(0.0, 1.0, normalized));
}

juce::String milliseconds(double value)
{
    return value >= 1000.0 ? juce::String(value / 1000.0, 1) + " s"
                           : juce::String(value, value < 100.0 ? 1 : 0) + " ms";
}
}

ZFilterEditor::ModernLookAndFeel::ModernLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, textColour);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff0c1014));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::rotarySliderFillColourId, limeColour);
    setColour(juce::ComboBox::textColourId, textColour);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d1116));
    setColour(juce::ComboBox::outlineColourId, panelEdge);
    setColour(juce::ComboBox::arrowColourId, mintColour);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff11161c));
    setColour(juce::PopupMenu::textColourId, textColour);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff29343a));
    setColour(juce::PopupMenu::highlightedTextColourId, limeColour);
}

void ZFilterEditor::ModernLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                                        int x, int y, int width, int height,
                                                        float sliderPos,
                                                        float rotaryStartAngle,
                                                        float rotaryEndAngle,
                                                        juce::Slider& slider)
{
    const auto diameter = static_cast<float>(juce::jmin(width, height)) - 8.0f;
    const auto radius = diameter * 0.5f;
    const auto centre = juce::Point<float>(static_cast<float>(x) + width * 0.5f,
                                           static_cast<float>(y) + height * 0.5f);
    const auto bounds = juce::Rectangle<float>(diameter, diameter).withCentre(centre);
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto enabledAlpha = slider.isEnabled() ? 1.0f : 0.28f;
    const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId)
                              .withMultipliedAlpha(enabledAlpha);

    g.setColour(juce::Colour(0xff07090c).withMultipliedAlpha(enabledAlpha));
    g.fillEllipse(bounds);
    g.setColour(panelEdge.withMultipliedAlpha(enabledAlpha));
    g.drawEllipse(bounds.reduced(1.0f), 1.2f);

    const auto arcBounds = bounds.reduced(5.0f);
    juce::Path backgroundArc;
    backgroundArc.addCentredArc(centre.x, centre.y, arcBounds.getWidth() * 0.5f,
                                arcBounds.getHeight() * 0.5f, 0.0f,
                                rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff343c45).withMultipliedAlpha(enabledAlpha));
    g.strokePath(backgroundArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));

    if (sliderPos > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc(centre.x, centre.y, arcBounds.getWidth() * 0.5f,
                               arcBounds.getHeight() * 0.5f, 0.0f,
                               rotaryStartAngle, angle, true);
        g.setColour(accent);
        g.strokePath(valueArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    juce::Path pointer;
    const auto pointerLength = radius * 0.58f;
    const auto pointerWidth = juce::jmax(2.0f, radius * 0.055f);
    pointer.addRoundedRectangle(-pointerWidth * 0.5f, -radius * 0.69f,
                                pointerWidth, pointerLength, pointerWidth * 0.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(textColour.withMultipliedAlpha(enabledAlpha));
    g.fillPath(pointer);
    g.setColour(accent.withAlpha(0.45f * enabledAlpha));
    g.fillEllipse(juce::Rectangle<float>(radius * 0.34f, radius * 0.34f).withCentre(centre));
}

void ZFilterEditor::ModernLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                            juce::Button& button,
                                                            const juce::Colour&,
                                                            bool highlighted,
                                                            bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto colour = button.getToggleState() ? mintColour : juce::Colour(0xff171d24);
    if (highlighted)
        colour = colour.brighter(0.08f);
    if (down)
        colour = colour.darker(0.12f);
    g.setColour(colour.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.35f));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(panelEdge);
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
}

void ZFilterEditor::ModernLookAndFeel::drawButtonText(juce::Graphics& g,
                                                      juce::TextButton& button,
                                                      bool, bool)
{
    g.setColour(button.getToggleState() ? pageColour : textColour);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

void ZFilterEditor::ModernLookAndFeel::drawToggleButton(juce::Graphics& g,
                                                        juce::ToggleButton& button,
                                                        bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const auto active = button.getToggleState();
    auto fill = active ? mintColour : juce::Colour(0xff171d24);
    if (highlighted)
        fill = fill.brighter(0.07f);
    if (down)
        fill = fill.darker(0.12f);
    const auto alpha = button.isEnabled() ? 1.0f : 0.35f;

    g.setColour(fill.withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(bounds, bounds.getHeight() * 0.5f);
    g.setColour(panelEdge.withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(bounds, bounds.getHeight() * 0.5f, 1.0f);
    g.setColour((active ? pageColour : textColour).withMultipliedAlpha(alpha));
    g.setFont(juce::Font(10.5f, juce::Font::bold));
    g.drawText(button.getButtonText(), button.getLocalBounds().reduced(8, 0),
               juce::Justification::centred);
}

void ZFilterEditor::ModernLookAndFeel::drawComboBox(juce::Graphics& g,
                                                    int width, int height, bool,
                                                    int, int, int, int,
                                                    juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f,
                                         static_cast<float>(width - 1),
                                         static_cast<float>(height - 1));
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    juce::Path arrow;
    const auto cx = static_cast<float>(width - 17);
    const auto cy = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
    arrow.lineTo(cx, cy + 2.0f);
    arrow.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.strokePath(arrow, juce::PathStrokeType(1.8f));
}

void ZFilterEditor::ModernLookAndFeel::positionComboBoxText(juce::ComboBox& box,
                                                            juce::Label& label)
{
    label.setBounds(12, 1, box.getWidth() - 38, box.getHeight() - 2);
    label.setFont(juce::Font(12.0f, juce::Font::bold));
}

void ZFilterEditor::ModernLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.setColour(label.findColour(juce::Label::textColourId)
                     .withMultipliedAlpha(label.isEnabled() ? 1.0f : 0.35f));
    g.setFont(label.getFont());
    g.drawFittedText(label.getText(), label.getLocalBounds().reduced(3, 0),
                     label.getJustificationType(), 1, 0.9f);
}

ZFilterEditor::ZFilterEditor(ZFilterProcessor& processor)
    : AudioProcessorEditor(&processor), processorRef(processor)
{
    setOpaque(true);
    setLookAndFeel(&lookAndFeel);

    responseGraph = createFilterResponseComponent(processorRef);
    addAndMakeVisible(*responseGraph);

    configureToggle(filterAEnabled, "A ON");
    configureCombo(filterAType, ZFilterProcessor::getFilterTypeChoiceNames());
    configureSlider(filterAQ, "Q / RES");
    filterAQ.setColour(juce::Slider::rotarySliderFillColourId, filterAColour);

    configureToggle(filterBEnabled, "B ON");
    configureCombo(filterBType, ZFilterProcessor::getFilterTypeChoiceNames());
    configureSlider(filterBQ, "Q / RES");
    filterBQ.setColour(juce::Slider::rotarySliderFillColourId, filterBColour);

    configureSlider(frequency, "CUTOFF", true);
    frequency.setColour(juce::Slider::rotarySliderFillColourId, limeColour);
    configureToggle(frequencySmooth, "SMOOTH");
    configureSlider(input, "INPUT");
    configureSlider(resonance, "POLES");
    configureSlider(output, "LEVEL");
    configureSlider(mix, "MIX");

    configureToggle(morphEnabled, "MORPH ON");
    configureSlider(morph, "POSITION");
    morph.setColour(juce::Slider::rotarySliderFillColourId, limeColour);
    configureToggle(morphSmooth2, "SMOOTH 2");
    configureToggle(morphSmooth3, "SMOOTH 3");

    configureCombo(envelopeMode, ZFilterProcessor::getEnvelopeModeChoiceNames());
    envelopeMode.setName("MODE");
    configureSlider(envelopeAmount, "AMOUNT");
    configureSlider(envelopeAttack, "ATTACK");
    configureSlider(envelopeRelease, "RELEASE");
    configureSlider(envelopeSensitivity, "SENSITIVITY");
    configureSlider(envelopeShape, "SHAPE");

    configureCombo(lfoTarget, { "CUTOFF", "MORPH", "CUTOFF + MORPH" });
    lfoTarget.setName("TARGET");
    configureSlider(lfoSpeed, "RATE");
    configureSlider(lfoDepth, "DEPTH");
    configureToggle(lfoSync, "HOST SYNC");

    configureToggle(bypass, "BYPASS");
    configureToggle(zOutput, "Z-OUTPUT");

    auto attachSlider = [this](const char* id, juce::Slider& slider)
    {
        sliderAttachments.push_back(std::make_unique<SliderAttachment>(processorRef.apvts, id, slider));
    };
    attachSlider("eqQA", filterAQ);
    attachSlider("eqQB", filterBQ);
    attachSlider("frequency", frequency);
    attachSlider("resonance", resonance);
    attachSlider("input", input);
    attachSlider("output", output);
    attachSlider("mix", mix);
    attachSlider("morph", morph);
    attachSlider("envAmount", envelopeAmount);
    attachSlider("envAttack", envelopeAttack);
    attachSlider("envRelease", envelopeRelease);
    attachSlider("envSensitivity", envelopeSensitivity);
    attachSlider("envShape", envelopeShape);
    attachSlider("lfoSpeed", lfoSpeed);
    attachSlider("lfoDepth", lfoDepth);

    auto attachButton = [this](const char* id, juce::ToggleButton& button)
    {
        buttonAttachments.push_back(std::make_unique<ButtonAttachment>(processorRef.apvts, id, button));
    };
    attachButton("filterAEnabled", filterAEnabled);
    attachButton("filterBEnabled", filterBEnabled);
    attachButton("freqSmooth", frequencySmooth);
    attachButton("morphEnabled", morphEnabled);
    attachButton("morphSmooth2", morphSmooth2);
    attachButton("morphSmooth3", morphSmooth3);
    attachButton("lfoSync", lfoSync);
    attachButton("bypass", bypass);
    attachButton("zOutputStage", zOutput);

    comboAttachments.push_back(std::make_unique<ComboAttachment>(processorRef.apvts, "filterTypeA", filterAType));
    comboAttachments.push_back(std::make_unique<ComboAttachment>(processorRef.apvts, "filterTypeB", filterBType));
    comboAttachments.push_back(std::make_unique<ComboAttachment>(processorRef.apvts, "envMode", envelopeMode));
    comboAttachments.push_back(std::make_unique<ComboAttachment>(processorRef.apvts, "lfoTarget", lfoTarget));

    // SliderAttachment installs the parameter's generic value formatting, so the
    // UI-specific units are deliberately applied after all attachments exist.
    filterAQ.textFromValueFunction = [](double value) { return "x" + juce::String(qScale(value), 2); };
    filterBQ.textFromValueFunction = filterAQ.textFromValueFunction;
    frequency.textFromValueFunction = [](double value) { return percent(value, 1); };
    resonance.textFromValueFunction = [](double value) { return percent(value * value, 0); };
    input.textFromValueFunction = [](double value) { return juce::String((value * 40.0) - 20.0, 1) + " dB"; };
    output.textFromValueFunction = [](double value) { return percent(value, 0); };
    mix.textFromValueFunction = output.textFromValueFunction;
    morph.textFromValueFunction = output.textFromValueFunction;
    envelopeAmount.textFromValueFunction = [](double value) { return signedPercent(value); };
    envelopeAttack.textFromValueFunction = [](double value) { return milliseconds(attackMs(value)); };
    envelopeRelease.textFromValueFunction = [](double value) { return milliseconds(releaseMs(value)); };
    envelopeSensitivity.textFromValueFunction = [](double value) { return percent(value, 0); };
    envelopeShape.textFromValueFunction = [](double value) { return signedPercent((value * 2.0) - 1.0); };
    lfoSpeed.textFromValueFunction = [](double value)
    {
        return juce::String(zfilter::dsp::freeLfoFrequencyHz(static_cast<float>(value)), 2) + " Hz";
    };
    lfoDepth.textFromValueFunction = output.textFromValueFunction;
    for (auto* slider : { &filterAQ, &filterBQ, &frequency, &resonance, &input, &output, &mix,
                          &morph, &envelopeAmount, &envelopeAttack, &envelopeRelease,
                          &envelopeSensitivity, &envelopeShape, &lfoSpeed, &lfoDepth })
        slider->updateText();

    auto turnOff = [this](const char* parameterId)
    {
        if (auto* parameter = processorRef.apvts.getParameter(parameterId))
            parameter->setValueNotifyingHost(0.0f);
    };
    morphSmooth2.onClick = [this, turnOff]
    {
        if (morphSmooth2.getToggleState())
            turnOff("morphSmooth3");
    };
    morphSmooth3.onClick = [this, turnOff]
    {
        if (morphSmooth3.getToggleState())
            turnOff("morphSmooth2");
    };

    setSize(1280, 780);
    updateControlAvailability();
    startTimerHz(20);
}

ZFilterEditor::~ZFilterEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ZFilterEditor::configureSlider(juce::Slider& slider, const juce::String& name, bool large)
{
    slider.setName(name);
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, large ? 100 : 72, 20);
    slider.setDoubleClickReturnValue(true, 0.5);
    slider.setMouseDragSensitivity(180);
    addAndMakeVisible(slider);
}

void ZFilterEditor::configureToggle(juce::ToggleButton& button, const juce::String& text)
{
    button.setButtonText(text);
    button.setClickingTogglesState(true);
    addAndMakeVisible(button);
}

void ZFilterEditor::configureCombo(juce::ComboBox& combo, const juce::StringArray& choices)
{
    combo.addItemList(choices, 1);
    combo.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(combo);
}

void ZFilterEditor::paint(juce::Graphics& g)
{
    juce::ColourGradient background(juce::Colour(0xff11171d), 0.0f, 0.0f,
                                    pageColour, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(background);
    g.fillAll();

    g.setColour(juce::Colour(0xff0b0f13));
    g.fillRect(0, 0, getWidth(), 70);
    g.setColour(panelEdge);
    g.drawHorizontalLine(69, 16.0f, static_cast<float>(getWidth() - 16));

    g.setColour(textColour);
    g.setFont(juce::Font(26.0f, juce::Font::bold));
    g.drawText("Z-FILTER", 20, 12, 126, 32, juce::Justification::centredLeft);
    g.setColour(limeColour);
    g.setFont(juce::Font(32.0f, juce::Font::bold));
    g.drawText("3", 147, 8, 28, 38, juce::Justification::centredLeft);
    g.setColour(mutedTextColour);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("MORPHING FILTER / EQ", 21, 43, 240, 16, juce::Justification::centredLeft);
    g.setColour(mintColour);
    g.drawText("MODERN SIGNAL VIEW", 760, 26, 285, 16, juce::Justification::centredRight);

    drawCard(g, { 16, 82, 280, 210 }, "FILTER A", filterAColour);
    drawCard(g, { 16, 304, 280, 216 }, "FILTER B", filterBColour);
    drawCard(g, { 308, 404, 650, 116 }, "SIGNAL STATUS", mintColour);
    drawCard(g, { 970, 82, 294, 285 }, "MASTER CUTOFF", limeColour);
    drawCard(g, { 970, 379, 294, 141 }, "GAIN / SHAPE", mintColour);
    drawCard(g, { 16, 532, 250, 232 }, "MORPH", limeColour);
    drawCard(g, { 278, 532, 620, 232 }, "ENVELOPE", mintColour);
    drawCard(g, { 910, 532, 354, 232 }, "LFO", filterBColour);

    g.setColour(mutedTextColour);
    g.setFont(juce::Font(10.5f));
    const auto typeA = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeA"))));
    const auto typeB = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeB"))));
    g.drawText(ZFilterProcessor::isEqMorphType(typeA) ? "Authored EQ slot" :
               ZFilterProcessor::isAnalogType(typeA) ? "Analog state-variable model" : "Classic Airwindows model",
               164, 210, 114, 34, juce::Justification::centredLeft, true);
    g.drawText(ZFilterProcessor::isEqMorphType(typeB) ? "Authored EQ slot" :
               ZFilterProcessor::isAnalogType(typeB) ? "Analog state-variable model" : "Classic Airwindows model",
               164, 432, 114, 34, juce::Justification::centredLeft, true);

    drawControlLabel(g, filterAQ);
    drawControlLabel(g, filterBQ);
    drawControlLabel(g, input);
    drawControlLabel(g, resonance);
    drawControlLabel(g, output);
    drawControlLabel(g, mix);
    drawControlLabel(g, morph);
    drawControlLabel(g, envelopeAmount);
    drawControlLabel(g, envelopeAttack);
    drawControlLabel(g, envelopeRelease);
    drawControlLabel(g, envelopeSensitivity);
    drawControlLabel(g, envelopeShape);
    drawControlLabel(g, lfoSpeed);
    drawControlLabel(g, lfoDepth);

    g.setColour(mutedTextColour);
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText("FILTER MODEL", 32, 122, 150, 14, juce::Justification::centredLeft);
    g.drawText("FILTER MODEL", 32, 344, 150, 14, juce::Justification::centredLeft);
    g.drawText("MODE", 298, 557, 128, 14, juce::Justification::centredLeft);
    g.drawText("TARGET", 930, 557, 160, 14, juce::Justification::centredLeft);

    drawStatusPanel(g);
}

void ZFilterEditor::drawCard(juce::Graphics& g, juce::Rectangle<int> area,
                             const juce::String& title, juce::Colour accent)
{
    if (accent.isTransparent())
        accent = panelEdge;
    auto bounds = area.toFloat();
    g.setColour(panelColour);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(panelEdge);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);
    g.setColour(accent.withAlpha(0.85f));
    g.fillRoundedRectangle(static_cast<float>(area.getX() + 14), static_cast<float>(area.getY() + 15),
                           3.0f, 16.0f, 1.5f);
    g.setColour(textColour);
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.drawText(title, area.getX() + 25, area.getY() + 10, area.getWidth() - 40, 25,
               juce::Justification::centredLeft);
}

void ZFilterEditor::drawControlLabel(juce::Graphics& g, const juce::Component& control) const
{
    g.setColour(control.isEnabled() ? mutedTextColour : mutedTextColour.withAlpha(0.35f));
    g.setFont(juce::Font(9.5f, juce::Font::bold));
    g.drawText(control.getName(), control.getX() - 4, control.getY() - 15,
               control.getWidth() + 8, 13, juce::Justification::centred);
}

void ZFilterEditor::drawStatusPanel(juce::Graphics& g)
{
    const auto enabledA = read("filterAEnabled") > 0.5f;
    const auto enabledB = read("filterBEnabled") > 0.5f;
    const auto typeA = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeA"))));
    const auto typeB = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeB"))));
    const auto morphOn = read("morphEnabled") > 0.5f && enabledA && enabledB;
    const auto env = static_cast<ZFilterProcessor::EnvelopeMode>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::EnvelopeModeCount) - 1,
        static_cast<int>(read("envMode"))));
    const auto targetIndex = juce::jlimit(0, 2, static_cast<int>(read("lfoTarget")));
    const juce::StringArray targetNames { "CUTOFF", "MORPH", "CUTOFF + MORPH" };
    const auto sync = read("lfoSync") > 0.5f;
    const auto lfoRate = sync
        ? zfilter::dsp::syncedLfoFrequencyHz(read("lfoSpeed"), 120.0)
        : zfilter::dsp::freeLfoFrequencyHz(read("lfoSpeed"));

    auto route = juce::String("NO FILTER");
    if (enabledA && enabledB)
        route = morphOn ? "MORPH " + percent(read("morph"), 1) : "SERIAL A > B";
    else if (enabledA)
        route = "A ONLY";
    else if (enabledB)
        route = "B ONLY";

    auto smoothing = juce::String("COEFFICIENT");
    if (read("morphSmooth2") > 0.5f)
        smoothing = "SMOOTH 2";
    else if (read("morphSmooth3") > 0.5f)
        smoothing = "SMOOTH 3";

    const juce::String leftLines[] {
        "A  " + juce::String(enabledA ? "ON  " : "OFF  ") + ZFilterProcessor::getFilterTypeDisplayName(typeA)
            + "   Q x" + juce::String(qScale(read("eqQA")), 2),
        "B  " + juce::String(enabledB ? "ON  " : "OFF  ") + ZFilterProcessor::getFilterTypeDisplayName(typeB)
            + "   Q x" + juce::String(qScale(read("eqQB")), 2),
        "CUTOFF " + percent(read("frequency"), 1) + "   POLES " + percent(read("resonance") * read("resonance"), 0),
        "ROUTE " + route + "   LAW " + smoothing
    };

    const juce::String rightLines[] {
        "ENV " + ZFilterProcessor::getEnvelopeModeDisplayName(env) + "   AMOUNT " + signedPercent(read("envAmount"))
            + "   SHAPE " + signedPercent((read("envShape") * 2.0f) - 1.0f),
        "ATTACK " + milliseconds(attackMs(read("envAttack"))) + "   "
            + (env == ZFilterProcessor::EnvAr ? "DECAY " : "RELEASE ")
            + milliseconds(releaseMs(read("envRelease"))) + "   SENSE " + percent(read("envSensitivity"), 0),
        "LFO " + targetNames[targetIndex] + "   " + juce::String(lfoRate, 2) + " Hz   DEPTH "
            + percent(read("lfoDepth"), 0) + (sync ? "   SYNC @ 120 BPM" : "   FREE"),
        "INPUT " + percent(read("input"), 0) + "   LEVEL " + percent(read("output"), 0)
            + "   MIX " + percent(read("mix"), 0)
            + (read("freqSmooth") > 0.5f ? "   FREQ SMOOTH" : "")
            + (read("zOutputStage") > 0.5f ? "   Z-OUT" : "")
            + (read("bypass") > 0.5f ? "   BYPASSED" : "")
    };

    g.setFont(juce::Font(10.2f, juce::Font::bold));
    for (int row = 0; row < 4; ++row)
    {
        const auto y = 440 + row * 18;
        g.setColour(row < 2 ? (row == 0 ? filterAColour : filterBColour) : mintColour);
        g.drawFittedText(leftLines[row], 324, y, 300, 16, juce::Justification::centredLeft, 1, 0.82f);
        g.setColour(row == 2 ? filterBColour : mintColour);
        g.drawFittedText(rightLines[row], 632, y, 310, 16, juce::Justification::centredLeft, 1, 0.76f);
    }
}

void ZFilterEditor::resized()
{
    responseGraph->setBounds(308, 82, 650, 310);

    filterAEnabled.setBounds(206, 91, 72, 26);
    filterAType.setBounds(32, 140, 248, 34);
    filterAQ.setBounds(42, 197, 110, 84);
    filterBEnabled.setBounds(206, 313, 72, 26);
    filterBType.setBounds(32, 362, 248, 34);
    filterBQ.setBounds(42, 419, 110, 84);

    bypass.setBounds(1076, 21, 82, 28);
    zOutput.setBounds(1167, 21, 96, 28);

    frequency.setBounds(1012, 111, 210, 218);
    frequencySmooth.setBounds(1040, 331, 154, 26);
    input.setBounds(979, 419, 65, 88);
    resonance.setBounds(1050, 419, 65, 88);
    output.setBounds(1121, 419, 65, 88);
    mix.setBounds(1192, 419, 65, 88);

    morphEnabled.setBounds(165, 541, 84, 27);
    morph.setBounds(35, 594, 122, 145);
    morphSmooth2.setBounds(158, 613, 90, 28);
    morphSmooth3.setBounds(158, 651, 90, 28);

    envelopeMode.setBounds(298, 574, 128, 32);
    envelopeAmount.setBounds(294, 633, 100, 112);
    envelopeAttack.setBounds(410, 633, 100, 112);
    envelopeRelease.setBounds(526, 633, 100, 112);
    envelopeSensitivity.setBounds(642, 633, 100, 112);
    envelopeShape.setBounds(758, 633, 100, 112);

    lfoTarget.setBounds(930, 574, 160, 32);
    lfoSync.setBounds(1101, 576, 142, 28);
    lfoSpeed.setBounds(938, 633, 120, 112);
    lfoDepth.setBounds(1082, 633, 120, 112);
}

float ZFilterEditor::read(const char* parameterId) const
{
    return *processorRef.apvts.getRawParameterValue(parameterId);
}

void ZFilterEditor::timerCallback()
{
    updateControlAvailability();
    repaint();
}

void ZFilterEditor::updateControlAvailability()
{
    const auto enabledA = read("filterAEnabled") > 0.5f;
    const auto enabledB = read("filterBEnabled") > 0.5f;
    const auto typeA = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeA"))));
    const auto typeB = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
        0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(read("filterTypeB"))));
    const auto qAAvailable = enabledA && (ZFilterProcessor::isEqMorphType(typeA) || ZFilterProcessor::isAnalogType(typeA));
    const auto qBAvailable = enabledB && (ZFilterProcessor::isEqMorphType(typeB) || ZFilterProcessor::isAnalogType(typeB));
    const auto morphAvailable = enabledA && enabledB;
    const auto triggerMode = static_cast<int>(read("envMode")) == ZFilterProcessor::EnvAr;

    filterAType.setEnabled(enabledA);
    filterAQ.setEnabled(qAAvailable);
    filterBType.setEnabled(enabledB);
    filterBQ.setEnabled(qBAvailable);
    morphEnabled.setEnabled(morphAvailable);
    morph.setEnabled(morphAvailable);
    morphSmooth2.setEnabled(morphAvailable);
    morphSmooth3.setEnabled(morphAvailable);
    envelopeRelease.setName(triggerMode ? "DECAY" : "RELEASE");

    filterAType.setAlpha(enabledA ? 1.0f : 0.45f);
    filterBType.setAlpha(enabledB ? 1.0f : 0.45f);
}
