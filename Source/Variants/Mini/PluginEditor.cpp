#include "PluginEditor.h"
#include "BinaryData.h"
#include "Shared/VariantSpec.h"

//==============================================================================
//==============================================================================
// Editor
//==============================================================================
ZFilterMiniEditor::ZFilterMiniEditor(ZFilterMiniProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    const auto windowSize = zfilter::currentVariantSpec().window_size;
    setSize(windowSize.x, windowSize.y);

    // Load background image
    backgroundImage = juce::ImageCache::getFromMemory(
        BinaryData::GUIminiLogo_png, BinaryData::GUIminiLogo_pngSize);

    // LCD
    addAndMakeVisible(lcd);

    // Knobs
    addAndMakeVisible(frequencyKnob);
    addAndMakeVisible(polesKnob);
    addAndMakeVisible(outputKnob);
    addAndMakeVisible(inputKnob);
    addAndMakeVisible(mixKnob);

    // Buttons
    addAndMakeVisible(lpBtn);
    addAndMakeVisible(hpBtn);
    addAndMakeVisible(bpBtn);
    addAndMakeVisible(ntBtn);
    addAndMakeVisible(freqSmoothBtn);

    // LEDs
    addAndMakeVisible(lpLED);
    addAndMakeVisible(hpLED);
    addAndMakeVisible(bpLED);
    addAndMakeVisible(ntLED);
    addAndMakeVisible(freqSmoothLED);

    // Filter type button callbacks (4 types: divisor = 3.0f)
    auto setFilter = [this](int index) {
        processorRef.apvts.getParameter("filterType")->setValueNotifyingHost((float)index / 3.0f);
    };
    lpBtn.onClick = [setFilter]() { setFilter(0); };
    hpBtn.onClick = [setFilter]() { setFilter(1); };
    bpBtn.onClick = [setFilter]() { setFilter(2); };
    ntBtn.onClick = [setFilter]() { setFilter(3); };

    freqSmoothBtn.onClick = [this]() {
        auto* param = processorRef.apvts.getParameter("freqSmooth");
        param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
    };

    // Parameter attachments
    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "frequency", frequencyKnob);
    polesAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "poles", polesKnob);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "output", outputKnob);
    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "input", inputKnob);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processorRef.apvts, "mix", mixKnob);

    updateDisplay();
    startTimerHz(15);
}

ZFilterMiniEditor::~ZFilterMiniEditor()
{
    stopTimer();
}

void ZFilterMiniEditor::timerCallback()
{
    updateDisplay();
}

void ZFilterMiniEditor::updateDisplay()
{
    int filterType = (int)*processorRef.apvts.getRawParameterValue("filterType");
    float freq = *processorRef.apvts.getRawParameterValue("frequency");
    float input = *processorRef.apvts.getRawParameterValue("input");
    float poles = *processorRef.apvts.getRawParameterValue("poles");
    float mix = *processorRef.apvts.getRawParameterValue("mix");
    bool freqSmooth = *processorRef.apvts.getRawParameterValue("freqSmooth") > 0.5f;

    // Row 0: "Z-FILTER" (8 chars exactly)
    lcd.setText(0, "Z-FILTER");

    // Row 1: "MINI" + filter type abbreviation + SM indicator
    const char* typeShort[] = { " LP", " HP", " BP", " NT" };
    lcd.setText(1, "MINI" + juce::String(typeShort[juce::jlimit(0, 3, filterType)]) + (freqSmooth ? " SM" : ""));

    // Row 2: F and I values (e.g. "F:50 I:50")
    lcd.setText(2, "F:" + juce::String((int)(freq * 100.0f)).paddedLeft(' ', 3) +
                    " I:" + juce::String((int)(input * 100.0f)));

    // Row 3: P and M values (e.g. "P:50 M:99")
    lcd.setText(3, "P:" + juce::String((int)(poles * 100.0f)).paddedLeft(' ', 3) +
                    " M:" + juce::String((int)(mix * 100.0f)));

    // LEDs
    lpLED.setActive(filterType == 0);
    hpLED.setActive(filterType == 1);
    bpLED.setActive(filterType == 2);
    ntLED.setActive(filterType == 3);
    freqSmoothLED.setActive(freqSmooth);

    repaint();
}

//==============================================================================
void ZFilterMiniEditor::paint(juce::Graphics& g)
{
    if (backgroundImage.isValid())
        g.drawImageAt(backgroundImage, 0, 0);
    else
        g.fillAll(juce::Colour(0xff1a1a1a));

    g.setColour(juce::Colour(0xffb0b0b0));
    g.setFont(juce::Font(11.0f));

    const int labelY = 288;
    const int spacing = 60;
    const int startX = 168;      // shifted left 50px
    const int labelW = 50;

    // Frequency label (under big knob, centered on 15 + 150/2 = 90)
    g.drawText("Freq", 540, 190, 150, 14, juce::Justification::centred);

    // Button labels
    auto lx = [&](int i) { return startX + i * spacing - labelW / 2; };
    g.drawText("LP",    lx(0), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("HP",    lx(1), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("BP",    lx(2), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("NT",    lx(3), labelY, labelW, 14, juce::Justification::centred);

    // Knob labels
    g.drawText("Input", lx(4), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("Poles", lx(5), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("Level", lx(6), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("Mix",   lx(7), labelY, labelW, 14, juce::Justification::centred);
    g.drawText("Smth",  668, 260, 50, 14, juce::Justification::centredLeft);
}

void ZFilterMiniEditor::resized()
{
    // LCD display — 4 rows x 8 cols, positioned over the green area
    lcd.setBounds(250, 50, 236, 120);

    // Big frequency knob — prominent, left side, overlapping panel and strip
    frequencyKnob.setBounds(540, 35, 150, 150);

    // Bottom strip controls — evenly spaced, moved up 20px
    const int btnW = 36, btnH = 22;
    const int kS = 38;           // small knob size
    const int ledS = 10;

    const int controlY = 248;    // top of knobs
    const int btnY = 256;        // top of buttons (vertically centered with knobs)
    const int ledY = 240;        // LEDs above buttons
    const int spacing = 60;      // uniform center-to-center spacing
    const int startX = 168;      // center of first control (LP button) — shifted left 50px

    // Filter type buttons + LEDs
    auto btnCX = [&](int i) { return startX + i * spacing; };

    lpBtn.setBounds(btnCX(0) - btnW / 2, btnY, btnW, btnH);
    lpLED.setBounds(btnCX(0) - ledS / 2, ledY, ledS, ledS);

    hpBtn.setBounds(btnCX(1) - btnW / 2, btnY, btnW, btnH);
    hpLED.setBounds(btnCX(1) - ledS / 2, ledY, ledS, ledS);

    bpBtn.setBounds(btnCX(2) - btnW / 2, btnY, btnW, btnH);
    bpLED.setBounds(btnCX(2) - ledS / 2, ledY, ledS, ledS);

    ntBtn.setBounds(btnCX(3) - btnW / 2, btnY, btnW, btnH);
    ntLED.setBounds(btnCX(3) - ledS / 2, ledY, ledS, ledS);

    // Small knobs — Input, Poles, Level, Mix
    inputKnob.setBounds(btnCX(4) - kS / 2, controlY, kS, kS);
    polesKnob.setBounds(btnCX(5) - kS / 2, controlY, kS, kS);
    outputKnob.setBounds(btnCX(6) - kS / 2, controlY, kS, kS);
    mixKnob.setBounds(btnCX(7) - kS / 2, controlY, kS, kS);

    // Freq Smooth button + LED (position 8)
    freqSmoothBtn.setBounds(btnCX(8) - btnW / 2, btnY, btnW, btnH);
    freqSmoothLED.setBounds(btnCX(8) - ledS / 2, ledY, ledS, ledS);
}
