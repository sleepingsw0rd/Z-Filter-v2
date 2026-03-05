#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "VariantSpec.h"

namespace zfilter
{
template <typename Processor>
inline void writeVersionedState(Processor& processor, juce::AudioProcessorValueTreeState& apvts, juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    const auto& spec = currentVariantSpec();

    state.setProperty("pluginVersion", JucePlugin_VersionString, nullptr);
    state.setProperty("variantId", spec.id, nullptr);
    state.setProperty("variantDisplayName", spec.display_name, nullptr);
    state.setProperty("variantBundleName", spec.bundle_name, nullptr);
    state.setProperty("variantPluginCode", spec.plugin_code, nullptr);
    state.setProperty("variantAssetSet", spec.asset_set, nullptr);

    if (auto xml = state.createXml())
        processor.copyXmlToBinary(*xml, destData);
}

template <typename Processor>
inline void readVersionedState(Processor& processor, juce::AudioProcessorValueTreeState& apvts, const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(processor.getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}
}
