#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace sourui
{
const juce::Colour yellow     { 0xffffd60a };
const juce::Colour yellowLite { 0xfffff27a };
const juce::Colour pink       { 0xffff3ea5 };
const juce::Colour hotPink    { 0xffff0080 };
const juce::Colour deepPink   { 0xffb0005c };
const juce::Colour ink        { 0xff2a0a1e };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

// Animated cosmic window that reacts to the output level.
class Cosmos : public juce::Component, private juce::Timer
{
public:
    explicit Cosmos (SourstringsProcessor& p);
    void paint (juce::Graphics&) override;
    void setWeirdness (float w) { weirdness = w; }
private:
    void timerCallback() override;
    SourstringsProcessor& proc;
    struct Star { float x, y, z; };
    std::vector<Star> stars;
    float level = 0, phase = 0, weirdness = 0;
    juce::Random rnd;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};
} // namespace sourui

class SourstringsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SourstringsEditor (SourstringsProcessor&);
    ~SourstringsEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void stepEffect (int delta);
    void setEffect (int index);
    int currentEffect() const;

    SourstringsProcessor& proc;
    sourui::LookAndFeel lnf;
    sourui::Cosmos cosmos;
    juce::ComboBox effectBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, randBtn { "RANDOM" };
    juce::ToggleButton freezeBtn { "FREEZE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> effectAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAtt;
    juce::OwnedArray<sourui::Knob> knobs;
    juce::Rectangle<int> displayArea, meterArea;
    int shownEffect = -1;
    juce::Random rnd;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SourstringsEditor)
};
