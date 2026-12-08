#include "PluginEditor.h"

#include <array>
#include <cmath>
#include <iterator>

namespace
{
    using BandType = EightBandEQAudioProcessor::BandType;

    constexpr float minPlotDb = -24.0f;
    constexpr float maxPlotDb = 24.0f;
    constexpr float minPlotHz = 20.0f;
    constexpr float maxPlotHz = 20000.0f;

    const std::array<juce::Colour, EightBandEQAudioProcessor::numBands> bandColours
    {
        juce::Colour (0xfff472b6),
        juce::Colour (0xfffb923c),
        juce::Colour (0xfffacc15),
        juce::Colour (0xff4ade80),
        juce::Colour (0xff2dd4bf),
        juce::Colour (0xff60a5fa),
        juce::Colour (0xffa78bfa),
        juce::Colour (0xfff87171)
    };

    juce::Font makeFont (float height, bool bold = false)
    {
        const auto font = juce::Font (juce::FontOptions (height));return bold ? font.boldened() : font;
    }

    bool bandHasGain (BandType type) noexcept
    {
        return type == BandType::lowShelf
            || type == BandType::peak
            || type == BandType::highShelf;
    }

    juce::String formatFrequency (float hz)
    {
        if (hz >= 1000.0f)
        {
            const auto kHz = hz / 1000.0f;
            return juce::String (kHz, kHz < 10.0f ? 2 : 1) + " kHz";
        }

        return juce::String (juce::roundToInt (hz)) + " Hz";
    }
}

EightBandEQAudioProcessorEditor::EightBandEQAudioProcessorEditor (EightBandEQAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (760, 480, 1300, 820);
    setSize (900, 560);
auto configureKnob = [this] (Knob& knob, const juce::String& title)
    {
        addAndMakeVisible (knob.slider);

        knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 18);
        knob.slider.setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (0xff67e8f9));
        knob.slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2b3242));
        knob.slider.setColour (juce::Slider::thumbColourId,               juce::Colour (0xffe2e8f0));
        knob.slider.setColour (juce::Slider::textBoxTextColourId,         juce::Colour (0xffcbd5e1));
        knob.slider.setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
        knob.slider.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        knob.slider.setColour (juce::Slider::textBoxHighlightColourId,    juce::Colour (0xff67e8f9).withAlpha (0.25f));

        addAndMakeVisible (knob.label);
        knob.label.setText (title, juce::dontSendNotification);
        knob.label.setJustificationType (juce::Justification::centred);
        knob.label.setFont (makeFont (11.0f, true));
        knob.label.setColour (juce::Label::textColourId, juce::Colour (0xff8b93a7));
    };

    configureKnob (frequencyKnob, "FREQUENCY");
    configureKnob (gainKnob,      "GAIN");
    configureKnob (qKnob,         "Q");
    configureKnob (outputKnob,    "OUTPUT");

    gainKnob.slider.setTextValueSuffix (" dB");
    outputKnob.slider.setTextValueSuffix (" dB");

    addAndMakeVisible (bandLabel);
 bandLabel.setFont (makeFont (14.0f, true));
    bandLabel.setJustificationType (juce::Justification::centredLeft);

    outputAttachment = std::make_unique<SliderAttachment> (
        processorRef.apvts, ParamIDs::output(), outputKnob.slider);

    setSelectedBand (2, true);

    startTimerHz (30);
}

EightBandEQAudioProcessorEditor::~EightBandEQAudioProcessorEditor()
{
    stopTimer();
}

void EightBandEQAudioProcessorEditor::setSelectedBand (int newBand, bool retargetSliders)
{
    selectedBand = juce::jlimit (0, EightBandEQAudioProcessor::numBands - 1, newBand);

    const auto type = EightBandEQAudioProcessor::getBandType (selectedBand);

    bandLabel.setText ("BAND " + juce::String (selectedBand + 1)
                           + "  |  " + EightBandEQAudioProcessor::getBandName (selectedBand).toUpperCase(),
                       juce::dontSendNotification);
    bandLabel.setColour (juce::Label::textColourId, bandColours[(size_t) selectedBand]);

    if (retargetSliders)
    {
        frequencyAttachment.reset();
        gainAttachment.reset();
        qAttachment.reset();

        frequencyAttachment = std::make_unique<SliderAttachment> (
            processorRef.apvts, ParamIDs::freq (selectedBand), frequencyKnob.slider);
        gainAttachment = std::make_unique<SliderAttachment> (
            processorRef.apvts, ParamIDs::gain (selectedBand), gainKnob.slider);
        qAttachment = std::make_unique<SliderAttachment> (
            processorRef.apvts, ParamIDs::q (selectedBand), qKnob.slider);

        const bool hasGain = bandHasGain (type);

        gainKnob.slider.setEnabled (hasGain);
        gainKnob.slider.setAlpha (hasGain ? 1.0f : 0.3f);
        gainKnob.label.setAlpha (hasGain ? 1.0f : 0.3f);
    }

    repaint();
}

void EightBandEQAudioProcessorEditor::beginGestures (int band)
{
    for (const auto& id : { ParamIDs::freq (band), ParamIDs::gain (band), ParamIDs::q (band) })
        if (auto* parameter = processorRef.apvts.getParameter (id))
            parameter->beginChangeGesture();
}

void EightBandEQAudioProcessorEditor::endGestures (int band)
{
    for (const auto& id : { ParamIDs::freq (band), ParamIDs::gain (band), ParamIDs::q (band) })
        if (auto* parameter = processorRef.apvts.getParameter (id))
            parameter->endChangeGesture();
}

void EightBandEQAudioProcessorEditor::setParameterValue (const juce::String& parameterID, float value)
{
    if (auto* parameter = processorRef.apvts.getParameter (parameterID))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float EightBandEQAudioProcessorEditor::getUiScale() const
{
    return juce::jlimit (0.82f, 1.35f, (float) getWidth() / 900.0f);
}

juce::Rectangle<float> EightBandEQAudioProcessorEditor::getPlotBounds() const
{
    auto bounds = getLocalBounds().toFloat();
    const auto scale = getUiScale();
    const auto panelHeight = juce::jlimit (118.0f, 175.0f, bounds.getHeight() * 0.27f);

    bounds.removeFromBottom (panelHeight);

    return bounds.reduced (16.0f * scale, 0.0f)
                 .withTrimmedTop (50.0f * scale)
                 .withTrimmedBottom (12.0f * scale);
}

float EightBandEQAudioProcessorEditor::xFromFrequency (float frequency, juce::Rectangle<float> plot)
{
const auto f = juce::jlimit (minPlotHz, maxPlotHz, frequency);
    const auto proportion = std::log (f / minPlotHz) / std::log (maxPlotHz / minPlotHz);

    return plot.getX() + proportion * plot.getWidth();
}

float EightBandEQAudioProcessorEditor::frequencyFromX (float x, juce::Rectangle<float> plot)
{
    const auto proportion = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());

    return minPlotHz * std::pow (maxPlotHz / minPlotHz, proportion);
}

float EightBandEQAudioProcessorEditor::yFromDb (float gainDb, juce::Rectangle<float> plot)
{
    const auto proportion = juce::jlimit (0.0f, 1.0f,
                                          (maxPlotDb - gainDb) / (maxPlotDb - minPlotDb));

    return plot.getY() + proportion * plot.getHeight();
}

float EightBandEQAudioProcessorEditor::dbFromY (float y, juce::Rectangle<float> plot)
{
    const auto proportion = juce::jlimit (0.0f, 1.0f, (y - plot.getY()) / plot.getHeight());

    return maxPlotDb - proportion * (maxPlotDb - minPlotDb);
}

juce::Point<float> EightBandEQAudioProcessorEditor::getHandlePosition (int band) const
{
    const auto plot = getPlotBounds();

    const auto frequency = processorRef.apvts.getRawParameterValue (ParamIDs::freq (band))->load();
    const auto type = EightBandEQAudioProcessor::getBandType (band);

    float gainDb = 0.0f;

    if (bandHasGain (type))
        gainDb = processorRef.apvts.getRawParameterValue (ParamIDs::gain (band))->load();

    return { juce::jlimit (plot.getX(), plot.getRight(), xFromFrequency (frequency, plot)),
             juce::jlimit (plot.getY(), plot.getBottom(), yFromDb (gainDb, plot)) };
}

int EightBandEQAudioProcessorEditor::findBandAt (juce::Point<float> position, float maxDistance) const
{
    int result = -1;
    auto bestDistance = maxDistance;

    for (int i = 0; i < EightBandEQAudioProcessor::numBands; ++i)
    {
        const auto distance = position.getDistanceFrom (getHandlePosition (i));

        if (distance <= bestDistance)
        {
            bestDistance = distance;
            result = i;
        }
    }

    return result;
}

void EightBandEQAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto scale = getUiScale();
    const auto plot = getPlotBounds();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1d2230), 0.0f, 0.0f,
                                             juce::Colour (0xff0c0e14), 0.0f, bounds.getHeight(),
                                             false));
    g.fillRect (bounds);

    g.setColour (juce::Colour (0xff121722));
    g.fillRoundedRectangle (plot.expanded (2.0f), 10.0f * scale);
    g.setColour (juce::Colour (0xff2b3345));
    g.drawRoundedRectangle (plot.expanded (2.0f), 10.0f * scale, 1.0f);

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plot.toNearestInt());

        drawGrid (g, plot);
        drawCurve (g, plot);
    }

    drawHandles (g, plot);

    drawHeader (g);
}

void EightBandEQAudioProcessorEditor::drawHeader (juce::Graphics& g) const
{
    const auto scale = getUiScale();
    const auto area = getLocalBounds().toFloat()
                          .reduced (20.0f * scale, 0.0f)
                          .withHeight (46.0f * scale)
                          .toNearestInt();

    g.setColour (juce::Colour (0xfff1f5f9));
    g.setFont (makeFont (18.0f * scale, true));
    g.drawText ("EIGHT-BAND EQ", area, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff77839a));
    g.setFont (makeFont (10.5f * scale));
    g.drawText ("Drag  |  Wheel = Q  |  Double-click = reset gain",
                area, juce::Justification::centredRight);
}


void EightBandEQAudioProcessorEditor::drawGrid (juce::Graphics& g,
                                                juce::Rectangle<float> plot) const
{
    const auto scale = getUiScale();

    static constexpr float gridFrequencies[] { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f,
                                               1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f };
    static constexpr const char* gridLabels[] { "20", "50", "100", "200", "500",
                                                "1k", "2k", "5k", "10k", "20k" };

    g.setFont (makeFont (10.0f * scale));

    for (size_t i = 0; i < std::size (gridFrequencies); ++i)
    {
        const auto x = xFromFrequency (gridFrequencies[i], plot);

        g.setColour (juce::Colour (0xff2a3040).withAlpha (i == 5 ? 0.9f : 0.55f));
        g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());

        g.setColour (juce::Colour (0xff6b768d).withAlpha (0.9f));

        const auto labelWidth = 40;
        const auto labelX = juce::jlimit (juce::roundToInt (plot.getX()),
                                          juce::roundToInt (plot.getRight()) - labelWidth,
                                          juce::roundToInt (x) - labelWidth / 2);

        g.drawText (gridLabels[i],
                    juce::Rectangle<int> (labelX,
                                          juce::roundToInt (plot.getBottom()) - 18,
                                          labelWidth, 16),
                    juce::Justification::centred);
    }

    for (int db = (int) minPlotDb; db <= (int) maxPlotDb; db += 6)
    {
        const auto y = yFromDb ((float) db, plot);

        g.setColour (juce::Colour (0xff2a3040).withAlpha (db == 0 ? 0.95f : 0.5f));
        g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());

        g.setColour (juce::Colour (0xff6b768d).withAlpha (0.85f));
        g.drawText (juce::String (db),
                    juce::Rectangle<int> (juce::roundToInt (plot.getX()) + 5,
                                          juce::roundToInt (y) - 7,
                                          30, 14),
                    juce::Justification::centredLeft);
    }
}

void EightBandEQAudioProcessorEditor::drawCurve (juce::Graphics& g,
                                                 juce::Rectangle<float> plot) const
{
    juce::Path curve;
    const auto step = juce::jmax (1.0f, plot.getWidth() / 900.0f);
    bool firstPoint = true;

    for (float x = plot.getX(); x <= plot.getRight(); x += step)
    {
        const auto db = processorRef.getResponseDb (frequencyFromX (x, plot));
        const auto y = yFromDb (db, plot);

        if (firstPoint)
        {
            curve.startNewSubPath (x, y);
            firstPoint = false;
        }
        else
        {
            curve.lineTo (x, y);
        }
    }

    if (firstPoint)
        return;

    const auto zeroY = yFromDb (0.0f, plot);

    auto fill = curve;
    fill.lineTo (plot.getRight(), zeroY);
    fill.lineTo (plot.getX(), zeroY);
    fill.closeSubPath();

    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff38bdf8).withAlpha (0.22f), 0.0f, plot.getY(),
        juce::Colour (0xff38bdf8).withAlpha (0.01f), 0.0f, plot.getBottom(),
        false));
    g.fillPath (fill);

    g.setColour (juce::Colour (0xff38bdf8).withAlpha (0.20f));
    g.strokePath (curve, juce::PathStrokeType (7.0f,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    g.setColour (juce::Colour (0xff7dd3fc));
    g.strokePath (curve, juce::PathStrokeType (2.0f,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void EightBandEQAudioProcessorEditor::drawHandles (juce::Graphics& g,
                                                   juce::Rectangle<float> plot) const
{
    const auto scale = getUiScale();

    for (int i = 0; i < EightBandEQAudioProcessor::numBands; ++i)
    {
        const auto position = getHandlePosition (i);
        const auto colour = bandColours[(size_t) i];
        const bool selected = (i == selectedBand);
        const auto radius = (selected ? 9.0f : 7.0f) * scale;
        if (selected)
        {
            g.setColour (colour.withAlpha (0.18f));
            g.fillEllipse (juce::Rectangle<float> (radius * 3.4f, radius * 3.4f).withCentre (position));

            g.setColour (colour.withAlpha (0.6f));
            g.drawEllipse (juce::Rectangle<float> (radius * 2.3f, radius * 2.3f).withCentre (position),
                           1.2f);
        }

        g.setColour (juce::Colour (0xff0c0e14));
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (position));

        g.setColour (colour);
        g.fillEllipse (juce::Rectangle<float> (radius * 1.6f, radius * 1.6f).withCentre (position));

        g.setColour (juce::Colour (0xff0c0e14));
        g.setFont (makeFont (juce::jmax (9.0f, 10.0f * scale), true));
        g.drawText (juce::String (i + 1),
                    juce::Rectangle<float> (radius * 1.6f, radius * 1.6f)
                        .withCentre (position).toNearestInt(),
                    juce::Justification::centred);
    }

    const auto frequency = processorRef.apvts.getRawParameterValue (ParamIDs::freq (selectedBand))->load();
    const auto gainDb = processorRef.apvts.getRawParameterValue (ParamIDs::gain (selectedBand))->load();
    const auto q = processorRef.apvts.getRawParameterValue (ParamIDs::q (selectedBand))->load();
    const auto type = EightBandEQAudioProcessor::getBandType (selectedBand);

    juce::String readout = formatFrequency (frequency);

    if (bandHasGain (type))
    {
        const juce::String gainText = (gainDb > 0.0f ? "+" : "") + juce::String (gainDb, 1) + " dB";
        readout = readout + "   " + gainText;
    }

    readout = readout + "   Q " + juce::String (q, 2);

    const auto bubble = juce::Rectangle<float> (
        plot.getRight() - 250.0f * scale - 10.0f * scale,
        plot.getY() + 10.0f * scale,
        250.0f * scale,
        24.0f * scale);

    g.setColour (juce::Colour (0xff0c0e14).withAlpha (0.82f));
    g.fillRoundedRectangle (bubble, 6.0f * scale);

    g.setColour (bandColours[(size_t) selectedBand].withAlpha (0.55f));
    g.drawRoundedRectangle (bubble, 6.0f * scale, 1.0f);

    g.setColour (juce::Colour (0xffe2e8f0));
    g.setFont (makeFont (11.0f * scale, true));
    g.drawText (readout, bubble.toNearestInt(), juce::Justification::centred);
}

void EightBandEQAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds().toFloat();
    const auto scale = getUiScale();
    const auto panelHeight = juce::jlimit (118.0f, 175.0f, bounds.getHeight() * 0.27f);

    auto panel = bounds.removeFromBottom (panelHeight)
                       .reduced (20.0f * scale, 10.0f * scale);

    auto infoArea = panel.removeFromLeft (panel.getWidth() * 0.28f);
    bandLabel.setBounds (infoArea.toNearestInt().reduced (juce::roundToInt (4.0f * scale), 0));

    const auto knobWidth = panel.getWidth() / 4.0f;

    for (auto* knob : { &frequencyKnob, &gainKnob, &qKnob, &outputKnob })
    {
        auto area = panel.removeFromLeft (knobWidth);

        knob->label.setBounds (area.removeFromTop (18.0f * scale).toNearestInt());
        knob->slider.setBounds (area.toNearestInt().reduced (juce::roundToInt (8.0f * scale), 0));
    }
}

void EightBandEQAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
        return;

    const auto hit = findBandAt (event.position, 20.0f * getUiScale());

    if (hit >= 0)
    {
        setSelectedBand (hit, true);

        dragging = true;
        gestureBand = hit;
        beginGestures (hit);

        repaint();
    }
}

void EightBandEQAudioProcessorEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (! dragging || gestureBand < 0)
        return;

    const auto plot = getPlotBounds();

    setParameterValue (ParamIDs::freq (gestureBand),
                       frequencyFromX (event.position.x, plot));

    if (bandHasGain (EightBandEQAudioProcessor::getBandType (gestureBand)))
        setParameterValue (ParamIDs::gain (gestureBand),
                           dbFromY (event.position.y, plot));

    repaint();
}

void EightBandEQAudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    if (gestureBand >= 0)
    {
        endGestures (gestureBand);
gestureBand = -1;
    }

    dragging = false;
}

void EightBandEQAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& event,
                                                      const juce::MouseWheelDetails& wheel)
{
    const auto hit = findBandAt (event.position, 24.0f * getUiScale());

    if (hit < 0)
        return;

    auto* parameter = processorRef.apvts.getParameter (ParamIDs::q (hit));

    if (parameter == nullptr)
        return;

    const auto currentQ = parameter->convertFrom0to1 (parameter->getValue());
    const auto factor = std::pow (2.0f, wheel.deltaY * 3.0f);

    setParameterValue (ParamIDs::q (hit), juce::jlimit (0.1f, 10.0f, currentQ * factor));
}

void EightBandEQAudioProcessorEditor::mouseDoubleClick (const juce::MouseEvent& event)
{
    const auto hit = findBandAt (event.position, 20.0f * getUiScale());

    if (hit < 0 || ! bandHasGain (EightBandEQAudioProcessor::getBandType (hit)))
        return;

    if (auto* parameter = processorRef.apvts.getParameter (ParamIDs::gain (hit)))
    {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (0.0f));
        parameter->endChangeGesture();
    }

    repaint();
}

