#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ScaledEditor.h"

namespace
{
using APF = juce::AudioParameterFloat;
juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }
juce::AudioParameterFloatAttributes fmt (std::function<juce::String (float)> f)
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); })
                                                .withValueFromStringFunction ([] (const juce::String& s) { return s.replaceCharacter (',', '.').getFloatValue(); });
}
juce::AudioParameterFloatAttributes db() { return fmt ([] (float v) { return (v > 0 ? "+" : "") + juce::String (v, 1).replaceCharacter ('.', ',') + " dB"; }); }
constexpr int chunk = 16;
}

juce::AudioProcessorValueTreeState::ParameterLayout ReiterAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<APF> (juce::ParameterID { "target", 1 }, "Zielpegel", juce::NormalisableRange<float> (-36.0f, -6.0f, 0.1f), -18.0f, db()));
    l.add (std::make_unique<APF> (juce::ParameterID { "up", 1 }, "Max. anheben", juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 6.0f, db()));
    l.add (std::make_unique<APF> (juce::ParameterID { "down", 1 }, "Max. absenken", juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 6.0f, db()));
    l.add (std::make_unique<APF> (juce::ParameterID { "speed", 1 }, "Tempo", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
                                  fmt ([] (float v) { return juce::String (juce::roundToInt (2000.0 * std::pow (0.03, v * 0.01))) + " ms"; })));
    l.add (std::make_unique<APF> (juce::ParameterID { "pause", 1 }, "Pausenschwelle", juce::NormalisableRange<float> (-70.0f, -30.0f, 0.1f), -50.0f, db()));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "voice", 1 }, "Detektor Stimme", true));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "music", 1 }, "Musik-Bezug (Sidechain)", false));
    l.add (std::make_unique<APF> (juce::ParameterID { "offset", 1 }, u8 ("\xc3\x9c" "ber der Musik"), juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 3.0f, db()));
    l.add (std::make_unique<APF> (juce::ParameterID { "out", 1 }, "Ausgang", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, db()));
    return l;
}

const std::vector<ReiterAudioProcessor::Preset>& ReiterAudioProcessor::presets()
{
    auto P = [] (const char* n, float target, float up, float down, float speed, float pause, bool voice, bool music, float offset)
    {
        return Preset { n, { { "target", target }, { "up", up }, { "down", down }, { "speed", speed }, { "pause", pause },
                             { "voice", voice ? 1.0f : 0.0f }, { "music", music ? 1.0f : 0.0f }, { "offset", offset }, { "out", 0.0f } } };
    };
    //                                                       ziel  hoch runter tempo pause stimme musik offset
    static const std::vector<Preset> p = {
        P ("Gesang \xe2\x80\x93 Standard",                     -18,  6,   6,   50,  -50, true,  false, 3),
        P ("Gesang \xe2\x80\x93 Ballade, sanft",               -18,  4,   4,   30,  -52, true,  false, 3),
        P ("Gesang \xe2\x80\x93 Soul & Blues, lebendig",       -18,  5,   7,   45,  -48, true,  false, 3),
        P ("Rap & schnelle Passagen",                          -17,  6,   6,   75,  -48, true,  false, 3),
        P ("Sprache \xe2\x80\x93 Podcast & Moderation",        -20,  9,   6,   60,  -46, true,  false, 3),
        P ("Gesang \xc3\xbc" "ber der Musik (Sidechain)",      -18,  6,   6,   50,  -50, true,  true,  3),
        P ("Bass \xe2\x80\x93 gleichm\xc3\xa4\xc3\x9fig",      -16,  4,   5,   55,  -55, false, false, 0),
        P ("Akustikgitarre",                                   -19,  4,   5,   40,  -55, false, false, 0),
        P ("Bl\xc3\xa4ser & Solo-Instrument",                  -18,  5,   6,   45,  -52, false, false, 0),
    };
    return p;
}

void ReiterAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size()))
        return;
    currentProgram = index;
    for (auto& [id, v] : presets()[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
}

const juce::String ReiterAudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) presets().size()) ? u8 (presets()[(size_t) index].name) : juce::String();
}

ReiterAudioProcessor::ReiterAudioProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                                       .withInput  ("Musik (Sidechain)", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KlangbildReiter", createLayout())
{
}

bool ReiterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    if (in != out && ! (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo()))
        return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void ReiterAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    hpV.set (sr, 100.0, 0.707, mixdsp::Biquad::highPass);
    lpV.set (sr, 6000.0, 0.707, mixdsp::Biquad::lowPass);
    hpB.set (sr, 40.0, 0.707, mixdsp::Biquad::highPass);
    hpM.set (sr, 60.0, 0.707, mixdsp::Biquad::highPass);
    for (auto* b : { &hpV, &lpV, &hpB, &hpM }) b->reset();
    detCoef = mixdsp::coefFor (0.12, sr);   // Pegelmessung über etwa eine Silbe
    musCoef = mixdsp::coefFor (0.4, sr);
    outCoef = mixdsp::coefFor (0.12, sr);
    powV = powIn = powM = powOut = 0;
    gainDb = 0; curGain = 1.0f;
    chunkPos = histPos = 0;
    histEvery = juce::jmax (1, (int) (sr * 0.025));
    smOut.reset (sr, 0.03);
    smOut.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out")->load()));
}

void ReiterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto main = getBusBuffer (buffer, false, 0);
    const int n = buffer.getNumSamples();
    const int inCh = getMainBusNumInputChannels(), outCh = juce::jmin (2, main.getNumChannels());
    if (n == 0 || outCh == 0) return;
    if (inCh == 1 && outCh == 2) main.copyFrom (1, 0, main, 0, 0, n);

    const float* scL = nullptr; const float* scR = nullptr;
    if (getBusCount (true) > 1 && getBus (true, 1) != nullptr && getBus (true, 1)->isEnabled())
    {
        auto sc = getBusBuffer (buffer, true, 1);
        if (sc.getNumChannels() > 0) { scL = sc.getReadPointer (0); scR = sc.getNumChannels() > 1 ? sc.getReadPointer (1) : scL; }
    }

    auto pv = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float target = pv ("target"), up = pv ("up"), down = pv ("down"), pause = pv ("pause"), offset = pv ("offset");
    const bool voice = pv ("voice") > 0.5f, useMusic = pv ("music") > 0.5f && scL != nullptr;
    const double tau = 2.0 * std::pow (0.03, pv ("speed") * 0.01);
    const float rideCoef = mixdsp::coefFor (tau / (double) chunk, sr);   // pro Block von 16 Samples
    smOut.setTargetValue (juce::Decibels::decibelsToGain (pv ("out")));

    float* L = main.getWritePointer (0);
    float* R = outCh > 1 ? main.getWritePointer (1) : nullptr;
    float effTarget = target;
    bool isPaused = false;
    for (int i0 = 0; i0 < n; i0 += chunk)
    {
        const int len = juce::jmin (chunk, n - i0);
        // 1) Messen
        for (int i = i0; i < i0 + len; ++i)
        {
            const float m = R != nullptr ? 0.5f * (L[i] + R[i]) : L[i];
            const float d = voice ? lpV.process (hpV.process (m)) : hpB.process (m);
            powV += (d * d - powV) * detCoef;
            powIn += (m * m - powIn) * outCoef;
            if (scL != nullptr)
            {
                const float s = hpM.process (0.5f * (scL[i] + scR[i]));
                powM += (s * s - powM) * musCoef;
            }
        }
        const float lvl = mixdsp::toDb (powV), mus = mixdsp::toDb (powM);
        // 2) Ziel: fest oder knapp über der Musik
        effTarget = target;
        if (useMusic && mus > pause) effTarget = juce::jlimit (-40.0f, -3.0f, mus + offset);
        // 3) In Pausen und bei Atmern nicht hochziehen – Verstärkung hält
        isPaused = lvl < pause;
        if (! isPaused)
        {
            const float want = juce::jlimit (-down, up, effTarget - lvl);
            gainDb += (want - gainDb) * rideCoef;
        }
        const float g1 = juce::Decibels::decibelsToGain (gainDb);
        // 4) Anwenden, innerhalb des Blocks linear überblenden
        for (int i = i0; i < i0 + len; ++i)
        {
            const float t = (float) (i - i0 + 1) / (float) len;
            const float g = (curGain + (g1 - curGain) * t) * smOut.getNextValue();
            L[i] *= g;
            if (R != nullptr) R[i] *= g;
            const float o = R != nullptr ? 0.5f * (L[i] + R[i]) : L[i];
            const float od = o;
            powOut += (od * od - powOut) * outCoef;
            if (++histPos >= histEvery)
            {
                histPos = 0;
                history.push ({ mixdsp::toDb (powIn), isPaused ? -100.0f : mixdsp::toDb (powOut), gainDb, effTarget });
            }
        }
        curGain = g1;
    }
    gainNow.store (gainDb);
    targetNow.store (effTarget);
    musicNow.store (scL != nullptr ? mixdsp::toDb (powM) : -100.0f);
    musicActive.store (useMusic);
    paused.store (isPaused);
}

void ReiterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ReiterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) tree.getProperty ("program", 0));
    apvts.replaceState (tree);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->convertTo0to1 (rp->convertFrom0to1 (rp->getValue())));
}

juce::AudioProcessorEditor* ReiterAudioProcessor::createEditor()
{
#ifdef KB_EMBEDDED
    return new ReiterAudioProcessorEditor (*this);
#else
    return new kb::ScaledEditor (*this, new ReiterAudioProcessorEditor (*this));
#endif
}

#ifndef KB_EMBEDDED
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ReiterAudioProcessor(); }
#endif
