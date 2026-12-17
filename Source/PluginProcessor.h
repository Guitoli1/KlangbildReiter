#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "MixDsp.h"

// Klangbild Reiter: fährt den Pegel automatisch wie ein Toningenieur am Fader –
// leise Stellen hoch, laute runter, Atmer und Pausen bleiben, wo sie sind.
class ReiterAudioProcessor : public juce::AudioProcessor
{
public:
    ReiterAudioProcessor();
    ~ReiterAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Klangbild Reiter"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };
    static const std::vector<Preset>& presets();
    int getNumPrograms() override { return (int) presets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Anzeige: Eingangspegel, Ausgangspegel, Verstärkung, Zielpegel (alle dB), etwa alle 25 ms
    mixdsp::History<400, 4> history;
    std::atomic<float> gainNow { 0 }, targetNow { -18 }, musicNow { -100 };
    std::atomic<bool> paused { false }, musicActive { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    mixdsp::Biquad hpV, lpV, hpB, hpM;
    float powV = 0, powIn = 0, powM = 0, powOut = 0, gainDb = 0, curGain = 1.0f;
    float detCoef = 0.001f, musCoef = 0.001f, outCoef = 0.001f;
    int chunkPos = 0, histPos = 0, histEvery = 1200;
    double sr = 48000.0;
    int currentProgram = 0;
    juce::SmoothedValue<float> smOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReiterAudioProcessor)
};
