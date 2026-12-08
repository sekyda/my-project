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

