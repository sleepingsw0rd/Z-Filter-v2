#pragma once

#include <array>
#include <utility>

#include <juce_core/juce_core.h>

#include "EQMorph/ZEqFrames.h"

using ZEqFrameType = aw::zeq::ZEqFrameType;

struct ZEqMorphPreset
{
    juce::String uiName;
    ZEqFrameType frameA = ZEqFrameType::ZPeak;
    ZEqFrameType frameB = ZEqFrameType::ZPeak;
    float bakedMorph = 0.5f;
    float frameAGainDb = 0.0f;
    float frameAReso = 1.0f;
    float frameBGainDb = 0.0f;
    float frameBReso = 1.0f;
    float bakedDrive = 0.0f;
    float bakedSplitHz = 2000.0f;
    float bakedTrimDb = 0.0f;
};

inline constexpr int kZEqMorphSlotCount = 8;

namespace zfilter::eqmorph::detail
{
inline ZEqFrameType parseFrameType(const juce::String& text, ZEqFrameType fallback)
{
    const auto candidate = text.trim();

    if (candidate.equalsIgnoreCase("ZPeak") || candidate.equalsIgnoreCase("Peak"))
        return ZEqFrameType::ZPeak;
    if (candidate.equalsIgnoreCase("ZLowPeak") || candidate.equalsIgnoreCase("LowPeak"))
        return ZEqFrameType::ZLowPeak;
    if (candidate.equalsIgnoreCase("ZHighPeak") || candidate.equalsIgnoreCase("HighPeak"))
        return ZEqFrameType::ZHighPeak;
    if (candidate.equalsIgnoreCase("ZLowShelf") || candidate.equalsIgnoreCase("LowShelf"))
        return ZEqFrameType::ZLowShelf;
    if (candidate.equalsIgnoreCase("ZHighShelf") || candidate.equalsIgnoreCase("HighShelf"))
        return ZEqFrameType::ZHighShelf;

    return fallback;
}

inline float getClampedFloat(const juce::DynamicObject& obj, const juce::Identifier& key, float fallback, float minValue, float maxValue)
{
    if (!obj.hasProperty(key))
        return fallback;

    const auto value = static_cast<float>(static_cast<double>(obj.getProperty(key)));
    return juce::jlimit(minValue, maxValue, value);
}

inline std::array<ZEqMorphPreset, kZEqMorphSlotCount> makeDefaultBank()
{
    std::array<ZEqMorphPreset, kZEqMorphSlotCount> bank{};
    for (int i = 0; i < kZEqMorphSlotCount; ++i)
    {
        auto& slot = bank[static_cast<size_t>(i)];
        slot.uiName = "Slot " + juce::String(i + 1);
        slot.frameA = ZEqFrameType::ZPeak;
        slot.frameB = ZEqFrameType::ZPeak;
        slot.bakedMorph = 0.5f;
        slot.frameAGainDb = 0.0f;
        slot.frameAReso = 1.0f;
        slot.frameBGainDb = 0.0f;
        slot.frameBReso = 1.0f;
        slot.bakedDrive = 0.0f;
        slot.bakedSplitHz = 2000.0f;
        slot.bakedTrimDb = 0.0f;
    }

    return bank;
}

inline bool parseSlotBankText(const juce::String& jsonText, std::array<ZEqMorphPreset, kZEqMorphSlotCount>& bank)
{
    if (jsonText.trim().isEmpty())
        return false;

    juce::var parsed;
    const auto parseResult = juce::JSON::parse(jsonText, parsed);
    if (parseResult.failed())
        return false;

    const juce::Array<juce::var>* slotsArray = nullptr;
    if (parsed.isArray())
    {
        slotsArray = parsed.getArray();
    }
    else if (auto* rootObj = parsed.getDynamicObject())
    {
        const auto slotsVar = rootObj->getProperty("slots");
        if (slotsVar.isArray())
            slotsArray = slotsVar.getArray();
    }

    if (slotsArray == nullptr)
        return false;

    int sequentialSlot = 0;
    for (const auto& item : *slotsArray)
    {
        auto* obj = item.getDynamicObject();
        if (obj == nullptr)
            continue;

        int slotIndex = -1;
        if (obj->hasProperty("slotIndex"))
        {
            slotIndex = juce::jlimit(0, kZEqMorphSlotCount - 1,
                                     juce::roundToInt(static_cast<float>(static_cast<double>(obj->getProperty("slotIndex")))));
        }
        else
        {
            if (sequentialSlot >= kZEqMorphSlotCount)
                continue;
            slotIndex = sequentialSlot++;
        }

        auto& slot = bank[static_cast<size_t>(slotIndex)];

        if (obj->hasProperty("uiName"))
        {
            const auto newName = obj->getProperty("uiName").toString().trim();
            if (!newName.isEmpty())
                slot.uiName = newName;
        }

        if (obj->hasProperty("frameA"))
            slot.frameA = parseFrameType(obj->getProperty("frameA").toString(), slot.frameA);
        if (obj->hasProperty("frameB"))
            slot.frameB = parseFrameType(obj->getProperty("frameB").toString(), slot.frameB);
        if (obj->hasProperty("a"))
            slot.frameA = parseFrameType(obj->getProperty("a").toString(), slot.frameA);
        if (obj->hasProperty("b"))
            slot.frameB = parseFrameType(obj->getProperty("b").toString(), slot.frameB);

        slot.bakedMorph = getClampedFloat(*obj, "bakedMorph", slot.bakedMorph, 0.0f, 1.0f);
        slot.frameAGainDb = getClampedFloat(*obj, "frameAGainDb", slot.frameAGainDb, -18.0f, 18.0f);
        slot.frameAReso = getClampedFloat(*obj, "frameAReso", slot.frameAReso, 0.3f, 8.0f);
        slot.frameBGainDb = getClampedFloat(*obj, "frameBGainDb", slot.frameBGainDb, -18.0f, 18.0f);
        slot.frameBReso = getClampedFloat(*obj, "frameBReso", slot.frameBReso, 0.3f, 8.0f);
        slot.bakedDrive = getClampedFloat(*obj, "bakedDrive", slot.bakedDrive, 0.0f, 1.0f);
        slot.bakedSplitHz = getClampedFloat(*obj, "bakedSplitHz", slot.bakedSplitHz, 200.0f, 12000.0f);
        slot.bakedTrimDb = getClampedFloat(*obj, "bakedTrimDb", slot.bakedTrimDb, -12.0f, 12.0f);
    }

    return true;
}

inline std::array<ZEqMorphPreset, kZEqMorphSlotCount> loadBank()
{
    constexpr const char* kExternalPath = R"(C:\_dev\Z-Peak-Shelf\zeq-slot-bank.json)";

    static constexpr auto kEmbeddedJson = R"json(
{
  "format": "Z_EQMorph_Authoring_Bank",
  "version": 2,
  "slots": [
    {
      "uiName": "Tiger Root Palm",
      "frameA": "ZLowPeak",
      "frameB": "ZLowShelf",
      "bakedMorph": 0.72,
      "frameAGainDb": 8.5,
      "frameAReso": 1.3,
      "frameBGainDb": 9.5,
      "frameBReso": 0.95,
      "bakedDrive": 0.08,
      "bakedSplitHz": 900.0,
      "bakedTrimDb": -0.8
    },
    {
      "uiName": "Iron Gourd Lift",
      "frameA": "ZLowPeak",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.4,
      "frameAGainDb": 6.5,
      "frameAReso": 1.55,
      "frameBGainDb": 5.5,
      "frameBReso": 0.9,
      "bakedDrive": 0.07,
      "bakedSplitHz": 1200.0,
      "bakedTrimDb": -0.5
    },
    {
      "uiName": "Dragon Scoop Fist",
      "frameA": "ZLowPeak",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.46,
      "frameAGainDb": 11.0,
      "frameAReso": 2.1,
      "frameBGainDb": 8.0,
      "frameBReso": 1.15,
      "bakedDrive": 0.1,
      "bakedSplitHz": 950.0,
      "bakedTrimDb": -1.1
    },
    {
      "uiName": "Temple Drum Heel",
      "frameA": "ZLowShelf",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.44,
      "frameAGainDb": 10.5,
      "frameAReso": 1.0,
      "frameBGainDb": -7.0,
      "frameBReso": 0.85,
      "bakedDrive": 0.12,
      "bakedSplitHz": 1800.0,
      "bakedTrimDb": -1.4
    },
    {
      "uiName": "Crane Veil Hat",
      "frameA": "ZLowPeak",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.38,
      "frameAGainDb": 4.0,
      "frameAReso": 1.8,
      "frameBGainDb": -8.5,
      "frameBReso": 1.05,
      "bakedDrive": 0.05,
      "bakedSplitHz": 2000.0,
      "bakedTrimDb": -0.4
    },
    {
      "uiName": "Phoenix Air Arc",
      "frameA": "ZPeak",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.6,
      "frameAGainDb": 8.0,
      "frameAReso": 1.45,
      "frameBGainDb": 7.5,
      "frameBReso": 0.88,
      "bakedDrive": 0.06,
      "bakedSplitHz": 2600.0,
      "bakedTrimDb": -0.3
    },
    {
      "uiName": "Shadow Tilt Step",
      "frameA": "ZLowShelf",
      "frameB": "ZHighShelf",
      "bakedMorph": 0.55,
      "frameAGainDb": -6.0,
      "frameAReso": 0.95,
      "frameBGainDb": 8.0,
      "frameBReso": 1.0,
      "bakedDrive": 0.07,
      "bakedSplitHz": 1800.0,
      "bakedTrimDb": -0.6
    },
    {
      "uiName": "Mantis Focus Peak",
      "frameA": "ZLowPeak",
      "frameB": "ZHighPeak",
      "bakedMorph": 0.64,
      "frameAGainDb": 10.5,
      "frameAReso": 2.8,
      "frameBGainDb": 9.0,
      "frameBReso": 2.3,
      "bakedDrive": 0.09,
      "bakedSplitHz": 2400.0,
      "bakedTrimDb": -1.0
    }
  ]
}
)json";

    auto bank = makeDefaultBank();

    const juce::File externalFile(kExternalPath);
    if (externalFile.existsAsFile())
    {
        if (parseSlotBankText(externalFile.loadFileAsString(), bank))
            return bank;
    }

    if (parseSlotBankText(juce::String::fromUTF8(kEmbeddedJson), bank))
        return bank;

    return bank;
}
} // namespace zfilter::eqmorph::detail

inline const std::array<ZEqMorphPreset, kZEqMorphSlotCount>& getZEqMorphPresets() noexcept
{
    static const auto presets = zfilter::eqmorph::detail::loadBank();
    return presets;
}

inline const ZEqMorphPreset& getZEqMorphPresetBySlot(int slotIndex) noexcept
{
    const auto safeIndex = juce::jlimit(0, kZEqMorphSlotCount - 1, slotIndex);
    return getZEqMorphPresets()[static_cast<size_t>(safeIndex)];
}

// Backwards-compatible accessor name used by existing integration.
inline const std::array<ZEqMorphPreset, kZEqMorphSlotCount>& kZEqMorphPresets = getZEqMorphPresets();

static_assert(kZEqMorphSlotCount == 8, "EQ slot integration expects exactly 8 presets.");
