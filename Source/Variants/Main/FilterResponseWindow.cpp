#include "FilterResponseWindow.h"

#include "PluginProcessor.h"
#include "EQMorph/ZFilter_EQMorphRuntime.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>
#include <tuple>
#include <vector>

namespace
{
constexpr double minimumFrequency = 20.0;
constexpr double minimumDb = -60.0;
constexpr double maximumDb = 24.0;

const juce::Colour filterAColour { 0xffff795f };
const juce::Colour filterBColour { 0xff54a8ff };
const juce::Colour resultColour  { 0xffd8ff72 };

struct ResponseSnapshot
{
    ZFilterProcessor::FilterType typeA = ZFilterProcessor::Lowpass;
    ZFilterProcessor::FilterType typeB = ZFilterProcessor::Bandpass;
    bool enabledA = true;
    bool enabledB = false;
    bool morphEnabled = false;
    bool smooth2 = false;
    bool smooth3 = false;
    double morph = 0.0;
    double cutoff = 0.5;
    double poles = 0.5;
    double qA = 0.5;
    double qB = 0.5;
    double sampleRate = 44100.0;

    bool operator==(const ResponseSnapshot& other) const noexcept
    {
        return std::tie(typeA, typeB, enabledA, enabledB, morphEnabled,
                        smooth2, smooth3, morph, cutoff, poles, qA, qB, sampleRate)
            == std::tie(other.typeA, other.typeB, other.enabledA, other.enabledB,
                        other.morphEnabled, other.smooth2, other.smooth3,
                        other.morph, other.cutoff, other.poles, other.qA,
                        other.qB, other.sampleRate);
    }
};

struct BiquadCoefficients
{
    double b0 = 1.0;
    double b1 = 0.0;
    double b2 = 0.0;
    double a1 = 0.0;
    double a2 = 0.0;
};

struct FilterModel
{
    ZFilterProcessor::FilterType type = ZFilterProcessor::Lowpass;
    BiquadCoefficients coefficients;
    double normalizedFrequency = 0.0;
    double resonance = 1.0;
    double cutoffHz = 1000.0;
    double wet = 0.25;
    double trim = 1.0;
    double clipFactor = 1.0;
    bool usesClipFactor = false;
    bool isEq = false;
    bool isAnalog = false;
};

double qScaleFromNormalized(double normalized) noexcept
{
    return std::pow(64.0, juce::jlimit(0.0, 1.0, normalized) - 0.5);
}

double maximumFrequencyForSampleRate(double sampleRate) noexcept
{
    return juce::jmax(minimumFrequency * 2.0, juce::jmin(20000.0, sampleRate * 0.45));
}

BiquadCoefficients makeBiquad(ZFilterProcessor::FilterType type,
                              double normalizedFrequency,
                              double resonance)
{
    const auto frequency = juce::jlimit(1.0e-6, 0.45, normalizedFrequency);
    const auto reso = juce::jmax(1.0e-6, resonance);
    const auto k = std::tan(juce::MathConstants<double>::pi * frequency);
    const auto norm = 1.0 / (1.0 + (k / reso) + (k * k));

    BiquadCoefficients result;
    result.a1 = 2.0 * ((k * k) - 1.0) * norm;
    result.a2 = (1.0 - (k / reso) + (k * k)) * norm;

    switch (type)
    {
        case ZFilterProcessor::Lowpass:
        case ZFilterProcessor::AnalogLowpass:
            result.b0 = k * k * norm;
            result.b1 = 2.0 * result.b0;
            result.b2 = result.b0;
            break;

        case ZFilterProcessor::Highpass:
        case ZFilterProcessor::AnalogHighpass:
            result.b0 = norm;
            result.b1 = -2.0 * result.b0;
            result.b2 = result.b0;
            break;

        case ZFilterProcessor::Bandpass:
        case ZFilterProcessor::AnalogBandpass:
            result.b0 = (k / reso) * norm;
            result.b1 = 0.0;
            result.b2 = -result.b0;
            break;

        case ZFilterProcessor::Notch:
        case ZFilterProcessor::AnalogNotch:
            result.b0 = (1.0 + (k * k)) * norm;
            result.b1 = result.a1;
            result.b2 = result.b0;
            break;

        default:
            break;
    }

    return result;
}

double classicNormalizedFrequency(ZFilterProcessor::FilterType type,
                                  double cutoff,
                                  double sampleRate) noexcept
{
    switch (type)
    {
        case ZFilterProcessor::Lowpass:
            return ((std::pow(cutoff, 3.0) * 18930.0) / sampleRate) + 0.00162;
        case ZFilterProcessor::Highpass:
            return ((std::pow(cutoff, 4.0) * 9500.0) / sampleRate) + 0.00076;
        case ZFilterProcessor::Bandpass:
            return ((std::pow(cutoff, 4.0) * 14300.0) / sampleRate) + 0.00079;
        case ZFilterProcessor::Notch:
            return ((std::pow(cutoff, 3.0) * 4700.0) / sampleRate) + 0.0009963;
        default:
            break;
    }

    return zEqCutoffNormToHz(cutoff) / sampleRate;
}

double classicResonance(ZFilterProcessor::FilterType type) noexcept
{
    switch (type)
    {
        case ZFilterProcessor::Lowpass:  return 0.7071;
        case ZFilterProcessor::Highpass: return 1.0;
        case ZFilterProcessor::Bandpass: return 0.314;
        case ZFilterProcessor::Notch:    return 0.618;
        default:                         return 1.0;
    }
}

FilterModel buildFilterModel(ZFilterProcessor::FilterType type,
                             double cutoff,
                             double poles,
                             double q,
                             double sampleRate)
{
    FilterModel model;
    model.type = type;
    model.wet = std::pow(juce::jlimit(0.0, 1.0, poles), 2.0);
    model.isEq = ZFilterProcessor::isEqMorphType(type);
    model.isAnalog = ZFilterProcessor::isAnalogType(type);

    if (model.isEq)
    {
        const auto runtime = buildZEqMorphRuntime(
            ZFilterProcessor::getEqMorphPreset(type),
            cutoff,
            sampleRate,
            std::numeric_limits<double>::quiet_NaN(),
            qScaleFromNormalized(q));

        model.coefficients = {
            runtime.coeffs.b0,
            runtime.coeffs.b1,
            runtime.coeffs.b2,
            runtime.coeffs.a1,
            runtime.coeffs.a2
        };
        model.normalizedFrequency = runtime.normalizedFreq;
        model.cutoffHz = runtime.normalizedFreq * sampleRate;
        model.resonance = 1.0;
        model.wet = 0.25;
        model.trim = runtime.trimLinear;
        return model;
    }

    if (model.isAnalog)
    {
        model.cutoffHz = zfilter::analog::cutoffNormToHz(cutoff, sampleRate);
        model.normalizedFrequency = model.cutoffHz / sampleRate;
        model.resonance = qScaleFromNormalized(q);
        model.coefficients = makeBiquad(type, model.normalizedFrequency, model.resonance);
        return model;
    }

    model.normalizedFrequency = classicNormalizedFrequency(type, cutoff, sampleRate);
    model.cutoffHz = model.normalizedFrequency * sampleRate;
    model.resonance = classicResonance(type);
    model.coefficients = makeBiquad(type, model.normalizedFrequency, model.resonance);

    switch (type)
    {
        case ZFilterProcessor::Lowpass:
            model.clipFactor = 1.212 - ((1.0 - cutoff) * 0.496);
            model.usesClipFactor = true;
            break;
        case ZFilterProcessor::Bandpass:
            model.clipFactor = 1.0 - ((1.0 - cutoff) * 0.304);
            model.usesClipFactor = true;
            break;
        case ZFilterProcessor::Notch:
            model.clipFactor = 0.91 - ((1.0 - cutoff) * 0.15);
            model.usesClipFactor = true;
            break;
        default:
            break;
    }

    return model;
}

std::complex<double> singleStageResponse(const BiquadCoefficients& coefficients,
                                         double frequency,
                                         double sampleRate)
{
    const auto omega = 2.0 * juce::MathConstants<double>::pi * frequency / sampleRate;
    const auto z1 = std::polar(1.0, -omega);
    const auto z2 = z1 * z1;
    const auto numerator = coefficients.b0 + (coefficients.b1 * z1) + (coefficients.b2 * z2);
    const auto denominator = 1.0 + (coefficients.a1 * z1) + (coefficients.a2 * z2);

    if (std::abs(denominator) < 1.0e-12)
        return {};

    return numerator / denominator;
}

std::complex<double> cascadedResponse(const BiquadCoefficients& coefficients,
                                      double frequency,
                                      double sampleRate,
                                      double wet,
                                      double clipFactor,
                                      bool usesClipFactor,
                                      double outerWetOverride = -1.0)
{
    const auto h = singleStageResponse(coefficients, frequency, sampleRate);
    const auto cf = usesClipFactor ? juce::jmax(1.0e-6, clipFactor) : 1.0;
    const auto depth = juce::jlimit(0.0, 1.0, wet) * 4.0;

    auto output = h / cf;
    if (depth >= 1.0)
    {
        const auto stageWet = juce::jmin(1.0, depth - 1.0);
        const auto stage = (output * h) / cf;
        output = (stage * stageWet) + (output * (1.0 - stageWet));
    }
    if (depth >= 2.0)
    {
        const auto stageWet = juce::jmin(1.0, depth - 2.0);
        const auto stage = (output * h) / cf;
        output = (stage * stageWet) + (output * (1.0 - stageWet));
    }
    if (depth >= 3.0)
    {
        const auto stageWet = juce::jmin(1.0, depth - 3.0);
        const auto stage = (output * h) / cf;
        output = (stage * stageWet) + (output * (1.0 - stageWet));
    }

    output /= cf;
    const auto outerWet = outerWetOverride >= 0.0
        ? juce::jlimit(0.0, 1.0, outerWetOverride)
        : juce::jmin(1.0, depth);
    return (output * outerWet) + std::complex<double>(1.0 - outerWet, 0.0);
}

std::complex<double> filterPathResponse(const FilterModel& model,
                                        double frequency,
                                        double sampleRate)
{
    if (model.isEq)
        return singleStageResponse(model.coefficients, frequency, sampleRate) * model.trim;

    return cascadedResponse(model.coefficients, frequency, sampleRate,
                            model.wet, model.clipFactor, model.usesClipFactor);
}

BiquadCoefficients linearBlend(const BiquadCoefficients& a,
                               const BiquadCoefficients& b,
                               double morph) noexcept
{
    const auto inverse = 1.0 - morph;
    return {
        (a.b0 * inverse) + (b.b0 * morph),
        (a.b1 * inverse) + (b.b1 * morph),
        (a.b2 * inverse) + (b.b2 * morph),
        (a.a1 * inverse) + (b.a1 * morph),
        (a.a2 * inverse) + (b.a2 * morph)
    };
}

BiquadCoefficients smooth2Blend(const FilterModel& a,
                                const FilterModel& b,
                                double morph)
{
    const auto inverse = 1.0 - morph;
    const auto frequency = (a.normalizedFrequency * inverse) + (b.normalizedFrequency * morph);
    const auto resonance = (a.resonance * inverse) + (b.resonance * morph);
    const auto k = std::tan(juce::MathConstants<double>::pi * frequency);
    const auto norm = 1.0 / (1.0 + (k / resonance) + (k * k));
    const auto denominator1 = 2.0 * ((k * k) - 1.0) * norm;
    const auto denominator2 = (1.0 - (k / resonance) + (k * k)) * norm;

    auto numeratorForType = [k, norm, resonance, denominator1](ZFilterProcessor::FilterType type)
    {
        BiquadCoefficients result;
        result.a1 = denominator1;

        switch (type)
        {
            case ZFilterProcessor::Lowpass:
                result.b0 = k * k * norm;
                result.b1 = 2.0 * result.b0;
                result.b2 = result.b0;
                break;
            case ZFilterProcessor::Highpass:
                result.b0 = norm;
                result.b1 = -2.0 * result.b0;
                result.b2 = result.b0;
                break;
            case ZFilterProcessor::Bandpass:
                result.b0 = (k / resonance) * norm;
                result.b2 = -result.b0;
                break;
            case ZFilterProcessor::Notch:
                result.b0 = (1.0 + (k * k)) * norm;
                result.b1 = denominator1;
                result.b2 = result.b0;
                break;
            default:
                break;
        }

        return result;
    };

    const auto numeratorA = numeratorForType(a.type);
    const auto numeratorB = numeratorForType(b.type);
    auto result = linearBlend(numeratorA, numeratorB, morph);
    result.a1 = denominator1;
    result.a2 = denominator2;
    return result;
}

BiquadCoefficients smooth3Blend(const BiquadCoefficients& a,
                                const BiquadCoefficients& b,
                                double morph)
{
    constexpr double epsilon = 1.0e-20;
    const auto inverse = 1.0 - morph;
    auto result = linearBlend(a, b, morph);

    const auto logA1 = std::log2(juce::jmax(a.a1 + 2.0, epsilon));
    const auto logA2 = std::log2(juce::jmax(1.0 - a.a2, epsilon));
    const auto logB1 = std::log2(juce::jmax(b.a1 + 2.0, epsilon));
    const auto logB2 = std::log2(juce::jmax(1.0 - b.a2, epsilon));

    result.a1 = std::exp2((logA1 * inverse) + (logB1 * morph)) - 2.0;
    result.a2 = 1.0 - std::exp2((logA2 * inverse) + (logB2 * morph));
    return result;
}

std::complex<double> resultResponse(const ResponseSnapshot& snapshot,
                                    const FilterModel& modelA,
                                    const FilterModel& modelB,
                                    double frequency)
{
    const auto responseA = filterPathResponse(modelA, frequency, snapshot.sampleRate);
    const auto responseB = filterPathResponse(modelB, frequency, snapshot.sampleRate);

    if (!snapshot.enabledA && !snapshot.enabledB)
        return { 1.0, 0.0 };
    if (snapshot.enabledA && !snapshot.enabledB)
        return responseA;
    if (!snapshot.enabledA && snapshot.enabledB)
        return responseB;

    const bool morphActive = snapshot.morphEnabled;
    if (!morphActive)
        return responseA * responseB;

    const auto morph = juce::jlimit(0.0, 1.0, snapshot.morph);
    const bool outputCrossfade = (modelA.isEq && modelB.isEq) || modelA.isAnalog || modelB.isAnalog;
    if (outputCrossfade)
    {
        const auto gainA = std::cos(morph * juce::MathConstants<double>::halfPi);
        const auto gainB = std::sin(morph * juce::MathConstants<double>::halfPi);
        return (responseA * gainA) + (responseB * gainB);
    }

    if (morph <= 0.0)
        return responseA;

    BiquadCoefficients blended;
    const bool eqInBlend = modelA.isEq || modelB.isEq;
    if (snapshot.smooth2 && !eqInBlend)
        blended = smooth2Blend(modelA, modelB, morph);
    else if (snapshot.smooth3 && !eqInBlend)
        blended = smooth3Blend(modelA.coefficients, modelB.coefficients, morph);
    else
        blended = linearBlend(modelA.coefficients, modelB.coefficients, morph);

    const auto inverse = 1.0 - morph;
    const auto blendedWet = (modelA.wet * inverse) + (modelB.wet * morph);
    const auto blendedClip = (modelA.clipFactor * inverse) + (modelB.clipFactor * morph);
    const auto usesClip = modelA.usesClipFactor || modelB.usesClipFactor;
    const auto blendedTrim = (modelA.trim * inverse) + (modelB.trim * morph);
    const auto aOuterWet = juce::jmin(1.0, modelA.wet * 4.0);

    return cascadedResponse(blended, frequency, snapshot.sampleRate,
                            blendedWet, blendedClip, usesClip, aOuterWet) * blendedTrim;
}

double magnitudeToDb(const std::complex<double>& response) noexcept
{
    const auto magnitude = juce::jmax(1.0e-9, std::abs(response));
    return juce::jlimit(minimumDb, maximumDb, 20.0 * std::log10(magnitude));
}

juce::String frequencyLabel(double frequency)
{
    if (frequency >= 1000.0)
        return juce::String(frequency / 1000.0, frequency < 10000.0 ? 1 : 0) + "k";

    return juce::String(juce::roundToInt(frequency));
}

class FilterResponseGraph final : public juce::Component,
                                  private juce::Timer
{
public:
    explicit FilterResponseGraph(ZFilterProcessor& processor)
        : processorRef(processor)
    {
        setOpaque(true);
        snapshot = readSnapshot();
        rebuildCurves();
        startTimerHz(30);
    }

    ~FilterResponseGraph() override
    {
        stopTimer();
    }

    void resized() override
    {
        rebuildCurves();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff101419));

        auto header = getLocalBounds().reduced(20, 12).removeFromTop(58);
        g.setColour(juce::Colour(0xfff1f1f1));
        g.setFont(juce::Font(18.0f, juce::Font::bold));
        g.drawText(juce::String(JucePlugin_Name).toUpperCase() + " RESPONSE",
                   header.removeFromTop(24), juce::Justification::centredLeft);

        g.setFont(juce::Font(12.0f, juce::Font::bold));
        auto legend = header.removeFromTop(24);
        const auto legendWidth = juce::jmax(120, legend.getWidth() / 3);
        auto aArea = legend.removeFromLeft(legendWidth);
        auto bArea = legend.removeFromLeft(legendWidth);
        g.setColour(filterAColour);
        g.drawText("A  " + sideName(snapshot.enabledA, snapshot.typeA), aArea, juce::Justification::centredLeft);
        g.setColour(filterBColour);
        g.drawText("B  " + sideName(snapshot.enabledB, snapshot.typeB), bArea, juce::Justification::centredLeft);
        g.setColour(resultColour);
        g.drawText(modeName(), legend, juce::Justification::centredRight);

        const auto plot = plotBounds();
        g.setColour(juce::Colour(0xff0b0e12));
        g.fillRoundedRectangle(plot.toFloat(), 6.0f);

        drawGrid(g, plot);
        drawCutoffMarker(g, plot, modelA.cutoffHz, filterAColour, snapshot.enabledA);
        drawCutoffMarker(g, plot, modelB.cutoffHz, filterBColour, snapshot.enabledB);

        if (snapshot.enabledA)
            drawCurve(g, plot, curveA, filterAColour.withAlpha(0.58f), 1.3f);
        if (snapshot.enabledB)
            drawCurve(g, plot, curveB, filterBColour.withAlpha(0.58f), 1.3f);
        drawCurve(g, plot, resultCurve, resultColour, 2.4f);

        g.setColour(juce::Colour(0xff89939d));
        g.setFont(juce::Font(10.0f));
        g.drawText("Core small-signal response: cutoff, Q/resonance, poles, serial routing and DSP morph law. "
                   "Drive, auto level, output flavour, LFO and envelope are excluded.",
                   20, getHeight() - 25, getWidth() - 40, 16, juce::Justification::centredLeft);
    }

private:
    ResponseSnapshot readSnapshot() const
    {
        auto read = [this](const char* parameterId)
        {
            return static_cast<double>(*processorRef.apvts.getRawParameterValue(parameterId));
        };

        ResponseSnapshot result;
        result.typeA = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
            0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
            static_cast<int>(read("filterTypeA"))));
        result.typeB = static_cast<ZFilterProcessor::FilterType>(juce::jlimit(
            0, static_cast<int>(ZFilterProcessor::FilterTypeCount) - 1,
            static_cast<int>(read("filterTypeB"))));
        result.enabledA = read("filterAEnabled") > 0.5;
        result.enabledB = read("filterBEnabled") > 0.5;
        result.morphEnabled = read("morphEnabled") > 0.5 && result.enabledA && result.enabledB;
        result.smooth2 = read("morphSmooth2") > 0.5;
        result.smooth3 = read("morphSmooth3") > 0.5;
        result.morph = read("morph");
        result.cutoff = read("frequency");
        result.poles = read("resonance");
        result.qA = read("eqQA");
        result.qB = read("eqQB");
        result.sampleRate = processorRef.getSampleRate() > 1000.0 ? processorRef.getSampleRate() : 44100.0;
        return result;
    }

    void timerCallback() override
    {
        if (!isShowing())
            return;

        const auto current = readSnapshot();
        if (!(current == snapshot))
        {
            snapshot = current;
            rebuildCurves();
            repaint();
        }
    }

    void rebuildCurves()
    {
        snapshot = readSnapshot();
        modelA = buildFilterModel(snapshot.typeA, snapshot.cutoff, snapshot.poles,
                                  snapshot.qA, snapshot.sampleRate);
        modelB = buildFilterModel(snapshot.typeB, snapshot.cutoff, snapshot.poles,
                                  snapshot.qB, snapshot.sampleRate);

        const auto pointCount = juce::jmax(320, plotBounds().getWidth());
        const auto maximumFrequency = maximumFrequencyForSampleRate(snapshot.sampleRate);
        const auto ratio = maximumFrequency / minimumFrequency;

        curveA.clear();
        curveB.clear();
        resultCurve.clear();
        curveA.reserve(static_cast<size_t>(pointCount));
        curveB.reserve(static_cast<size_t>(pointCount));
        resultCurve.reserve(static_cast<size_t>(pointCount));

        for (int i = 0; i < pointCount; ++i)
        {
            const auto normalized = pointCount > 1 ? static_cast<double>(i) / (pointCount - 1) : 0.0;
            const auto frequency = minimumFrequency * std::pow(ratio, normalized);
            curveA.push_back(static_cast<float>(magnitudeToDb(
                filterPathResponse(modelA, frequency, snapshot.sampleRate))));
            curveB.push_back(static_cast<float>(magnitudeToDb(
                filterPathResponse(modelB, frequency, snapshot.sampleRate))));
            resultCurve.push_back(static_cast<float>(magnitudeToDb(
                resultResponse(snapshot, modelA, modelB, frequency))));
        }
    }

    juce::Rectangle<int> plotBounds() const
    {
        auto area = getLocalBounds().reduced(18, 10);
        area.removeFromTop(70);
        area.removeFromBottom(30);
        area.removeFromLeft(42);
        area.removeFromRight(8);
        return area;
    }

    float xForFrequency(double frequency, juce::Rectangle<int> plot) const
    {
        const auto maximumFrequency = maximumFrequencyForSampleRate(snapshot.sampleRate);
        const auto normalized = std::log(frequency / minimumFrequency)
            / std::log(maximumFrequency / minimumFrequency);
        return plot.getX() + static_cast<float>(juce::jlimit(0.0, 1.0, normalized)) * plot.getWidth();
    }

    static float yForDb(double db, juce::Rectangle<int> plot)
    {
        const auto normalized = (maximumDb - juce::jlimit(minimumDb, maximumDb, db))
            / (maximumDb - minimumDb);
        return plot.getY() + static_cast<float>(normalized) * plot.getHeight();
    }

    void drawGrid(juce::Graphics& g, juce::Rectangle<int> plot) const
    {
        static constexpr double dbLines[] { 24.0, 12.0, 6.0, 0.0, -6.0, -12.0, -24.0, -36.0, -48.0, -60.0 };
        for (const auto db : dbLines)
        {
            const auto y = yForDb(db, plot);
            g.setColour(db == 0.0 ? juce::Colour(0x55ffffff) : juce::Colour(0x20ffffff));
            g.drawHorizontalLine(juce::roundToInt(y), static_cast<float>(plot.getX()), static_cast<float>(plot.getRight()));
            g.setColour(juce::Colour(0xff77818b));
            g.setFont(juce::Font(9.0f));
            g.drawText(juce::String(juce::roundToInt(db)) + " dB", 2,
                       juce::roundToInt(y) - 7, plot.getX() - 7, 14, juce::Justification::centredRight);
        }

        static constexpr double frequencies[] { 20.0, 50.0, 100.0, 200.0, 500.0,
                                                 1000.0, 2000.0, 5000.0, 10000.0, 20000.0 };
        const auto maximumFrequency = maximumFrequencyForSampleRate(snapshot.sampleRate);
        for (const auto frequency : frequencies)
        {
            if (frequency > maximumFrequency * 1.001)
                continue;

            const auto x = xForFrequency(frequency, plot);
            g.setColour(juce::Colour(0x20ffffff));
            g.drawVerticalLine(juce::roundToInt(x), static_cast<float>(plot.getY()), static_cast<float>(plot.getBottom()));
            g.setColour(juce::Colour(0xff77818b));
            g.drawText(frequencyLabel(frequency), juce::roundToInt(x) - 20,
                       plot.getBottom() + 3, 40, 14, juce::Justification::centred);
        }

        g.setColour(juce::Colour(0x60ffffff));
        g.drawRoundedRectangle(plot.toFloat().reduced(0.5f), 6.0f, 1.0f);
    }

    void drawCutoffMarker(juce::Graphics& g,
                          juce::Rectangle<int> plot,
                          double cutoffHz,
                          juce::Colour colour,
                          bool enabled) const
    {
        if (!enabled)
            return;

        const auto maximumFrequency = maximumFrequencyForSampleRate(snapshot.sampleRate);
        const auto x = xForFrequency(juce::jlimit(minimumFrequency, maximumFrequency, cutoffHz), plot);
        g.setColour(colour.withAlpha(0.24f));
        g.drawVerticalLine(juce::roundToInt(x), static_cast<float>(plot.getY()), static_cast<float>(plot.getBottom()));
    }

    static void drawCurve(juce::Graphics& g,
                          juce::Rectangle<int> plot,
                          const std::vector<float>& values,
                          juce::Colour colour,
                          float thickness)
    {
        if (values.empty())
            return;

        juce::Path path;
        for (size_t i = 0; i < values.size(); ++i)
        {
            const auto normalized = values.size() > 1
                ? static_cast<float>(i) / static_cast<float>(values.size() - 1)
                : 0.0f;
            const auto x = plot.getX() + normalized * plot.getWidth();
            const auto y = yForDb(values[i], plot);
            if (i == 0)
                path.startNewSubPath(x, y);
            else
                path.lineTo(x, y);
        }

        g.setColour(colour);
        g.strokePath(path, juce::PathStrokeType(thickness, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    static juce::String sideName(bool enabled, ZFilterProcessor::FilterType type)
    {
        return enabled ? ZFilterProcessor::getFilterTypeDisplayName(type) : juce::String("OFF");
    }

    juce::String modeName() const
    {
        if (!snapshot.enabledA && !snapshot.enabledB)
            return "RESULT  NO FILTER";
        if (snapshot.enabledA && !snapshot.enabledB)
            return "RESULT  A ONLY";
        if (!snapshot.enabledA && snapshot.enabledB)
            return "RESULT  B ONLY";
        if (!snapshot.morphEnabled)
            return "RESULT  SERIAL A > B";

        const auto morphText = juce::String(snapshot.morph * 100.0, 0) + "%";
        const bool outputCrossfade = (modelA.isEq && modelB.isEq) || modelA.isAnalog || modelB.isAnalog;
        if (outputCrossfade)
            return "RESULT  MORPH " + morphText + "  XFADE";
        if (snapshot.smooth2 && !modelA.isEq && !modelB.isEq)
            return "RESULT  MORPH " + morphText + "  SM2";
        if (snapshot.smooth3 && !modelA.isEq && !modelB.isEq)
            return "RESULT  MORPH " + morphText + "  SM3";
        return "RESULT  MORPH " + morphText + "  COEFF";
    }

    ZFilterProcessor& processorRef;
    ResponseSnapshot snapshot;
    FilterModel modelA;
    FilterModel modelB;
    std::vector<float> curveA;
    std::vector<float> curveB;
    std::vector<float> resultCurve;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterResponseGraph)
};
}

std::unique_ptr<juce::Component> createFilterResponseComponent(ZFilterProcessor& processor)
{
    return std::make_unique<FilterResponseGraph>(processor);
}

FilterResponseWindow::FilterResponseWindow(ZFilterProcessor& processor)
    : juce::DocumentWindow("Z-Filter2 Filter Response",
                           juce::Colour(0xff101419),
                           juce::DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(true);
    setResizable(true, true);
    setResizeLimits(640, 360, 1400, 900);
    auto graph = createFilterResponseComponent(processor);
    setContentOwned(graph.release(), true);
    centreWithSize(900, 520);
    setAlwaysOnTop(true);
}

FilterResponseWindow::~FilterResponseWindow() = default;

void FilterResponseWindow::closeButtonPressed()
{
    setVisible(false);
}
