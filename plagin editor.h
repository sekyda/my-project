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
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
    };

    void timerCallback() override { repaint(); }

    void setSelectedBand (int newBand, bool retargetSliders);
    void beginGestures (int band);
    void endGestures (int band);
    void setParameterValue (const juce::String& parameterID, float value);
