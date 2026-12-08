#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <complex>
#include <vector>

namespace
{
    constexpr float minFrequency = 20.0f;
    constexpr float maxFrequency = 20000.0f;
    constexpr float minGainDb    = -24.0f;
    constexpr float maxGainDb    = 24.0f;
    constexpr float minQ         = 0.1f;
    constexpr float maxQ         = 10.0f;

    constexpr std::array<float, EightBandEQAudioProcessor::numBands> defaultFrequencies
    {
        20.0f, 100.0f, 300.0f, 1000.0f, 3000.0f, 8000.0f, 12000.0f, 20000.0f
    };

    constexpr std::array<float, EightBandEQAudioProcessor::numBands> defaultQs
    {
        0.707f, 0.707f, 1.0f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f
    };

    constexpr double parameterSmoothingSeconds = 0.05;
    constexpr int coefficientUpdateInterval = 16;
}

EightBandEQAudioProcessor::BandType EightBandEQAudioProcessor::getBandType (int bandIndex) noexcept
{
    switch (bandIndex)
    {
        case 0:  return BandType::highPass;
        case 1:  return BandType::lowShelf;
        case 6:  return BandType::highShelf;
        case 7:  return BandType::lowPass;
        default: return BandType::peak;
    }
}

juce::String EightBandEQAudioProcessor::getBandName (int bandIndex)
{
    switch (getBandType (bandIndex))
    {
        case BandType::highPass:  return "High-pass";
        case BandType::lowShelf:  return "Low shelf";
        case BandType::peak:      return "Peak";
        case BandType::highShelf: return "High shelf";
        case BandType::lowPass:   return "Low-pass";
    }

    jassertfalse;
    return {};
}

EightBandEQAudioProcessor::BiquadCoefficients
EightBandEQAudioProcessor::makeCoefficients (BandType type,
                                             double sampleRate,
                                             float frequency,
                                             float gainDb,
                                             float q)
{
    BiquadCoefficients result;

const double fs = sampleRate > 0.0 ? sampleRate : 44100.0;
    const double f  = juce::jlimit (10.0, fs * 0.49, (double) frequency);
    const double qq = juce::jmax (0.05, (double) q);
    const double A  = std::pow (10.0, (double) gainDb / 40.0);

    const double w0     = 2.0 * juce::MathConstants<double>::pi * f / fs;
    const double cosw   = std::cos (w0);
    const double sinw   = std::sin (w0);
    const double alpha  = sinw / (2.0 * qq);

    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a0 = 1.0, a1 = 0.0, a2 = 0.0;

    switch (type)
    {
        case BandType::highPass:
        {
            b0 = (1.0 + cosw) * 0.5;
            b1 = -(1.0 + cosw);
            b2 = b0;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosw;
            a2 = 1.0 - alpha;
            break;
        }

        case BandType::lowShelf:
        {
            const double sqrtA = std::sqrt (A);

            b0 = A * ((A + 1.0) - (A - 1.0) * cosw + 2.0 * sqrtA * alpha);
            b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosw);
            b2 = A * ((A + 1.0) - (A - 1.0) * cosw - 2.0 * sqrtA * alpha);
            a0 = (A + 1.0) + (A - 1.0) * cosw + 2.0 * sqrtA * alpha;
            a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosw);
            a2 = (A + 1.0) + (A - 1.0) * cosw - 2.0 * sqrtA * alpha;
            break;
        }

case BandType::peak:
        {
            b0 = 1.0 + alpha * A;
            b1 = -2.0 * cosw;
            b2 = 1.0 - alpha * A;
            a0 = 1.0 + alpha / A;
            a1 = -2.0 * cosw;
            a2 = 1.0 - alpha / A;
            break;
        }

        case BandType::highShelf:
        {
            const double sqrtA = std::sqrt (A);

            b0 = A * ((A + 1.0) + (A - 1.0) * cosw + 2.0 * sqrtA * alpha);
            b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw);
            b2 = A * ((A + 1.0) + (A - 1.0) * cosw - 2.0 * sqrtA * alpha);
            a0 = (A + 1.0) - (A - 1.0) * cosw + 2.0 * sqrtA * alpha;
            a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosw);
            a2 = (A + 1.0) - (A - 1.0) * cosw - 2.0 * sqrtA * alpha;
            break;
        }

        case BandType::lowPass:
        {
            b0 = (1.0 - cosw) * 0.5;
            b1 = 1.0 - cosw;
            b2 = b0;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosw;
            a2 = 1.0 - alpha;
            break;
        }
    }

const double inverseA0 = 1.0 / a0;

    result.b0 = (float) (b0 * inverseA0);
    result.b1 = (float) (b1 * inverseA0);
    result.b2 = (float) (b2 * inverseA0);
    result.a1 = (float) (a1 * inverseA0);
    result.a2 = (float) (a2 * inverseA0);

    return result;
}

void EightBandEQAudioProcessor::BandState::updateCoefficients (double sampleRate) noexcept
{
    coeffs = EightBandEQAudioProcessor::makeCoefficients (type,
                                                          sampleRate,
                                                          frequency.getCurrentValue(),
                                                          gainDb.getCurrentValue(),
                                                          q.getCurrentValue());
}

float EightBandEQAudioProcessor::BandState::processSample (int channel, float input) noexcept
{
    const auto output = coeffs.b0 * input + z1[channel];

    z1[channel] = coeffs.b1 * input - coeffs.a1 * output + z2[channel];
    z2[channel] = coeffs.b2 * input - coeffs.a2 * output;

    return output;
}


juce::AudioProcessorValueTreeState::ParameterLayout
EightBandEQAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (numBands * 3 + 1);

    const auto frequencyAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float value, int)
        {
            if (value >= 1000.0f)
                return juce::String (value / 1000.0f, value < 10000.0f ? 2 : 1) + " kHz";

            return juce::String (juce::roundToInt (value)) + " Hz";
        })
        .withValueFromStringFunction ([] (const juce::String& text)
        {
            const auto trimmed = text.trim();

            if (trimmed.endsWithIgnoreCase ("khz"))
                return (float) (trimmed.dropLastCharacters (3).trim().getDoubleValue() * 1000.0);

            if (trimmed.endsWithIgnoreCase ("hz"))
                return (float) trimmed.dropLastCharacters (2).trim().getDoubleValue();

            return (float) trimmed.getDoubleValue();
        });

    const auto qAttributes = juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float value, int)
        {
   return juce::String (value, 2);
        });

    for (int i = 0; i < numBands; ++i)
    {
        auto frequencyRange = juce::NormalisableRange<float> (minFrequency, maxFrequency);
        frequencyRange.setSkewForCentre (1000.0f);

        auto qRange = juce::NormalisableRange<float> (minQ, maxQ);
        qRange.setSkewForCentre (0.7f);

        const auto prefix = "Band " + juce::String (i + 1) + " ";

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::freq (i), 1 },
            prefix + "Frequency",
            frequencyRange,
            defaultFrequencies[(size_t) i],
            frequencyAttributes));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::gain (i), 1 },
            prefix + "Gain",
            juce::NormalisableRange<float> (minGainDb, maxGainDb, 0.01f),
            0.0f));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::q (i), 1 },
            prefix + "Q",
            qRange,
            defaultQs[(size_t) i],
            qAttributes));
    }

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamIDs::output(), 1 },
        "Output Gain",
        juce::NormalisableRange<float> (minGainDb, maxGainDb, 0.01f),
        0.0f));

    return { params.begin(), params.end() };
}

EightBandEQAudioProcessor::EightBandEQAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "EQ_STATE", createParameterLayout())
{
    for (int i = 0; i < numBands; ++i)
    {
        bands[(size_t) i].type = getBandType (i);

        freqParams[(size_t) i] = apvts.getRawParameterValue (ParamIDs::freq (i));
        gainParams[(size_t) i] = apvts.getRawParameterValue (ParamIDs::gain (i));
        qParams[(size_t) i]    = apvts.getRawParameterValue (ParamIDs::q (i));
    }

    outputParam = apvts.getRawParameterValue (ParamIDs::output());

    jassert (outputParam != nullptr);
}

void EightBandEQAudioProcessor::prepareToPlay (double newSampleRate, int)
{
    currentSampleRate.store (newSampleRate, std::memory_order_relaxed);

    for (int i = 0; i < numBands; ++i)
    {
        auto& band = bands[(size_t) i];

        band.frequency.reset (newSampleRate, parameterSmoothingSeconds);
        band.gainDb.reset    (newSampleRate, parameterSmoothingSeconds);
        band.q.reset         (newSampleRate, parameterSmoothingSeconds);

        band.frequency.setCurrentAndTargetValue (freqParams[(size_t) i]->load());
        band.gainDb.setCurrentAndTargetValue    (gainParams[(size_t) i]->load());
        band.q.setCurrentAndTargetValue         (qParams[(size_t) i]->load());

        band.coeffs = makeCoefficients (band.type,
                                        newSampleRate,
                                        band.frequency.getCurrentValue(),
                                        band.gainDb.getCurrentValue(),
                                        band.q.getCurrentValue());

        band.z1[0] = band.z1[1] = 0.0f;
        band.z2[0] = band.z2[1] = 0.0f;
    }

    outputGain.reset (newSampleRate, parameterSmoothingSeconds);
    outputGain.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (outputParam->load()));
}

bool EightBandEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& outputSet = layouts.getMainOutputChannelSet();
if (outputSet != juce::AudioChannelSet::mono()
        && outputSet != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == outputSet;
}

void EightBandEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = juce::jmin (buffer.getNumChannels(), 2);

    for (int channel = numChannels; channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);

    if (numSamples == 0 || numChannels == 0)
        return;

    for (int i = 0; i < numBands; ++i)
    {
        auto& band = bands[(size_t) i];

        band.frequency.setTargetValue (freqParams[(size_t) i]->load());
        band.gainDb.setTargetValue    (gainParams[(size_t) i]->load());
        band.q.setTargetValue         (qParams[(size_t) i]->load());
    }

    outputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    const auto sampleRate = currentSampleRate.load (std::memory_order_relaxed);
    int samplesUntilCoefficientUpdate = 0;

for (int sample = 0; sample < numSamples; ++sample)
    {
        if (samplesUntilCoefficientUpdate == 0)
        {
            for (auto& band : bands)
            {
                if (band.isSmoothing())
                {
                    band.frequency.skip (coefficientUpdateInterval);
                    band.gainDb.skip    (coefficientUpdateInterval);
                    band.q.skip         (coefficientUpdateInterval);
                    band.updateCoefficients (sampleRate);
                }
            }

            samplesUntilCoefficientUpdate = coefficientUpdateInterval;
        }

        --samplesUntilCoefficientUpdate;

        const auto gain = outputGain.getNextValue();

        for (int channel = 0; channel < numChannels; ++channel)
        {
            auto x = buffer.getSample (channel, sample);

            for (auto& band : bands)
                x = band.processSample (channel, x);

            buffer.setSample (channel, sample, x * gain);
        }
    }
}

float EightBandEQAudioProcessor::getResponseDb (float frequencyHz) const
{
    const auto fs = currentSampleRate.load (std::memory_order_relaxed);

    const auto omega = 2.0 * juce::MathConstants<double>::pi
                     * (double) frequencyHz / fs;

    const std::complex<double> z  = std::polar (1.0, -omega);
    const std::complex<double> z2 = z * z;

    double magnitude = 1.0;


    for (int i = 0; i < numBands; ++i)
    {
        const auto coefficients = makeCoefficients (
            getBandType (i),
            fs,
            freqParams[(size_t) i]->load (std::memory_order_relaxed),
            gainParams[(size_t) i]->load (std::memory_order_relaxed),
            qParams[(size_t) i]->load (std::memory_order_relaxed));

        const std::complex<double> numerator =
            (double) coefficients.b0
            + (double) coefficients.b1 * z
            + (double) coefficients.b2 * z2;

        const std::complex<double> denominator =
            1.0
            + (double) coefficients.a1 * z
            + (double) coefficients.a2 * z2;

        magnitude *= std::abs (numerator / denominator);
    }
 return (float) juce::Decibels::gainToDecibels (magnitude, -120.0);
}

juce::AudioProcessorEditor* EightBandEQAudioProcessor::createEditor()
{
    return new EightBandEQAudioProcessorEditor (*this);
}

void EightBandEQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void EightBandEQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EightBandEQAudioProcessor();
}
