#include "PluginEditor.h"
#include "BinaryData.h"
#include "Shared/VariantSpec.h"

//==============================================================================
//==============================================================================
// Editor
//==============================================================================
ZFilterEditor::ZFilterEditor(ZFilterProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    const auto windowSize = zfilter::currentVariantSpec().window_size;
    setSize(windowSize.x, windowSize.y);

    // Load background image (1200x450 version)
    backgroundImage = juce::ImageCache::getFromMemory(
        BinaryData::GUIWithLogo1200BigUI_png, BinaryData::GUIWithLogo1200BigUI_pngSize);

    // LCD
    addAndMakeVisible(lcd);

    // Helper to add components
    auto addKnob = [this](KnobComponent& k) { addAndMakeVisible(k); };
    auto addBtn  = [this](RoundButtonComponent& b) { addAndMakeVisible(b); };
    auto addLED  = [this](LEDComponent& l) { addAndMakeVisible(l); };

    // Frequency knob
    addKnob(frequencyKnob);

    // Filter A row
    addBtn(filterAEnableBtn); addLED(filterAEnableLED);
    addBtn(lpABtn); addBtn(hpABtn); addBtn(bpABtn); addBtn(ntABtn);
    addBtn(eqA1Btn); addBtn(eqA2Btn); addBtn(eqA3Btn); addBtn(eqA4Btn);
    addBtn(eqA5Btn); addBtn(eqA6Btn); addBtn(eqA7Btn); addBtn(eqA8Btn);
    addKnob(polesAKnob);

    // Filter B row
    addBtn(filterBEnableBtn); addLED(filterBEnableLED);
    addBtn(lpBBtn); addBtn(hpBBtn); addBtn(bpBBtn); addBtn(ntBBtn);
    addBtn(eqB1Btn); addBtn(eqB2Btn); addBtn(eqB3Btn); addBtn(eqB4Btn);
    addBtn(eqB5Btn); addBtn(eqB6Btn); addBtn(eqB7Btn); addBtn(eqB8Btn);
    addKnob(polesBKnob);

    // Routing
    addBtn(routingBtn); addLED(routingLED);

    // LFO A
    addKnob(lfoASpeedKnob); addKnob(lfoADepthKnob);
    addBtn(lfoASyncBtn); addLED(lfoASyncLED);

    // LFO B
    addKnob(lfoBSpeedKnob); addKnob(lfoBDepthKnob);
    addBtn(lfoBSyncBtn); addLED(lfoBSyncLED);

    // LFO Link
    addBtn(lfoLinkBtn); addLED(lfoLinkLED);

    // Morph
    addBtn(morphEnableBtn); addLED(morphEnableLED);
    addKnob(morphKnob);
    addKnob(morphLfoSpeedKnob); addKnob(morphLfoDepthKnob);
    addBtn(morphLfoSyncBtn); addLED(morphLfoSyncLED);

    // Master
    addKnob(inputKnob); addKnob(outputKnob); addKnob(mixKnob);
    addBtn(zOutBtn); addLED(zOutLED);
    addBtn(bypassBtn); addLED(bypassLED);
    addAndMakeVisible(smooth1Btn);
    addAndMakeVisible(smooth2Btn);
    addAndMakeVisible(smooth3Btn);

    // Filter models are equal-status choices, so label and highlight the buttons
    // directly instead of relying on detached LEDs and tiny painted captions.
    auto setFilterButtonText = [](RoundButtonComponent& lp,
                                  RoundButtonComponent& hp,
                                  RoundButtonComponent& bp,
                                  RoundButtonComponent& notch,
                                  RoundButtonComponent& peakLs,
                                  RoundButtonComponent& peakHs,
                                  RoundButtonComponent& lowPeakLs,
                                  RoundButtonComponent& highPeakHs,
                                  RoundButtonComponent& lowPeakHs,
                                  RoundButtonComponent& highPeakLs,
                                  RoundButtonComponent& lowShelfHs,
                                  RoundButtonComponent& lowPeakHighPeak)
    {
        lp.setText("LP");
        hp.setText("HP");
        bp.setText("BP");
        notch.setText("NOTCH");
        peakLs.setText("PEAK > LS");
        peakHs.setText("PEAK > HS");
        lowPeakLs.setText("LOW PK > LS");
        highPeakHs.setText("HIGH PK > HS");
        lowPeakHs.setText("LOW PK > HS");
        highPeakLs.setText("HIGH PK > LS");
        lowShelfHs.setText("LS > HS");
        lowPeakHighPeak.setText("LOW PK > HIGH PK");
    };

    setFilterButtonText(lpABtn, hpABtn, bpABtn, ntABtn,
                        eqA1Btn, eqA2Btn, eqA3Btn, eqA4Btn,
                        eqA5Btn, eqA6Btn, eqA7Btn, eqA8Btn);
    setFilterButtonText(lpBBtn, hpBBtn, bpBBtn, ntBBtn,
                        eqB1Btn, eqB2Btn, eqB3Btn, eqB4Btn,
                        eqB5Btn, eqB6Btn, eqB7Btn, eqB8Btn);

    // === Button callbacks ===

    // Toggle helper
    auto makeToggle = [this](const juce::String& paramId) {
        return [this, paramId]() {
            auto* param = processorRef.apvts.getParameter(paramId);
            param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
        };
    };

    filterAEnableBtn.onClick = makeToggle("filterAEnabled");
    filterBEnableBtn.onClick = makeToggle("filterBEnabled");
    routingBtn.onClick       = makeToggle("routingMode");
    lfoASyncBtn.onClick      = makeToggle("lfoASync");
    lfoBSyncBtn.onClick      = makeToggle("lfoBSync");
    lfoLinkBtn.onClick       = makeToggle("lfoLink");
    morphEnableBtn.onClick   = makeToggle("morphEnabled");
    morphLfoSyncBtn.onClick  = makeToggle("morphLfoSync");
    zOutBtn.onClick          = makeToggle("zOutputStage");
    bypassBtn.onClick        = makeToggle("bypass");
    smooth1Btn.onClick = makeToggle("freqSmooth");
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

    // Filter A type quick-set buttons
    auto setChoiceIndex = [this](const juce::String& paramId, int index) {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processorRef.apvts.getParameter(paramId)))
        {
            const int maxIndex = juce::jmax(1, choice->choices.size() - 1);
            choice->setValueNotifyingHost((float)index / (float)maxIndex);
        }
    };

    auto setFilterA = [setChoiceIndex](int index) {
        setChoiceIndex("filterTypeA", index);
    };
    lpABtn.onClick = [setFilterA]() { setFilterA(0); };
    hpABtn.onClick = [setFilterA]() { setFilterA(1); };
    bpABtn.onClick = [setFilterA]() { setFilterA(2); };
    ntABtn.onClick = [setFilterA]() { setFilterA(3); };
    eqA1Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_Peak_to_LowShelf); };
    eqA2Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_Peak_to_HighShelf); };
    eqA3Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_LowPeak_to_LowShelf); };
    eqA4Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_HighPeak_to_HighShelf); };
    eqA5Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_LowPeak_to_HighShelf); };
    eqA6Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_HighPeak_to_LowShelf); };
    eqA7Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_LowShelf_to_HighShelf); };
    eqA8Btn.onClick = [setFilterA]() { setFilterA(ZFilterProcessor::EQ_LowPeak_to_HighPeak); };

    // Filter B type quick-set buttons
    auto setFilterB = [setChoiceIndex](int index) {
        setChoiceIndex("filterTypeB", index);
    };
    lpBBtn.onClick = [setFilterB]() { setFilterB(0); };
    hpBBtn.onClick = [setFilterB]() { setFilterB(1); };
    bpBBtn.onClick = [setFilterB]() { setFilterB(2); };
    ntBBtn.onClick = [setFilterB]() { setFilterB(3); };
    eqB1Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_Peak_to_LowShelf); };
    eqB2Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_Peak_to_HighShelf); };
    eqB3Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_LowPeak_to_LowShelf); };
    eqB4Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_HighPeak_to_HighShelf); };
    eqB5Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_LowPeak_to_HighShelf); };
    eqB6Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_HighPeak_to_LowShelf); };
    eqB7Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_LowShelf_to_HighShelf); };
    eqB8Btn.onClick = [setFilterB]() { setFilterB(ZFilterProcessor::EQ_LowPeak_to_HighPeak); };

    // === Parameter attachments ===
    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "frequency", frequencyKnob);
    polesAAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "polesA", polesAKnob);
    polesBAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "polesB", polesBKnob);
    lfoASpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoASpeed", lfoASpeedKnob);
    lfoADepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoADepth", lfoADepthKnob);
    lfoBSpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoBSpeed", lfoBSpeedKnob);
    lfoBDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "lfoBDepth", lfoBDepthKnob);
    morphAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "morph", morphKnob);
    morphLfoSpeedAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "morphLfoSpeed", morphLfoSpeedKnob);
    morphLfoDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "morphLfoDepth", morphLfoDepthKnob);
    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "input", inputKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "output", outputKnob);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "mix", mixKnob);

    updateDisplay();
    startTimerHz(15);
}

ZFilterEditor::~ZFilterEditor()
{
    stopTimer();
}

void ZFilterEditor::timerCallback()
{
    updateDisplay();
}

void ZFilterEditor::updateDisplay()
{
    // Read params
    auto filterTypeA = static_cast<ZFilterProcessor::FilterType>(
        juce::jlimit(0, (int)ZFilterProcessor::FilterTypeCount - 1,
            (int)*processorRef.apvts.getRawParameterValue("filterTypeA")));
    auto filterTypeB = static_cast<ZFilterProcessor::FilterType>(
        juce::jlimit(0, (int)ZFilterProcessor::FilterTypeCount - 1,
            (int)*processorRef.apvts.getRawParameterValue("filterTypeB")));
    bool filterAOn = *processorRef.apvts.getRawParameterValue("filterAEnabled") > 0.5f;
    bool filterBOn = *processorRef.apvts.getRawParameterValue("filterBEnabled") > 0.5f;
    bool morphOn = *processorRef.apvts.getRawParameterValue("morphEnabled") > 0.5f;
    bool parallel = *processorRef.apvts.getRawParameterValue("routingMode") > 0.5f;
    bool lfoLnk = *processorRef.apvts.getRawParameterValue("lfoLink") > 0.5f;
    float freq = *processorRef.apvts.getRawParameterValue("frequency");
    float polesA = *processorRef.apvts.getRawParameterValue("polesA");
    float polesB = *processorRef.apvts.getRawParameterValue("polesB");
    float output = *processorRef.apvts.getRawParameterValue("output");
    float mix = *processorRef.apvts.getRawParameterValue("mix");
    float input = *processorRef.apvts.getRawParameterValue("input");
    bool bypassed = *processorRef.apvts.getRawParameterValue("bypass") > 0.5f;
    bool zOut = *processorRef.apvts.getRawParameterValue("zOutputStage") > 0.5f;
    bool freqSmooth = *processorRef.apvts.getRawParameterValue("freqSmooth") > 0.5f;
    bool lfoASync = *processorRef.apvts.getRawParameterValue("lfoASync") > 0.5f;
    bool lfoBSync = *processorRef.apvts.getRawParameterValue("lfoBSync") > 0.5f;
    float lfoASpd = *processorRef.apvts.getRawParameterValue("lfoASpeed");
    float lfoADpt = *processorRef.apvts.getRawParameterValue("lfoADepth");
    float lfoBSpd = *processorRef.apvts.getRawParameterValue("lfoBSpeed");
    float lfoBDpt = *processorRef.apvts.getRawParameterValue("lfoBDepth");
    float mLfoDpt = *processorRef.apvts.getRawParameterValue("morphLfoDepth");
    bool morphLfoSync = *processorRef.apvts.getRawParameterValue("morphLfoSync") > 0.5f;
    float mLfoSpd = *processorRef.apvts.getRawParameterValue("morphLfoSpeed");

    // Sync division names (27 values, matching processor order)
    static const char* syncNames[] = {
        "4/1","4/1D","4/1T","2/1","2/1D","2/1T","1/1","1/1D","1/1T",
        "1/2","1/2D","1/2T","1/4","1/4D","1/4T","1/8","1/8D","1/8T",
        "1/16","1/16D","1/16T","1/32","1/32D","1/32T","1/64","1/64D","1/64T"
    };

    auto lfoStr = [&](float spd, bool sync) -> juce::String {
        if (sync) {
            int idx = juce::jlimit(0, 26, (int)(spd * 26.0f + 0.5f));
            return juce::String(syncNames[idx]);
        } else {
            double hz = 0.01 * std::pow(2000.0, (double)spd);
            if (hz < 10.0)
                return juce::String(hz, 1) + "Hz";
            else
                return juce::String((int)hz) + "Hz";
        }
    };

    juce::String tA = ZFilterProcessor::getFilterTypeShortName(filterTypeA);
    juce::String tB = ZFilterProcessor::getFilterTypeShortName(filterTypeB);

    juce::String row0, row1, row2, row3;

    // Row 0: Mode info
    if (morphOn) {
        row0 = "Z-FILTER v2 MORPH " + tA + ">" + tB;
    } else if (filterAOn && filterBOn) {
        row0 = "Z-FILTER v2 " + tA + (parallel ? "||" : "->") + tB;
    } else if (filterAOn) {
        row0 = "Z-FILTER v2 A:" + juce::String(ZFilterProcessor::getFilterTypeDisplayName(filterTypeA));
    } else if (filterBOn) {
        row0 = "Z-FILTER v2 B:" + juce::String(ZFilterProcessor::getFilterTypeDisplayName(filterTypeB));
    } else {
        row0 = "Z-FILTER v2 [NO FILTER]";
    }
    if (zOut) row0 += " ZOUT";
    if (freqSmooth) row0 += " SM1";
    if (*processorRef.apvts.getRawParameterValue("morphSmooth2") > 0.5f) row0 += " SM2";
    if (*processorRef.apvts.getRawParameterValue("morphSmooth3") > 0.5f) row0 += " SM3";

    // Row 1: Frequency + Poles + Input
    row1 = "FRQ:" + juce::String(freq * 100.0f, 1) + "%" +
           " PA:" + juce::String((int)(polesA * 100.0f)) +
           " PB:" + juce::String((int)(polesB * 100.0f)) +
           " IN:" + juce::String((int)(input * 100.0f));

    // Row 2: LFO A + LFO B info
    juce::String lfoAPart, lfoBPart;
    if (lfoADpt > 0.001f)
        lfoAPart = "LA:" + lfoStr(lfoASpd, lfoASync) + "/" + juce::String((int)(lfoADpt * 100.0f)) + "%";
    else
        lfoAPart = "LA:OFF";

    if (lfoBDpt > 0.001f)
        lfoBPart = "LB:" + lfoStr(lfoBSpd, lfoBSync) + "/" + juce::String((int)(lfoBDpt * 100.0f)) + "%";
    else
        lfoBPart = "LB:OFF";

    row2 = lfoAPart + " " + lfoBPart;

    // Row 3: Level/mix/bypass + morph LFO
    row3 = "LVL:" + juce::String((int)(output * 100.0f)) + "%" +
           " MIX:" + juce::String((int)(mix * 100.0f)) + "%";
    if (bypassed) row3 += " BYP";
    if (lfoLnk) row3 += " LNK";
    if (morphOn && mLfoDpt > 0.001f)
        row3 += " ML:" + lfoStr(mLfoSpd, morphLfoSync) + "/" + juce::String((int)(mLfoDpt * 100.0f)) + "%";

    lcd.setText(0, row0);
    lcd.setText(1, row1);
    lcd.setText(2, row2);
    lcd.setText(3, row3);

    // Filter model buttons show their own selection state.
    lpABtn.setActive(filterTypeA == ZFilterProcessor::Lowpass);
    hpABtn.setActive(filterTypeA == ZFilterProcessor::Highpass);
    bpABtn.setActive(filterTypeA == ZFilterProcessor::Bandpass);
    ntABtn.setActive(filterTypeA == ZFilterProcessor::Notch);
    eqA1Btn.setActive(filterTypeA == ZFilterProcessor::EQ_Peak_to_LowShelf);
    eqA2Btn.setActive(filterTypeA == ZFilterProcessor::EQ_Peak_to_HighShelf);
    eqA3Btn.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_LowShelf);
    eqA4Btn.setActive(filterTypeA == ZFilterProcessor::EQ_HighPeak_to_HighShelf);
    eqA5Btn.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_HighShelf);
    eqA6Btn.setActive(filterTypeA == ZFilterProcessor::EQ_HighPeak_to_LowShelf);
    eqA7Btn.setActive(filterTypeA == ZFilterProcessor::EQ_LowShelf_to_HighShelf);
    eqA8Btn.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_HighPeak);
    filterAEnableBtn.setActive(filterAOn);
    filterAEnableLED.setActive(filterAOn);

    lpBBtn.setActive(filterTypeB == ZFilterProcessor::Lowpass);
    hpBBtn.setActive(filterTypeB == ZFilterProcessor::Highpass);
    bpBBtn.setActive(filterTypeB == ZFilterProcessor::Bandpass);
    ntBBtn.setActive(filterTypeB == ZFilterProcessor::Notch);
    eqB1Btn.setActive(filterTypeB == ZFilterProcessor::EQ_Peak_to_LowShelf);
    eqB2Btn.setActive(filterTypeB == ZFilterProcessor::EQ_Peak_to_HighShelf);
    eqB3Btn.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_LowShelf);
    eqB4Btn.setActive(filterTypeB == ZFilterProcessor::EQ_HighPeak_to_HighShelf);
    eqB5Btn.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_HighShelf);
    eqB6Btn.setActive(filterTypeB == ZFilterProcessor::EQ_HighPeak_to_LowShelf);
    eqB7Btn.setActive(filterTypeB == ZFilterProcessor::EQ_LowShelf_to_HighShelf);
    eqB8Btn.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_HighPeak);
    filterBEnableBtn.setActive(filterBOn);
    filterBEnableLED.setActive(filterBOn);

    // LEDs - routing, LFO, morph, master
    routingBtn.setText(parallel ? "PAR" : "SER");
    routingBtn.setActive(parallel);
    routingLED.setActive(parallel);
    lfoASyncBtn.setActive(lfoASync);
    lfoASyncLED.setActive(lfoASync);
    lfoBSyncBtn.setActive(lfoBSync);
    lfoBSyncLED.setActive(lfoBSync);
    lfoLinkBtn.setActive(lfoLnk);
    lfoLinkLED.setActive(lfoLnk);
    morphEnableBtn.setActive(morphOn);
    morphEnableLED.setActive(morphOn);
    morphLfoSyncBtn.setActive(morphLfoSync);
    morphLfoSyncLED.setActive(morphLfoSync);
    zOutBtn.setActive(zOut);
    zOutLED.setActive(zOut);
    bypassBtn.setActive(bypassed);
    bypassLED.setActive(bypassed);
    smooth1Btn.setActive(freqSmooth);
    smooth2Btn.setActive(*processorRef.apvts.getRawParameterValue("morphSmooth2") > 0.5f);
    smooth3Btn.setActive(*processorRef.apvts.getRawParameterValue("morphSmooth3") > 0.5f);

    // LFO Link visual feedback: dim LFO B controls when linked
    lfoBSpeedKnob.setEnabled(!lfoLnk);
    lfoBDepthKnob.setEnabled(!lfoLnk);
    lfoBSyncBtn.setEnabled(!lfoLnk);
    lfoBSpeedKnob.setAlpha(lfoLnk ? 0.4f : 1.0f);
    lfoBDepthKnob.setAlpha(lfoLnk ? 0.4f : 1.0f);
    lfoBSyncBtn.setAlpha(lfoLnk ? 0.4f : 1.0f);

    // Make controls that have no effect in the current mode visibly contextual.
    const bool filterAIsEqMorph = ZFilterProcessor::isEqMorphType(filterTypeA);
    const bool filterBIsEqMorph = ZFilterProcessor::isEqMorphType(filterTypeB);
    polesAKnob.setEnabled(!filterAIsEqMorph);
    polesBKnob.setEnabled(!filterBIsEqMorph);
    polesAKnob.setAlpha(filterAIsEqMorph ? 0.35f : 1.0f);
    polesBKnob.setAlpha(filterBIsEqMorph ? 0.35f : 1.0f);

    const float normalPathAlpha = morphOn ? 0.45f : 1.0f;
    filterAEnableBtn.setAlpha(normalPathAlpha);
    filterAEnableLED.setAlpha(normalPathAlpha);
    filterBEnableBtn.setAlpha(normalPathAlpha);
    filterBEnableLED.setAlpha(normalPathAlpha);
    routingBtn.setAlpha(normalPathAlpha);
    routingLED.setAlpha(normalPathAlpha);

    const float morphLfoAlpha = morphOn ? 1.0f : 0.4f;
    morphLfoSpeedKnob.setAlpha(morphLfoAlpha);
    morphLfoDepthKnob.setAlpha(morphLfoAlpha);
    morphLfoSyncBtn.setAlpha(morphLfoAlpha);
    morphLfoSyncLED.setAlpha(morphLfoAlpha);

    const bool morphSmoothingAvailable = !filterAIsEqMorph && !filterBIsEqMorph;
    smooth2Btn.setEnabled(morphSmoothingAvailable);
    smooth3Btn.setEnabled(morphSmoothingAvailable);
    smooth2Btn.setAlpha(morphSmoothingAvailable ? 1.0f : 0.35f);
    smooth3Btn.setAlpha(morphSmoothingAvailable ? 1.0f : 0.35f);

    repaint();
}

//==============================================================================
void ZFilterEditor::paint(juce::Graphics& g)
{
    if (backgroundImage.isValid())
        g.drawImageAt(backgroundImage, 0, 0);
    else
        g.fillAll(juce::Colour(0xff1a1a1a));

    // Section labels and quiet dividers keep the dense XL controls scannable.
    g.setColour(juce::Colour(0xffe0e0e0));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText("[FILTERS]", 25, 232, 585, 18, juce::Justification::centred);
    g.drawText("[LFO]",    610, 232, 190, 18, juce::Justification::centred);
    g.drawText("[MORPH]",  800, 232, 180, 18, juce::Justification::centred);
    g.drawText("[MASTER]", 980, 232, 190, 18, juce::Justification::centred);

    g.setColour(juce::Colour(0x25ffffff));
    g.drawVerticalLine(610, 250.0f, 408.0f);
    g.drawVerticalLine(800, 250.0f, 408.0f);
    g.drawVerticalLine(980, 250.0f, 408.0f);
    g.drawHorizontalLine(329, 30.0f, 605.0f);

    // Control labels
    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xffb0b0b0));

    // Filter path controls. Model names live inside the large matrix buttons.
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffe0e0e0));
    g.drawText("A", 30, 266, 18, 20, juce::Justification::centred);
    g.drawText("B", 30, 344, 18, 20, juce::Justification::centred);

    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText("On",      50, 291, 36, 12, juce::Justification::centred);
    g.drawText("Poles",   87, 294, 40, 12, juce::Justification::centred);
    g.drawText("Route",  538, 292, 60, 12, juce::Justification::centred);
    g.drawText("On",      50, 369, 36, 12, juce::Justification::centred);
    g.drawText("Poles",   87, 372, 40, 12, juce::Justification::centred);
    g.drawText("Freq Sm", 537, 365, 62, 12, juce::Justification::centred);

    // Filter LFOs
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffe0e0e0));
    g.drawText("A", 611, 266, 15, 20, juce::Justification::centred);
    g.drawText("B", 611, 344, 15, 20, juce::Justification::centred);
    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText("Spd",  626, 296, 34, 12, juce::Justification::centred);
    g.drawText("Dpt",  668, 296, 34, 12, juce::Justification::centred);
    g.drawText("Sync", 710, 296, 36, 12, juce::Justification::centred);
    g.drawText("Link", 754, 296, 36, 12, juce::Justification::centred);
    g.drawText("Spd",  626, 374, 34, 12, juce::Justification::centred);
    g.drawText("Dpt",  668, 374, 34, 12, juce::Justification::centred);
    g.drawText("Sync", 710, 374, 36, 12, juce::Justification::centred);

    // Morph labels
    g.drawText("On",    814, 296, 36, 12, juce::Justification::centred);
    g.drawText("Morph", 857, 296, 42, 12, juce::Justification::centred);
    g.drawText("Sm2",   906, 296, 30, 12, juce::Justification::centred);
    g.drawText("Sm3",   944, 296, 30, 12, juce::Justification::centred);
    g.drawText("MSpd",  814, 374, 34, 12, juce::Justification::centred);
    g.drawText("MDpt",  856, 374, 34, 12, juce::Justification::centred);
    g.drawText("Sync",  900, 374, 36, 12, juce::Justification::centred);

    // Master labels
    g.drawText("ZOut",  1003, 296, 36, 12, juce::Justification::centred);
    g.drawText("Byp",   1060, 296, 36, 12, juce::Justification::centred);
    g.drawText("Input",  999, 374, 34, 12, juce::Justification::centred);
    g.drawText("Level", 1055, 374, 34, 12, juce::Justification::centred);
    g.drawText("Mix",   1111, 374, 34, 12, juce::Justification::centred);
}

void ZFilterEditor::resized()
{
    // LCD display
    lcd.setBounds(250, 62, 560, 110);

    // Frequency knob (large)
    frequencyKnob.setBounds(990, 18, 188, 188);

    constexpr int buttonW = 36;
    constexpr int buttonH = 22;
    constexpr int knobSize = 34;

    // === [FILTERS] (left half) ===
    filterAEnableBtn.setBounds(50, 266, buttonW, buttonH);
    filterAEnableLED.setBounds(63, 254, 10, 10);
    polesAKnob.setBounds(90, 259, knobSize, knobSize);

    filterBEnableBtn.setBounds(50, 344, buttonW, buttonH);
    filterBEnableLED.setBounds(63, 332, 10, 10);
    polesBKnob.setBounds(90, 337, knobSize, knobSize);

    constexpr int modelX = 132;
    constexpr int modelW = 95;
    constexpr int modelStep = 99;
    constexpr int modelH = 22;
    constexpr int rowAClassicY = 253;
    constexpr int rowAEq1Y = 279;
    constexpr int rowAEq2Y = 305;
    constexpr int rowBClassicY = 331;
    constexpr int rowBEq1Y = 357;
    constexpr int rowBEq2Y = 383;

    lpABtn.setBounds(modelX + modelStep * 0, rowAClassicY, modelW, modelH);
    hpABtn.setBounds(modelX + modelStep * 1, rowAClassicY, modelW, modelH);
    bpABtn.setBounds(modelX + modelStep * 2, rowAClassicY, modelW, modelH);
    ntABtn.setBounds(modelX + modelStep * 3, rowAClassicY, modelW, modelH);
    eqA1Btn.setBounds(modelX + modelStep * 0, rowAEq1Y, modelW, modelH);
    eqA2Btn.setBounds(modelX + modelStep * 1, rowAEq1Y, modelW, modelH);
    eqA3Btn.setBounds(modelX + modelStep * 2, rowAEq1Y, modelW, modelH);
    eqA4Btn.setBounds(modelX + modelStep * 3, rowAEq1Y, modelW, modelH);
    eqA5Btn.setBounds(modelX + modelStep * 0, rowAEq2Y, modelW, modelH);
    eqA6Btn.setBounds(modelX + modelStep * 1, rowAEq2Y, modelW, modelH);
    eqA7Btn.setBounds(modelX + modelStep * 2, rowAEq2Y, modelW, modelH);
    eqA8Btn.setBounds(modelX + modelStep * 3, rowAEq2Y, modelW, modelH);

    lpBBtn.setBounds(modelX + modelStep * 0, rowBClassicY, modelW, modelH);
    hpBBtn.setBounds(modelX + modelStep * 1, rowBClassicY, modelW, modelH);
    bpBBtn.setBounds(modelX + modelStep * 2, rowBClassicY, modelW, modelH);
    ntBBtn.setBounds(modelX + modelStep * 3, rowBClassicY, modelW, modelH);
    eqB1Btn.setBounds(modelX + modelStep * 0, rowBEq1Y, modelW, modelH);
    eqB2Btn.setBounds(modelX + modelStep * 1, rowBEq1Y, modelW, modelH);
    eqB3Btn.setBounds(modelX + modelStep * 2, rowBEq1Y, modelW, modelH);
    eqB4Btn.setBounds(modelX + modelStep * 3, rowBEq1Y, modelW, modelH);
    eqB5Btn.setBounds(modelX + modelStep * 0, rowBEq2Y, modelW, modelH);
    eqB6Btn.setBounds(modelX + modelStep * 1, rowBEq2Y, modelW, modelH);
    eqB7Btn.setBounds(modelX + modelStep * 2, rowBEq2Y, modelW, modelH);
    eqB8Btn.setBounds(modelX + modelStep * 3, rowBEq2Y, modelW, modelH);

    routingBtn.setBounds(538, 266, 60, buttonH);
    routingLED.setBounds(563, 254, 10, 10);
    smooth1Btn.setBounds(558, 340, 20, 20);

    // === [LFO] ===
    lfoASpeedKnob.setBounds(626, 258, knobSize, knobSize);
    lfoADepthKnob.setBounds(668, 258, knobSize, knobSize);
    lfoASyncBtn.setBounds(710, 266, buttonW, buttonH);
    lfoASyncLED.setBounds(723, 254, 10, 10);
    lfoLinkBtn.setBounds(754, 266, buttonW, buttonH);
    lfoLinkLED.setBounds(767, 254, 10, 10);

    lfoBSpeedKnob.setBounds(626, 336, knobSize, knobSize);
    lfoBDepthKnob.setBounds(668, 336, knobSize, knobSize);
    lfoBSyncBtn.setBounds(710, 344, buttonW, buttonH);
    lfoBSyncLED.setBounds(723, 332, 10, 10);

    // === [MORPH] ===
    morphEnableBtn.setBounds(814, 266, buttonW, buttonH);
    morphEnableLED.setBounds(827, 254, 10, 10);
    morphKnob.setBounds(861, 258, knobSize, knobSize);
    smooth2Btn.setBounds(911, 263, 20, 20);
    smooth3Btn.setBounds(949, 263, 20, 20);

    morphLfoSpeedKnob.setBounds(814, 336, knobSize, knobSize);
    morphLfoDepthKnob.setBounds(856, 336, knobSize, knobSize);
    morphLfoSyncBtn.setBounds(900, 344, buttonW, buttonH);
    morphLfoSyncLED.setBounds(913, 332, 10, 10);

    // === [MASTER] ===
    zOutBtn.setBounds(1003, 266, buttonW, buttonH);
    zOutLED.setBounds(1016, 254, 10, 10);
    bypassBtn.setBounds(1060, 266, buttonW, buttonH);
    bypassLED.setBounds(1073, 254, 10, 10);

    inputKnob.setBounds(999, 336, knobSize, knobSize);
    outputKnob.setBounds(1055, 336, knobSize, knobSize);
    mixKnob.setBounds(1111, 336, knobSize, knobSize);
}
