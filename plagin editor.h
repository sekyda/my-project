#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

class EightBandEQAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit EightBandEQAudioProcessorEditor (EightBandEQAudioProcessor&);
    ~EightBandEQAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
