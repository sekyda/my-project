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

 EightBandEQAudioProcessor();
    ~EightBandEQAudioProcessor() override = default;

    void prepareToPlay (double newSampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

 const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    float getResponseDb (float frequencyHz) const;

    juce::AudioProcessorValueTreeState apvts;

private:

    struct BiquadCoefficients
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    };

    static BiquadCoefficients makeCoefficients (BandType type,
                                                double sampleRate,
                                                float frequency,
                                                float gainDb,
                                                float q);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    struct BandState
    {
        BandType type = BandType::peak;

        juce::SmoothedValue<float> frequency { 1000.0f };
        juce::SmoothedValue<float> gainDb    { 0.0f };
        juce::SmoothedValue<float> q         { 1.0f };

        BiquadCoefficients coeffs;

        float z1[2] { 0.0f, 0.0f };
        float z2[2] { 0.0f, 0.0f };

        void updateCoefficients (double sampleRate) noexcept;
        float processSample (int channel, float input) noexcept;

        bool isSmoothing() const noexcept
        {
            return frequency.isSmoothing() || gainDb.isSmoothing() || q.isSmoothing();
        }
    };

std::array<BandState, numBands> bands;

    juce::SmoothedValue<float> outputGain { 1.0f };

    std::array<std::atomic<float>*, numBands> freqParams {};
    std::array<std::atomic<float>*, numBands> gainParams {};
    std::array<std::atomic<float>*, numBands> qParams {};
    std::atomic<float>* outputParam = nullptr;

    std::atomic<double> currentSampleRate { 44100.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EightBandEQAudioProcessor)
};
