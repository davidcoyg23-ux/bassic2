#pragma once
#include <array>
#include "PluginProcessor.h"

namespace BassicsColours
{
    const juce::Colour accent   { 0xffd2600a };   // dark orange
    const juce::Colour accentLo { 0xff8a3d06 };
    const juce::Colour bgTop    { 0xff1d1612 };
    const juce::Colour bgBottom { 0xff0e0a08 };
    const juce::Colour panel    { 0xff241b16 };
    const juce::Colour knob     { 0xff2e231c };
    const juce::Colour text     { 0xffe8cdb4 };
}

class BassicsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BassicsLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class BassicsEditor : public juce::AudioProcessorEditor
{
public:
    explicit BassicsEditor (BassicsProcessor&);
    ~BassicsEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void stepPreset (int delta);

    BassicsProcessor& proc;
    BassicsLookAndFeel laf;
    std::array<Knob, 8> knobs;
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" };
    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BassicsEditor)
};
