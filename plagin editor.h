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

    juce::Rectangle<float> getPlotBounds() const;
    float getUiScale() const;
    juce::Point<float> getHandlePosition (int band) const;
    int findBandAt (juce::Point<float> position, float maxDistance) const;

    void drawHeader (juce::Graphics&) const;
    void drawGrid (juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawCurve (juce::Graphics&, juce::Rectangle<float> plot) const;
    void drawHandles (juce::Graphics&, juce::Rectangle<float> plot) const;

    static float xFromFrequency (float frequency, juce::Rectangle<float> plot);
    static float frequencyFromX (float x, juce::Rectangle<float> plot);
    static float yFromDb (float gainDb, juce::Rectangle<float> plot);
    static float dbFromY (float y, juce::Rectangle<float> plot);

    EightBandEQAudioProcessor& processorRef;

    Knob frequencyKnob, gainKnob, qKnob, outputKnob;
    juce::Label bandLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
std::unique_ptr<SliderAttachment> frequencyAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> qAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment;

    int selectedBand = 2;
    int gestureBand = -1;
    bool dragging = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EightBandEQAudioProcessorEditor)
};

