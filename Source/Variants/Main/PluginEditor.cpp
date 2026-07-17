#include "PluginEditor.h"
#include "BinaryData.h"
#include "FilterResponseWindow.h"
#include "Shared/VariantSpec.h"

namespace
{
struct InfoSection
{
    const char* title;
    const char* body;
};

constexpr std::array<InfoSection, 6> infoSections {{
    { "Usage",
      "Start with the big Frequency knob to set cutoff, then choose a filter in slot A or B.\n\n"
      "Run one slot by itself for a single filter sound, or enable both slots to blend two filter characters.\n\n"
      "Typical workflow:\n"
      "1. Pick a filter in A.\n"
      "2. Set Frequency and Poles.\n"
      "3. Add resonance with A Res if the type is Analog or EQ.\n"
      "4. Bring in B and Morph if you want movement between two sounds.\n"
      "5. Add Envelope or LFO for automatic motion.\n\n"
      "Input feeds the processing path, Level trims the processed output, and Mix blends wet against dry." },

    { "Filters",
      "Filter A and Filter B are the two processing slots. OFF disables the slot.\n\n"
      "LP / HP / BP / Notch are the original Airwindows Z filter types.\n"
      "Analog LP / HP / BP / Notch are the newer analog-style multimode filters.\n"
      "EQ1 to EQ8 load shaped Z-EQ style responses instead of the Airwindows Z filter family.\n\n"
      "A Res and B Res only apply when the chosen type is Analog or EQ.\n"
      "For Analog filters they act as resonance.\n"
      "For EQ filters they scale Q and shape intensity.\n\n"
      "Poles controls cascade depth. On the Airwindows Z filters it pushes the multi-stage slope harder. On analog filters it drives deeper stage stacking in the analog cascade." },

    { "Morph",
      "Morph only works when both A and B are active.\n\n"
      "Morph turns the blend path on.\n"
      "Morph Amt moves the sound between slot A and slot B.\n\n"
      "Use it to sweep between:\n"
      "- two Airwindows Z filters\n"
      "- two analog filters\n"
      "- two EQ shapes\n"
      "- mixed families for more complex transitions\n\n"
      "Target lets the LFO modulate cutoff, morph, or both, so morph can also become an animated tone control." },

    { "Envelope",
      "Sweep sets how much the input envelope moves the cutoff. Positive values open the filter. Negative values pull it down.\n\n"
      "Peak follows the fastest level changes.\n"
      "RMS follows average energy for smoother motion.\n"
      "Punch adds extra transient emphasis for a harder quack.\n"
      "Trigger converts the detector into a one-shot attack / decay sweep when hits cross the trigger threshold.\n\n"
      "Attack sets how fast the sweep rises.\n"
      "Release sets how fast follower modes fall back.\n"
      "Decay sets how fast Trigger mode falls after opening.\n"
      "Sense scales detector strength in follower modes.\n"
      "Trigger sets how easily Trigger mode fires from incoming audio.\n"
      "Curve reshapes the envelope from smooth to sharp." },

    { "Other",
      "Rate sets free-running LFO speed or tempo division when Sync is on.\n"
      "Depth sets LFO amount.\n"
      "Sync switches between Hz and host sync.\n"
      "Target sends the LFO to cutoff, morph, or both.\n\n"
      "Bypass bypasses the whole plugin.\n"
      "Input sets level into the filter path.\n"
      "Level sets the output level after the shared flavor stage.\n"
      "Mix blends processed signal with dry signal.\n"
      "Sm1 smooths cutoff movement to reduce zippering on fast sweeps." },

    { "Airwindows",
      "The LP, HP, BP, and Notch Airwindows Z filters in Z-Filter Main come from Airwindows code by Chris Johnson, adapted here into this plugin structure.\n\n"
      "The shared output flavor stage also draws from that Airwindows-style processing approach, which is part of why the Airwindows Z filter paths have that slightly driven, opamp-like finish.\n\n"
      "Airwindows code is released under the MIT License. That license allows reuse, modification, and redistribution, provided the copyright and license notice stay with the code.\n\n"
      "This plugin keeps that lineage acknowledged here because those Airwindows building blocks are a real part of the sound and design history." }
}};
}

//==============================================================================
InfoOverlayComponent::InfoOverlayComponent()
{
    setOpaque(false);

    body.setMultiLine(true);
    body.setReadOnly(true);
    body.setScrollbarsShown(true);
    body.setCaretVisible(false);
    body.setPopupMenuEnabled(false);
    body.setWantsKeyboardFocus(false);
    body.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff121212));
    body.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    body.setColour(juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
    body.setColour(juce::TextEditor::textColourId, juce::Colour(0xffdfdfdf));
    body.setColour(juce::CaretComponent::caretColourId, juce::Colours::transparentBlack);
    body.setFont(juce::Font(14.0f));
    addAndMakeVisible(body);

    for (int i = 0; i < tabCount; ++i)
    {
        tabButtons[(size_t)i].setText(infoSections[(size_t)i].title);
        tabButtons[(size_t)i].onClick = [this, i]() { setActiveTab(i); };
        addAndMakeVisible(tabButtons[(size_t)i]);
    }

    closeButton.setText("CLOSE");
    closeButton.onClick = [this]()
    {
        if (onClose)
            onClose();
    };
    addAndMakeVisible(closeButton);

    setActiveTab(0);
}

void InfoOverlayComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xb0000000));

    g.setColour(juce::Colour(0xff101010));
    g.fillRoundedRectangle(panelBounds.toFloat(), 16.0f);

    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawRoundedRectangle(panelBounds.toFloat().reduced(0.5f), 16.0f, 1.5f);

    g.setColour(juce::Colour(0xffefefef));
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("Z-FILTER MAIN HELP", panelBounds.getX() + 22, panelBounds.getY() + 16, 280, 24,
               juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff9c9c9c));
    g.setFont(juce::Font(12.0f));
    g.drawText("Tabbed quick guide", panelBounds.getX() + 22, panelBounds.getY() + 40, 280, 18,
               juce::Justification::centredLeft);
}

void InfoOverlayComponent::resized()
{
    panelBounds = getLocalBounds().reduced(34, 24);
    auto contentArea = panelBounds;

    const auto headerArea = contentArea.removeFromTop(66);
    closeButton.setBounds(headerArea.getRight() - 92, headerArea.getY() + 14, 74, 28);

    auto tabsArea = contentArea.removeFromTop(44).reduced(18, 0);
    constexpr int gap = 8;
    const int buttonWidth = (tabsArea.getWidth() - (gap * (tabCount - 1))) / tabCount;
    int x = tabsArea.getX();
    for (int i = 0; i < tabCount; ++i)
    {
        tabButtons[(size_t)i].setBounds(x, tabsArea.getY(), buttonWidth, 28);
        x += buttonWidth + gap;
    }

    auto bodyArea = contentArea.reduced(18, 12);
    body.setBounds(bodyArea);
}

void InfoOverlayComponent::mouseUp(const juce::MouseEvent& e)
{
    if (!panelBounds.contains(e.getPosition()) && onClose)
        onClose();
}

void InfoOverlayComponent::setActiveTab(int newTab)
{
    activeTab = juce::jlimit(0, tabCount - 1, newTab);
    body.setText(infoSections[(size_t)activeTab].body, false);
    body.moveCaretToTop(false);
    refreshTabState();
}

void InfoOverlayComponent::refreshTabState()
{
    for (int i = 0; i < tabCount; ++i)
        tabButtons[(size_t)i].setActive(i == activeTab);
}

//==============================================================================
// Editor
//==============================================================================
ZFilterEditor::ZFilterEditor(ZFilterProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    const auto windowSize = zfilter::currentVariantSpec().window_size;
    setSize(windowSize.x, windowSize.y);

    // Load background image (1200px wide version with logo)
    backgroundImage = juce::ImageCache::getFromMemory(BinaryData::GUIWithLogo1200_png, BinaryData::GUIWithLogo1200_pngSize);

    // LCD
    addAndMakeVisible(lcd);

    // Knobs
    addAndMakeVisible(frequencyKnob);
    addAndMakeVisible(filterAKnob);
    addAndMakeVisible(resonanceKnob);
    addAndMakeVisible(eqQAKnob);
    addAndMakeVisible(filterBKnob);
    addAndMakeVisible(eqQBKnob);
    addAndMakeVisible(outputKnob);
    addAndMakeVisible(mixKnob);
    addAndMakeVisible(inputKnob);
    addAndMakeVisible(envAmountKnob);
    addAndMakeVisible(envAttackKnob);
    addAndMakeVisible(envReleaseKnob);
    addAndMakeVisible(envSensitivityKnob);
    addAndMakeVisible(envShapeKnob);
    addAndMakeVisible(lfoSpeedKnob);
    addAndMakeVisible(lfoDepthKnob);
    addAndMakeVisible(morphKnob);

    // Buttons
    auto addBtn = [this](RoundButtonComponent& btn) { addAndMakeVisible(btn); };
    addBtn(infoBtn);
    addBtn(responseBtn);
    addBtn(bypassBtn);
    addBtn(lfoSyncBtn);
    addBtn(morphEnableBtn);
    addBtn(envModeBtn);
    addBtn(lfoTargetBtn);
    addAndMakeVisible(smooth1Btn);
    addAndMakeVisible(infoOverlay);
    infoOverlay.setVisible(false);
    infoOverlay.onClose = [this]() { setInfoOverlayVisible(false); };

    // LEDs
    addAndMakeVisible(bypassLED);
    addAndMakeVisible(lfoSyncLED);
    addAndMakeVisible(morphEnableLED);
    addAndMakeVisible(filterALED);
    addAndMakeVisible(filterBLED);
    addAndMakeVisible(lfoTargetLED);

    // Button callbacks
    bypassBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("bypass");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };

    infoBtn.setText("INFO");
    infoBtn.onClick = [this]() {
        setInfoOverlayVisible(!infoOverlay.isVisible());
    };

    responseBtn.setText("CURVE");
    responseBtn.onClick = [this]() {
        const auto isVisible = responseWindow != nullptr && responseWindow->isVisible();
        setResponseWindowVisible(!isVisible);
    };

    zOutBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("zOutputStage");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };

    lfoSyncBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("lfoSync");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };

    // Morph enable toggle
    morphEnableBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("morphEnabled");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };

    filterAKnob.setRange(0.0, (double)ZFilterProcessor::FilterTypeCount, 1.0);
    filterAKnob.onValueChange = [this]() {
        if (!syncingFilterSelectors)
            applyFilterSelectorChange(true, filterAKnob.getValue());
    };

    filterBKnob.setRange(0.0, (double)ZFilterProcessor::FilterTypeCount, 1.0);
    filterBKnob.onValueChange = [this]() {
        if (!syncingFilterSelectors)
            applyFilterSelectorChange(false, filterBKnob.getValue());
    };

    // LFO target 3-way toggle (Cutoff/Morph/Both)
    lfoTargetBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("lfoTarget");
        int current = (int)(param->getValue() * 2.0f + 0.5f);
        int next = (current + 1) % 3;
        param->setValueNotifyingHost((float)next / 2.0f);
    };

    envModeBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("envMode");
        int current = (int)(param->getValue() * (double)(ZFilterProcessor::EnvelopeModeCount - 1) + 0.5);
        int next = (current + 1) % (int)ZFilterProcessor::EnvelopeModeCount;
        param->setValueNotifyingHost((float)next / (float)(ZFilterProcessor::EnvelopeModeCount - 1));
    };

    smooth1Btn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("freqSmooth");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };
    smooth2Btn.onClick = [this]() {
        auto* p2 = processorRef.apvts.getParameter("morphSmooth2");
        auto* p3 = processorRef.apvts.getParameter("morphSmooth3");
        if (p2->getValue() < 0.5f) {
            p2->setValueNotifyingHost(1.0f);
            p3->setValueNotifyingHost(0.0f);
        } else {
            p2->setValueNotifyingHost(0.0f);
        }
    };
    smooth3Btn.onClick = [this]() {
        auto* p2 = processorRef.apvts.getParameter("morphSmooth2");
        auto* p3 = processorRef.apvts.getParameter("morphSmooth3");
        if (p3->getValue() < 0.5f) {
            p3->setValueNotifyingHost(1.0f);
            p2->setValueNotifyingHost(0.0f);
        } else {
            p3->setValueNotifyingHost(0.0f);
        }
    };

    // Parameter attachments
    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "frequency", frequencyKnob);
    resonanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "resonance", resonanceKnob);
    eqQAAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "eqQA", eqQAKnob);
    eqQBAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "eqQB", eqQBKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "output", outputKnob);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "mix", mixKnob);
    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "input", inputKnob);
    envAmountAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "envAmount", envAmountKnob);
    envAttackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "envAttack", envAttackKnob);
    envReleaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "envRelease", envReleaseKnob);
    envSensitivityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "envSensitivity", envSensitivityKnob);
    envShapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "envShape", envShapeKnob);
    lfoSpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoSpeed", lfoSpeedKnob);
    lfoDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoDepth", lfoDepthKnob);
    morphAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "morph", morphKnob);

    updateDisplay();
    startTimerHz(15);
}

ZFilterEditor::~ZFilterEditor()
{
    stopTimer();
}

double ZFilterEditor::getFilterSelectorValue(bool enabled, int typeIndex) const
{
    if (!enabled)
        return 0.0;

    return (double)juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1, typeIndex) + 1.0;
}

void ZFilterEditor::setInfoOverlayVisible(bool shouldBeVisible)
{
    infoOverlay.setVisible(shouldBeVisible);
    if (shouldBeVisible)
        infoOverlay.toFront(false);
    else
        infoBtn.toFront(false);
}

void ZFilterEditor::setResponseWindowVisible(bool shouldBeVisible)
{
    if (shouldBeVisible)
    {
        if (responseWindow == nullptr)
            responseWindow = std::make_unique<FilterResponseWindow>(processorRef);

        responseWindow->setVisible(true);
        responseWindow->toFront(true);
    }
    else if (responseWindow != nullptr)
    {
        responseWindow->setVisible(false);
    }

    responseBtn.setActive(shouldBeVisible);
}

void ZFilterEditor::applyFilterSelectorChange(bool isA, double knobValue)
{
    auto* enabledParam = processorRef.apvts.getParameter(isA ? "filterAEnabled" : "filterBEnabled");
    auto* otherEnabledParam = processorRef.apvts.getParameter(isA ? "filterBEnabled" : "filterAEnabled");
    auto* typeParam = dynamic_cast<juce::RangedAudioParameter*>(
        processorRef.apvts.getParameter(isA ? "filterTypeA" : "filterTypeB"));
    auto* morphEnabledParam = processorRef.apvts.getParameter("morphEnabled");

    if (enabledParam == nullptr || otherEnabledParam == nullptr || typeParam == nullptr || morphEnabledParam == nullptr)
        return;

    const int selectorStep = juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount),
                                          juce::roundToInt(knobValue));

    enabledParam->setValueNotifyingHost(selectorStep > 0 ? 1.0f : 0.0f);

    if (selectorStep > 0)
    {
        const auto typeDen = static_cast<float>(ZFilterProcessor::FilterTypeCount - 1);
        typeParam->setValueNotifyingHost((float)(selectorStep - 1) / typeDen);
    }

    const bool thisEnabled = selectorStep > 0;
    const bool otherEnabled = otherEnabledParam->getValue() > 0.5f;
    if (!(thisEnabled && otherEnabled))
        morphEnabledParam->setValueNotifyingHost(0.0f);
}

void ZFilterEditor::timerCallback()
{
    updateDisplay();
}

void ZFilterEditor::updateDisplay()
{
    // Read params
    int filterTypeA = juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(*processorRef.apvts.getRawParameterValue("filterTypeA")));
    bool filterAEnabled = *processorRef.apvts.getRawParameterValue("filterAEnabled") > 0.5f;
    int filterTypeB = juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(*processorRef.apvts.getRawParameterValue("filterTypeB")));
    bool filterBEnabled = *processorRef.apvts.getRawParameterValue("filterBEnabled") > 0.5f;
    bool morphOn = *processorRef.apvts.getRawParameterValue("morphEnabled") > 0.5f;
    float morph = *processorRef.apvts.getRawParameterValue("morph");
    int envMode = (int)*processorRef.apvts.getRawParameterValue("envMode");
    int lfoTgt = (int)*processorRef.apvts.getRawParameterValue("lfoTarget");
    const auto envModeType = static_cast<ZFilterProcessor::EnvelopeMode>(
        juce::jlimit(0, static_cast<int>(ZFilterProcessor::EnvelopeModeCount) - 1, envMode));
    float freq = *processorRef.apvts.getRawParameterValue("frequency");
    float reso = *processorRef.apvts.getRawParameterValue("resonance");
    float eqQA = *processorRef.apvts.getRawParameterValue("eqQA");
    float eqQB = *processorRef.apvts.getRawParameterValue("eqQB");
    float envAmt = *processorRef.apvts.getRawParameterValue("envAmount");
    float lfoSpd = *processorRef.apvts.getRawParameterValue("lfoSpeed");
    float lfoDpt = *processorRef.apvts.getRawParameterValue("lfoDepth");
    bool bypassed = *processorRef.apvts.getRawParameterValue("bypass") > 0.5f;
    bool lfoSync = *processorRef.apvts.getRawParameterValue("lfoSync") > 0.5f;
    bool freqSmooth = *processorRef.apvts.getRawParameterValue("freqSmooth") > 0.5f;

    const auto typeA = static_cast<ZFilterProcessor::FilterType>(filterTypeA);
    const auto typeB = static_cast<ZFilterProcessor::FilterType>(filterTypeB);
    const bool eqAActive = filterAEnabled && ZFilterProcessor::isEqMorphType(typeA);
    const bool eqBActive = filterBEnabled && ZFilterProcessor::isEqMorphType(typeB);
    const bool analogAActive = filterAEnabled && ZFilterProcessor::isAnalogType(typeA);
    const bool analogBActive = filterBEnabled && ZFilterProcessor::isAnalogType(typeB);
    const bool resAActive = eqAActive || analogAActive;
    const bool resBActive = eqBActive || analogBActive;
    const bool bothFiltersActive = filterAEnabled && filterBEnabled;
    const bool morphAvailable = bothFiltersActive;
    const bool morphActive = morphOn && morphAvailable;

    syncingFilterSelectors = true;
    if (!filterAKnob.isMouseButtonDown())
        filterAKnob.setValue(getFilterSelectorValue(filterAEnabled, filterTypeA), juce::dontSendNotification);
    if (!filterBKnob.isMouseButtonDown())
        filterBKnob.setValue(getFilterSelectorValue(filterBEnabled, filterTypeB), juce::dontSendNotification);
    syncingFilterSelectors = false;

    eqQAKnob.setEnabled(resAActive);
    eqQAKnob.setAlpha(resAActive ? 1.0f : 0.35f);
    eqQBKnob.setEnabled(resBActive);
    eqQBKnob.setAlpha(resBActive ? 1.0f : 0.35f);
    morphEnableBtn.setEnabled(morphAvailable);
    morphEnableBtn.setAlpha(morphAvailable ? 1.0f : 0.35f);
    morphKnob.setEnabled(morphAvailable);
    morphKnob.setAlpha(morphAvailable ? 1.0f : 0.35f);

    auto clipRow = [](juce::String text) {
        return text.substring(0, 31);
    };
    const char* tgtNames[] = { "CUT", "MRP", "C+M" };
    auto formatEqScale = [](float normalized) {
        const auto scale = std::pow(64.0, juce::jlimit(0.0, 1.0, (double)normalized) - 0.5);
        return "Qx" + juce::String(scale, 2);
    };
    auto formatAnalogRes = [](float normalized) {
        const auto resonance = std::pow(64.0, juce::jlimit(0.0, 1.0, (double)normalized) - 0.5);
        return "R:" + juce::String(resonance, 2);
    };
    auto formatSideRow = [&](char side, bool enabled, ZFilterProcessor::FilterType type, float eqParam) {
        const auto prefix = juce::String::charToString(side) + ": ";
        if (!enabled)
            return clipRow(prefix + "OFF");

        const auto shortName = ZFilterProcessor::getFilterTypeShortName(type);

        if (ZFilterProcessor::isEqMorphType(type))
        {
            const auto eqName = ZFilterProcessor::getEqMorphPreset(type).uiName.toUpperCase();
            return clipRow(prefix + shortName + " " + formatEqScale(eqParam) + " " + eqName);
        }

        if (ZFilterProcessor::isAnalogType(type))
            return clipRow(prefix + shortName + " " + formatAnalogRes(eqParam) + " " + ZFilterProcessor::getFilterTypeDisplayName(type));

        return clipRow(prefix + shortName + " " + ZFilterProcessor::getFilterTypeDisplayName(type));
    };

    juce::String row0, row1, row2, row3;
    row0 = formatSideRow('A', filterAEnabled, typeA, eqQA);
    row1 = formatSideRow('B', filterBEnabled, typeB, eqQB);

    const bool classicInPath = (filterAEnabled && !eqAActive) || (filterBEnabled && !eqBActive);
    const int poleIndex = juce::jlimit(0, 3, (int)std::floor(std::pow((double)reso, 2.0) * 4.0));
    const int poleCount = 12 * (poleIndex + 1);
    const auto polesText = classicInPath ? ("POL:" + juce::String(poleCount))
                                         : ((filterAEnabled || filterBEnabled) ? juce::String("POL:EQ")
                                                                              : juce::String("POL:OFF"));
    const auto morphText = morphActive ? ("MRP:" + juce::String(morph * 100.0f, 0) + "%")
                                       : juce::String("MORPH OFF");
    row2 = clipRow("FRQ:" + juce::String(freq * 100.0f, 1) + "% " + polesText + " " + morphText);

    juce::String lfoRateText;
    if (lfoSync)
    {
        static const char* divNames[] = {
            "4/1","4/1D","4/1T","2/1","2/1D","2/1T",
            "1/1","1/1D","1/1T","1/2","1/2D","1/2T",
            "1/4","1/4D","1/4T","1/8","1/8D","1/8T",
            "1/16","1/16D","1/16T","1/32","1/32D","1/32T",
            "1/64","1/64D","1/64T"
        };
        const int divIdx = juce::jlimit(0, 26, (int)(lfoSpd * 26.0f + 0.5f));
        lfoRateText = divNames[divIdx];
    }
    else
    {
        const double hz = 0.01 * std::pow(2000.0, (double)lfoSpd);
        lfoRateText = juce::String(hz, hz < 10.0 ? 1 : 0) + "H";
    }

    const auto lfoTargetText = juce::String(tgtNames[juce::jlimit(0, 2, lfoTgt)]);
    row3 = lfoDpt > 0.001f
        ? ("LFO:" + lfoRateText + " D:" + juce::String(lfoDpt * 100.0f, 0) + "% T:" + lfoTargetText)
        : ("LFO OFF T:" + lfoTargetText);
    const auto envModeText = ZFilterProcessor::getEnvelopeModeShortName(envModeType);
    const auto envAmountText = juce::String(envAmt >= 0.0f ? "+" : "") + juce::String(envAmt * 100.0f, 0) + "%";
    row3 += std::abs(envAmt) > 0.001f
        ? (" E:" + envModeText + envAmountText)
        : (" E:" + envModeText + " OFF");
    if (bypassed) row3 += " BYP";
    row3 = clipRow(row3);

    lcd.setText(0, row0);
    lcd.setText(1, row1);
    lcd.setText(2, row2);
    lcd.setText(3, row3);

    // LEDs
    bypassLED.setActive(bypassed);
    lfoSyncLED.setActive(lfoSync);
    morphEnableLED.setActive(morphActive);
    filterALED.setActive(filterAEnabled);
    filterBLED.setActive(filterBEnabled);
    lfoTargetLED.setActive(lfoTgt > 0);
    smooth1Btn.setActive(freqSmooth);
    responseBtn.setActive(responseWindow != nullptr && responseWindow->isVisible());

    repaint();
}

//==============================================================================
void ZFilterEditor::paint(juce::Graphics& g)
{
    if (backgroundImage.isValid())
        g.drawImageAt(backgroundImage, 0, 0);
    else
        g.fillAll(juce::Colour(0xff1a1a1a));

    // Draw text labels for all controls
    g.setColour(juce::Colour(0xffb0b0b0));
    g.setFont(juce::Font(11.0f));

    // Dynamic labels for Flt A, Flt B, and Tgt
    const char* tgtNames[] = { "CUT", "MRP", "C+M" };
    int filterTypeA = juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(*processorRef.apvts.getRawParameterValue("filterTypeA")));
    bool filterAEnabled = *processorRef.apvts.getRawParameterValue("filterAEnabled") > 0.5f;
    int filterTypeB = juce::jlimit(0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
        static_cast<int>(*processorRef.apvts.getRawParameterValue("filterTypeB")));
    bool filterBEnabled = *processorRef.apvts.getRawParameterValue("filterBEnabled") > 0.5f;
    int lfoTgt = (int)*processorRef.apvts.getRawParameterValue("lfoTarget");
    const auto typeA = static_cast<ZFilterProcessor::FilterType>(filterTypeA);
    const auto typeB = static_cast<ZFilterProcessor::FilterType>(filterTypeB);
    const bool morphAvailable = filterAEnabled && filterBEnabled;
    const bool resAAvailable = filterAEnabled && (ZFilterProcessor::isEqMorphType(typeA) || ZFilterProcessor::isAnalogType(typeA));
    const bool resBAvailable = filterBEnabled && (ZFilterProcessor::isEqMorphType(typeB) || ZFilterProcessor::isAnalogType(typeB));

    juce::String fltALabel = filterAEnabled ? ("A>" + ZFilterProcessor::getFilterTypeShortName(typeA)) : "A>OFF";
    juce::String fltBLabel = filterBEnabled ? ("B>" + ZFilterProcessor::getFilterTypeShortName(typeB)) : "B>OFF";
    juce::String tgtLabel = juce::String("Tgt>") + tgtNames[juce::jlimit(0, 2, lfoTgt)];

    int envMode = juce::jlimit(0, static_cast<int>(ZFilterProcessor::EnvelopeModeCount) - 1,
        static_cast<int>(*processorRef.apvts.getRawParameterValue("envMode")));
    const auto envModeType = static_cast<ZFilterProcessor::EnvelopeMode>(envMode);
    const bool envArMode = envModeType == ZFilterProcessor::EnvAr;
    const auto envModeLabel = ZFilterProcessor::getEnvelopeModeDisplayName(envModeType);
    const auto envSenseLabel = envArMode ? juce::String("Trigger") : juce::String("Sense");
    const auto envReleaseLabel = envArMode ? juce::String("Decay") : juce::String("Release");

    const int headerY = 218;
    const int labelY = 253;
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffd4d4d4));
    g.drawText("FILTERS",   52, headerY, 258, 12, juce::Justification::centred);
    g.drawText("MORPH",    311, headerY, 130, 12, juce::Justification::centred);
    g.drawText("ENVELOPE", 422, headerY, 299, 12, juce::Justification::centred);
    g.drawText("LFO",      734, headerY, 195, 12, juce::Justification::centred);
    g.drawText("GLOBAL",   942, headerY, 190, 12, juce::Justification::centred);

    g.setFont(juce::Font(11.0f));
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText("Bypass",   52, labelY, 50, 14, juce::Justification::centred);
    const auto eqLabelColour = juce::Colour(0xffb0b0b0);

    g.drawText(fltALabel,  104, labelY, 50, 14, juce::Justification::centred);
    g.setColour(eqLabelColour.withMultipliedAlpha(resAAvailable ? 1.0f : 0.35f));
    g.drawText("A Res", 147, labelY, 68, 14, juce::Justification::centred);
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText(fltBLabel,  208, labelY, 50, 14, juce::Justification::centred);
    g.setColour(eqLabelColour.withMultipliedAlpha(resBAvailable ? 1.0f : 0.35f));
    g.drawText("B Res", 251, labelY, 68, 14, juce::Justification::centred);
    g.setColour(juce::Colour(0xffb0b0b0).withMultipliedAlpha(morphAvailable ? 1.0f : 0.35f));
    g.drawText("Morph",   312, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Morph Amt", 346, labelY, 86, 14, juce::Justification::centred);
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText("Sweep",   416, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Attack",  468, labelY, 50, 14, juce::Justification::centred);
    g.drawText(envReleaseLabel, 520, labelY, 50, 14, juce::Justification::centred);
    g.drawText(envSenseLabel, 575, labelY, 44, 14, juce::Justification::centred);
    g.drawText("Curve",   627, labelY, 44, 14, juce::Justification::centred);
    g.drawText(envModeLabel, 676, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Spd",     728, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Dpt",     780, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Sync",    832, labelY, 50, 14, juce::Justification::centred);
    g.drawText(tgtLabel,  884, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Input",   936, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Poles",   988, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Level",  1040, labelY, 50, 14, juce::Justification::centred);
    g.drawText("Mix",    1094, labelY, 47, 14, juce::Justification::centred);
    g.setFont(juce::Font(9.0f));
    g.drawText("Sm1", 1088, 209, 34, 10, juce::Justification::centredRight);
}

void ZFilterEditor::resized()
{
    infoBtn.setBounds(18, 36, 54, 24);
    responseBtn.setBounds(18, 66, 54, 24);

    // LCD display - shifted right to make room for logo
    lcd.setBounds(270, 62, 520, 110);

    // Frequency knob (large) - aligned with knob recess in background
    frequencyKnob.setBounds(990, 18, 188, 188);

    // Control strip layout for 1200px width.
    // All small controls share one compact row at 52px center spacing.
    const int ledY  = 241;
    const int btnY  = 274;
    const int knobY = 267;

    // Bypass (center=77)
    bypassBtn.setBounds(57, btnY, 40, 24);
    bypassLED.setBounds(72, ledY, 10, 10);

    // Filter A stepped selector (center=129)
    filterAKnob.setBounds(110, knobY, 38, 38);
    filterALED.setBounds(124, ledY, 10, 10);

    // Res A (center=181)
    eqQAKnob.setBounds(162, knobY, 38, 38);

    // Filter B stepped selector (center=233)
    filterBKnob.setBounds(214, knobY, 38, 38);
    filterBLED.setBounds(228, ledY, 10, 10);

    // Res B (center=285)
    eqQBKnob.setBounds(266, knobY, 38, 38);

    // Morph Enable (center=337)
    morphEnableBtn.setBounds(317, btnY, 40, 24);
    morphEnableLED.setBounds(332, ledY, 10, 10);

    // Morph amount (center=389)
    morphKnob.setBounds(370, knobY, 38, 38);

    // Envelope controls inline with the main strip.
    envAmountKnob.setBounds(422, knobY, 38, 38);
    envAttackKnob.setBounds(474, knobY, 38, 38);
    envReleaseKnob.setBounds(526, knobY, 38, 38);
    envSensitivityKnob.setBounds(578, knobY, 38, 38);
    envShapeKnob.setBounds(630, knobY, 38, 38);
    envModeBtn.setBounds(681, btnY, 40, 24);

    // LFO controls
    lfoSpeedKnob.setBounds(734, knobY, 38, 38);
    lfoDepthKnob.setBounds(786, knobY, 38, 38);
    lfoSyncBtn.setBounds(837, btnY, 40, 24);
    lfoSyncLED.setBounds(852, ledY, 10, 10);

    // LFO Target (center=909)
    lfoTargetBtn.setBounds(889, btnY, 40, 24);
    lfoTargetLED.setBounds(904, ledY, 10, 10);

    // Parameter knobs
    inputKnob.setBounds(942, knobY, 38, 38);
    resonanceKnob.setBounds(994, knobY, 38, 38);
    outputKnob.setBounds(1046, knobY, 38, 38);
    mixKnob.setBounds(1098, knobY, 38, 38);

    // Smooth button parked below the big cutoff knob, out of the main strip.
    smooth1Btn.setBounds(1126, 204, 20, 20);

    infoOverlay.setBounds(getLocalBounds());
    if (infoOverlay.isVisible())
        infoOverlay.toFront(false);
}
