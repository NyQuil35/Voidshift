#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Palette: deep indigo base, plasma violet + ice cyan as the two voices,
// signal coral reserved for glitch hits.
namespace Pal
{
    inline const juce::Colour bg0    { 0xff060717 };
    inline const juce::Colour bg1    { 0xff0e1133 };
    inline const juce::Colour panel  { 0xff101440 };
    inline const juce::Colour edge   { 0xff3b41a6 };
    inline const juce::Colour track  { 0xff23286b };
    inline const juce::Colour violet { 0xff8a63ff };
    inline const juce::Colour cyan   { 0xff4de8ff };
    inline const juce::Colour coral  { 0xffff5c7a };
    inline const juce::Colour amber  { 0xffffb84d };
    inline const juce::Colour ice    { 0xffe9f4ff };
    inline const juce::Colour text   { 0xffaeb6ec };
    inline const juce::Colour dim    { 0xff626aa8 };
}

//==============================================================================
class VoidLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VoidLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool highlighted, bool down) override;

    static juce::Font font (float height, bool bold = false);
    static juce::Path chamfer (juce::Rectangle<float> r, float cut);
};

//==============================================================================
// Live waveform, 16-step glitch history and output meters.
class ScopeView : public juce::Component, private juce::Timer
{
public:
    explicit ScopeView (VoidShiftProcessor& p);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    VoidShiftProcessor& proc;
    std::array<float, VoidShiftProcessor::scopeSize> local {};
    float flash = 0.0f;
    int   lastTrigger = 0;
    float lvl[2] = { 0.0f, 0.0f };
    juce::Random rng;
};

//==============================================================================
class VoidShiftEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoidShiftEditor (VoidShiftProcessor&);
    ~VoidShiftEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setPitchPreset (float semitones);
    float scale() const { return (float) getWidth() / 900.0f; }
    juce::Rectangle<float> R (float x, float y, float w, float h) const;
    void drawPanel (juce::Graphics&, juce::Rectangle<float>, const juce::String& title);
    void drawKnobLabel (juce::Graphics&, const juce::Slider&, const juce::String&);

    VoidShiftProcessor& proc;
    VoidLookAndFeel laf;

    juce::Slider pitch, formant, mix, chance, rate, crush, decim, gain;
    juce::ToggleButton bStutter, bReverse, bTape, bGate;
    juce::TextButton chip24, chip12, chip7, chip0;
    ScopeView scope;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SA> aPitch, aFormant, aMix, aChance, aRate, aCrush, aDecim, aGain;
    std::unique_ptr<BA> aStutter, aReverse, aTape, aGate;

    float flash = 0.0f;
    int   lastTrigger = 0;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoidShiftEditor)
};
