#include "PluginEditor.h"

using namespace BassicsColours;

BassicsLookAndFeel::BassicsLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, accentLo);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentLo);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::textColourOffId, accent);
}

void BassicsLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                           float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff3a2c22));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = r - 9.0f;
    g.setGradientFill (juce::ColourGradient (knob.brighter (0.15f), c.x, c.y - kr, knob.darker (0.5f), c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (juce::Colour (0xff0b0806));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -kr + 3.0f, 3.0f, kr * 0.5f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    g.setColour (accent.brighter (0.2f));
    g.fillPath (pointer);
}

BassicsEditor::BassicsEditor (BassicsProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&laf);

    static const char* ids[]   = { "tone", "decay", "pick", "slap", "sub", "mute", "drive", "volume" };
    static const char* names[] = { "TONE", "DECAY", "PICK POS", "SLAP", "SUB", "MUTE", "DRIVE", "VOLUME" };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedItemIndex (proc.getCurrentProgram(), juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    keyboard.setAvailableRange (24, 72);
    keyboard.setLowestVisibleKey (24);
    keyboard.setKeyWidth (24.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent.withAlpha (0.85f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe9dccf));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff1a1410));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff3a2c22));
    addAndMakeVisible (keyboard);

    setSize (760, 430);
}

BassicsEditor::~BassicsEditor() { setLookAndFeel (nullptr); }

void BassicsEditor::stepPreset (int delta)
{
    const int n = proc.getNumPrograms();
    const int next = (proc.getCurrentProgram() + delta + n) % n;
    presetBox.setSelectedItemIndex (next, juce::sendNotificationSync);
}

void BassicsEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (36.0f, juce::Font::bold)));
    g.drawText ("BASSICS", 28, 14, 300, 44, juce::Justification::centredLeft);

    g.setColour (accentLo.brighter (0.4f));
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("DISCO  \xe2\x80\xa2  FUNK  \xe2\x80\xa2  LOW END", 30, 52, 300, 16, juce::Justification::centredLeft);

    g.setColour (accentLo);
    g.fillRect (28, 76, getWidth() - 56, 2);

    g.setColour (panel);
    g.fillRoundedRectangle (20.0f, 92.0f, (float) getWidth() - 40.0f, 200.0f, 12.0f);

    g.setColour (accentLo.withAlpha (0.6f));
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("click or drag on the keys to play", 0, getHeight() - 22, getWidth(), 16, juce::Justification::centred);
}

void BassicsEditor::resized()
{
    auto area = getLocalBounds();

    auto header = area.removeFromTop (76).reduced (28, 20);
    nextButton.setBounds (header.removeFromRight (34));
    header.removeFromRight (6);
    presetBox.setBounds (header.removeFromRight (190));
    header.removeFromRight (6);
    prevButton.setBounds (header.removeFromRight (34));

    auto row = juce::Rectangle<int> (20, 92, getWidth() - 40, 200).reduced (6, 10);
    const int cw = row.getWidth() / 8;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto cell = row.removeFromLeft (cw);
        knobs[i].label.setBounds (cell.removeFromTop (20));
        knobs[i].slider.setBounds (cell);
    }

    const int kw = 29 * 24;
    keyboard.setBounds ((getWidth() - kw) / 2, 312, kw, 92);
}
