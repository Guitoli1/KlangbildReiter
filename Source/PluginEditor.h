#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "VintageUI.h"
#include "RackStyle.h"

class ReiterAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ReiterAudioProcessorEditor (ReiterAudioProcessor&);
    ~ReiterAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    // Verlauf der letzten 10 Sekunden: oben Pegel vorher/nachher und Ziel, unten die Fader-Fahrt
    struct RideView : public juce::Component
    {
        explicit RideView (ReiterAudioProcessor& p) : proc (p) {}
        ReiterAudioProcessor& proc;
        void paint (juce::Graphics&) override;
    };
    // Motorfader: zeigt, wo der Reiter gerade steht
    struct FaderView : public juce::Component
    {
        float gainDb = 0, shown = 0; bool paused = false;
        void paint (juce::Graphics&) override;
    };

    struct Knob { juce::Slider slider; juce::String name; std::unique_ptr<SliderAttachment> attachment; };
    Knob& addKnob (const juce::String& paramID, const juce::String& name, const juce::String& steps = {});
    void setupSwitch (juce::ToggleButton& b, const juce::String& paramID, const juce::String& onText, const juce::String& offText, juce::Colour lamp);
    void timerCallback() override;
    void renderPanel();

    ReiterAudioProcessor& proc;
    RackLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    juce::ToggleButton voiceSwitch, musicSwitch;
    RideView view { proc };
    FaderView fader;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    juce::ComboBox presetBox;

    static constexpr int rackW = 1400, rackH = 560;
    juce::Rectangle<int> nameplate, viewBezel, faderBezel, tagArea;
    std::array<juce::Rectangle<int>, 5> sections;
    std::array<juce::Rectangle<int>, 2> switchLabels;
    juce::Image panelImage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReiterAudioProcessorEditor)
};
