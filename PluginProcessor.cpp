#include <complex>
#include "PluginProcessor.h"
#include "PluginEditor.h"

PoincareDiskAudioProcessor::PoincareDiskAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

PoincareDiskAudioProcessor::~PoincareDiskAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PoincareDiskAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("warp", "Warp", juce::NormalisableRange<float>(0.0f, 0.999f, 0.001f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("angle", "Angle", juce::NormalisableRange<float>(0.0f, juce::MathConstants<float>::twoPi, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("ratio", "Osc 2 Ratio", juce::NormalisableRange<float>(0.125f, 8.0f, 0.001f, 0.5f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("mix", "Mix", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Gain", juce::NormalisableRange<float>(-36.0f, 12.0f, 0.1f), -6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("attack", "Attack", juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.3f), 0.05f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("release", "Release", juce::NormalisableRange<float>(0.01f, 5.0f, 0.01f, 0.3f), 0.5f));

    return { params.begin(), params.end() };
}

const juce::String PoincareDiskAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PoincareDiskAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool PoincareDiskAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool PoincareDiskAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double PoincareDiskAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int PoincareDiskAudioProcessor::getNumPrograms()
{
    return 1;
}

int PoincareDiskAudioProcessor::getCurrentProgram()
{
    return 0;
}

void PoincareDiskAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String PoincareDiskAudioProcessor::getProgramName (int index)
{
    return {};
}

void PoincareDiskAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

void PoincareDiskAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    for (auto& voice : voices)
        voice.reset();
}

void PoincareDiskAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool PoincareDiskAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
    #endif

    return true;
  #endif
}
#endif

void PoincareDiskAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PoincareDiskAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* PoincareDiskAudioProcessor::createEditor()
{
    return new PluginEditor (*this);
}

bool PoincareDiskAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PoincareDiskAudioProcessor();
}

void PoincareDiskAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    float warpParam = apvts.getRawParameterValue("warp")->load();
    float angleParam = apvts.getRawParameterValue("angle")->load();
    float ratioParam = apvts.getRawParameterValue("ratio")->load();
    float mixParam = apvts.getRawParameterValue("mix")->load();
    float gainParam = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("gain")->load());

    float attack = apvts.getRawParameterValue("attack")->load();
    float release = apvts.getRawParameterValue("release")->load();

    float attackIncr = 1.0f / (attack * currentSampleRate);
    float releaseDecr = 1.0f / (release * currentSampleRate);

    // Handle MIDI
    for (const auto metadata : midiMessages) {
        auto msg = metadata.getMessage();
        if (msg.isNoteOn()) {
            int note = msg.getNoteNumber();
            float velocity = msg.getFloatVelocity();

            // Find free voice
            bool found = false;
            for (auto& voice : voices) {
                if (!voice.active) {
                    voice.active = true;
                    voice.noteNumber = note;
                    voice.velocity = velocity;
                    voice.phase1 = 0.0;
                    voice.phase2 = 0.0;
                    double freq1 = juce::MidiMessage::getMidiNoteInHertz(note);
                    voice.phaseIncrement1 = freq1 * juce::MathConstants<double>::twoPi / currentSampleRate;
                    voice.releasing = false;
                    found = true;
                    break;
                }
            }
            // If no free voice, steal oldest/releasing? Simple implementation: just skip if full.
        } else if (msg.isNoteOff()) {
            for (auto& voice : voices) {
                if (voice.active && voice.noteNumber == msg.getNoteNumber()) {
                    voice.releasing = true;
                }
            }
        }
    }

    // The Mobius transformation parameters
    // a = e^(i * angle), b = warp * e^(i * angle)
    // f(z) = (a*z + b) / (conj(b)*z + conj(a))
    // Actually, a simpler automorphism of the unit disk is:
    // f(z) = e^{i * theta} * (z - alpha) / (1 - conj(alpha)*z)
    // Let's use this where alpha = warp * e^{i * angle}

    std::complex<double> alpha (warpParam * std::cos(angleParam), warpParam * std::sin(angleParam));
    std::complex<double> conjAlpha = std::conj(alpha);

    // Process audio
    float* leftChannel = buffer.getWritePointer(0);
    float* rightChannel = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    int numSamples = buffer.getNumSamples();

    float latestZReal = 0.0f;
    float latestZImag = 0.0f;

    for (int s = 0; s < numSamples; ++s) {
        float outVal = 0.0f;

        for (auto& voice : voices) {
            if (voice.active) {
                // Envelope
                if (voice.releasing) {
                    voice.envelope -= releaseDecr;
                    if (voice.envelope <= 0.0f) {
                        voice.reset();
                        continue;
                    }
                } else {
                    voice.envelope += attackIncr;
                    if (voice.envelope > 1.0f) voice.envelope = 1.0f;
                }

                // Update increments if ratio changed
                voice.phaseIncrement2 = voice.phaseIncrement1 * ratioParam;

                // Advance phases
                voice.phase1 += voice.phaseIncrement1;
                if (voice.phase1 >= juce::MathConstants<double>::twoPi) voice.phase1 -= juce::MathConstants<double>::twoPi;

                voice.phase2 += voice.phaseIncrement2;
                if (voice.phase2 >= juce::MathConstants<double>::twoPi) voice.phase2 -= juce::MathConstants<double>::twoPi;

                // Generate z in unit disk
                // We map two oscillators to a 2D coordinate.
                // To keep it strictly within the unit disk (Poincare disk),
                // we can map one to radius and one to angle, OR map both to x and y and normalize.
                // Let's use phase1 for angle, and an oscillating function of phase2 for radius.
                // r = sin(phase2), but we want it in [0, 1). So r = 0.5 * (sin(phase2) + 1)
                // Actually, let's make it a true 2D Lissajous figure in the disk!
                double r = 0.99 * std::abs(std::sin(voice.phase2)); // Keeps it < 1
                std::complex<double> z (r * std::cos(voice.phase1), r * std::sin(voice.phase1));

                // Apply Mobius transformation
                std::complex<double> w = (z - alpha) / (1.0 - conjAlpha * z);

                latestZReal = static_cast<float>(w.real());
                latestZImag = static_cast<float>(w.imag());

                // Extract sound from transformed coordinate
                // We can take the real part, or a mix of real and imag
                float warpedSound = static_cast<float>(w.real());
                float unwarpedSound = static_cast<float>(z.real());

                float voiceOut = unwarpedSound * (1.0f - mixParam) + warpedSound * mixParam;
                outVal += voiceOut * voice.envelope * voice.velocity;
            }
        }

        outVal *= gainParam;

        leftChannel[s] = outVal;
        if (rightChannel != nullptr)
            rightChannel[s] = outVal;
    }

    visualZReal.store(latestZReal);
    visualZImag.store(latestZImag);
}
