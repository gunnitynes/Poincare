#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Custom LookAndFeel for a dark, sleek design
class PoincareLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PoincareLookAndFeel()
    {
        setColour(juce::Slider::thumbColourId, juce::Colours::cyan);
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::cyan.withAlpha(0.7f));
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff111111));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        auto radius = (float) juce::jmin (width / 2, height / 2) - 4.0f;
        auto centreX = (float) x + (float) width  * 0.5f;
        auto centreY = (float) y + (float) height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // fill
        g.setColour (juce::Colour(0xff222222));
        g.fillEllipse (rx, ry, rw, rw);

        // outline
        g.setColour (findColour (juce::Slider::rotarySliderOutlineColourId));
        g.drawEllipse (rx, ry, rw, rw, 2.0f);

        // dial value
        juce::Path p;
        auto pointerLength = radius * 0.8f;
        auto pointerThickness = 3.0f;
        p.addRectangle (-pointerThickness * 0.5f, -radius, pointerThickness, pointerLength);
        p.applyTransform (juce::AffineTransform::rotation (angle).translated (centreX, centreY));

        g.setColour (findColour (juce::Slider::thumbColourId));
        g.fillPath (p);
    }
};

class PluginEditor : public juce::AudioProcessorEditor, public juce::Timer {
public:
    PluginEditor(PoincareDiskAudioProcessor&);
    ~PluginEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    PoincareDiskAudioProcessor& audioProcessor;

    PoincareLookAndFeel customLookAndFeel;

    juce::Slider warpSlider;
    juce::Slider angleSlider;
    juce::Slider ratioSlider;
    juce::Slider mixSlider;
    juce::Slider gainSlider;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> warpAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> angleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    juce::Label warpLabel;
    juce::Label angleLabel;
    juce::Label ratioLabel;
    juce::Label mixLabel;
    juce::Label gainLabel;

    float currentZReal = 0.0f;
    float currentZImag = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
