#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#if defined(ZFILTER_TEST_VARIANT_MAIN)
#include "Variants/Main/PluginProcessor.h"
using ProcessorUnderTest = ZFilterProcessor;
#elif defined(ZFILTER_TEST_VARIANT_MINI)
#include "Variants/Mini/PluginProcessor.h"
using ProcessorUnderTest = ZFilterMiniProcessor;
#elif defined(ZFILTER_TEST_VARIANT_XL)
#include "Variants/XL/PluginProcessor.h"
using ProcessorUnderTest = ZFilterProcessor;
#else
#error A ZFILTER_TEST_VARIANT_* definition is required
#endif

namespace
{
enum class ParameterKind
{
    boolean,
    choice,
    floating
};

struct ExpectedParameter
{
    const char* id;
    int version;
    ParameterKind kind;
    float minimum;
    float maximum;
    float interval;
    float defaultValue;
    std::vector<const char*> choices;
};

struct ExpectedVariant
{
    const char* name;
    const char* id;
    const char* pluginCode;
    std::vector<ExpectedParameter> parameters;
};

ExpectedParameter booleanParameter(const char* id, int version, bool defaultValue)
{
    return { id, version, ParameterKind::boolean, 0.0f, 1.0f, 1.0f, defaultValue ? 1.0f : 0.0f, {} };
}

ExpectedParameter floatParameter(const char* id, int version, float defaultValue)
{
    return { id, version, ParameterKind::floating, 0.0f, 1.0f, 0.001f, defaultValue, {} };
}

ExpectedParameter choiceParameter(const char* id,
                                  int version,
                                  int defaultValue,
                                  std::initializer_list<const char*> choices)
{
    return { id,
             version,
             ParameterKind::choice,
             0.0f,
             static_cast<float>(choices.size() - 1),
             1.0f,
             static_cast<float>(defaultValue),
             choices };
}

ExpectedVariant expectedVariant()
{
#if defined(ZFILTER_TEST_VARIANT_MAIN)
    const auto filterChoices = std::initializer_list<const char*>
    {
        "Lowpass", "Highpass", "Bandpass", "Notch",
        "Low Peak + Shelf", "Low + Air Boost", "Big Low + Air", "Warm Shelf Tilt",
        "Body + Air Cut", "Presence + Air", "Bright Tilt", "Dual Peak Boost",
        "Analog LP", "Analog HP", "Analog BP", "Analog Notch"
    };

    return {
        "Z-Filter2",
        "main",
        "ZF21",
        {
            choiceParameter("filterTypeA", 2, 0, filterChoices),
            booleanParameter("filterAEnabled", 1, true),
            choiceParameter("filterTypeB", 2, 2, filterChoices),
            booleanParameter("filterBEnabled", 1, false),
            booleanParameter("morphEnabled", 1, false),
            floatParameter("morph", 1, 0.0f),
            choiceParameter("envMode", 1, 0, { "Peak", "RMS", "Punch", "Trigger" }),
            { "envAmount", 1, ParameterKind::floating, -1.0f, 1.0f, 0.001f, 0.0f, {} },
            floatParameter("envAttack", 1, 0.2f),
            floatParameter("envRelease", 1, 0.35f),
            floatParameter("envSensitivity", 1, 0.55f),
            floatParameter("envShape", 1, 0.5f),
            choiceParameter("lfoTarget", 1, 0, { "Cutoff", "Morph", "Both" }),
            booleanParameter("bypass", 1, false),
            floatParameter("mix", 1, 1.0f),
            floatParameter("frequency", 1, 0.5f),
            floatParameter("output", 1, 1.0f),
            floatParameter("input", 1, 0.5f),
            floatParameter("resonance", 1, 0.5f),
            floatParameter("eqQA", 1, 0.5f),
            floatParameter("eqQB", 1, 0.5f),
            booleanParameter("zOutputStage", 1, false),
            floatParameter("lfoSpeed", 1, 0.25f),
            floatParameter("lfoDepth", 1, 0.0f),
            booleanParameter("lfoSync", 1, false),
            booleanParameter("freqSmooth", 1, false),
            booleanParameter("morphSmooth2", 2, false),
            booleanParameter("morphSmooth3", 2, false)
        }
    };
#elif defined(ZFILTER_TEST_VARIANT_MINI)
    return {
        "Z-FilterMini2",
        "mini",
        "ZF2M",
        {
            choiceParameter("filterType", 1, 0, { "Lowpass", "Highpass", "Bandpass", "Notch" }),
            floatParameter("frequency", 1, 0.5f),
            floatParameter("poles", 1, 0.5f),
            floatParameter("input", 1, 0.5f),
            floatParameter("output", 1, 1.0f),
            floatParameter("mix", 1, 1.0f),
            booleanParameter("bypass", 1, false),
            booleanParameter("freqSmooth", 1, false)
        }
    };
#else
    const auto filterChoices = std::initializer_list<const char*>
    {
        "Lowpass", "Highpass", "Bandpass", "Notch",
        "Peak->LowShelf", "Peak->HighShelf", "LowPeak->LowShelf", "HighPeak->HighShelf",
        "LowPeak->HighShelf", "HighPeak->LowShelf", "LowShelf->HighShelf", "LowPeak->HighPeak"
    };

    return {
        "Z-FilterXL2",
        "xl",
        "ZF2X",
        {
            choiceParameter("filterTypeA", 2, 0, filterChoices),
            booleanParameter("filterAEnabled", 2, true),
            floatParameter("polesA", 2, 0.5f),
            choiceParameter("filterTypeB", 2, 2, filterChoices),
            booleanParameter("filterBEnabled", 2, false),
            floatParameter("polesB", 2, 0.5f),
            booleanParameter("routingMode", 2, false),
            floatParameter("lfoASpeed", 2, 0.25f),
            floatParameter("lfoADepth", 2, 0.0f),
            booleanParameter("lfoASync", 2, false),
            floatParameter("lfoBSpeed", 2, 0.25f),
            floatParameter("lfoBDepth", 2, 0.0f),
            booleanParameter("lfoBSync", 2, false),
            booleanParameter("lfoLink", 2, false),
            booleanParameter("morphEnabled", 2, false),
            floatParameter("morph", 2, 0.0f),
            floatParameter("morphLfoSpeed", 2, 0.25f),
            floatParameter("morphLfoDepth", 2, 0.0f),
            booleanParameter("morphLfoSync", 2, false),
            floatParameter("frequency", 2, 0.5f),
            floatParameter("input", 2, 0.5f),
            floatParameter("output", 2, 1.0f),
            floatParameter("mix", 2, 1.0f),
            booleanParameter("zOutputStage", 2, false),
            booleanParameter("bypass", 2, false),
            booleanParameter("freqSmooth", 2, false),
            booleanParameter("morphSmooth2", 2, false),
            booleanParameter("morphSmooth3", 2, false)
        }
    };
#endif
}

class TestContext
{
public:
    void expect(bool condition, const std::string& message)
    {
        if (condition)
            return;

        ++failures;
        std::cerr << "FAIL: " << message << '\n';
    }

    void expectNear(float actual, float expected, const std::string& message)
    {
        expect(std::abs(actual - expected) <= 1.0e-6f,
               message + " (expected " + std::to_string(expected) + ", got " + std::to_string(actual) + ")");
    }

    int failures = 0;
};

std::string parameterLabel(size_t index, const ExpectedParameter& parameter)
{
    return "parameter[" + std::to_string(index) + "] '" + parameter.id + "'";
}

void testParameterContract(TestContext& context,
                           ProcessorUnderTest& processor,
                           const ExpectedVariant& expected)
{
    context.expect(processor.getName() == expected.name,
                   "plugin name changed (expected '" + std::string(expected.name) + "')");

    const auto& actualParameters = processor.getParameters();
    context.expect(actualParameters.size() == expected.parameters.size(),
                   "parameter count changed (expected " + std::to_string(expected.parameters.size())
                       + ", got " + std::to_string(actualParameters.size()) + ")");

    const auto count = std::min(actualParameters.size(), static_cast<int>(expected.parameters.size()));
    for (int index = 0; index < count; ++index)
    {
        const auto& expectedParameter = expected.parameters[static_cast<size_t>(index)];
        auto* actual = actualParameters[index];
        const auto label = parameterLabel(static_cast<size_t>(index), expectedParameter);

        auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*>(actual);
        context.expect(withId != nullptr, label + " no longer has a stable parameter ID");
        if (withId == nullptr)
            continue;

        context.expect(withId->paramID == expectedParameter.id, label + " ID or ordering changed");
        context.expect(actual->getVersionHint() == expectedParameter.version, label + " version hint changed");

        auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(actual);
        context.expect(ranged != nullptr, label + " is no longer a ranged parameter");
        if (ranged == nullptr)
            continue;

        const auto& range = ranged->getNormalisableRange();
        context.expectNear(range.start, expectedParameter.minimum, label + " minimum changed");
        context.expectNear(range.end, expectedParameter.maximum, label + " maximum changed");
        context.expectNear(range.interval, expectedParameter.interval, label + " interval changed");
        context.expectNear(range.convertFrom0to1(actual->getDefaultValue()),
                           expectedParameter.defaultValue,
                           label + " default changed");

        const auto isBool = dynamic_cast<juce::AudioParameterBool*>(actual) != nullptr;
        const auto isChoice = dynamic_cast<juce::AudioParameterChoice*>(actual) != nullptr;
        const auto isFloat = dynamic_cast<juce::AudioParameterFloat*>(actual) != nullptr;
        context.expect((expectedParameter.kind == ParameterKind::boolean && isBool)
                           || (expectedParameter.kind == ParameterKind::choice && isChoice)
                           || (expectedParameter.kind == ParameterKind::floating && isFloat),
                       label + " type changed");

        if (expectedParameter.kind == ParameterKind::choice)
        {
            const auto actualChoices = actual->getAllValueStrings();
            context.expect(actualChoices.size() == static_cast<int>(expectedParameter.choices.size()),
                           label + " choice count changed");

            const auto choiceCount = std::min(actualChoices.size(), static_cast<int>(expectedParameter.choices.size()));
            for (int choice = 0; choice < choiceCount; ++choice)
            {
                context.expect(actualChoices[choice] == expectedParameter.choices[static_cast<size_t>(choice)],
                               label + " choice " + std::to_string(choice) + " changed");
            }
        }
    }
}

using ParameterSetting = std::pair<const char*, float>;

float alternateValue(const ExpectedParameter& parameter)
{
    switch (parameter.kind)
    {
        case ParameterKind::boolean:
            return parameter.defaultValue > 0.5f ? 0.0f : 1.0f;
        case ParameterKind::choice:
            return std::fmod(parameter.defaultValue + 1.0f, parameter.maximum + 1.0f);
        case ParameterKind::floating:
            return parameter.minimum + ((parameter.maximum - parameter.minimum) * 0.37f);
    }

    return parameter.defaultValue;
}

void testStateRoundTrip(TestContext& context, const ExpectedVariant& expected)
{
    ProcessorUnderTest source;
    std::vector<float> expectedValues;
    expectedValues.reserve(expected.parameters.size());

    for (const auto& parameter : expected.parameters)
    {
        auto* ranged = source.apvts.getParameter(parameter.id);
        context.expect(ranged != nullptr, "state source is missing parameter '" + std::string(parameter.id) + "'");
        if (ranged == nullptr)
        {
            expectedValues.push_back(parameter.defaultValue);
            continue;
        }

        const auto value = alternateValue(parameter);
        expectedValues.push_back(value);
        ranged->setValueNotifyingHost(ranged->convertTo0to1(value));
    }

    juce::MemoryBlock stateData;
    source.getStateInformation(stateData);
    context.expect(stateData.getSize() > 0, "serialized state is empty");

    ProcessorUnderTest restored;
    restored.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize()));

    for (size_t index = 0; index < expected.parameters.size(); ++index)
    {
        const auto& parameter = expected.parameters[index];
        const auto* raw = restored.apvts.getRawParameterValue(parameter.id);
        context.expect(raw != nullptr, "restored state is missing parameter '" + std::string(parameter.id) + "'");
        if (raw != nullptr)
            context.expectNear(raw->load(), expectedValues[index], "state round-trip changed '" + std::string(parameter.id) + "'");
    }

    const auto state = restored.apvts.copyState();
    context.expect(state.getProperty("pluginVersion").toString() == ZFILTER_EXPECTED_VERSION,
                   "serialized pluginVersion changed");
    context.expect(state.getProperty("variantId").toString() == expected.id,
                   "serialized variantId changed");
    context.expect(state.getProperty("variantDisplayName").toString() == expected.name,
                   "serialized variantDisplayName changed");
    context.expect(state.getProperty("variantPluginCode").toString() == expected.pluginCode,
                   "serialized variantPluginCode changed");
}

void testLegacyStateFixture(TestContext& context, const ExpectedVariant& expected)
{
#if defined(ZFILTER_TEST_VARIANT_MAIN)
    const auto fixtureName = "main-v2.0.0.xml";
    const std::vector<ParameterSetting> legacyValues
    {
        { "filterTypeA", 1.0f }, { "filterTypeB", 2.0f }, { "morphEnabled", 1.0f },
        { "morph", 0.42f }, { "lfoTarget", 2.0f }, { "mix", 0.73f },
        { "frequency", 0.61f }, { "output", 0.82f }, { "input", 0.37f },
        { "resonance", 0.68f }, { "zOutputStage", 1.0f }, { "lfoSpeed", 0.29f },
        { "lfoDepth", 0.54f }, { "freqSmooth", 1.0f }, { "morphSmooth3", 1.0f }
    };
#elif defined(ZFILTER_TEST_VARIANT_MINI)
    const auto fixtureName = "mini-v2.0.0.xml";
    const std::vector<ParameterSetting> legacyValues
    {
        { "filterType", 3.0f }, { "frequency", 0.27f }, { "poles", 0.81f },
        { "input", 0.39f }, { "output", 0.76f }, { "mix", 0.64f },
        { "freqSmooth", 1.0f }
    };
#else
    const auto fixtureName = "xl-v2.0.0.xml";
    const std::vector<ParameterSetting> legacyValues
    {
        { "filterTypeA", 3.0f }, { "filterAEnabled", 1.0f }, { "polesA", 0.72f },
        { "filterTypeB", 10.0f }, { "filterBEnabled", 1.0f }, { "polesB", 0.43f },
        { "routingMode", 1.0f }, { "lfoASpeed", 0.28f }, { "lfoADepth", 0.47f },
        { "lfoBSpeed", 0.39f }, { "lfoBDepth", 0.58f }, { "lfoLink", 1.0f },
        { "morphEnabled", 1.0f }, { "morph", 0.46f }, { "morphLfoSpeed", 0.31f },
        { "morphLfoDepth", 0.52f }, { "frequency", 0.57f }, { "input", 0.41f },
        { "output", 0.79f }, { "mix", 0.69f }, { "zOutputStage", 1.0f },
        { "freqSmooth", 1.0f }, { "morphSmooth2", 1.0f }
    };
#endif

    const auto fixture = juce::File(ZFILTER_TEST_FIXTURE_DIR).getChildFile(fixtureName);
    context.expect(fixture.existsAsFile(), "missing legacy state fixture " + fixture.getFullPathName().toStdString());
    auto xml = juce::XmlDocument::parse(fixture);
    context.expect(xml != nullptr, "could not parse legacy state fixture " + fixture.getFullPathName().toStdString());
    if (xml == nullptr)
        return;

    juce::MemoryBlock stateData;
    juce::AudioProcessor::copyXmlToBinary(*xml, stateData);

    ProcessorUnderTest restored;
    restored.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize()));

    for (const auto& setting : legacyValues)
    {
        const auto* raw = restored.apvts.getRawParameterValue(setting.first);
        context.expect(raw != nullptr, "legacy state is missing parameter '" + std::string(setting.first) + "'");
        if (raw != nullptr)
            context.expectNear(raw->load(), setting.second, "legacy state changed '" + std::string(setting.first) + "'");
    }

    const auto loadedState = restored.apvts.copyState();
    context.expect(loadedState.getProperty("pluginVersion").toString() == "2.0.0",
                   "legacy fixture version was not retained on load");
    context.expect(loadedState.getProperty("variantId").toString() == expected.id,
                   "legacy fixture variant changed on load");

    juce::MemoryBlock upgradedStateData;
    restored.getStateInformation(upgradedStateData);
    auto upgradedXml = juce::AudioProcessor::getXmlFromBinary(upgradedStateData.getData(),
                                                               static_cast<int>(upgradedStateData.getSize()));
    context.expect(upgradedXml != nullptr, "could not decode re-saved legacy state");
    if (upgradedXml != nullptr)
        context.expect(upgradedXml->getStringAttribute("pluginVersion") == ZFILTER_EXPECTED_VERSION,
                       "re-saved legacy state did not upgrade pluginVersion metadata");
}

struct RenderScenario
{
    std::string name;
    std::vector<ParameterSetting> settings;
};

void setParameter(ProcessorUnderTest& processor,
                  TestContext& context,
                  const ParameterSetting& setting,
                  const std::string& scenarioName)
{
    auto* parameter = processor.apvts.getParameter(setting.first);
    context.expect(parameter != nullptr,
                   "render scenario '" + scenarioName + "' is missing parameter '" + setting.first + "'");
    if (parameter != nullptr)
        parameter->setValueNotifyingHost(parameter->convertTo0to1(setting.second));
}

void hashFloat(uint64_t& hash, float value)
{
    uint32_t bits = 0;
    static_assert(sizeof(bits) == sizeof(value));
    std::memcpy(&bits, &value, sizeof(bits));

    for (int byte = 0; byte < 4; ++byte)
    {
        hash ^= static_cast<uint8_t>((bits >> (byte * 8)) & 0xffu);
        hash *= 1099511628211ull;
    }
}

std::vector<RenderScenario> renderScenarios()
{
    std::vector<RenderScenario> scenarios;

#if defined(ZFILTER_TEST_VARIANT_MINI)
    for (int type = 0; type < 4; ++type)
    {
        scenarios.push_back({ "classic-" + std::to_string(type),
                              { { "filterType", static_cast<float>(type) },
                                { "frequency", 0.18f + (0.19f * static_cast<float>(type)) },
                                { "poles", 0.28f + (0.15f * static_cast<float>(type)) },
                                { "input", 0.43f },
                                { "output", 0.72f },
                                { "mix", 1.0f },
                                { "freqSmooth", type == 3 ? 1.0f : 0.0f } } });
    }
    scenarios.push_back({ "bypass", { { "bypass", 1.0f }, { "mix", 0.41f } } });
#elif defined(ZFILTER_TEST_VARIANT_MAIN)
    for (int type = 0; type < 16; ++type)
    {
        scenarios.push_back({ "filter-a-" + std::to_string(type),
                              { { "filterTypeA", static_cast<float>(type) },
                                { "filterAEnabled", 1.0f },
                                { "filterBEnabled", 0.0f },
                                { "frequency", 0.16f + (0.047f * static_cast<float>(type)) },
                                { "resonance", 0.31f + (0.021f * static_cast<float>(type)) },
                                { "eqQA", 0.41f },
                                { "input", 0.46f },
                                { "output", 0.74f },
                                { "freqSmooth", type == 15 ? 1.0f : 0.0f } } });
    }

    scenarios.push_back({ "serial-classic",
                          { { "filterTypeA", 0.0f }, { "filterTypeB", 2.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 0.0f }, { "frequency", 0.58f } } });
    scenarios.push_back({ "morph-classic-sm2",
                          { { "filterTypeA", 0.0f }, { "filterTypeB", 3.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.37f },
                            { "morphSmooth2", 1.0f } } });
    scenarios.push_back({ "morph-classic-sm3",
                          { { "filterTypeA", 1.0f }, { "filterTypeB", 2.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.63f },
                            { "morphSmooth3", 1.0f } } });
    scenarios.push_back({ "morph-eq",
                          { { "filterTypeA", 4.0f }, { "filterTypeB", 11.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.52f },
                            { "eqQA", 0.66f }, { "eqQB", 0.29f } } });
    scenarios.push_back({ "morph-analog",
                          { { "filterTypeA", 12.0f }, { "filterTypeB", 15.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.48f } } });
    scenarios.push_back({ "modulation",
                          { { "filterTypeA", 6.0f }, { "filterTypeB", 13.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "lfoDepth", 0.71f },
                            { "lfoSpeed", 0.38f }, { "lfoTarget", 2.0f },
                            { "envMode", 2.0f }, { "envAmount", 0.46f },
                            { "envAttack", 0.14f }, { "envRelease", 0.44f },
                            { "envSensitivity", 0.62f }, { "envShape", 0.73f },
                            { "zOutputStage", 1.0f } } });
    scenarios.push_back({ "bypass", { { "bypass", 1.0f }, { "mix", 0.39f } } });
#else
    for (int type = 0; type < 12; ++type)
    {
        scenarios.push_back({ "filter-a-" + std::to_string(type),
                              { { "filterTypeA", static_cast<float>(type) },
                                { "filterAEnabled", 1.0f },
                                { "filterBEnabled", 0.0f },
                                { "frequency", 0.19f + (0.057f * static_cast<float>(type)) },
                                { "polesA", 0.33f + (0.031f * static_cast<float>(type)) },
                                { "input", 0.45f }, { "output", 0.73f },
                                { "freqSmooth", type == 11 ? 1.0f : 0.0f } } });
    }

    scenarios.push_back({ "serial",
                          { { "filterTypeA", 0.0f }, { "filterTypeB", 2.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "routingMode", 0.0f }, { "morphEnabled", 0.0f } } });
    scenarios.push_back({ "parallel",
                          { { "filterTypeA", 1.0f }, { "filterTypeB", 3.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "routingMode", 1.0f }, { "morphEnabled", 0.0f } } });
    scenarios.push_back({ "morph-classic-sm2",
                          { { "filterTypeA", 0.0f }, { "filterTypeB", 2.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.41f },
                            { "morphSmooth2", 1.0f } } });
    scenarios.push_back({ "morph-classic-sm3",
                          { { "filterTypeA", 1.0f }, { "filterTypeB", 3.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.59f },
                            { "morphSmooth3", 1.0f } } });
    scenarios.push_back({ "morph-eq",
                          { { "filterTypeA", 4.0f }, { "filterTypeB", 11.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "morphEnabled", 1.0f }, { "morph", 0.51f } } });
    scenarios.push_back({ "modulation",
                          { { "filterTypeA", 5.0f }, { "filterTypeB", 9.0f },
                            { "filterAEnabled", 1.0f }, { "filterBEnabled", 1.0f },
                            { "routingMode", 1.0f }, { "lfoADepth", 0.67f },
                            { "lfoASpeed", 0.31f }, { "lfoBDepth", 0.54f },
                            { "lfoBSpeed", 0.43f }, { "lfoLink", 1.0f },
                            { "morphEnabled", 1.0f }, { "morphLfoDepth", 0.72f },
                            { "morphLfoSpeed", 0.36f }, { "zOutputStage", 1.0f } } });
    scenarios.push_back({ "bypass", { { "bypass", 1.0f }, { "mix", 0.43f } } });
#endif

    return scenarios;
}

std::vector<uint64_t> expectedRenderFingerprints()
{
#if defined(ZFILTER_TEST_VARIANT_MAIN)
    return {
        1652667387245070140ull,  // Windows desktop MSVC build
        13138164643114440152ull  // GitHub-hosted Windows MSVC build
    };
#elif defined(ZFILTER_TEST_VARIANT_MINI)
    return { 13568010103254701505ull };
#else
    return {
        13740552512693258831ull,  // Windows desktop MSVC build
        16005259293517235596ull   // GitHub-hosted Windows MSVC build
    };
#endif
}

void testDspRegression(TestContext& context, const ExpectedVariant& expected)
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 64;
    constexpr int sampleCount = 2048;
    constexpr double pi = 3.1415926535897932384626433832795;

    uint64_t fingerprint = 1469598103934665603ull;
    double totalEnergy = 0.0;

    for (const auto& scenario : renderScenarios())
    {
        ProcessorUnderTest processor;
        for (const auto& setting : scenario.settings)
            setParameter(processor, context, setting, scenario.name);

        std::srand(0x5a17);
        processor.setRateAndBufferSizeDetails(sampleRate, blockSize);
        processor.prepareToPlay(sampleRate, blockSize);

        int position = 0;
        bool reportedNonFinite = false;
        while (position < sampleCount)
        {
            const auto samplesThisBlock = std::min(blockSize, sampleCount - position);
            juce::AudioBuffer<float> buffer(2, samplesThisBlock);

            for (int sample = 0; sample < samplesThisBlock; ++sample)
            {
                const auto absoluteSample = position + sample;
                const auto impulse = absoluteSample == 0 ? 0.65 : 0.0;
                const auto left = impulse
                    + (0.19 * std::sin(2.0 * pi * 173.0 * absoluteSample / sampleRate))
                    + (0.07 * std::sin(2.0 * pi * 2237.0 * absoluteSample / sampleRate));
                const auto right = (-impulse * 0.7)
                    + (0.17 * std::sin(2.0 * pi * 251.0 * absoluteSample / sampleRate))
                    - (0.05 * std::sin(2.0 * pi * 3911.0 * absoluteSample / sampleRate));
                buffer.setSample(0, sample, static_cast<float>(left));
                buffer.setSample(1, sample, static_cast<float>(right));
            }

            juce::MidiBuffer midi;
            processor.processBlock(buffer, midi);

            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            {
                for (int sample = 0; sample < samplesThisBlock; ++sample)
                {
                    const auto value = buffer.getSample(channel, sample);
                    if (!std::isfinite(value) && !reportedNonFinite)
                    {
                        context.expect(false, "non-finite DSP output in scenario '" + scenario.name + "'");
                        reportedNonFinite = true;
                    }
                    hashFloat(fingerprint, value);
                    totalEnergy += static_cast<double>(value) * static_cast<double>(value);
                }
            }

            position += samplesThisBlock;
        }
    }

    context.expect(totalEnergy > 1.0e-9, "DSP regression render produced silence");

    const auto expectedFingerprints = expectedRenderFingerprints();
    std::cout << "DSP fingerprint for " << expected.name << ": " << fingerprint << '\n';
    context.expect(std::find(expectedFingerprints.begin(), expectedFingerprints.end(), fingerprint)
                       != expectedFingerprints.end(),
                   "DSP render fingerprint is not a recognized Windows baseline");
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    TestContext context;
    const auto expected = expectedVariant();

    ProcessorUnderTest processor;
    testParameterContract(context, processor, expected);
    testStateRoundTrip(context, expected);
    testLegacyStateFixture(context, expected);
    testDspRegression(context, expected);

    if (context.failures != 0)
    {
        std::cerr << context.failures << " contract test(s) failed for " << expected.name << '\n';
        return 1;
    }

    std::cout << "Parameter and state contract verified for " << expected.name << '\n';
    return 0;
}
