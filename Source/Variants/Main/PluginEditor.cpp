#include "PluginEditor.h"
#include "BinaryData.h"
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
// 5x7 dot-matrix font data (ASCII 32-127)
// Each character is 5 bytes, one per column, LSB = top row
//==============================================================================
const uint8_t DotMatrixLCD::font5x7[] = {
    // 32 SPACE
    0x00, 0x00, 0x00, 0x00, 0x00,
    // 33 !
    0x00, 0x00, 0x5F, 0x00, 0x00,
    // 34 "
    0x00, 0x07, 0x00, 0x07, 0x00,
    // 35 #
    0x14, 0x7F, 0x14, 0x7F, 0x14,
    // 36 $
    0x24, 0x2A, 0x7F, 0x2A, 0x12,
    // 37 %
    0x23, 0x13, 0x08, 0x64, 0x62,
    // 38 &
    0x36, 0x49, 0x55, 0x22, 0x50,
    // 39 '
    0x00, 0x05, 0x03, 0x00, 0x00,
    // 40 (
    0x00, 0x1C, 0x22, 0x41, 0x00,
    // 41 )
    0x00, 0x41, 0x22, 0x1C, 0x00,
    // 42 *
    0x14, 0x08, 0x3E, 0x08, 0x14,
    // 43 +
    0x08, 0x08, 0x3E, 0x08, 0x08,
    // 44 ,
    0x00, 0x50, 0x30, 0x00, 0x00,
    // 45 -
    0x08, 0x08, 0x08, 0x08, 0x08,
    // 46 .
    0x00, 0x60, 0x60, 0x00, 0x00,
    // 47 /
    0x20, 0x10, 0x08, 0x04, 0x02,
    // 48 0
    0x3E, 0x51, 0x49, 0x45, 0x3E,
    // 49 1
    0x00, 0x42, 0x7F, 0x40, 0x00,
    // 50 2
    0x42, 0x61, 0x51, 0x49, 0x46,
    // 51 3
    0x21, 0x41, 0x45, 0x4B, 0x31,
    // 52 4
    0x18, 0x14, 0x12, 0x7F, 0x10,
    // 53 5
    0x27, 0x45, 0x45, 0x45, 0x39,
    // 54 6
    0x3C, 0x4A, 0x49, 0x49, 0x30,
    // 55 7
    0x01, 0x71, 0x09, 0x05, 0x03,
    // 56 8
    0x36, 0x49, 0x49, 0x49, 0x36,
    // 57 9
    0x06, 0x49, 0x49, 0x29, 0x1E,
    // 58 :
    0x00, 0x36, 0x36, 0x00, 0x00,
    // 59 ;
    0x00, 0x56, 0x36, 0x00, 0x00,
    // 60 <
    0x08, 0x14, 0x22, 0x41, 0x00,
    // 61 =
    0x14, 0x14, 0x14, 0x14, 0x14,
    // 62 >
    0x00, 0x41, 0x22, 0x14, 0x08,
    // 63 ?
    0x02, 0x01, 0x51, 0x09, 0x06,
    // 64 @
    0x32, 0x49, 0x79, 0x41, 0x3E,
    // 65 A
    0x7E, 0x11, 0x11, 0x11, 0x7E,
    // 66 B
    0x7F, 0x49, 0x49, 0x49, 0x36,
    // 67 C
    0x3E, 0x41, 0x41, 0x41, 0x22,
    // 68 D
    0x7F, 0x41, 0x41, 0x22, 0x1C,
    // 69 E
    0x7F, 0x49, 0x49, 0x49, 0x41,
    // 70 F
    0x7F, 0x09, 0x09, 0x09, 0x01,
    // 71 G
    0x3E, 0x41, 0x49, 0x49, 0x7A,
    // 72 H
    0x7F, 0x08, 0x08, 0x08, 0x7F,
    // 73 I
    0x00, 0x41, 0x7F, 0x41, 0x00,
    // 74 J
    0x20, 0x40, 0x41, 0x3F, 0x01,
    // 75 K
    0x7F, 0x08, 0x14, 0x22, 0x41,
    // 76 L
    0x7F, 0x40, 0x40, 0x40, 0x40,
    // 77 M
    0x7F, 0x02, 0x0C, 0x02, 0x7F,
    // 78 N
    0x7F, 0x04, 0x08, 0x10, 0x7F,
    // 79 O
    0x3E, 0x41, 0x41, 0x41, 0x3E,
    // 80 P
    0x7F, 0x09, 0x09, 0x09, 0x06,
    // 81 Q
    0x3E, 0x41, 0x51, 0x21, 0x5E,
    // 82 R
    0x7F, 0x09, 0x19, 0x29, 0x46,
    // 83 S
    0x46, 0x49, 0x49, 0x49, 0x31,
    // 84 T
    0x01, 0x01, 0x7F, 0x01, 0x01,
    // 85 U
    0x3F, 0x40, 0x40, 0x40, 0x3F,
    // 86 V
    0x1F, 0x20, 0x40, 0x20, 0x1F,
    // 87 W
    0x3F, 0x40, 0x38, 0x40, 0x3F,
    // 88 X
    0x63, 0x14, 0x08, 0x14, 0x63,
    // 89 Y
    0x07, 0x08, 0x70, 0x08, 0x07,
    // 90 Z
    0x61, 0x51, 0x49, 0x45, 0x43,
    // 91 [
    0x00, 0x7F, 0x41, 0x41, 0x00,
    // 92 backslash
    0x02, 0x04, 0x08, 0x10, 0x20,
    // 93 ]
    0x00, 0x41, 0x41, 0x7F, 0x00,
    // 94 ^
    0x04, 0x02, 0x01, 0x02, 0x04,
    // 95 _
    0x40, 0x40, 0x40, 0x40, 0x40,
    // 96 `
    0x00, 0x01, 0x02, 0x04, 0x00,
    // 97 a
    0x20, 0x54, 0x54, 0x54, 0x78,
    // 98 b
    0x7F, 0x48, 0x44, 0x44, 0x38,
    // 99 c
    0x38, 0x44, 0x44, 0x44, 0x20,
    // 100 d
    0x38, 0x44, 0x44, 0x48, 0x7F,
    // 101 e
    0x38, 0x54, 0x54, 0x54, 0x18,
    // 102 f
    0x08, 0x7E, 0x09, 0x01, 0x02,
    // 103 g
    0x0C, 0x52, 0x52, 0x52, 0x3E,
    // 104 h
    0x7F, 0x08, 0x04, 0x04, 0x78,
    // 105 i
    0x00, 0x44, 0x7D, 0x40, 0x00,
    // 106 j
    0x20, 0x40, 0x44, 0x3D, 0x00,
    // 107 k
    0x7F, 0x10, 0x28, 0x44, 0x00,
    // 108 l
    0x00, 0x41, 0x7F, 0x40, 0x00,
    // 109 m
    0x7C, 0x04, 0x18, 0x04, 0x78,
    // 110 n
    0x7C, 0x08, 0x04, 0x04, 0x78,
    // 111 o
    0x38, 0x44, 0x44, 0x44, 0x38,
    // 112 p
    0x7C, 0x14, 0x14, 0x14, 0x08,
    // 113 q
    0x08, 0x14, 0x14, 0x18, 0x7C,
    // 114 r
    0x7C, 0x08, 0x04, 0x04, 0x08,
    // 115 s
    0x48, 0x54, 0x54, 0x54, 0x20,
    // 116 t
    0x04, 0x3F, 0x44, 0x40, 0x20,
    // 117 u
    0x3C, 0x40, 0x40, 0x20, 0x7C,
    // 118 v
    0x1C, 0x20, 0x40, 0x20, 0x1C,
    // 119 w
    0x3C, 0x40, 0x30, 0x40, 0x3C,
    // 120 x
    0x44, 0x28, 0x10, 0x28, 0x44,
    // 121 y
    0x0C, 0x50, 0x50, 0x50, 0x3C,
    // 122 z
    0x44, 0x64, 0x54, 0x4C, 0x44,
    // 123 {
    0x00, 0x08, 0x36, 0x41, 0x00,
    // 124 |
    0x00, 0x00, 0x7F, 0x00, 0x00,
    // 125 }
    0x00, 0x41, 0x36, 0x08, 0x00,
    // 126 ~
    0x10, 0x08, 0x08, 0x10, 0x08,
    // 127 DEL
    0x00, 0x00, 0x00, 0x00, 0x00,
};

DotMatrixLCD::DotMatrixLCD()
{
    setOpaque(false);
}

void DotMatrixLCD::setText(int row, const juce::String& text)
{
    if (row >= 0 && row < kRows && rows[row] != text)
    {
        rows[row] = text;
        dirty = true;
        repaint();
    }
}

void DotMatrixLCD::drawChar(juce::Graphics& g, char ch, float x, float y, float dotSize, float dotPitch) const
{
    int idx = (int)ch - 32;
    if (idx < 0 || idx > 95) idx = 0; // fallback to space

    const uint8_t* glyph = &font5x7[idx * 5];

    for (int col = 0; col < kCharW; col++)
    {
        uint8_t colData = glyph[col];
        for (int row = 0; row < kCharH; row++)
        {
            float dx = x + col * dotPitch;
            float dy = y + row * dotPitch;

            if (colData & (1 << row))
            {
                // Active dot - dark green/black
                g.setColour(juce::Colour(0xff0a2a0a));
                g.fillEllipse(dx, dy, dotSize, dotSize);
            }
            else
            {
                // Ghost dot - very faint
                g.setColour(juce::Colour(0x15000000));
                g.fillEllipse(dx, dy, dotSize, dotSize);
            }
        }
    }
}

void DotMatrixLCD::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Calculate dot sizing to fit within bounds
    float totalDotsW = (float)(kCols * (kCharW + 1) - 1);
    float totalDotsH = (float)(kRows * (kCharH + 2) - 2);
    float dotPitch = juce::jmin(bounds.getWidth() / (totalDotsW + 2.0f),
                                 bounds.getHeight() / (totalDotsH + 2.0f));
    float dotSize = dotPitch * 0.75f;

    float charPitchX = (kCharW + 1) * dotPitch;
    float charPitchY = (kCharH + 2) * dotPitch;

    // Center the display
    float totalW = kCols * charPitchX - dotPitch;
    float totalH = kRows * charPitchY - 2 * dotPitch;
    float startX = bounds.getX() + (bounds.getWidth() - totalW) / 2.0f;
    float startY = bounds.getY() + (bounds.getHeight() - totalH) / 2.0f;

    for (int row = 0; row < kRows; row++)
    {
        auto text = rows[row];
        for (int col = 0; col < kCols; col++)
        {
            char ch = (col < text.length()) ? (char)text[col] : ' ';
            float cx = startX + col * charPitchX;
            float cy = startY + row * charPitchY;
            drawChar(g, ch, cx, cy, dotSize, dotPitch);
        }
    }

    dirty = false;
}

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
