#include "PluginEditor.h"
#include "PluginProcessor.h"

PluginEditor::PluginEditor(PoincareDiskAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&customLookAndFeel);

    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& name) {
        addAndMakeVisible(slider);
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);

        addAndMakeVisible(label);
        label.setText(name, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::white);
    };

    setupSlider(warpSlider, warpLabel, "Warp");
    setupSlider(angleSlider, angleLabel, "Angle");
    setupSlider(ratioSlider, ratioLabel, "Ratio");
    setupSlider(mixSlider, mixLabel, "Mix");
    setupSlider(gainSlider, gainLabel, "Gain");

    warpAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "warp", warpSlider);
    angleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "angle", angleSlider);
    ratioAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "ratio", ratioSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "mix", mixSlider);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "gain", gainSlider);

    setSize(700, 500);
    startTimerHz(60);
}

PluginEditor::~PluginEditor()
{
    setLookAndFeel(nullptr);
}

void PluginEditor::timerCallback()
{
    repaint();
}

void PluginEditor::resized()
{
    auto area = getLocalBounds();
    auto topArea = area.removeFromTop(100);

    int numSliders = 5;
    int sliderWidth = area.getWidth() / numSliders;

    auto sliderRect1 = area.removeFromBottom(100).withWidth(sliderWidth);
    warpSlider.setBounds(sliderRect1.reduced(10).withTrimmedBottom(20));
    warpLabel.setBounds(sliderRect1.withTop(warpSlider.getBottom()));

    auto sliderRect2 = sliderRect1.translated(sliderWidth, 0);
    angleSlider.setBounds(sliderRect2.reduced(10).withTrimmedBottom(20));
    angleLabel.setBounds(sliderRect2.withTop(angleSlider.getBottom()));

    auto sliderRect3 = sliderRect2.translated(sliderWidth, 0);
    ratioSlider.setBounds(sliderRect3.reduced(10).withTrimmedBottom(20));
    ratioLabel.setBounds(sliderRect3.withTop(ratioSlider.getBottom()));

    auto sliderRect4 = sliderRect3.translated(sliderWidth, 0);
    mixSlider.setBounds(sliderRect4.reduced(10).withTrimmedBottom(20));
    mixLabel.setBounds(sliderRect4.withTop(mixSlider.getBottom()));

    auto sliderRect5 = sliderRect4.translated(sliderWidth, 0);
    gainSlider.setBounds(sliderRect5.reduced(10).withTrimmedBottom(20));
    gainLabel.setBounds(sliderRect5.withTop(gainSlider.getBottom()));
}

void PluginEditor::paint(juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0a0a0c)); // deep dark background

    auto bounds = getLocalBounds();
    auto topArea = bounds.removeFromTop(bounds.getHeight() - 100);

    // Draw Poincare Disk Background
    int radius = juce::jmin(topArea.getWidth(), topArea.getHeight()) / 2 - 20;
    int cx = topArea.getCentreX();
    int cy = topArea.getCentreY();

    g.setColour (juce::Colours::darkcyan.withAlpha(0.2f));
    g.fillEllipse(cx - radius, cy - radius, radius * 2, radius * 2);

    g.setColour (juce::Colours::cyan.withAlpha(0.5f));
    g.drawEllipse(cx - radius, cy - radius, radius * 2, radius * 2, 2.0f);

    // Draw hyperbolic grid lines (approximate for visual flair)
    g.setColour(juce::Colours::cyan.withAlpha(0.1f));
    for (int i = 1; i <= 4; ++i) {
        float r = radius * (i / 5.0f);
        g.drawEllipse(cx - r, cy - r, r * 2, r * 2, 1.0f);
    }
    for (int i = 0; i < 8; ++i) {
        float angle = i * juce::MathConstants<float>::pi / 4.0f;
        g.drawLine(cx, cy, cx + radius * std::cos(angle), cy + radius * std::sin(angle), 1.0f);
    }

    // Draw current transformation point
    float zR = audioProcessor.visualZReal.load();
    float zI = audioProcessor.visualZImag.load();

    float px = cx + zR * radius;
    float py = cy - zI * radius; // y is inverted in screen coordinates

    // Draw a glow or comet trail effect for the point
    juce::Path p;
    p.addEllipse(px - 5, py - 5, 10, 10);
    g.setColour(juce::Colours::white);
    g.fillPath(p);

    g.setColour(juce::Colours::cyan);
    g.drawEllipse(px - 8, py - 8, 16, 16, 2.0f);

    // Draw text for the title
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("Poincare Disk", topArea.withTrimmedTop(10).withHeight(30), juce::Justification::centredTop);

    g.setFont(juce::Font(14.0f, juce::Font::italic));
    g.drawText("Hyperbolic Phase Loom", topArea.withTrimmedTop(35).withHeight(20), juce::Justification::centredTop);
}
