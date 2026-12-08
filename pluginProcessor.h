#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

namespace ParamIDs
{
    inline juce::String freq   (int band) { return "freq" + juce::String (band); }
    inline juce::String gain   (int band) { return "gain" + juce::String (band); }
    inline juce::String q      (int band) { return "q"    + juce::String (band); }
    inline juce::String output()          { return "output"; }
}

class EightBandEQAudioProcessor : public juce::AudioProcessor
{
public:

    enum class BandType
    {
        highPass,
        lowShelf,
        peak,
        highShelf,
        lowPass
    };

    static constexpr int numBands = 8;

    static BandType getBandType (int bandIndex) noexcept;
    static juce::String getBandName (int bandIndex);
