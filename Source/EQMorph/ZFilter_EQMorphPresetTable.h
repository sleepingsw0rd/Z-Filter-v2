#pragma once

#include <array>

enum class ZEqFrameType
{
    ZPeak,
    ZLowPeak,
    ZHighPeak,
    ZLowShelf,
    ZHighShelf
};

enum class ZEqMorphComboId
{
    Peak_to_LowShelf,
    Peak_to_HighShelf,
    LowPeak_to_LowShelf,
    HighPeak_to_HighShelf,
    LowPeak_to_HighShelf,
    HighPeak_to_LowShelf,
    LowShelf_to_HighShelf,
    LowPeak_to_HighPeak
};

struct ZEqMorphPreset
{
    ZEqMorphComboId id;
    ZEqFrameType a;
    ZEqFrameType b;
    float bakedMorph;
    float bakedTrimDb;
    const char* uiName;
};

static constexpr std::array<ZEqMorphPreset, 8> kZEqMorphPresets =
{{
    { ZEqMorphComboId::Peak_to_LowShelf, ZEqFrameType::ZPeak, ZEqFrameType::ZLowShelf, 0.74f, 0.288f, "Peak->LowShelf" },
    { ZEqMorphComboId::Peak_to_HighShelf, ZEqFrameType::ZPeak, ZEqFrameType::ZHighShelf, 0.644f, 0.0f, "Peak->HighShelf" },
    { ZEqMorphComboId::LowPeak_to_LowShelf, ZEqFrameType::ZLowPeak, ZEqFrameType::ZLowShelf, 0.64f, 0.0f, "LowPeak->LowShelf" },
    { ZEqMorphComboId::HighPeak_to_HighShelf, ZEqFrameType::ZHighPeak, ZEqFrameType::ZHighShelf, 0.624f, 0.0f, "HighPeak->HighShelf" },
    { ZEqMorphComboId::LowPeak_to_HighShelf, ZEqFrameType::ZLowPeak, ZEqFrameType::ZHighShelf, 0.776f, 0.0f, "LowPeak->HighShelf" },
    { ZEqMorphComboId::HighPeak_to_LowShelf, ZEqFrameType::ZHighPeak, ZEqFrameType::ZLowShelf, 0.34f, 0.0f, "HighPeak->LowShelf" },
    { ZEqMorphComboId::LowShelf_to_HighShelf, ZEqFrameType::ZLowShelf, ZEqFrameType::ZHighShelf, 0.32f, 0.0f, "LowShelf->HighShelf" },
    { ZEqMorphComboId::LowPeak_to_HighPeak, ZEqFrameType::ZLowPeak, ZEqFrameType::ZHighPeak, 0.656f, 0.288f, "LowPeak->HighPeak" }
}};