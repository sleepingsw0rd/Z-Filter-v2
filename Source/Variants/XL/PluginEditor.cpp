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
    addLED(lpALED); addLED(hpALED); addLED(bpALED); addLED(ntALED);
    addBtn(eqA1Btn); addBtn(eqA2Btn); addBtn(eqA3Btn); addBtn(eqA4Btn);
    addBtn(eqA5Btn); addBtn(eqA6Btn); addBtn(eqA7Btn); addBtn(eqA8Btn);
    addLED(eqA1LED); addLED(eqA2LED); addLED(eqA3LED); addLED(eqA4LED);
    addLED(eqA5LED); addLED(eqA6LED); addLED(eqA7LED); addLED(eqA8LED);
    addKnob(polesAKnob);

    // Filter B row
    addBtn(filterBEnableBtn); addLED(filterBEnableLED);
    addBtn(lpBBtn); addBtn(hpBBtn); addBtn(bpBBtn); addBtn(ntBBtn);
    addLED(lpBLED); addLED(hpBLED); addLED(bpBLED); addLED(ntBLED);
    addBtn(eqB1Btn); addBtn(eqB2Btn); addBtn(eqB3Btn); addBtn(eqB4Btn);
    addBtn(eqB5Btn); addBtn(eqB6Btn); addBtn(eqB7Btn); addBtn(eqB8Btn);
    addLED(eqB1LED); addLED(eqB2LED); addLED(eqB3LED); addLED(eqB4LED);
    addLED(eqB5LED); addLED(eqB6LED); addLED(eqB7LED); addLED(eqB8LED);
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

    // LEDs - Filter A type
    lpALED.setActive(filterTypeA == ZFilterProcessor::Lowpass);
    hpALED.setActive(filterTypeA == ZFilterProcessor::Highpass);
    bpALED.setActive(filterTypeA == ZFilterProcessor::Bandpass);
    ntALED.setActive(filterTypeA == ZFilterProcessor::Notch);
    eqA1LED.setActive(filterTypeA == ZFilterProcessor::EQ_Peak_to_LowShelf);
    eqA2LED.setActive(filterTypeA == ZFilterProcessor::EQ_Peak_to_HighShelf);
    eqA3LED.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_LowShelf);
    eqA4LED.setActive(filterTypeA == ZFilterProcessor::EQ_HighPeak_to_HighShelf);
    eqA5LED.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_HighShelf);
    eqA6LED.setActive(filterTypeA == ZFilterProcessor::EQ_HighPeak_to_LowShelf);
    eqA7LED.setActive(filterTypeA == ZFilterProcessor::EQ_LowShelf_to_HighShelf);
    eqA8LED.setActive(filterTypeA == ZFilterProcessor::EQ_LowPeak_to_HighPeak);
    filterAEnableLED.setActive(filterAOn);

    // LEDs - Filter B type
    lpBLED.setActive(filterTypeB == ZFilterProcessor::Lowpass);
    hpBLED.setActive(filterTypeB == ZFilterProcessor::Highpass);
    bpBLED.setActive(filterTypeB == ZFilterProcessor::Bandpass);
    ntBLED.setActive(filterTypeB == ZFilterProcessor::Notch);
    eqB1LED.setActive(filterTypeB == ZFilterProcessor::EQ_Peak_to_LowShelf);
    eqB2LED.setActive(filterTypeB == ZFilterProcessor::EQ_Peak_to_HighShelf);
    eqB3LED.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_LowShelf);
    eqB4LED.setActive(filterTypeB == ZFilterProcessor::EQ_HighPeak_to_HighShelf);
    eqB5LED.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_HighShelf);
    eqB6LED.setActive(filterTypeB == ZFilterProcessor::EQ_HighPeak_to_LowShelf);
    eqB7LED.setActive(filterTypeB == ZFilterProcessor::EQ_LowShelf_to_HighShelf);
    eqB8LED.setActive(filterTypeB == ZFilterProcessor::EQ_LowPeak_to_HighPeak);
    filterBEnableLED.setActive(filterBOn);

    // LEDs - routing, LFO, morph, master
    routingLED.setActive(parallel);
    lfoASyncLED.setActive(lfoASync);
    lfoBSyncLED.setActive(lfoBSync);
    lfoLinkLED.setActive(lfoLnk);
    morphEnableLED.setActive(morphOn);
    morphLfoSyncLED.setActive(morphLfoSync);
    zOutLED.setActive(zOut);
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

    repaint();
}

//==============================================================================
void ZFilterEditor::paint(juce::Graphics& g)
{
    if (backgroundImage.isValid())
        g.drawImageAt(backgroundImage, 0, 0);
    else
        g.fillAll(juce::Colour(0xff1a1a1a));

    // Section labels
    g.setColour(juce::Colour(0xffe0e0e0));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    g.drawText("[FILTERS]", 10, 232, 510, 18, juce::Justification::centred);
    g.drawText("[LFO]",    490, 232, 190, 18, juce::Justification::centred);
    g.drawText("[MORPH]",  730, 232, 150, 18, juce::Justification::centred);
    g.drawText("[MASTER]", 930, 232, 220, 18, juce::Justification::centred);

    // Control labels
    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xffb0b0b0));

    const int rowALblY = 300;
    const int rowBLblY = 370;

    // Filter A row labels (+40px shift right)
    g.drawText("On",    55, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("LP",   100, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("HP",   150, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("BP",   200, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("NT",   250, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("Poles", 353, rowALblY, 44, 12, juce::Justification::centred);

    // Routing label (moved to Filter A row, dynamic SER/PAR)
    bool parallel = *processorRef.apvts.getRawParameterValue("routingMode") > 0.5f;
    g.drawText(parallel ? "PAR" : "SER", 405, rowALblY, 36, 12, juce::Justification::centred);

    // EQ Morph banks (reuse former RG area)
    g.setFont(juce::Font(9.0f, juce::Font::bold));
    g.drawText("A EQ", 423, 242, 76, 10, juce::Justification::centred);
    g.drawText("B EQ", 423, 312, 76, 10, juce::Justification::centred);
    g.setFont(juce::Font(7.0f));
    g.drawText("P-LS", 426, 248, 16, 8, juce::Justification::centred);
    g.drawText("P-HS", 444, 248, 16, 8, juce::Justification::centred);
    g.drawText("LP-LS", 462, 248, 16, 8, juce::Justification::centred);
    g.drawText("HP-HS", 480, 248, 16, 8, juce::Justification::centred);
    g.drawText("LP-HS", 426, 298, 16, 8, juce::Justification::centred);
    g.drawText("HP-LS", 444, 298, 16, 8, juce::Justification::centred);
    g.drawText("LS-HS", 462, 298, 16, 8, juce::Justification::centred);
    g.drawText("LP-HP", 480, 298, 16, 8, juce::Justification::centred);
    g.drawText("P-LS", 426, 318, 16, 8, juce::Justification::centred);
    g.drawText("P-HS", 444, 318, 16, 8, juce::Justification::centred);
    g.drawText("LP-LS", 462, 318, 16, 8, juce::Justification::centred);
    g.drawText("HP-HS", 480, 318, 16, 8, juce::Justification::centred);
    g.drawText("LP-HS", 426, 368, 16, 8, juce::Justification::centred);
    g.drawText("HP-LS", 444, 368, 16, 8, juce::Justification::centred);
    g.drawText("LS-HS", 462, 368, 16, 8, juce::Justification::centred);
    g.drawText("LP-HP", 480, 368, 16, 8, juce::Justification::centred);
    g.setFont(juce::Font(10.0f));

    // Filter B row labels (+40px shift right)
    g.drawText("On",    55, rowBLblY, 36, 12, juce::Justification::centred);
    g.drawText("LP",   100, rowBLblY, 36, 12, juce::Justification::centred);
    g.drawText("HP",   150, rowBLblY, 36, 12, juce::Justification::centred);
    g.drawText("BP",   200, rowBLblY, 36, 12, juce::Justification::centred);
    g.drawText("NT",   250, rowBLblY, 36, 12, juce::Justification::centred);
    g.drawText("Poles", 353, rowBLblY, 44, 12, juce::Justification::centred);

    // Row labels (A / B) shifted right
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xffe0e0e0));
    g.drawText("A", 38, 276, 14, 20, juce::Justification::centred);
    g.drawText("B", 38, 346, 14, 20, juce::Justification::centred);

    // LFO labels (shifted left)
    g.setFont(juce::Font(10.0f));
    g.setColour(juce::Colour(0xffb0b0b0));
    g.drawText("Spd",  500, rowALblY, 34, 12, juce::Justification::centred);
    g.drawText("Dpt",  545, rowALblY, 34, 12, juce::Justification::centred);
    g.drawText("Sync", 590, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("Link", 640, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("Spd",  500, rowBLblY, 34, 12, juce::Justification::centred);
    g.drawText("Dpt",  545, rowBLblY, 34, 12, juce::Justification::centred);
    g.drawText("Sync", 590, rowBLblY, 36, 12, juce::Justification::centred);

    // Morph labels
    g.drawText("On",    745, rowALblY, 30, 12, juce::Justification::centred);
    g.drawText("Mrph",  805, rowALblY, 40, 12, juce::Justification::centred);
    g.drawText("MSpd",  745, rowBLblY, 40, 12, juce::Justification::centred);
    g.drawText("MDpt",  805, rowBLblY, 40, 12, juce::Justification::centred);
    g.drawText("Sync",  855, rowBLblY, 36, 12, juce::Justification::centred);

    // Master labels
    // Button labels (row A)
    g.drawText("ZOut",   975, rowALblY, 36, 12, juce::Justification::centred);
    g.drawText("Byp",  1040, rowALblY, 36, 12, juce::Justification::centred);
    g.setFont(juce::Font(9.0f));
    g.drawText("Sm1", 1135, 267, 30, 10, juce::Justification::centredLeft);
    g.drawText("Sm2", 1135, 291, 30, 10, juce::Justification::centredLeft);
    g.drawText("Sm3", 1135, 315, 30, 10, juce::Justification::centredLeft);
    g.setFont(juce::Font(10.0f));
    // Knob labels (row B)
    g.drawText("Input",  952, rowBLblY, 34, 12, juce::Justification::centred);
    g.drawText("Level", 1002, rowBLblY, 34, 12, juce::Justification::centred);
    g.drawText("Mix",   1052, rowBLblY, 34, 12, juce::Justification::centred);
}

void ZFilterEditor::resized()
{
    // LCD display
    lcd.setBounds(250, 62, 560, 110);

    // Frequency knob (large)
    frequencyKnob.setBounds(990, 18, 188, 188);

    // Layout constants
    const int rowAKnobY = 264;  // Row A: knobs Y (bottom at 298, 2px to label at 300)
    const int rowBKnobY = 334;  // Row B: knobs Y (bottom at 368, 2px to label at 370)
    const int rowABtnY = 276;   // Row A: buttons Y (bottom at 298, 2px to label at 300)
    const int rowBBtnY = 346;   // Row B: buttons Y (bottom at 368, 2px to label at 370)
    const int rowALedY = 264;   // Row A: LED Y (bottom at 274, 2px to btn at 276)
    const int rowBLedY = 334;   // Row B: LED Y (bottom at 344, 2px to btn at 346)
    const int bW = 36, bH = 22;   // Button size
    const int kS = 34;             // Knob size
    const int eqBW = 16, eqBH = 16;
    const int eqStep = 18;
    const int eqX0 = 426;
    const int eqA1Y = 258, eqA2Y = 278;
    const int eqB1Y = 328, eqB2Y = 348;
    const int eqLedOffset = 5;

    // === [FILTERS] section (x: 10-510) ===
    // Filter A row (+40px shift right)
    filterAEnableBtn.setBounds(55, rowABtnY, bW, bH);
    filterAEnableLED.setBounds(68, rowALedY, 10, 10);
    lpABtn.setBounds(100, rowABtnY, bW, bH);  lpALED.setBounds(113, rowALedY, 10, 10);
    hpABtn.setBounds(150, rowABtnY, bW, bH);  hpALED.setBounds(163, rowALedY, 10, 10);
    bpABtn.setBounds(200, rowABtnY, bW, bH);  bpALED.setBounds(213, rowALedY, 10, 10);
    ntABtn.setBounds(250, rowABtnY, bW, bH);  ntALED.setBounds(263, rowALedY, 10, 10);
    polesAKnob.setBounds(358, rowAKnobY, kS, kS);
    // Routing button at end of Filter A row
    routingBtn.setBounds(405, rowABtnY, bW, bH);
    routingLED.setBounds(418, rowALedY, 10, 10);
    eqA1Btn.setBounds(eqX0 + (0 * eqStep), eqA1Y, eqBW, eqBH); eqA1LED.setBounds(eqX0 + (0 * eqStep) + eqLedOffset, eqA1Y - 8, 6, 6);
    eqA2Btn.setBounds(eqX0 + (1 * eqStep), eqA1Y, eqBW, eqBH); eqA2LED.setBounds(eqX0 + (1 * eqStep) + eqLedOffset, eqA1Y - 8, 6, 6);
    eqA3Btn.setBounds(eqX0 + (2 * eqStep), eqA1Y, eqBW, eqBH); eqA3LED.setBounds(eqX0 + (2 * eqStep) + eqLedOffset, eqA1Y - 8, 6, 6);
    eqA4Btn.setBounds(eqX0 + (3 * eqStep), eqA1Y, eqBW, eqBH); eqA4LED.setBounds(eqX0 + (3 * eqStep) + eqLedOffset, eqA1Y - 8, 6, 6);
    eqA5Btn.setBounds(eqX0 + (0 * eqStep), eqA2Y, eqBW, eqBH); eqA5LED.setBounds(eqX0 + (0 * eqStep) + eqLedOffset, eqA2Y - 8, 6, 6);
    eqA6Btn.setBounds(eqX0 + (1 * eqStep), eqA2Y, eqBW, eqBH); eqA6LED.setBounds(eqX0 + (1 * eqStep) + eqLedOffset, eqA2Y - 8, 6, 6);
    eqA7Btn.setBounds(eqX0 + (2 * eqStep), eqA2Y, eqBW, eqBH); eqA7LED.setBounds(eqX0 + (2 * eqStep) + eqLedOffset, eqA2Y - 8, 6, 6);
    eqA8Btn.setBounds(eqX0 + (3 * eqStep), eqA2Y, eqBW, eqBH); eqA8LED.setBounds(eqX0 + (3 * eqStep) + eqLedOffset, eqA2Y - 8, 6, 6);

    // Filter B row (+40px shift right)
    filterBEnableBtn.setBounds(55, rowBBtnY, bW, bH);
    filterBEnableLED.setBounds(68, rowBLedY, 10, 10);
    lpBBtn.setBounds(100, rowBBtnY, bW, bH);  lpBLED.setBounds(113, rowBLedY, 10, 10);
    hpBBtn.setBounds(150, rowBBtnY, bW, bH);  hpBLED.setBounds(163, rowBLedY, 10, 10);
    bpBBtn.setBounds(200, rowBBtnY, bW, bH);  bpBLED.setBounds(213, rowBLedY, 10, 10);
    ntBBtn.setBounds(250, rowBBtnY, bW, bH);  ntBLED.setBounds(263, rowBLedY, 10, 10);
    polesBKnob.setBounds(358, rowBKnobY, kS, kS);
    eqB1Btn.setBounds(eqX0 + (0 * eqStep), eqB1Y, eqBW, eqBH); eqB1LED.setBounds(eqX0 + (0 * eqStep) + eqLedOffset, eqB1Y - 8, 6, 6);
    eqB2Btn.setBounds(eqX0 + (1 * eqStep), eqB1Y, eqBW, eqBH); eqB2LED.setBounds(eqX0 + (1 * eqStep) + eqLedOffset, eqB1Y - 8, 6, 6);
    eqB3Btn.setBounds(eqX0 + (2 * eqStep), eqB1Y, eqBW, eqBH); eqB3LED.setBounds(eqX0 + (2 * eqStep) + eqLedOffset, eqB1Y - 8, 6, 6);
    eqB4Btn.setBounds(eqX0 + (3 * eqStep), eqB1Y, eqBW, eqBH); eqB4LED.setBounds(eqX0 + (3 * eqStep) + eqLedOffset, eqB1Y - 8, 6, 6);
    eqB5Btn.setBounds(eqX0 + (0 * eqStep), eqB2Y, eqBW, eqBH); eqB5LED.setBounds(eqX0 + (0 * eqStep) + eqLedOffset, eqB2Y - 8, 6, 6);
    eqB6Btn.setBounds(eqX0 + (1 * eqStep), eqB2Y, eqBW, eqBH); eqB6LED.setBounds(eqX0 + (1 * eqStep) + eqLedOffset, eqB2Y - 8, 6, 6);
    eqB7Btn.setBounds(eqX0 + (2 * eqStep), eqB2Y, eqBW, eqBH); eqB7LED.setBounds(eqX0 + (2 * eqStep) + eqLedOffset, eqB2Y - 8, 6, 6);
    eqB8Btn.setBounds(eqX0 + (3 * eqStep), eqB2Y, eqBW, eqBH); eqB8LED.setBounds(eqX0 + (3 * eqStep) + eqLedOffset, eqB2Y - 8, 6, 6);

    // === [LFO] section (shifted left ~30px) ===
    // LFO A row
    lfoASpeedKnob.setBounds(500, rowAKnobY, kS, kS);
    lfoADepthKnob.setBounds(545, rowAKnobY, kS, kS);
    lfoASyncBtn.setBounds(590, rowABtnY, bW, bH);
    lfoASyncLED.setBounds(603, rowALedY, 10, 10);
    // LFO Link button at end of LFO A row
    lfoLinkBtn.setBounds(640, rowABtnY, bW, bH);
    lfoLinkLED.setBounds(653, rowALedY, 10, 10);

    // LFO B row
    lfoBSpeedKnob.setBounds(500, rowBKnobY, kS, kS);
    lfoBDepthKnob.setBounds(545, rowBKnobY, kS, kS);
    lfoBSyncBtn.setBounds(590, rowBBtnY, bW, bH);
    lfoBSyncLED.setBounds(603, rowBLedY, 10, 10);

    // === [MORPH] section (x: 730-880) ===
    // Row 1: Enable + Morph knob
    morphEnableBtn.setBounds(745, rowABtnY, bW, bH);
    morphEnableLED.setBounds(758, rowALedY, 10, 10);
    morphKnob.setBounds(805, rowAKnobY, kS, kS);

    // Row 2: Morph LFO speed + depth + sync
    morphLfoSpeedKnob.setBounds(745, rowBKnobY, kS, kS);
    morphLfoDepthKnob.setBounds(805, rowBKnobY, kS, kS);
    morphLfoSyncBtn.setBounds(855, rowBBtnY, bW, bH);
    morphLfoSyncLED.setBounds(868, rowBLedY, 10, 10);

    // === [MASTER] section (x: 930-1150) ===
    // Row A (upper): ZOut, Bypass, Smooth buttons
    zOutBtn.setBounds(975, rowABtnY, bW, bH);
    zOutLED.setBounds(988, rowALedY, 10, 10);
    bypassBtn.setBounds(1040, rowABtnY, bW, bH);
    bypassLED.setBounds(1053, rowALedY, 10, 10);
    // Smooth buttons (stacked vertically, 20x20 each, 4px gap)
    smooth1Btn.setBounds(1113, 262, 20, 20);
    smooth2Btn.setBounds(1113, 286, 20, 20);
    smooth3Btn.setBounds(1113, 310, 20, 20);

    // Row B (lower): Input, Level, Mix knobs
    inputKnob.setBounds(952, rowBKnobY, kS, kS);
    outputKnob.setBounds(1002, rowBKnobY, kS, kS);
    mixKnob.setBounds(1052, rowBKnobY, kS, kS);
}
