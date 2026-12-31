#include "PluginEditor.h"

#include <cmath>

namespace
{
juce::String resolveCrossPlatformMonoFont()
{
    const auto available = juce::Font::findAllTypefaceNames();
    const juce::StringArray preferred { "JetBrains Mono", "SF Mono", "Consolas", "Menlo", "Monaco", "Courier New" };
    for (const auto& name : preferred)
    {
        if (available.contains (name))
            return name;
    }
    return juce::Font::getDefaultMonospacedFontName();
}
} // namespace

//==============================================================================
// KanagawaConsoleLookAndFeel (Flat Matte Vector, Zero Neon / Zero Glow)
//==============================================================================
KanagawaConsoleLookAndFeel::KanagawaConsoleLookAndFeel()
    : monoTypefaceName (resolveCrossPlatformMonoFont())
{
    setColour (juce::ComboBox::backgroundColourId, kanagawa::kSumiInk0);
    setColour (juce::ComboBox::outlineColourId, kanagawa::kSumiInk4);
    setColour (juce::ComboBox::textColourId, kanagawa::kFujiWhite);
    setColour (juce::ComboBox::arrowColourId, kanagawa::kFujiGray);

    setColour (juce::PopupMenu::backgroundColourId, kanagawa::kSumiInk0);
    setColour (juce::PopupMenu::textColourId, kanagawa::kFujiWhite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kanagawa::kSumiInk1);
    setColour (juce::PopupMenu::highlightedTextColourId, kanagawa::kCarpYellow);
}

juce::Font KanagawaConsoleLookAndFeel::makeMonoFont (float size, bool bold) const
{
    auto options = juce::FontOptions (monoTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (options);
}

void KanagawaConsoleLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                   int x, int y, int width, int height,
                                                   float sliderPosProportional,
                                                   float rotaryStartAngle,
                                                   float rotaryEndAngle,
                                                   juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height));
    const float maxR = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const bool isLarge = (maxR >= 29.0f);

    const float tickOuterR = maxR - 1.5f;
    const float tickInnerR = tickOuterR - (isLarge ? 4.5f : 3.2f);
    const float capR       = tickInnerR - (isLarge ? 3.5f : 2.5f);
    const float angle      = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 11 radial vintage instrument tick marks around the outside
    constexpr int kNumTicks = 11;
    for (int i = 0; i < kNumTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (kNumTicks - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (a);
        const float cosA = -std::cos (a);
        const bool isActiveTick = (norm <= sliderPosProportional + 0.01f);

        g.setColour (isActiveTick ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
        const float inner = (i == 0 || i == kNumTicks - 1 || i == kNumTicks / 2) ? (tickInnerR - 1.0f) : tickInnerR;
        g.drawLine (centre.x + sinA * inner, centre.y + cosA * inner,
                    centre.x + sinA * tickOuterR, centre.y + cosA * tickOuterR,
                    1.0f);
    }

    // Matte dial cap (#16161D) with crisp 1px #54546D rim
    g.setColour (kanagawa::kSumiInk0);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (slider.isMouseOverOrDragging() ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // Thin matte active arc directly along the cap rim (no glow)
    if (sliderPosProportional > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, capR, capR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (kanagawa::kOniViolet);
        g.strokePath (valArc, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    // Sharp matte #957FB8 pointer needle / wedge
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);
    const float perpX = cosA;
    const float perpY = sinA;

    const float tipR   = capR - 1.0f;
    const float baseR  = capR * 0.42f;
    const float halfW  = isLarge ? 2.1f : 1.5f;

    juce::Path needle;
    needle.startNewSubPath (centre.x + sinA * tipR, centre.y + cosA * tipR);
    needle.lineTo (centre.x + sinA * baseR + perpX * halfW, centre.y + cosA * baseR + perpY * halfW);
    needle.lineTo (centre.x + sinA * baseR - perpX * halfW, centre.y + cosA * baseR - perpY * halfW);
    needle.closeSubPath();

    g.setColour (kanagawa::kOniViolet);
    g.fillPath (needle);

    // Numeric monospace readout centered in the dial cap
    g.setFont (makeMonoFont (isLarge ? 10.5f : 9.0f, false));
    g.setColour (slider.isMouseOverOrDragging() ? kanagawa::kFujiWhite : kanagawa::kFujiWhite.withAlpha (0.88f));

    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (static_cast<int> (centre.x - capR + 2.0f),
                                            static_cast<int> (centre.y - 7.0f),
                                            static_cast<int> ((capR - 2.0f) * 2.0f),
                                            14),
                      juce::Justification::centred, 1);
}

void KanagawaConsoleLookAndFeel::drawToggleButton (juce::Graphics& g,
                                                   juce::ToggleButton& button,
                                                   bool shouldDrawButtonAsHighlighted,
                                                   bool /*shouldDrawButtonAsDown*/)
{
    // Avionics recessed rectangular rocker toggle (fills matte #E6C384 when latched)
    const auto outer = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    // Recessed bezel housing
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (outer);
    g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
    g.drawRect (outer, 1.0f);

    const auto inner = outer.reduced (2.5f);
    if (on)
    {
        g.setColour (kanagawa::kCarpYellow);
        g.fillRect (inner);
        g.setColour (kanagawa::kSumiInk0);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kSumiInk1.brighter (0.05f) : kanagawa::kSumiInk1);
        g.fillRect (inner);
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.65f));
        g.drawRect (inner, 1.0f);
        g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray);
    }

    // Small rocker notch indicator bar on left
    const float notchX = inner.getX() + 5.0f;
    const float notchY = inner.getCentreY() - 4.0f;
    g.setColour (on ? kanagawa::kSumiInk0 : kanagawa::kSumiInk4);
    g.fillRect (notchX, notchY, 2.5f, 8.0f);

    auto font = makeMonoFont (10.5f, on);
    font.setExtraKerningFactor (0.12f);
    g.setFont (font);
    g.setColour (on ? kanagawa::kSumiInk0 : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(), inner.toNearestInt().withTrimmedLeft (8), juce::Justification::centred, 1);
}

void KanagawaConsoleLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                       juce::Button& button,
                                                       const juce::Colour& /*backgroundColour*/,
                                                       bool shouldDrawButtonAsHighlighted,
                                                       bool shouldDrawButtonAsDown)
{
    const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = button.getToggleState();

    if (toggled)
    {
        g.setColour (kanagawa::kOniViolet);
        g.fillRect (r);
        g.setColour (kanagawa::kOniViolet);
        g.drawRect (r, 1.0f);
    }
    else
    {
        g.setColour (shouldDrawButtonAsDown ? kanagawa::kSumiInk1 : kanagawa::kSumiInk0);
        g.fillRect (r);
        g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
        g.drawRect (r, 1.0f);
    }
}

void KanagawaConsoleLookAndFeel::drawButtonText (juce::Graphics& g,
                                                 juce::TextButton& button,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool /*shouldDrawButtonAsDown*/)
{
    const bool toggled = button.getToggleState();
    auto font = makeMonoFont (10.0f, toggled);
    font.setExtraKerningFactor (0.08f);
    g.setFont (font);
    g.setColour (toggled ? kanagawa::kSumiInk0 : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void KanagawaConsoleLookAndFeel::drawComboBox (juce::Graphics& g,
                                               int width, int height,
                                               bool /*isButtonDown*/,
                                               int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                               juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
    const bool hovered = box.isMouseOver() || box.isPopupActive();

    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (r);

    g.setColour (hovered ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
    g.drawRect (r, 1.0f);

    const float cx = static_cast<float> (width) - 11.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 3.5f, cy - 1.5f);
    arrow.lineTo (cx, cy + 2.0f);
    arrow.lineTo (cx + 3.5f, cy - 1.5f);

    g.setColour (hovered ? kanagawa::kFujiWhite : kanagawa::kFujiGray);
    g.strokePath (arrow, juce::PathStrokeType (1.1f));
}

void KanagawaConsoleLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (7, 1, box.getWidth() - 22, box.getHeight() - 2);
    label.setFont (makeMonoFont (10.5f));
    label.setColour (juce::Label::textColourId, kanagawa::kFujiWhite);
}

void KanagawaConsoleLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (kanagawa::kSumiInk0);
    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (0, 0, width, height, 1);
}

void KanagawaConsoleLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g,
                                                             const juce::Rectangle<int>& area,
                                                             const juce::String& sectionName)
{
    auto font = makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kFujiGray);
    g.drawFittedText (sectionName.toUpperCase(), area.reduced (8, 0), juce::Justification::centredLeft, 1);
}

void KanagawaConsoleLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
                                                    const juce::Rectangle<int>& area,
                                                    bool isSeparator,
                                                    bool isActive,
                                                    bool isHighlighted,
                                                    bool isTicked,
                                                    bool /*hasSubMenu*/,
                                                    const juce::String& text,
                                                    const juce::String& /*shortcutKeyText*/,
                                                    const juce::Drawable* /*icon*/,
                                                    const juce::Colour* /*textColourToUse*/)
{
    if (isSeparator)
    {
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.5f));
        g.fillRect (area.reduced (6, area.getHeight() / 2));
        return;
    }

    auto r = area.reduced (2, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (kanagawa::kSumiInk1);
        g.fillRect (r);
        g.setColour (kanagawa::kOniViolet);
        g.fillRect (r.removeFromLeft (2));
    }

    g.setFont (makeMonoFont (10.5f, isTicked));
    g.setColour (isTicked ? kanagawa::kCarpYellow : (isHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiWhite.withAlpha (0.85f)));
    g.drawFittedText (text, area.reduced (10, 0), juce::Justification::centredLeft, 1);
}

//==============================================================================
// SagCloudAudioProcessorEditor
//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&consoleLnf);
    setSize (kWidth, kCollapsedHeight);

    // --- Header Preset Browser (16 categorized presets + < > + SAVE / LOAD) ---
    prevPresetBtn.onClick = [this] { cyclePreset (-1); };
    nextPresetBtn.onClick = [this] { cyclePreset (1); };
    savePresetBtn.onClick = [this] { saveUserPreset(); };
    loadPresetBtn.onClick = [this] { loadUserPreset(); };

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);
    addAndMakeVisible (loadPresetBtn);

    tooltipMap[&prevPresetBtn] = "PREV // step to previous factory preset";
    tooltipMap[&nextPresetBtn] = "NEXT // step to next factory preset";
    tooltipMap[&presetBox]     = "PRESETS // 16 curated lo-fi tape & cloud patches";
    tooltipMap[&savePresetBtn] = "SAVE // export current state to XML preset";
    tooltipMap[&loadPresetBtn] = "LOAD // import saved XML preset from disk";

    const auto& presets = SagCloudAudioProcessor::getFactoryPresets();
    juce::String lastCategory;
    for (int i = 0; i < SagCloudAudioProcessor::kNumPresets; ++i)
    {
        const juce::String cat (presets[static_cast<size_t> (i)].category);
        if (cat != lastCategory)
        {
            if (i > 0)
                presetBox.addSeparator();
            presetBox.addSectionHeading (cat);
            lastCategory = cat;
        }
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);
    }

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.applyPreset (idx);
    };

    // --- Row 1: Primary Machined Dials ---
    setupDial (sagSlider,   sagLabel,   "[ SAG ]", 0.68, "SAG // loud hits drag pitch & choke battery", true);
    setupDial (cloudSlider, cloudLabel, "[ CLD ]", 0.22, "CLOUD // tonal granular halo locked to musical intervals", true);
    setupDial (driftSlider, driftLabel, "[ DRF ]", 0.58, "DRIFT // slow wow & flutter tape pitch wander", true);
    setupDial (murkSlider,  murkLabel,  "[ MRK ]", 0.62, "MURK // warm tape saturation & dark resonant low-pass", true);

    setupDrawerButton (sagDrawerBtn,   ActiveDrawer::Sag,   "SAG BAY // expand input trim, envelope, pitch & choke");
    setupDrawerButton (cloudDrawerBtn, ActiveDrawer::Cloud, "CLOUD BAY // expand grain size, density, intervals & freeze");
    setupDrawerButton (driftDrawerBtn, ActiveDrawer::Drift, "DRIFT BAY // expand independent wow & flutter rates");
    setupDrawerButton (murkDrawerBtn,  ActiveDrawer::Murk,  "MURK BAY // expand filter cutoff, Q, drive, grit & L/R offset");

    // --- Row 2: Utility Strip ---
    setupDial (mixSlider,      mixLabel,      "[ MIX ]", 0.85, "MIX // parallel wet/dry blend with unprocessed input", false);
    setupDial (feedbackSlider, feedbackLabel, "[ FBK ]", 0.24, "FEEDBACK // routes darkened output back into cloud & tape", false);
    setupDial (outputSlider,   outputLabel,   "[ OUT ]", 0.00, "OUTPUT // final trim before -0.5 dBFS soft safety limiter", false);

    halfTimeButton.setClickingTogglesState (true);
    addAndMakeVisible (halfTimeButton);
    tooltipMap[&halfTimeButton] = "HALF-TIME // 0.5x syrupy varispeed pitch-drop buffer";

    // --- SAG Drawer Controls ---
    setupDial (inputGainSlider,  inputGainLabel,  "IN GAIN",  0.0,  "IN GAIN // push quiet tracks harder into Sag or tame hot buses", false);
    setupDial (sagAttackSlider,  sagAttackLabel,  "ATTACK",   12.0, "ATTACK // how quickly loud transients pull pitch down", false);
    setupDial (sagReleaseSlider, sagReleaseLabel, "RELEASE",  240.0,"RELEASE // battery recovery time back to true pitch", false);
    setupDial (sagPitchSlider,   sagPitchLabel,   "PITCH",    65.0, "PITCH DEPTH // maximum downward pitch droop in cents", false);
    setupDial (sagChokeSlider,   sagChokeLabel,   "CHOKE",    0.50, "CHOKE // soft-knee voltage compression & saturation bite", false);

    // --- CLOUD Drawer Controls ---
    setupDial (cloudSizeSlider,    cloudSizeLabel,    "SIZE",    260.0, "GRAIN SIZE // length of each overlapping granular window", false);
    setupDial (cloudDensitySlider, cloudDensityLabel, "DENSITY", 6.0,   "DENSITY // active simultaneous granular read heads (1-6)", false);
    setupDial (cloudSpreadSlider,  cloudSpreadLabel,  "SPREAD",  0.65,  "SPREAD // stereo width of scattered tonal grains", false);

    cloudIntervalLabel.setText ("INTERVAL", juce::dontSendNotification);
    cloudIntervalLabel.setJustificationType (juce::Justification::centred);
    cloudIntervalLabel.setFont (consoleLnf.makeMonoFont (9.5f));
    cloudIntervalLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (cloudIntervalLabel);

    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    tooltipMap[&cloudIntervalBox] = "INTERVAL // locks grain pitch strictly to consonant intervals";

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    tooltipMap[&cloudFreezeButton] = "FREEZE // halts recording to loop current 1s buffer as a drone";

    // --- DRIFT Drawer Controls ---
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, "WOW RATE // speed of slow tape capstan pitch drift", false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, "WOW DEPTH // intensity of slow wow & random walk", false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, "FLUTTER RATE // speed of faster motor vibration wobble", false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, "FLUTTER DEPTH // intensity of high-rate tape flutter", false);

    // --- MURK Drawer Controls ---
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF", 12000.0,"CUTOFF // upper ceiling for the dark resonant low-pass", false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",  0.85,   "RESONANCE // filter peak emphasis at the cutoff edge", false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",  0.55,   "DRIVE // asymmetric tape saturation warmth & harmonics", false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",   0.35,   "GRIT // subtle upper-band sample-and-hold lo-fi dust", false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF",0.50,   "L/R OFFSET // analog component mismatch for organic width", false);

    // Hide drawer widgets initially
    updateDrawerVisibility();

    // --- Bind all APVTS Attachments ---
    auto& apvts = audioProcessor.getAPVTS();
    sagAttach      = std::make_unique<SliderAttach> (apvts, "sag",      sagSlider);
    cloudAttach    = std::make_unique<SliderAttach> (apvts, "cloud",    cloudSlider);
    driftAttach    = std::make_unique<SliderAttach> (apvts, "drift",    driftSlider);
    murkAttach     = std::make_unique<SliderAttach> (apvts, "murk",     murkSlider);
    mixAttach      = std::make_unique<SliderAttach> (apvts, "mix",      mixSlider);
    feedbackAttach = std::make_unique<SliderAttach> (apvts, "feedback", feedbackSlider);
    outputAttach   = std::make_unique<SliderAttach> (apvts, "output",   outputSlider);
    halfTimeAttach = std::make_unique<ButtonAttach> (apvts, "halftime", halfTimeButton);

    inputGainAttach  = std::make_unique<SliderAttach> (apvts, "inputGain",  inputGainSlider);
    sagAttackAttach  = std::make_unique<SliderAttach> (apvts, "sagAttack",  sagAttackSlider);
    sagReleaseAttach = std::make_unique<SliderAttach> (apvts, "sagRelease", sagReleaseSlider);
    sagPitchAttach   = std::make_unique<SliderAttach> (apvts, "sagPitch",   sagPitchSlider);
    sagChokeAttach   = std::make_unique<SliderAttach> (apvts, "sagChoke",   sagChokeSlider);

    cloudSizeAttach     = std::make_unique<SliderAttach> (apvts, "cloudSize",     cloudSizeSlider);
    cloudDensityAttach  = std::make_unique<SliderAttach> (apvts, "cloudDensity",  cloudDensitySlider);
    cloudIntervalAttach = std::make_unique<ComboAttach>  (apvts, "cloudInterval", cloudIntervalBox);
    cloudSpreadAttach   = std::make_unique<SliderAttach> (apvts, "cloudSpread",   cloudSpreadSlider);
    cloudFreezeAttach   = std::make_unique<ButtonAttach> (apvts, "cloudFreeze",   cloudFreezeButton);

    driftWowRateAttach      = std::make_unique<SliderAttach> (apvts, "driftWowRate",      driftWowRateSlider);
    driftWowDepthAttach     = std::make_unique<SliderAttach> (apvts, "driftWowDepth",     driftWowDepthSlider);
    driftFlutterRateAttach  = std::make_unique<SliderAttach> (apvts, "driftFlutterRate",  driftFlutterRateSlider);
    driftFlutterDepthAttach = std::make_unique<SliderAttach> (apvts, "driftFlutterDepth", driftFlutterDepthSlider);

    murkCutoffAttach   = std::make_unique<SliderAttach> (apvts, "murkCutoff",    murkCutoffSlider);
    murkResAttach      = std::make_unique<SliderAttach> (apvts, "murkResonance", murkResSlider);
    murkDriveAttach    = std::make_unique<SliderAttach> (apvts, "murkDrive",     murkDriveSlider);
    murkGritAttach     = std::make_unique<SliderAttach> (apvts, "murkGrit",      murkGritSlider);
    murkLrOffsetAttach = std::make_unique<SliderAttach> (apvts, "murkLrOffset",  murkLrOffsetSlider);

    scopeSamples.fill (0.0f);
    grainPos.fill (0.5f);
    grainAmp.fill (0.0f);
    blipBrightness.fill (0.0f);

    // Lightweight 30 Hz UI & radar timer
    startTimerHz (kTimerHz);
}

SagCloudAudioProcessorEditor::~SagCloudAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SagCloudAudioProcessorEditor::setupDial (juce::Slider& slider,
                                              juce::Label& label,
                                              const juce::String& text,
                                              double defaultVal,
                                              const juce::String& tooltipText,
                                              bool isLarge)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f,
                                true);
    slider.setDoubleClickReturnValue (true, defaultVal);
    addAndMakeVisible (slider);
    tooltipMap[&slider] = tooltipText;

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    auto font = consoleLnf.makeMonoFont (isLarge ? 10.5f : 9.5f, false);
    font.setExtraKerningFactor (0.12f);
    label.setFont (font);
    label.setColour (juce::Label::textColourId, isLarge ? kanagawa::kFujiWhite : kanagawa::kFujiGray);
    addAndMakeVisible (label);
}

void SagCloudAudioProcessorEditor::setupDrawerButton (juce::TextButton& btn,
                                                      ActiveDrawer target,
                                                      const juce::String& tooltipText)
{
    btn.onClick = [this, target] { toggleDrawer (target); };
    addAndMakeVisible (btn);
    tooltipMap[&btn] = tooltipText;
}

void SagCloudAudioProcessorEditor::toggleDrawer (ActiveDrawer target)
{
    activeDrawer = (activeDrawer == target) ? ActiveDrawer::None : target;

    sagDrawerBtn.setToggleState   (activeDrawer == ActiveDrawer::Sag,   juce::dontSendNotification);
    cloudDrawerBtn.setToggleState (activeDrawer == ActiveDrawer::Cloud, juce::dontSendNotification);
    driftDrawerBtn.setToggleState (activeDrawer == ActiveDrawer::Drift, juce::dontSendNotification);
    murkDrawerBtn.setToggleState  (activeDrawer == ActiveDrawer::Murk,  juce::dontSendNotification);

    sagDrawerBtn.setButtonText   (activeDrawer == ActiveDrawer::Sag   ? "-" : "+");
    cloudDrawerBtn.setButtonText (activeDrawer == ActiveDrawer::Cloud ? "-" : "+");
    driftDrawerBtn.setButtonText (activeDrawer == ActiveDrawer::Drift ? "-" : "+");
    murkDrawerBtn.setButtonText  (activeDrawer == ActiveDrawer::Murk  ? "-" : "+");

    updateDrawerVisibility();
    setSize (kWidth, activeDrawer == ActiveDrawer::None ? kCollapsedHeight : kExpandedHeight);
    repaint();
}

void SagCloudAudioProcessorEditor::updateDrawerVisibility()
{
    const bool showSag   = (activeDrawer == ActiveDrawer::Sag);
    const bool showCloud = (activeDrawer == ActiveDrawer::Cloud);
    const bool showDrift = (activeDrawer == ActiveDrawer::Drift);
    const bool showMurk  = (activeDrawer == ActiveDrawer::Murk);

    inputGainSlider.setVisible (showSag);   inputGainLabel.setVisible (showSag);
    sagAttackSlider.setVisible (showSag);   sagAttackLabel.setVisible (showSag);
    sagReleaseSlider.setVisible (showSag);  sagReleaseLabel.setVisible (showSag);
    sagPitchSlider.setVisible (showSag);    sagPitchLabel.setVisible (showSag);
    sagChokeSlider.setVisible (showSag);    sagChokeLabel.setVisible (showSag);

    cloudSizeSlider.setVisible (showCloud);    cloudSizeLabel.setVisible (showCloud);
    cloudDensitySlider.setVisible (showCloud); cloudDensityLabel.setVisible (showCloud);
    cloudSpreadSlider.setVisible (showCloud);  cloudSpreadLabel.setVisible (showCloud);
    cloudIntervalBox.setVisible (showCloud);   cloudIntervalLabel.setVisible (showCloud);
    cloudFreezeButton.setVisible (showCloud);

    driftWowRateSlider.setVisible (showDrift);      driftWowRateLabel.setVisible (showDrift);
    driftWowDepthSlider.setVisible (showDrift);     driftWowDepthLabel.setVisible (showDrift);
    driftFlutterRateSlider.setVisible (showDrift);  driftFlutterRateLabel.setVisible (showDrift);
    driftFlutterDepthSlider.setVisible (showDrift); driftFlutterDepthLabel.setVisible (showDrift);

    murkCutoffSlider.setVisible (showMurk);   murkCutoffLabel.setVisible (showMurk);
    murkResSlider.setVisible (showMurk);      murkResLabel.setVisible (showMurk);
    murkDriveSlider.setVisible (showMurk);    murkDriveLabel.setVisible (showMurk);
    murkGritSlider.setVisible (showMurk);     murkGritLabel.setVisible (showMurk);
    murkLrOffsetSlider.setVisible (showMurk); murkLrOffsetLabel.setVisible (showMurk);
}

void SagCloudAudioProcessorEditor::cyclePreset (int delta)
{
    int idx = audioProcessor.getCurrentProgram() + delta;
    if (idx < 0)
        idx = SagCloudAudioProcessor::kNumPresets - 1;
    else if (idx >= SagCloudAudioProcessor::kNumPresets)
        idx = 0;

    audioProcessor.applyPreset (idx);
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
}

juce::File SagCloudAudioProcessorEditor::getUserPresetDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("SAG_CLOUD_Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

void SagCloudAudioProcessorEditor::saveUserPreset()
{
    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Save SAG // CLOUD Preset",
        getUserPresetDirectory().getChildFile ("CustomPatch.xml"),
        "*.xml");

    activeFileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc)
                                    {
                                        auto file = fc.getResult();
                                        if (file != juce::File{})
                                            audioProcessor.savePresetToFile (file.withFileExtension (".xml"));
                                    });
}

void SagCloudAudioProcessorEditor::loadUserPreset()
{
    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Load SAG // CLOUD Preset",
        getUserPresetDirectory(),
        "*.xml");

    activeFileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc)
                                    {
                                        auto file = fc.getResult();
                                        if (file.existsAsFile())
                                            audioProcessor.loadPresetFromFile (file);
                                    });
}

void SagCloudAudioProcessorEditor::timerCallback()
{
    // 1. Pull latest waveform & telemetry
    audioProcessor.getScopeBuffer().copyLatestSamples (scopeSamples.data(), kScopePoints);

    const auto& tel = audioProcessor.getTelemetry();
    const float rawSag = tel.sagLevel.load (std::memory_order_relaxed);
    smoothedSagVisual = smoothedSagVisual * 0.70f + rawSag * 0.30f;

    smoothedDriftX = smoothedDriftX * 0.84f + tel.driftX.load (std::memory_order_relaxed) * 0.16f;
    smoothedDriftY = smoothedDriftY * 0.84f + tel.driftY.load (std::memory_order_relaxed) * 0.16f;

    // 2. Advance rotating radar sweep arm:
    //    Slows down when Sag hits hard; drops to 0.5x speed when HALF-TIME is active
    constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
    const float prevSweep = sweepAngle;
    float baseSpeedRadPerSec = 1.45f; // ~4.3s per revolution (classic weather radar)
    if (halfTimeButton.getToggleState())
        baseSpeedRadPerSec *= 0.5f;
    baseSpeedRadPerSec *= std::clamp (1.0f - smoothedSagVisual * 0.65f, 0.25f, 1.0f);

    sweepAngle += baseSpeedRadPerSec / static_cast<float> (kTimerHz);
    if (sweepAngle >= kTwoPi)
        sweepAngle -= kTwoPi;

    // 3. Update Cloud grain radar blips (brighten when sweep arm passes over them, then decay)
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainPos[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);

        // Deterministic polar bearing per grain tap distributed around the 360° scope
        const float blipAngle = std::fmod (static_cast<float> (i) * 1.0471975f + grainPos[i] * 0.9f, kTwoPi);

        // Check if sweep arm just crossed blipAngle
        bool crossed = false;
        if (sweepAngle >= prevSweep)
            crossed = (blipAngle >= prevSweep && blipAngle <= sweepAngle);
        else
            crossed = (blipAngle >= prevSweep || blipAngle <= sweepAngle);

        if (crossed && cloudMix > 0.02f && grainAmp[i] > 0.05f)
            blipBrightness[i] = std::clamp (0.45f + cloudMix * 0.55f, 0.0f, 1.0f);
        else
            blipBrightness[i] *= 0.94f; // smooth phosphor-like matte decay
    }

    // 4. 2.0-second delayed hover tooltip tracker
    const auto& mouseSource = juce::Desktop::getInstance().getMainMouseSource();
    juce::Component* underMouse = mouseSource.getComponentUnderMouse();
    const bool isDragging = mouseSource.isDragging() || juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown();

    if (underMouse != nullptr && ! isDragging)
    {
        // Walk up if hovering a child label inside a ComboBox
        juce::Component* target = underMouse;
        while (target != nullptr && target != this && tooltipMap.find (target) == tooltipMap.end())
            target = target->getParentComponent();

        auto it = tooltipMap.find (target);
        if (it != tooltipMap.end())
        {
            if (target == hoveredComponent)
            {
                if (hoverTicks < kTimerHz * 2)
                    ++hoverTicks;

                if (hoverTicks >= kTimerHz * 2 && ! tooltipVisible)
                {
                    tooltipVisible = true;
                    activeTooltipText = it->second;
                    tooltipAnchor = getMouseXYRelative();
                    repaint();
                }
            }
            else
            {
                hoveredComponent = target;
                hoverTicks = 0;
                if (tooltipVisible)
                {
                    tooltipVisible = false;
                    repaint();
                }
            }
        }
        else
        {
            hoveredComponent = nullptr;
            hoverTicks = 0;
            if (tooltipVisible)
            {
                tooltipVisible = false;
                repaint();
            }
        }
    }
    else
    {
        hoveredComponent = nullptr;
        hoverTicks = 0;
        if (tooltipVisible)
        {
            tooltipVisible = false;
            repaint();
        }
    }

    // Repaint upper instrument bay (radar + telemetry readouts)
    repaint (0, 38, getWidth(), 196);
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 38;

    // Header right: Preset Browser [<] [ComboBox] [>] [SAVE] [LOAD]
    int rx = getWidth() - pad;
    loadPresetBtn.setBounds (rx - 44, 8, 44, 22);
    rx -= 48;
    savePresetBtn.setBounds (rx - 44, 8, 44, 22);
    rx -= 52;
    nextPresetBtn.setBounds (rx - 22, 8, 22, 22);
    rx -= 24;
    presetBox.setBounds (rx - 166, 8, 166, 22);
    rx -= 168;
    prevPresetBtn.setBounds (rx - 22, 8, 22, 22);

    // Top Center: 180 x 180 Round Retro Radar Console Scope
    constexpr float radarSize = 180.0f;
    radarArea = juce::Rectangle<float> ((static_cast<float> (getWidth()) - radarSize) * 0.5f,
                                        static_cast<float> (headerH + 8),
                                        radarSize,
                                        radarSize);

    // Control Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<float> (static_cast<float> (pad),
                                       radarArea.getBottom() + 12.0f,
                                       static_cast<float> (getWidth() - pad * 2),
                                       204.0f);

    const int deckX = static_cast<int> (deckArea.getX()) + 16;
    const int deckW = static_cast<int> (deckArea.getWidth()) - 32;
    const int colW  = deckW / 4;

    // Row 1: 4 Large Machined Radio Dials + [ + ] Drawer Toggles
    const int row1Y = static_cast<int> (deckArea.getY()) + 8;
    const int bigDial = 72;

    auto placePrimaryDial = [&] (int col, juce::Slider& s, juce::Label& l, juce::TextButton& b)
    {
        const int cx = deckX + col * colW + colW / 2;
        s.setBounds (cx - bigDial / 2, row1Y, bigDial, bigDial);
        l.setBounds (cx - 46, row1Y + bigDial - 1, 92, 15);
        b.setBounds (cx - 14, row1Y + bigDial + 16, 28, 16);
    };

    placePrimaryDial (0, sagSlider,   sagLabel,   sagDrawerBtn);
    placePrimaryDial (1, cloudSlider, cloudLabel, cloudDrawerBtn);
    placePrimaryDial (2, driftSlider, driftLabel, driftDrawerBtn);
    placePrimaryDial (3, murkSlider,  murkLabel,  murkDrawerBtn);

    // Row 2: Compact Utility Strip ([ MIX ], [ FBK ], [ OUT ], [ HALF-TIME ])
    const int row2Y = row1Y + bigDial + 46;
    const int smallDial = 48;

    auto placeUtilityDial = [&] (int col, juce::Slider& s, juce::Label& l)
    {
        const int cx = deckX + col * colW + colW / 2;
        s.setBounds (cx - smallDial / 2, row2Y, smallDial, smallDial);
        l.setBounds (cx - 40, row2Y + smallDial - 1, 80, 14);
    };

    placeUtilityDial (0, mixSlider,      mixLabel);
    placeUtilityDial (1, feedbackSlider, feedbackLabel);
    placeUtilityDial (2, outputSlider,   outputLabel);

    const int rockerCx = deckX + 3 * colW + colW / 2;
    halfTimeButton.setBounds (rockerCx - 62, row2Y + 12, 124, 30);

    // Expandable Telemetry Drawer Bay (below deckArea)
    drawerArea = juce::Rectangle<float> (static_cast<float> (pad),
                                         deckArea.getBottom() + 10.0f,
                                         static_cast<float> (getWidth() - pad * 2),
                                         96.0f);

    const int dX = static_cast<int> (drawerArea.getX()) + 14;
    const int dY = static_cast<int> (drawerArea.getY()) + 22;
    const int dW = static_cast<int> (drawerArea.getWidth()) - 28;
    const int dDial = 50;

    auto placeDrawerRow5 = [&] (int idx, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / 5;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, dY, dDial, dDial);
        l.setBounds (cx - 44, dY + dDial, 88, 14);
    };

    auto placeDrawerRow4 = [&] (int idx, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / 4;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, dY, dDial, dDial);
        l.setBounds (cx - 48, dY + dDial, 96, 14);
    };

    // SAG Drawer (5 dials)
    placeDrawerRow5 (0, inputGainSlider,  inputGainLabel);
    placeDrawerRow5 (1, sagAttackSlider,  sagAttackLabel);
    placeDrawerRow5 (2, sagReleaseSlider, sagReleaseLabel);
    placeDrawerRow5 (3, sagPitchSlider,   sagPitchLabel);
    placeDrawerRow5 (4, sagChokeSlider,   sagChokeLabel);

    // CLOUD Drawer (3 dials + Interval ComboBox + FREEZE latch)
    {
        const int slotW = dW / 5;
        placeDrawerRow5 (0, cloudSizeSlider,    cloudSizeLabel);
        placeDrawerRow5 (1, cloudDensitySlider, cloudDensityLabel);
        placeDrawerRow5 (2, cloudSpreadSlider,  cloudSpreadLabel);

        const int c3 = dX + 3 * slotW + slotW / 2;
        cloudIntervalBox.setBounds (c3 - 56, dY + 14, 112, 24);
        cloudIntervalLabel.setBounds (c3 - 44, dY + dDial, 88, 14);

        const int c4 = dX + 4 * slotW + slotW / 2;
        cloudFreezeButton.setBounds (c4 - 48, dY + 11, 96, 30);
    }

    // DRIFT Drawer (4 dials)
    placeDrawerRow4 (0, driftWowRateSlider,      driftWowRateLabel);
    placeDrawerRow4 (1, driftWowDepthSlider,     driftWowDepthLabel);
    placeDrawerRow4 (2, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeDrawerRow4 (3, driftFlutterDepthSlider, driftFlutterDepthLabel);

    // MURK Drawer (5 dials)
    placeDrawerRow5 (0, murkCutoffSlider,   murkCutoffLabel);
    placeDrawerRow5 (1, murkResSlider,      murkResLabel);
    placeDrawerRow5 (2, murkDriveSlider,    murkDriveLabel);
    placeDrawerRow5 (3, murkGritSlider,     murkGritLabel);
    placeDrawerRow5 (4, murkLrOffsetSlider, murkLrOffsetLabel);
}

void SagCloudAudioProcessorEditor::drawCornerBrackets (juce::Graphics& g,
                                                       juce::Rectangle<float> r,
                                                       float armLen,
                                                       juce::Colour col) const
{
    g.setColour (col);
    const float x1 = r.getX(), y1 = r.getY(), x2 = r.getRight(), y2 = r.getBottom();

    g.drawLine (x1, y1, x1 + armLen, y1, 1.0f);
    g.drawLine (x1, y1, x1, y1 + armLen, 1.0f);
    g.drawLine (x2, y1, x2 - armLen, y1, 1.0f);
    g.drawLine (x2, y1, x2, y1 + armLen, 1.0f);
    g.drawLine (x1, y2, x1 + armLen, y2, 1.0f);
    g.drawLine (x1, y2, x1, y2 - armLen, 1.0f);
    g.drawLine (x2, y2, x2 - armLen, y2, 1.0f);
    g.drawLine (x2, y2, x2, y2 - armLen, 1.0f);
}

void SagCloudAudioProcessorEditor::drawRadarScope (juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto centre = area.getCentre();
    const float outerR = area.getWidth() * 0.5f;
    const float glassR = outerR - 14.0f;

    // 4 subtle bolted corner notches on the outer square bezel mount
    const float boltOff = outerR - 6.0f;
    const std::array<juce::Point<float>, 4> bolts {{
        { centre.x - boltOff, centre.y - boltOff },
        { centre.x + boltOff, centre.y - boltOff },
        { centre.x - boltOff, centre.y + boltOff },
        { centre.x + boltOff, centre.y + boltOff }
    }};
    for (const auto& b : bolts)
    {
        g.setColour (kanagawa::kSumiInk0);
        g.fillEllipse (b.x - 3.0f, b.y - 3.0f, 6.0f, 6.0f);
        g.setColour (kanagawa::kSumiInk4);
        g.drawEllipse (b.x - 3.0f, b.y - 3.0f, 6.0f, 6.0f, 1.0f);
        g.drawLine (b.x - 1.8f, b.y - 1.8f, b.x + 1.8f, b.y + 1.8f, 0.8f);
    }

    // Thick matte #16161D circular bezel with 1px #54546D outer and inner rings
    g.setColour (kanagawa::kSumiInk0);
    g.fillEllipse (area);
    g.setColour (kanagawa::kSumiInk4);
    g.drawEllipse (area.reduced (0.5f), 1.0f);
    g.drawEllipse (centre.x - glassR, centre.y - glassR, glassR * 2.0f, glassR * 2.0f, 1.0f);

    // Degree bearing labels around the rim (000°, 090°, 180°, 270°)
    g.setFont (consoleLnf.makeMonoFont (8.5f));
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("000", static_cast<int> (centre.x - 14), static_cast<int> (area.getY() + 2), 28, 10, juce::Justification::centred);
    g.drawText ("180", static_cast<int> (centre.x - 14), static_cast<int> (area.getBottom() - 12), 28, 10, juce::Justification::centred);
    g.drawText ("270", static_cast<int> (area.getX() - 26), static_cast<int> (centre.y - 5), 24, 10, juce::Justification::centredRight);
    g.drawText ("090", static_cast<int> (area.getRight() + 2), static_cast<int> (centre.y - 5), 24, 10, juce::Justification::centredLeft);

    // Clip to inner circular radar tube glass
    juce::Path clipCircle;
    clipCircle.addEllipse (centre.x - glassR + 0.5f, centre.y - glassR + 0.5f,
                           (glassR - 0.5f) * 2.0f, (glassR - 0.5f) * 2.0f);

    g.saveState();
    g.reduceClipRegion (clipCircle);

    // Matte scope glass background
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (area);

    // Concentric matte polar range rings (25%, 50%, 75%, 100%) & crosshairs at 0.35 alpha
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.35f));
    for (int ring = 1; ring <= 3; ++ring)
    {
        const float r = glassR * (static_cast<float> (ring) * 0.25f);
        g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    g.drawLine (centre.x - glassR, centre.y, centre.x + glassR, centre.y, 1.0f);
    g.drawLine (centre.x, centre.y - glassR, centre.x, centre.y + glassR, 1.0f);

    // Rotating radar sweep trailing wedge (soft matte fading slices, zero neon glow)
    constexpr int kWedgeSlices = 14;
    constexpr float kTrailSpan = 0.72f; // ~41 degrees trailing wedge
    for (int s = 0; s < kWedgeSlices; ++s)
    {
        const float t0 = static_cast<float> (s) / static_cast<float> (kWedgeSlices);
        const float t1 = static_cast<float> (s + 1) / static_cast<float> (kWedgeSlices);
        const float a0 = sweepAngle - t0 * kTrailSpan;
        const float a1 = sweepAngle - t1 * kTrailSpan;

        juce::Path slice;
        slice.startNewSubPath (centre);
        slice.lineTo (centre.x + std::sin (a0) * glassR, centre.y - std::cos (a0) * glassR);
        slice.lineTo (centre.x + std::sin (a1) * glassR, centre.y - std::cos (a1) * glassR);
        slice.closeSubPath();

        const float alpha = 0.14f * (1.0f - t0) * (1.0f - t0);
        g.setColour (kanagawa::kSpringGreen.withAlpha (alpha));
        g.fillPath (slice);
    }

    // Main matte #98BB6C sweep arm line
    g.setColour (kanagawa::kSpringGreen.withAlpha (0.85f));
    g.drawLine (centre.x, centre.y,
                centre.x + std::sin (sweepAngle) * glassR,
                centre.y - std::cos (sweepAngle) * glassR,
                1.3f);

    // Cloud granular taps rendered as tiny matte #98BB6C radar blips along the rings
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    if (cloudMix > 0.01f)
    {
        constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
        for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
        {
            const float bright = blipBrightness[i];
            const float baseAlpha = std::max (bright, grainAmp[i] * cloudMix * 0.25f);
            if (baseAlpha <= 0.02f)
                continue;

            const float blipAngle = std::fmod (static_cast<float> (i) * 1.0471975f + grainPos[i] * 0.9f, kTwoPi);
            const float ringR = glassR * (0.24f + 0.62f * grainPos[i]);
            const float bx = centre.x + std::sin (blipAngle) * ringR;
            const float by = centre.y - std::cos (blipAngle) * ringR;

            g.setColour (kanagawa::kSpringGreen.withAlpha (std::clamp (baseAlpha, 0.0f, 0.95f)));
            const float sz = 2.6f + bright * 2.0f;
            g.fillEllipse (bx - sz * 0.5f, by - sz * 0.5f, sz, sz);
        }
    }

    // Live stereo-summed horizontal waveform trace across center crosshair in matte #7E9CD8
    const float driftVal = static_cast<float> (driftSlider.getValue());
    const float sagPullY = smoothedSagVisual * 16.0f;
    const float driftY   = smoothedDriftY * driftVal * 8.0f;
    const float driftX   = smoothedDriftX * driftVal * 7.0f;

    const float baseY    = centre.y + sagPullY + driftY;
    const float ampScale = glassR * 0.52f;
    const float startX   = centre.x - glassR;
    const float stepX    = (glassR * 2.0f) / static_cast<float> (kScopePoints - 1);

    juce::Path wavePath;
    for (uint32_t i = 0; i < kScopePoints; ++i)
    {
        const float px = startX + static_cast<float> (i) * stepX + driftX;
        const float sample = std::clamp (scopeSamples[i], -1.0f, 1.0f);
        const float py = baseY - sample * ampScale;

        if (i == 0)
            wavePath.startNewSubPath (px, py);
        else
            wavePath.lineTo (px, py);
    }

    g.setColour (kanagawa::kCrystalBlue);
    g.strokePath (wavePath, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Thin matte #98BB6C SAG intensity arc along the bottom inner rim
    if (smoothedSagVisual > 0.005f)
    {
        const float halfSpan = std::clamp (smoothedSagVisual, 0.0f, 1.0f) * 1.05f;
        const float bottomCenter = juce::MathConstants<float>::pi;
        juce::Path sagArc;
        sagArc.addCentredArc (centre.x, centre.y, glassR - 3.5f, glassR - 3.5f, 0.0f,
                              bottomCenter - halfSpan, bottomCenter + halfSpan, true);
        g.setColour (kanagawa::kSpringGreen);
        g.strokePath (sagArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    // Center crosshair pivot dot
    g.setColour (kanagawa::kSumiInk4);
    g.fillEllipse (centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);

    g.restoreState();
}

void SagCloudAudioProcessorEditor::drawSideTelemetry (juce::Graphics& g) const
{
    auto font = consoleLnf.makeMonoFont (9.5f);
    font.setExtraKerningFactor (0.10f);
    g.setFont (font);

    // Left console telemetry block
    const int leftX = 24;
    const int topY  = 64;
    auto drawReadout = [&] (int x, int y, const juce::String& key, const juce::String& val, juce::Colour valCol)
    {
        g.setColour (kanagawa::kFujiGray);
        g.drawText (key, x, y, 78, 15, juce::Justification::centredLeft);
        g.setColour (valCol);
        g.drawText (val, x + 78, y, 108, 15, juce::Justification::centredRight);
    };

    const bool halfOn   = halfTimeButton.getToggleState();
    const bool freezeOn = cloudFreezeButton.getToggleState();

    const double inGainDb = inputGainSlider.getValue();
    const juce::String inTrimStr = (inGainDb >= 0.0 ? "+" : "") + juce::String (inGainDb, 1) + "dB";
    const double cutHz = murkCutoffSlider.getValue();
    const juce::String cutoffStr = cutHz >= 1000.0 ? (juce::String (cutHz / 1000.0, 1) + "k") : (juce::String (juce::roundToInt (cutHz)) + "Hz");

    drawReadout (leftX, topY,      "SWEEP",    halfOn ? "0.5X HALF" : "1.0X NORM", halfOn ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
    drawReadout (leftX, topY + 20, "SAG LOAD", juce::String (juce::roundToInt (smoothedSagVisual * 100.0f)) + "%",
                 smoothedSagVisual > 0.05f ? kanagawa::kSpringGreen : kanagawa::kFujiGray);
    drawReadout (leftX, topY + 40, "IN TRIM",  inTrimStr, kanagawa::kFujiWhite);
    drawReadout (leftX, topY + 60, "CEILING",  "-0.5 dBFS", kanagawa::kFujiGray);

    // Right console telemetry block
    const int rightX = getWidth() - 24 - 186;
    drawReadout (rightX, topY,      "BUFFER",   freezeOn ? "FROZEN 1.0S" : "LIVE 1.0S", freezeOn ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
    drawReadout (rightX, topY + 20, "INTERVAL", cloudIntervalBox.getText(), kanagawa::kOniViolet);
    drawReadout (rightX, topY + 40, "CUTOFF",   cutoffStr, kanagawa::kFujiWhite);
    drawReadout (rightX, topY + 60, "SCOPE",    "30HZ RADAR", kanagawa::kFujiGray);
}

void SagCloudAudioProcessorEditor::drawDrawerBay (juce::Graphics& g) const
{
    if (activeDrawer == ActiveDrawer::None)
        return;

    // Flat recessed #16161D telemetry bay framed by 1px #54546D border + corner brackets
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (drawerArea);
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.75f));
    g.drawRect (drawerArea, 1.0f);
    drawCornerBrackets (g, drawerArea, 8.0f, kanagawa::kOniViolet);

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:   title = "SAG // TELEMETRY BAY";   break;
        case ActiveDrawer::Cloud: title = "CLOUD // TELEMETRY BAY"; break;
        case ActiveDrawer::Drift: title = "DRIFT // TELEMETRY BAY"; break;
        case ActiveDrawer::Murk:  title = "MURK // TELEMETRY BAY";  break;
        case ActiveDrawer::None:  break;
    }

    auto font = consoleLnf.makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kOniViolet);
    g.drawText (title,
                static_cast<int> (drawerArea.getX()) + 10,
                static_cast<int> (drawerArea.getY()) + 4,
                260, 14, juce::Justification::centredLeft);
}

void SagCloudAudioProcessorEditor::drawHoverTooltip (juce::Graphics& g) const
{
    if (! tooltipVisible || activeTooltipText.isEmpty())
        return;

    auto font = consoleLnf.makeMonoFont (10.0f);
    g.setFont (font);

    const int textW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, activeTooltipText)));
    const int boxW  = std::min (getWidth() - 24, textW + 18);
    const int boxH  = 24;

    int bx = tooltipAnchor.x - boxW / 2;
    int by = tooltipAnchor.y - boxH - 12;
    if (by < 42)
        by = tooltipAnchor.y + 18;

    bx = std::clamp (bx, 12, getWidth() - boxW - 12);
    by = std::clamp (by, 12, getHeight() - boxH - 12);

    const auto box = juce::Rectangle<int> (bx, by, boxW, boxH).toFloat();
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (box);
    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (box, 1.0f);

    g.setColour (kanagawa::kFujiWhite);
    g.drawFittedText (activeTooltipText, box.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, 1);
}

void SagCloudAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Kanagawa sumiInk1 matte chassis
    g.fillAll (kanagawa::kSumiInk1);

    // 1px outer structural frame
    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);

    // Header bar background (#16161D) & hairline divider
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (1, 1, getWidth() - 2, 37);
    g.setColour (kanagawa::kSumiInk4);
    g.drawLine (0.0f, 38.0f, static_cast<float> (getWidth()), 38.0f, 1.0f);

    // Header Left: Matte springGreen LED dot + SAG // CLOUD title
    g.setColour (kanagawa::kSpringGreen);
    g.fillEllipse (16.0f, 16.5f, 5.0f, 5.0f);

    auto titleFont = consoleLnf.makeMonoFont (13.0f, true);
    titleFont.setExtraKerningFactor (0.18f);
    g.setFont (titleFont);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText ("SAG // CLOUD", 28, 0, 200, 38, juce::Justification::centredLeft);

    // Side telemetry readouts flanking the round radar scope
    drawSideTelemetry (g);

    // Top Center: 180 x 180 Round Retro Radar Console Scope
    drawRadarScope (g, radarArea);

    // Control Deck frame + Row 1 / Row 2 hairline divider
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.55f));
    g.drawRect (deckArea, 1.0f);
    drawCornerBrackets (g, deckArea, 9.0f, kanagawa::kSumiInk4);

    const float rowDividerY = deckArea.getY() + 124.0f;
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.45f));
    g.drawLine (deckArea.getX() + 14.0f, rowDividerY, deckArea.getRight() - 14.0f, rowDividerY, 1.0f);

    // Expandable Per-Effect Telemetry Bay (when active)
    drawDrawerBay (g);
}

void SagCloudAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    drawHoverTooltip (g);
}
