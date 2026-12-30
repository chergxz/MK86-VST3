#include "PluginEditor.h"

namespace
{
const juce::Colour kBg      = juce::Colour::fromRGB(11, 11, 16);
const juce::Colour kCard    = juce::Colour::fromRGB(20, 20, 28);
const juce::Colour kBorder  = juce::Colour::fromRGB(42, 42, 56);
const juce::Colour kRed     = juce::Colour::fromRGB(255, 42, 85);
const juce::Colour kCyan    = juce::Colour::fromRGB(0, 229, 255);
const juce::Colour kPurple  = juce::Colour::fromRGB(168, 85, 247);
const juce::Colour kText    = juce::Colour::fromRGB(235, 235, 245);
const juce::Colour kSubText = juce::Colour::fromRGB(145, 145, 165);
}

MK86LookAndFeel::MK86LookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour::fromRGB(26, 26, 36));
    setColour(juce::ComboBox::textColourId, kText);
    setColour(juce::ComboBox::outlineColourId, kBorder);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour::fromRGB(22, 22, 30));
    setColour(juce::PopupMenu::textColourId, kText);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kRed);
    setColour(juce::TextButton::buttonColourId, juce::Colour::fromRGB(28, 28, 38));
    setColour(juce::TextButton::textColourOffId, kText);
    setColour(juce::ToggleButton::tickColourId, kCyan);
    setColour(juce::ToggleButton::textColourId, kText);
}

void MK86LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);

    // Background track
    juce::Path bgArc;
    bgArc.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f,
                        0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour::fromRGB(36, 36, 48));
    g.strokePath(bgArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    juce::Path valArc;
    valArc.addCentredArc(centre.x, centre.y, radius - 3.0f, radius - 3.0f,
                         0.0f, rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(valArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Inner knob body
    float innerR = radius - 9.0f;
    g.setColour(juce::Colour::fromRGB(26, 26, 36));
    g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(kBorder);
    g.drawEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    // Pointer line
    juce::Path p;
    p.addRectangle(-1.5f, -innerR + 2.0f, 3.0f, innerR * 0.52f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(kText);
    g.fillPath(p);
}

MK86AudioProcessorEditor::MK86AudioProcessorEditor(MK86AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lnf);
    setSize(820, 500);

    auto setupBtn = [this](juce::TextButton& b, int idx)
    {
        addAndMakeVisible(b);
        b.onClick = [this, idx]() { audioProcessor.loadStylePreset(idx); };
    };
    setupBtn(btnMadk1d, 0);
    setupBtn(btnTewiq, 1);
    setupBtn(btnCardin, 2);
    setupBtn(btnDoubles, 3);

    btnAutoMix.setColour(juce::TextButton::buttonColourId, kRed);
    btnAutoMix.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    btnAutoMix.onClick = [this]() { audioProcessor.startAutoMix(); };
    addAndMakeVisible(btnAutoMix);

    // Row 1: Dynamics & Base
    setupKnob(kInput,    "inputGain",  "VOLTAGE",   " dB", kCyan);
    setupKnob(kGate,     "gateThresh", "GATE",      " dB", kCyan);
    setupKnob(kPressure, "pressure",   "PRESSURE",  "%",   kCyan);
    setupKnob(kDeEss,    "deEsser",    "DE-ESSER",  "%",   kCyan);

    // Row 2: SC Grit & Character
    setupKnob(kSat,      "saturation",  "SATURATE",  "%",  kRed);
    setupKnob(kOtt,      "hyperComp",   "HYPER OTT", "%",  kRed);
    setupKnob(kDrive,    "driveAmount", "OVERDRIVE", "%",  kRed);
    setupKnob(kCrush,    "bitcrush",    "BITCRUSH",  "%",  kRed);

    // Row 3: Space & Out
    setupKnob(kWidth,    "width",      "WIDTH",     "%",   kPurple);
    setupKnob(kReverb,   "reverbMix",  "REVERB",    "%",   kPurple);
    setupKnob(kDelay,    "delayMix",   "DELAY",     "%",   kPurple);
    setupKnob(kOutput,   "outputGain", "OUTPUT",    " dB", kCyan);

    // Combos & Toggle
    cbTone.addItemList({ "1: Clean SC", "2: madk1d", "3: Dark/Tewiq", "4: Hyper Air" }, 1);
    addAndMakeVisible(cbTone);
    attTone = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "toneMode", cbTone);

    cbDriveMode.addItemList({ "Drive: OFF", "Drive: Crunch", "Drive: Fuzz" }, 1);
    addAndMakeVisible(cbDriveMode);
    attDriveMode = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "driveMode", cbDriveMode);

    cbDelayDiv.addItemList({ "Delay: 1/4", "Delay: 1/8", "Delay: 1/8D", "Delay: 1/16" }, 1);
    addAndMakeVisible(cbDelayDiv);
    attDelayDiv = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "delayDiv", cbDelayDiv);

    addAndMakeVisible(tbPingPong);
    attPingPong = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "delayPingPong", tbPingPong);

    startTimerHz(30);
}

MK86AudioProcessorEditor::~MK86AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MK86AudioProcessorEditor::setupKnob(KnobUnit& k, const juce::String& paramId,
                                         const juce::String& text, const juce::String& suffix,
                                         juce::Colour accent)
{
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    k.slider.setTextValueSuffix(suffix);
    k.slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    k.slider.setColour(juce::Slider::textBoxTextColourId, kText);
    k.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(k.slider);

    k.label.setText(text, juce::dontSendNotification);
    k.label.setJustificationType(juce::Justification::centred);
    k.label.setColour(juce::Label::textColourId, kSubText);
    k.label.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    addAndMakeVisible(k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, paramId, k.slider);
}

void MK86AudioProcessorEditor::timerCallback()
{
    auto normDb = [](float db) { return juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f); };

    float inTarget  = normDb(audioProcessor.inputLevelDb.load());
    float outTarget = normDb(audioProcessor.outputLevelDb.load());
    float grTarget  = juce::jlimit(0.0f, 1.0f, audioProcessor.compGrDb.load() / 24.0f);

    meterIn  = std::max(inTarget,  meterIn  * 0.86f);
    meterOut = std::max(outTarget, meterOut * 0.86f);
    meterGr  = std::max(grTarget,  meterGr  * 0.86f);

    int st = audioProcessor.autoMixState.load();
    if (st == 1)
    {
        int pct = static_cast<int>(audioProcessor.autoMixProgress.load() * 100.0f);
        btnAutoMix.setButtonText("LISTENING... " + juce::String(pct) + "%");
    }
    else if (st == 2)
    {
        btnAutoMix.setButtonText("AUTO-MIX DONE!");
    }
    else
    {
        btnAutoMix.setButtonText("AUTO-MIX (2.5s)");
    }

    repaint();
}

void MK86AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBg);

    // Header bar
    g.setColour(kCard);
    g.fillRect(0, 0, getWidth(), 62);
    g.setColour(kBorder);
    g.drawLine(0.0f, 62.0f, static_cast<float>(getWidth()), 62.0f, 1.0f);

    g.setColour(kText);
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("MK86", 18, 10, 90, 26, juce::Justification::centredLeft);

    g.setColour(kRed);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("SC VOCAL CHAIN // VST3", 18, 36, 170, 16, juce::Justification::centredLeft);

    // Section cards
    auto drawCard = [&](int x, int y, int w, int h, const juce::String& title, juce::Colour accent)
    {
        g.setColour(kCard);
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(w), static_cast<float>(h), 10.0f);
        g.setColour(kBorder);
        g.drawRoundedRectangle(static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(w), static_cast<float>(h), 10.0f, 1.0f);
        g.setColour(accent);
        g.fillRect(x + 12, y + 10, 4, 14);
        g.setColour(kText);
        g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
        g.drawText(title, x + 22, y + 8, w - 30, 18, juce::Justification::centredLeft);
    };

    drawCard(16, 76, 480, 192, "BASE & DYNAMICS", kCyan);
    drawCard(16, 280, 480, 204, "SC GRIT & MADK1D DRIVE", kRed);
    drawCard(508, 76, 296, 408, "SPACE, WIDTH & METERS", kPurple);

    // Live vertical meters (IN / GR / OUT)
    auto drawMeter = [&](int x, int y, int w, int h, float val, juce::Colour col, const juce::String& lbl)
    {
        g.setColour(juce::Colour::fromRGB(14, 14, 20));
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y),
                               static_cast<float>(w), static_cast<float>(h), 4.0f);
        int fillH = static_cast<int>(val * static_cast<float>(h));
        g.setColour(col);
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y + h - fillH),
                               static_cast<float>(w), static_cast<float>(fillH), 4.0f);
        g.setColour(kSubText);
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(lbl, x - 6, y + h + 4, w + 12, 14, juce::Justification::centred);
    };

    drawMeter(536, 366, 22, 92, meterIn,  kCyan,   "IN");
    drawMeter(578, 366, 22, 92, meterGr,  kRed,    "GR");
    drawMeter(620, 366, 22, 92, meterOut, kPurple, "OUT");
}

void MK86AudioProcessorEditor::resized()
{
    // Top bar presets & Auto-Mix
    btnMadk1d.setBounds(190, 16, 86, 30);
    btnTewiq.setBounds(284, 16, 76, 30);
    btnCardin.setBounds(368, 16, 98, 30);
    btnDoubles.setBounds(474, 16, 86, 30);
    btnAutoMix.setBounds(644, 14, 160, 34);

    auto placeKnob = [](KnobUnit& k, int x, int y)
    {
        k.label.setBounds(x, y, 96, 16);
        k.slider.setBounds(x + 4, y + 16, 88, 92);
    };

    // Card 1: Base & Dynamics
    placeKnob(kInput,    30,  108);
    placeKnob(kGate,     144, 108);
    placeKnob(kPressure, 258, 108);
    placeKnob(kDeEss,    372, 108);
    cbTone.setBounds(30, 226, 210, 28);

    // Card 2: SC Grit & Drive
    placeKnob(kSat,   30,  312);
    placeKnob(kOtt,   144, 312);
    placeKnob(kDrive, 258, 312);
    placeKnob(kCrush, 372, 312);
    cbDriveMode.setBounds(30, 438, 210, 28);

    // Card 3: Space & Out
    placeKnob(kWidth,  526, 108);
    placeKnob(kReverb, 672, 108);
    placeKnob(kDelay,  526, 224);
    placeKnob(kOutput, 672, 224);

    cbDelayDiv.setBounds(668, 366, 120, 28);
    tbPingPong.setBounds(668, 404, 120, 26);
}
