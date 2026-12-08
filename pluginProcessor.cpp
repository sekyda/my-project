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

