#pragma once

#include <juce_core/juce_core.h>

namespace zfilter
{
struct VariantSpec
{
    juce::String id;
    juce::String display_name;
    juce::String bundle_name;
    juce::String plugin_code;
    juce::Point<int> window_size;
    juce::StringArray capabilities;
    juce::String asset_set;
};

inline const VariantSpec& currentVariantSpec()
{
#if defined(ZFILTER_VARIANT_V3)
    static const VariantSpec spec {
        "main-v3",
        "Z-Filter3",
        "Z-Filter3",
        "ZF31",
        { 1280, 780 },
        { "dual-filter", "morph", "single-lfo", "envelope", "freq-smooth", "eq-morph", "analog-models", "routing", "z-output", "embedded-response", "modern-ui" },
        "code-drawn-v3"
    };
#elif defined(ZFILTER_VARIANT_MAIN)
    static const VariantSpec spec {
        "main",
        "Z-Filter2",
        "Z-Filter2",
        "ZF21",
        { 1200, 344 },
        { "dual-filter", "morph", "single-lfo", "envelope", "freq-smooth", "eq-morph", "analog-models", "routing", "z-output" },
        "GUI-WithLogo1200"
    };
#elif defined(ZFILTER_VARIANT_MINI)
    static const VariantSpec spec {
        "mini",
        "Z-FilterMini2",
        "Z-FilterMini2",
        "ZF2M",
        { 723, 342 },
        { "single-filter", "compact-ui", "freq-smooth" },
        "GUI-mini-Logo"
    };
#elif defined(ZFILTER_VARIANT_XL)
    static const VariantSpec spec {
        "xl",
        "Z-FilterXL2",
        "Z-FilterXL2",
        "ZF2X",
        { 1200, 450 },
        { "dual-filter", "dual-lfo", "morph", "freq-smooth", "eq-morph", "routing", "z-output" },
        "GUI-WithLogo1200-BigUI"
    };
#else
    static const VariantSpec spec {
        "unknown",
        "Z-Filter2",
        "Z-Filter2",
        "ZF20",
        { 1200, 344 },
        {},
        "unknown"
    };
#endif

    return spec;
}
}
