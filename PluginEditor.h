#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MK86LookAndFeel : public juce::LookAndFeel_V4
{
public:
    MK86LookAndFeel();
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;
};

class MK86AudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit MK86AudioProcessorEditor(MK86AudioProcessor&);
    ~MK86AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MK86AudioProcessor& audioProcessor;
    MK86LookAndFeel lnf;

    struct KnobUnit
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob(KnobUnit& k, const juce::String& paramId, const juce::String& text,
                   const juce::String& suffix, juce::Colour accent);

    // Preset & Auto-Mix controls
    juce::TextButton btnMadk1d { "madk1d" };
    juce::TextButton btnTewiq { "tewiq" };
    juce::TextButton btnCardin { "cardinparis" };
    juce::TextButton btnDoubles { "DOUBLES" };
    juce::TextButton btnAutoMix { "AUTO-MIX (2.5s)" };

    // Knobs
    KnobUnit kInput, kGate, kPressure, kDeEss;
    KnobUnit kSat, kOtt, kDrive, kCrush;
    KnobUnit kWidth, kReverb, kDelay, kOutput;

    // Dropdowns & Toggles
    juce::ComboBox cbTone, cbDriveMode, cbDelayDiv;
    juce::ToggleButton tbPingPong { "PING-PONG" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attTone, attDriveMode, attDelayDiv;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attPingPong;

    float meterIn = 0.0f, meterOut = 0.0f, meterGr = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MK86AudioProcessorEditor)
};
