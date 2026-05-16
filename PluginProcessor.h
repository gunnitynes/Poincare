#pragma once

#include <JuceHeader.h>

class PoincareDiskAudioProcessor  : public juce::AudioProcessor
{
public:
    PoincareDiskAudioProcessor();
    ~PoincareDiskAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // DSP variables
    double currentSampleRate = 44100.0;

    // Voices for polyphony
    static constexpr int numVoices = 8;

    struct Voice {
        bool active = false;
        int noteNumber = -1;
        float velocity = 0.0f;

        double phase1 = 0.0;
        double phase2 = 0.0;

        double phaseIncrement1 = 0.0;
        double phaseIncrement2 = 0.0;

        float envelope = 0.0f;
        bool releasing = false;

        void reset() {
            active = false;
            noteNumber = -1;
            velocity = 0.0f;
            envelope = 0.0f;
            releasing = false;
        }
    };

    std::array<Voice, numVoices> voices;

public:
    // We.ll also have a visualizer ring buffer to pass data to the editor
    public:
    std::atomic<float> visualZReal { 0.0f };
        std::atomic<float> visualZImag { 0.0f };
private:

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PoincareDiskAudioProcessor)
};
