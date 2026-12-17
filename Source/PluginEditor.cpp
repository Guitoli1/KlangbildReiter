#include "PluginEditor.h"

using namespace vintage;

namespace
{
juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }
const juce::Colour amber { 0xffe7b45a }, sky { 0xff8cc4ec }, screenBg { 0xff101418 };
juce::String dbText (float v) { return (v > 0.05f ? "+" : "") + juce::String (v, 1).replaceCharacter ('.', ',') + " dB"; }
}

ReiterAudioProcessorEditor::ReiterAudioProcessorEditor (ReiterAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    addKnob ("target", "ZIELPEGEL (DB)", u8 ("\xe2\x88\x92" "36|\xe2\x88\x92" "28|\xe2\x88\x92" "21|\xe2\x88\x92" "14|\xe2\x88\x92" "6"));
    addKnob ("speed", "TEMPO", "LANGSAM||||SCHNELL");
    addKnob ("up", "MAX. ANHEBEN", "0|3|6|9|12");
    addKnob ("down", "MAX. ABSENKEN", "0|3|6|9|12");
    addKnob ("pause", "PAUSE AB", u8 ("\xe2\x88\x92" "70|\xe2\x88\x92" "60|\xe2\x88\x92" "50|\xe2\x88\x92" "40|\xe2\x88\x92" "30"));
    addKnob ("offset", u8 ("\xc3\x9c" "BER DER MUSIK"), u8 ("\xe2\x88\x92" "12|\xe2\x88\x92" "6|0|+6|+12"));
    addKnob ("out", "AUSGANG (DB)", u8 ("\xe2\x88\x92" "12|\xe2\x88\x92" "6|0|+6|+12"));

    setupSwitch (voiceSwitch, "voice", "STIMME", "BREIT", lampAmber);
    setupSwitch (musicSwitch, "music", "AN", "AUS", lampGreen);
    addAndMakeVisible (view);
    addAndMakeVisible (fader);
    view.setInterceptsMouseClicks (false, false);
    fader.setInterceptsMouseClicks (false, false);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    rack::styleToggle (voiceSwitch);
    rack::styleToggle (musicSwitch);
    setSize (rackW, rackH);
    startTimerHz (30);
}

ReiterAudioProcessorEditor::~ReiterAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

ReiterAudioProcessorEditor::Knob& ReiterAudioProcessorEditor::addKnob (const juce::String& paramID, const juce::String& name, const juce::String& steps)
{
    auto k = std::make_unique<Knob>();
    k->name = name;
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    k->slider.setMouseDragSensitivity (220);
    if (steps.isNotEmpty())
        k->slider.getProperties().set ("stepLabels", steps);
    addAndMakeVisible (k->slider);
    k->attachment = std::make_unique<SliderAttachment> (proc.apvts, paramID, k->slider);
    if (auto* rp = proc.apvts.getParameter (paramID))
    {
        k->slider.setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
        k->slider.setTooltip (rp->getName (64));
    }
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void ReiterAudioProcessorEditor::setupSwitch (juce::ToggleButton& b, const juce::String& paramID,
                                              const juce::String& onText, const juce::String& offText, juce::Colour lamp)
{
    b.setButtonText ("x");
    b.getProperties().set ("onText", onText);
    b.getProperties().set ("offText", offText);
    b.getProperties().set ("lamp", (int) lamp.getARGB());
    addAndMakeVisible (b);
    buttonAttachments.push_back (std::make_unique<ButtonAttachment> (proc.apvts, paramID, b));
}

void ReiterAudioProcessorEditor::timerCallback()
{
    fader.gainDb = proc.gainNow.load();
    fader.paused = proc.paused.load();
    fader.repaint();
    view.repaint();
    const bool music = proc.apvts.getRawParameterValue ("music")->load() > 0.5f;
    knobs[5]->slider.setAlpha (music ? 1.0f : 0.45f);
    knobs[0]->slider.setAlpha (music && proc.musicActive.load() ? 0.6f : 1.0f);
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

//==============================================================================
void ReiterAudioProcessorEditor::RideView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (screenBg);
    g.fillRoundedRectangle (b, 4.0f);
    const auto inner = b.reduced (10.0f, 8.0f).withTrimmedLeft (30.0f);
    const auto top = inner.withHeight (inner.getHeight() * 0.66f);
    const auto bot = inner.withTrimmedTop (inner.getHeight() * 0.72f);
    auto yLvl = [top] (float d) { return top.getBottom() - (juce::jlimit (-54.0f, 0.0f, d) + 54.0f) / 54.0f * top.getHeight(); };
    auto yGain = [bot] (float d) { return bot.getCentreY() - juce::jlimit (-12.0f, 12.0f, d) / 12.0f * bot.getHeight() * 0.5f; };

    g.setFont (juce::FontOptions (10.0f));
    for (int d = 0; d >= -48; d -= 12)
    {
        const float y = yLvl ((float) d);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine ((int) y, top.getX(), top.getRight());
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.drawText (juce::String (d), juce::Rectangle<float> (b.getX() + 4.0f, y - 6.0f, 32.0f, 12.0f), juce::Justification::centredLeft);
    }
    for (int d : { 12, 0, -12 })
    {
        const float y = yGain ((float) d);
        g.setColour (juce::Colours::white.withAlpha (d == 0 ? 0.25f : 0.08f));
        g.drawHorizontalLine ((int) y, bot.getX(), bot.getRight());
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.drawText ((d > 0 ? "+" : "") + juce::String (d), juce::Rectangle<float> (b.getX() + 4.0f, y - 6.0f, 32.0f, 12.0f), juce::Justification::centredLeft);
    }

    const int p = proc.history.pos.load (std::memory_order_acquire);
    constexpr int H = decltype (proc.history)::size;
    auto xOf = [&inner] (int i) { return inner.getX() + (float) i / (float) (H - 1) * inner.getWidth(); };
    juce::Path in, out, tgt, gain;
    bool inStarted = false;
    for (int i = 0; i < H; ++i)
    {
        const float x = xOf (i);
        const float vi = proc.history.get (0, i, p), vo = proc.history.get (1, i, p), vg = proc.history.get (2, i, p), vt = proc.history.get (3, i, p);
        if (! inStarted) { in.startNewSubPath (x, yLvl (-54.0f)); inStarted = true; }
        in.lineTo (x, yLvl (vi));
        if (i == 0) { out.startNewSubPath (x, yLvl (vo)); tgt.startNewSubPath (x, yLvl (vt)); gain.startNewSubPath (x, yGain (vg)); }
        else        { out.lineTo (x, yLvl (vo)); tgt.lineTo (x, yLvl (vt)); gain.lineTo (x, yGain (vg)); }
    }
    in.lineTo (inner.getRight(), yLvl (-54.0f));
    in.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillPath (in);
    g.setColour (amber.withAlpha (0.8f));
    juce::Path dashed;
    const float dash[] = { 6.0f, 4.0f };
    juce::PathStrokeType (1.4f).createDashedStroke (dashed, tgt, dash, 2);
    g.fillPath (dashed);
    g.setColour (rack::silk);
    g.strokePath (out, juce::PathStrokeType (1.6f));
    g.setColour (sky);
    g.strokePath (gain, juce::PathStrokeType (2.0f));

    g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
    const auto leg = inner.withHeight (14.0f).translated (0.0f, -2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f)); g.drawText ("VORHER", leg, juce::Justification::topLeft);
    g.setColour (rack::silk);                              g.drawText ("NACHHER", leg.withTrimmedLeft (70.0f), juce::Justification::topLeft);
    g.setColour (amber);                                   g.drawText ("ZIEL", leg.withTrimmedLeft (148.0f), juce::Justification::topLeft);
    g.setColour (sky);                                     g.drawText ("FADER-FAHRT", bot.withHeight (14.0f).translated (0.0f, -16.0f), juce::Justification::topLeft);
    if (proc.musicActive.load())
    {
        g.setColour (amber);
        g.drawText (u8 ("MUSIK " ) + dbText (proc.musicNow.load()), leg, juce::Justification::topRight);
    }
}

void ReiterAudioProcessorEditor::FaderView::paint (juce::Graphics& g)
{
    shown += (gainDb - shown) * 0.5f;
    const auto b = getLocalBounds().toFloat();
    g.setColour (screenBg);
    g.fillRoundedRectangle (b, 4.0f);
    const auto track = b.reduced (0.0f, 26.0f).withTrimmedBottom (14.0f);
    const float cx = b.getCentreX() + 12.0f;
    auto yOf = [track] (float d) { return track.getCentreY() - juce::jlimit (-12.0f, 12.0f, d) / 12.0f * track.getHeight() * 0.5f; };
    // Schlitz und Skala
    g.setColour (juce::Colours::black);
    g.fillRoundedRectangle (cx - 3.0f, track.getY(), 6.0f, track.getHeight(), 3.0f);
    g.setFont (juce::FontOptions (10.0f));
    for (int d = 12; d >= -12; d -= 3)
    {
        const float y = yOf ((float) d);
        g.setColour (juce::Colours::white.withAlpha (d == 0 ? 0.7f : 0.35f));
        g.drawHorizontalLine ((int) y, cx - 22.0f, cx - 10.0f);
        if (d % 6 == 0)
            g.drawText ((d > 0 ? "+" : "") + juce::String (d), juce::Rectangle<float> (b.getX() + 4.0f, y - 6.0f, 34.0f, 12.0f), juce::Justification::centredRight);
    }
    // Faderkappe
    const auto cap = juce::Rectangle<float> (46.0f, 24.0f).withCentre ({ cx, yOf (shown) });
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (cap.translated (1.5f, 3.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d4cc), 0, cap.getY(), juce::Colour (0xff8c8880), 0, cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawHorizontalLine ((int) cap.getCentreY(), cap.getX() + 4.0f, cap.getRight() - 4.0f);
    g.setColour (paused ? juce::Colours::white.withAlpha (0.45f) : sky);
    g.setFont (juce::FontOptions (13.0f).withStyle ("Bold"));
    g.drawText (dbText (shown), b.withHeight (22.0f).translated (0.0f, 4.0f), juce::Justification::centred);
    g.setFont (juce::FontOptions (10.0f).withStyle ("Bold"));
    if (paused)
        g.drawText (u8 ("PAUSE \xc2\xb7 H\xc3\x84LT"), b.withTrimmedTop (b.getHeight() - 18.0f), juce::Justification::centred);
}

//==============================================================================
void ReiterAudioProcessorEditor::renderPanel()
{
    panelImage = rack::renderPanel (rackW, rackH, 41);
    juce::Graphics g (panelImage);
    const char* titles[] = { "VERLAUF \xc2\xb7 10 SEKUNDEN", "FADER", "REGELUNG", "ERKENNUNG", "MUSIK-BEZUG \xc2\xb7 SIDECHAIN" };
    for (size_t i = 0; i < sections.size(); ++i)
        rack::drawSection (g, sections[i], u8 (titles[i]), lnf);
    rack::drawBezel (g, viewBezel, 8.0f);
    rack::drawBezel (g, faderBezel, 8.0f);
    for (auto& k : knobs)
        rack::drawKnobLabel (g, k->slider, k->name, lnf, 11.0f);
    rack::drawLabel (g, "DETEKTOR", switchLabels[0].toFloat(), lnf, 11.0f, juce::Justification::centredLeft);
    rack::drawLabel (g, u8 ("ZIEL = MUSIK +"), switchLabels[1].toFloat(), lnf, 11.0f, juce::Justification::centredLeft);
    rack::drawNameplate (g, nameplate, "REITER", rack::u8 ("AUTOMATISCHER PEGEL-REITER"), lnf);
    rack::drawLabel (g, "PROGRAMM", presetBox.getBounds().toFloat().withY ((float) presetBox.getY() - 16.0f).withHeight (14.0f), lnf, 11.0f, juce::Justification::centredLeft);
    rack::drawTypeTag (g, rack::u8 ("TYP KB-91  \xc2\xb7  NR. 1311"), tagArea, lnf);
}

void ReiterAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.drawImageAt (panelImage, 0, 0);
}

void ReiterAudioProcessorEditor::resized()
{
    const int top = 30, bottom = rackH - 34;
    const int topH = 300;
    sections[0] = { 72, top, 910, topH };
    sections[1] = { 994, top, 156, topH };
    const int ry = top + topH + 18, rh = bottom - ry;
    sections[2] = { 72, ry, 470, rh };
    sections[3] = { 554, ry, 300, rh };
    sections[4] = { 866, ry, 284, rh };

    viewBezel = sections[0].reduced (14).withTrimmedTop (20);
    view.setBounds (viewBezel.reduced (8));
    faderBezel = sections[1].reduced (14).withTrimmedTop (20);
    fader.setBounds (faderBezel.reduced (8));

    const int ky = ry + 30 + 64;
    for (int k = 0; k < 4; ++k)
        knobs[(size_t) k]->slider.setBounds (juce::Rectangle<int> (104, 104).withCentre ({ sections[2].getX() + 60 + k * 116, ky }));
    knobs[4]->slider.setBounds (juce::Rectangle<int> (104, 104).withCentre ({ sections[3].getX() + 70, ky }));
    switchLabels[0] = { sections[3].getX() + 140, ry + 50, 150, 14 };
    voiceSwitch.setBounds (sections[3].getX() + 140, ry + 68, 150, 40);
    switchLabels[1] = { sections[4].getX() + 16, ry + 50, 170, 14 };
    musicSwitch.setBounds (sections[4].getX() + 16, ry + 68, 150, 40);
    knobs[5]->slider.setBounds (juce::Rectangle<int> (96, 96).withCentre ({ sections[4].getRight() - 60, ky }));

    const int colX = 1166, colW = rackW - 56 - 16 - colX;
    nameplate = { colX, top - 8, colW, 88 };
    presetBox.setBounds (colX, top + 112, colW, 28);
    knobs[6]->slider.setBounds (juce::Rectangle<int> (110, 110).withCentre ({ colX + colW / 2, top + 250 }));
    tagArea = { colX - 60, rackH - 28, colW + 60, 16 };
    renderPanel();
}
