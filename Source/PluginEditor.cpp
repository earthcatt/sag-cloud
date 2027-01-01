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
    const float tickInnerR = tickOuterR - (isLarge ? 4.5f : 3.0f);
    const float capR       = tickInnerR - (isLarge ? 3.5f : 2.2f);
    const float angle      = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    constexpr int kNumTicks = 11;
    for (int i = 0; i < kNumTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (kNumTicks - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (a);
        const float cosA = -std::cos (a);
        const bool isActiveTick = (norm <= sliderPosProportional + 0.01f);

        g.setColour (isActiveTick ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
        const float inner = (i == 0 || i == kNumTicks - 1 || i == kNumTicks / 2) ? (tickInnerR - 0.9f) : tickInnerR;
        g.drawLine (centre.x + sinA * inner, centre.y + cosA * inner,
                    centre.x + sinA * tickOuterR, centre.y + cosA * tickOuterR,
                    1.0f);
    }

    g.setColour (kanagawa::kSumiInk0);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (slider.isMouseOverOrDragging() ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    if (sliderPosProportional > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, capR, capR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (kanagawa::kOniViolet);
        g.strokePath (valArc, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);
    const float perpX = cosA;
    const float perpY = sinA;

    const float tipR   = capR - 1.0f;
    const float baseR  = capR * 0.42f;
    const float halfW  = isLarge ? 2.1f : 1.4f;

    juce::Path needle;
    needle.startNewSubPath (centre.x + sinA * tipR, centre.y + cosA * tipR);
    needle.lineTo (centre.x + sinA * baseR + perpX * halfW, centre.y + cosA * baseR + perpY * halfW);
    needle.lineTo (centre.x + sinA * baseR - perpX * halfW, centre.y + cosA * baseR - perpY * halfW);
    needle.closeSubPath();

    g.setColour (kanagawa::kOniViolet);
    g.fillPath (needle);

    g.setFont (makeMonoFont (isLarge ? 10.5f : 8.5f, false));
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
    const auto outer = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (outer);
    g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kOniViolet : kanagawa::kSumiInk4);
    g.drawRect (outer, 1.0f);

    const auto inner = outer.reduced (2.0f);
    if (on)
    {
        g.setColour (kanagawa::kCarpYellow);
        g.fillRect (inner);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kSumiInk1.brighter (0.05f) : kanagawa::kSumiInk1);
        g.fillRect (inner);
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.65f));
        g.drawRect (inner, 1.0f);
    }

    const float notchX = inner.getX() + 4.0f;
    const float notchY = inner.getCentreY() - 3.5f;
    g.setColour (on ? kanagawa::kSumiInk0 : kanagawa::kSumiInk4);
    g.fillRect (notchX, notchY, 2.0f, 7.0f);

    auto font = makeMonoFont (9.5f, on);
    font.setExtraKerningFactor (0.10f);
    g.setFont (font);
    g.setColour (on ? kanagawa::kSumiInk0 : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(), inner.toNearestInt().withTrimmedLeft (7), juce::Justification::centred, 1);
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

    const float cx = static_cast<float> (width) - 10.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 3.0f, cy - 1.5f);
    arrow.lineTo (cx, cy + 1.8f);
    arrow.lineTo (cx + 3.0f, cy - 1.5f);

    g.setColour (hovered ? kanagawa::kFujiWhite : kanagawa::kFujiGray);
    g.strokePath (arrow, juce::PathStrokeType (1.1f));
}

void KanagawaConsoleLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 20, box.getHeight() - 2);
    label.setFont (makeMonoFont (10.0f));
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

    // --- Header: Editable BPM Input + Host Sync ---
    bpmTitleLabel.setText ("BPM", juce::dontSendNotification);
    bpmTitleLabel.setJustificationType (juce::Justification::centredRight);
    bpmTitleLabel.setFont (consoleLnf.makeMonoFont (9.5f));
    bpmTitleLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addAndMakeVisible (bpmTitleLabel);

    bpmValueEditor.setEditable (true, true, false);
    bpmValueEditor.setJustificationType (juce::Justification::centred);
    bpmValueEditor.setFont (consoleLnf.makeMonoFont (10.5f, true));
    bpmValueEditor.setColour (juce::Label::backgroundColourId, kanagawa::kSumiInk1);
    bpmValueEditor.setColour (juce::Label::outlineColourId, kanagawa::kSumiInk4);
    bpmValueEditor.setColour (juce::Label::textColourId, kanagawa::kFujiWhite);
    bpmValueEditor.setColour (juce::Label::backgroundWhenEditingColourId, kanagawa::kSumiInk0);
    bpmValueEditor.setColour (juce::Label::outlineWhenEditingColourId, kanagawa::kCarpYellow);
    bpmValueEditor.setColour (juce::Label::textWhenEditingColourId, kanagawa::kCarpYellow);
    bpmValueEditor.setText ("120.0", juce::dontSendNotification);
    bpmValueEditor.onTextChange = [this]
    {
        const double parsed = bpmValueEditor.getText().getDoubleValue();
        const float clamped = static_cast<float> (std::clamp (parsed > 0.0 ? parsed : 120.0, 40.0, 240.0));
        if (auto* param = audioProcessor.getAPVTS().getParameter ("manualBpm"))
            param->setValueNotifyingHost (param->convertTo0to1 (clamped));
        bpmValueEditor.setText (juce::String (clamped, 1), juce::dontSendNotification);
    };
    addAndMakeVisible (bpmValueEditor);
    tooltipMap[&bpmValueEditor] = "BPM // click to type tempo (40-240 BPM) for scratch & skip sync";

    hostBpmButton.setClickingTogglesState (true);
    addAndMakeVisible (hostBpmButton);
    tooltipMap[&hostBpmButton] = "HOST // latch to follow DAW tempo instead of manual BPM";

    // --- Header Preset Browser ---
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

    setupDrawerButton (sagDrawerBtn,      ActiveDrawer::Sag,      "SAG BAY // mix, input gain, attack, release, pitch & choke");
    setupDrawerButton (cloudDrawerBtn,    ActiveDrawer::Cloud,    "CLOUD BAY // mix, grain size, scatter, smear, skip & freeze");
    setupDrawerButton (driftDrawerBtn,    ActiveDrawer::Drift,    "DRIFT BAY // mix, wow/flutter rates & L/R phase offset");
    setupDrawerButton (murkDrawerBtn,     ActiveDrawer::Murk,     "MURK BAY // mix, cutoff, Q, drive, grit & L/R offset");
    setupDrawerButton (feedbackDrawerBtn, ActiveDrawer::Feedback, "FEEDBACK BAY // mix, delay tap, amount & HPF/LPF loop haze");
    setupDrawerButton (halfTimeDrawerBtn, ActiveDrawer::HalfTime, "HALF-TIME & SCRATCH BAY // speed ratio, glide, reverse & scrub");

    // --- Row 2: Utility Strip ---
    setupDial (mixSlider,      mixLabel,      "[ MIX ]", 0.85, "MASTER MIX // global parallel wet/dry blend", false);
    setupDial (feedbackSlider, feedbackLabel, "[ FBK ]", 0.24, "FEEDBACK // routes darkened output back into cloud & tape", false);
    setupDial (outputSlider,   outputLabel,   "[ OUT ]", 0.00, "OUTPUT // final trim before -0.5 dBFS soft safety limiter", false);

    halfTimeButton.setClickingTogglesState (true);
    addAndMakeVisible (halfTimeButton);
    tooltipMap[&halfTimeButton] = "HALF-TIME // syrupy varispeed pitch-drop with motor glide";

    scratchButton.setClickingTogglesState (true);
    addAndMakeVisible (scratchButton);
    tooltipMap[&scratchButton] = "SCRATCH // automation-driven vinyl scrub trigger (Ableton lane)";

    // --- Drawer 1: SAG (6 dials) ---
    setupDial (sagMixSlider,     sagMixLabel,     "MIX",     1.0,  "SAG MIX // parallel wet/dry blend for Sag stage", false);
    setupDial (inputGainSlider,  inputGainLabel,  "IN GAIN", 0.0,  "IN GAIN // push quiet tracks into Sag or pull back hot buses", false);
    setupDial (sagAttackSlider,  sagAttackLabel,  "ATTACK",  12.0, "ATTACK // how quickly loud transients pull pitch down", false);
    setupDial (sagReleaseSlider, sagReleaseLabel, "RELEASE", 240.0,"RELEASE // battery recovery time back to true pitch", false);
    setupDial (sagPitchSlider,   sagPitchLabel,   "PITCH",   65.0, "PITCH DEPTH // maximum downward pitch droop in cents", false);
    setupDial (sagChokeSlider,   sagChokeLabel,   "CHOKE",   0.50, "CHOKE // soft-knee voltage compression & saturation bite", false);

    // --- Drawer 2: CLOUD (2 rows) ---
    setupDial (cloudMixSlider,     cloudMixLabel,     "MIX",     1.0,  "CLOUD MIX // parallel wet/dry blend for Cloud stage", false);
    setupDial (cloudSizeSlider,    cloudSizeLabel,    "SIZE",    260.0,"GRAIN SIZE // length of each overlapping granular window", false);
    setupDial (cloudDensitySlider, cloudDensityLabel, "DENSITY", 6.0,  "DENSITY // active simultaneous granular read heads (1-6)", false);
    setupDial (cloudSpreadSlider,  cloudSpreadLabel,  "SPREAD",  0.65, "SPREAD // stereo width of scattered tonal grains", false);
    setupDial (cloudScatterSlider, cloudScatterLabel, "SCATTER", 0.30, "SCATTER // randomizes grain start & timing for broken droplets", false);
    setupDial (cloudSmearSlider,   cloudSmearLabel,   "SMEAR",   0.80, "SMEAR // morphs crisp micro-chops into blurred ambient washes", false);
    setupDial (cloudSkipSlider,    cloudSkipLabel,    "SKIP",    0.08, "SKIP // probability of beat-like tonal buffer jumps", false);

    cloudIntervalLabel.setText ("INTERVAL", juce::dontSendNotification);
    cloudIntervalLabel.setJustificationType (juce::Justification::centred);
    cloudIntervalLabel.setFont (consoleLnf.makeMonoFont (9.0f));
    cloudIntervalLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (cloudIntervalLabel);

    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    tooltipMap[&cloudIntervalBox] = "INTERVAL // locks grain pitch strictly to consonant intervals";

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    tooltipMap[&cloudFreezeButton] = "FREEZE // halts recording to loop current 1s buffer as a bed";

    // --- Drawer 3: DRIFT (6 dials) ---
    setupDial (driftMixSlider,          driftMixLabel,          "MIX",     1.0,  "DRIFT MIX // parallel wet/dry blend for tape Drift stage", false);
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, "WOW RATE // speed of slow tape capstan pitch drift", false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, "WOW DEPTH // intensity of slow wow & random walk", false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, "FLUTTER RATE // speed of faster motor vibration wobble", false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, "FLUTTER DEPTH // intensity of high-rate tape flutter", false);
    setupDial (driftPhaseSlider,        driftPhaseLabel,        "PHASE",   60.0, "PHASE OFFSET // decouples L/R wow & flutter phases (0-180 deg)", false);

    // --- Drawer 4: MURK (6 dials) ---
    setupDial (murkMixSlider,      murkMixLabel,      "MIX",     1.0,    "MURK MIX // parallel wet/dry blend for tape saturation & LPF", false);
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF",  12000.0,"CUTOFF // upper ceiling for the dark resonant low-pass", false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",   0.85,   "RESONANCE // filter peak emphasis at the cutoff edge", false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",   0.55,   "DRIVE // asymmetric tape saturation warmth & harmonics", false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",    0.35,   "GRIT // subtle upper-band sample-and-hold lo-fi dust", false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF", 0.50,   "L/R OFFSET // analog component mismatch for organic width", false);

    // --- Drawer 5: FEEDBACK (5 dials) ---
    setupDial (fbMixSlider,    fbMixLabel,    "MIX",    1.0,    "FEEDBACK MIX // parallel wet/dry blend for feedback return", false);
    setupDial (fbDelaySlider,  fbDelayLabel,  "DELAY",  210.0,  "DELAY TAP // feedback loop tap offset in milliseconds", false);
    setupDial (fbAmountSlider, fbAmountLabel, "AMOUNT", 0.24,   "AMOUNT // feedback loop regeneration intensity", false);
    setupDial (fbHpfSlider,    fbHpfLabel,    "HPF",    180.0,  "LOOP HPF // cuts muddy lows inside feedback for warm haze", false);
    setupDial (fbLpfSlider,    fbLpfLabel,    "LPF",    3800.0, "LOOP LPF // rolls off highs inside feedback so repeats melt", false);

    // --- Drawer 6: HALF-TIME & VINYL SCRATCH (2 rows) ---
    setupDial (halfTimeMixSlider,    halfTimeMixLabel,    "MIX",    1.0,   "HALF-TIME MIX // parallel wet/dry blend for Varispeed stage", false);
    setupDial (halfTimeWindowSlider, halfTimeWindowLabel, "WINDOW", 400.0, "WINDOW // dual-head Hann crossfade grain length (ms)", false);
    setupDial (glideTimeSlider,      glideTimeLabel,      "GLIDE",  240.0, "GLIDE TIME // cassette-motor pitch slew on Half-Time & Intervals", false);

    halfTimeRatioLabel.setText ("RATIO", juce::dontSendNotification);
    halfTimeRatioLabel.setJustificationType (juce::Justification::centred);
    halfTimeRatioLabel.setFont (consoleLnf.makeMonoFont (9.0f));
    halfTimeRatioLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (halfTimeRatioLabel);

    halfTimeRatioBox.addItemList ({ "0.5x", "0.75x", "0.25x" }, 1);
    addChildComponent (halfTimeRatioBox);
    tooltipMap[&halfTimeRatioBox] = "SPEED RATIO // selects 0.5x, 0.75x, or 0.25x playback speed";

    halfTimeReverseButton.setClickingTogglesState (true);
    addChildComponent (halfTimeReverseButton);
    tooltipMap[&halfTimeReverseButton] = "REVERSE // flips Varispeed read heads backward through buffer";

    setupDial (scratchMixSlider,   scratchMixLabel,   "SCR MIX", 1.0,   "SCRATCH MIX // parallel wet/dry blend for Vinyl Scratch", false);
    setupDial (scratchRateSlider,  scratchRateLabel,  "RATE",    1.5,   "SCRATCH RATE // forward/backward scrub velocity when triggered", false);
    setupDial (scratchDepthSlider, scratchDepthLabel, "DEPTH",   120.0, "SCRATCH DEPTH // circular buffer slice length (20-250 ms)", false);

    scratchPatternLabel.setText ("PATTERN", juce::dontSendNotification);
    scratchPatternLabel.setJustificationType (juce::Justification::centred);
    scratchPatternLabel.setFont (consoleLnf.makeMonoFont (9.0f));
    scratchPatternLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (scratchPatternLabel);

    scratchPatternBox.addItemList ({ "Rewind Dip", "Baby Scratch", "Drag Stop" }, 1);
    addChildComponent (scratchPatternBox);
    tooltipMap[&scratchPatternBox] = "PATTERN // scrub curve fired by automation scratchTrigger";

    scratchSyncLabel.setText ("SYNC", juce::dontSendNotification);
    scratchSyncLabel.setJustificationType (juce::Justification::centred);
    scratchSyncLabel.setFont (consoleLnf.makeMonoFont (9.0f));
    scratchSyncLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (scratchSyncLabel);

    scratchSyncBox.addItemList ({ "Free (Hz)", "1/2", "1/4", "1/8", "1/16", "1/8T" }, 1);
    addChildComponent (scratchSyncBox);
    tooltipMap[&scratchSyncBox] = "SYNC // locks scratch pattern rate to BPM note division or Free Hz";

    updateDrawerVisibility();

    // --- Bind all APVTS Attachments ---
    auto& apvts = audioProcessor.getAPVTS();
    sagAttach            = std::make_unique<SliderAttach> (apvts, "sag",            sagSlider);
    cloudAttach          = std::make_unique<SliderAttach> (apvts, "cloud",          cloudSlider);
    driftAttach          = std::make_unique<SliderAttach> (apvts, "drift",          driftSlider);
    murkAttach           = std::make_unique<SliderAttach> (apvts, "murk",           murkSlider);
    mixAttach            = std::make_unique<SliderAttach> (apvts, "mix",            mixSlider);
    feedbackAttach       = std::make_unique<SliderAttach> (apvts, "feedback",       feedbackSlider);
    outputAttach         = std::make_unique<SliderAttach> (apvts, "output",         outputSlider);
    halfTimeAttach       = std::make_unique<ButtonAttach> (apvts, "halftime",       halfTimeButton);
    scratchTriggerAttach = std::make_unique<ButtonAttach> (apvts, "scratchTrigger", scratchButton);

    sagMixAttach     = std::make_unique<SliderAttach> (apvts, "sagMix",     sagMixSlider);
    inputGainAttach  = std::make_unique<SliderAttach> (apvts, "inputGain",  inputGainSlider);
    sagAttackAttach  = std::make_unique<SliderAttach> (apvts, "sagAttack",  sagAttackSlider);
    sagReleaseAttach = std::make_unique<SliderAttach> (apvts, "sagRelease", sagReleaseSlider);
    sagPitchAttach   = std::make_unique<SliderAttach> (apvts, "sagPitch",   sagPitchSlider);
    sagChokeAttach   = std::make_unique<SliderAttach> (apvts, "sagChoke",   sagChokeSlider);

    cloudMixAttach      = std::make_unique<SliderAttach> (apvts, "cloudMix",      cloudMixSlider);
    cloudSizeAttach     = std::make_unique<SliderAttach> (apvts, "cloudSize",     cloudSizeSlider);
    cloudDensityAttach  = std::make_unique<SliderAttach> (apvts, "cloudDensity",  cloudDensitySlider);
    cloudSpreadAttach   = std::make_unique<SliderAttach> (apvts, "cloudSpread",   cloudSpreadSlider);
    cloudScatterAttach  = std::make_unique<SliderAttach> (apvts, "cloudScatter",  cloudScatterSlider);
    cloudSmearAttach    = std::make_unique<SliderAttach> (apvts, "cloudSmear",    cloudSmearSlider);
    cloudSkipAttach     = std::make_unique<SliderAttach> (apvts, "cloudSkip",     cloudSkipSlider);
    cloudIntervalAttach = std::make_unique<ComboAttach>  (apvts, "cloudInterval", cloudIntervalBox);
    cloudFreezeAttach   = std::make_unique<ButtonAttach> (apvts, "cloudFreeze",   cloudFreezeButton);

    driftMixAttach          = std::make_unique<SliderAttach> (apvts, "driftMix",          driftMixSlider);
    driftWowRateAttach      = std::make_unique<SliderAttach> (apvts, "driftWowRate",      driftWowRateSlider);
    driftWowDepthAttach     = std::make_unique<SliderAttach> (apvts, "driftWowDepth",     driftWowDepthSlider);
    driftFlutterRateAttach  = std::make_unique<SliderAttach> (apvts, "driftFlutterRate",  driftFlutterRateSlider);
    driftFlutterDepthAttach = std::make_unique<SliderAttach> (apvts, "driftFlutterDepth", driftFlutterDepthSlider);
    driftPhaseAttach        = std::make_unique<SliderAttach> (apvts, "driftPhase",        driftPhaseSlider);

    murkMixAttach      = std::make_unique<SliderAttach> (apvts, "murkMix",       murkMixSlider);
    murkCutoffAttach   = std::make_unique<SliderAttach> (apvts, "murkCutoff",    murkCutoffSlider);
    murkResAttach      = std::make_unique<SliderAttach> (apvts, "murkResonance", murkResSlider);
    murkDriveAttach    = std::make_unique<SliderAttach> (apvts, "murkDrive",     murkDriveSlider);
    murkGritAttach     = std::make_unique<SliderAttach> (apvts, "murkGrit",      murkGritSlider);
    murkLrOffsetAttach = std::make_unique<SliderAttach> (apvts, "murkLrOffset",  murkLrOffsetSlider);

    fbMixAttach    = std::make_unique<SliderAttach> (apvts, "fbMix",    fbMixSlider);
    fbDelayAttach  = std::make_unique<SliderAttach> (apvts, "fbDelay",  fbDelaySlider);
    fbAmountAttach = std::make_unique<SliderAttach> (apvts, "feedback", fbAmountSlider);
    fbHpfAttach    = std::make_unique<SliderAttach> (apvts, "fbHpf",    fbHpfSlider);
    fbLpfAttach    = std::make_unique<SliderAttach> (apvts, "fbLpf",    fbLpfSlider);

    halfTimeMixAttach     = std::make_unique<SliderAttach> (apvts, "halfTimeMix",     halfTimeMixSlider);
    halfTimeRatioAttach   = std::make_unique<ComboAttach>  (apvts, "halfTimeRatio",   halfTimeRatioBox);
    halfTimeWindowAttach  = std::make_unique<SliderAttach> (apvts, "halfTimeWindow",  halfTimeWindowSlider);
    halfTimeReverseAttach = std::make_unique<ButtonAttach> (apvts, "halfTimeReverse", halfTimeReverseButton);
    glideTimeAttach       = std::make_unique<SliderAttach> (apvts, "glideTime",       glideTimeSlider);

    scratchMixAttach     = std::make_unique<SliderAttach> (apvts, "scratchMix",     scratchMixSlider);
    scratchPatternAttach = std::make_unique<ComboAttach>  (apvts, "scratchPattern", scratchPatternBox);
    scratchSyncAttach    = std::make_unique<ComboAttach>  (apvts, "scratchSync",    scratchSyncBox);
    scratchRateAttach    = std::make_unique<SliderAttach> (apvts, "scratchRate",    scratchRateSlider);
    scratchDepthAttach   = std::make_unique<SliderAttach> (apvts, "scratchDepth",   scratchDepthSlider);
    hostBpmAttach        = std::make_unique<ButtonAttach> (apvts, "hostBpmSync",    hostBpmButton);

    scopeSamples.fill (0.0f);
    grainPos.fill (0.5f);
    grainAmp.fill (0.0f);
    blipBrightness.fill (0.0f);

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
    auto font = consoleLnf.makeMonoFont (isLarge ? 10.5f : 9.0f, false);
    font.setExtraKerningFactor (0.10f);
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

    auto syncBtn = [this] (juce::TextButton& b, ActiveDrawer d)
    {
        const bool open = (activeDrawer == d);
        b.setToggleState (open, juce::dontSendNotification);
        b.setButtonText (open ? "-" : "+");
    };

    syncBtn (sagDrawerBtn,      ActiveDrawer::Sag);
    syncBtn (cloudDrawerBtn,    ActiveDrawer::Cloud);
    syncBtn (driftDrawerBtn,    ActiveDrawer::Drift);
    syncBtn (murkDrawerBtn,     ActiveDrawer::Murk);
    syncBtn (feedbackDrawerBtn, ActiveDrawer::Feedback);
    syncBtn (halfTimeDrawerBtn, ActiveDrawer::HalfTime);

    updateDrawerVisibility();

    const int targetH = (activeDrawer == ActiveDrawer::None)
                            ? kCollapsedHeight
                            : (isTwoRowDrawer() ? kDrawer2RowHeight : kDrawer1RowHeight);
    setSize (kWidth, targetH);
    repaint();
}

void SagCloudAudioProcessorEditor::updateDrawerVisibility()
{
    const bool showSag   = (activeDrawer == ActiveDrawer::Sag);
    const bool showCloud = (activeDrawer == ActiveDrawer::Cloud);
    const bool showDrift = (activeDrawer == ActiveDrawer::Drift);
    const bool showMurk  = (activeDrawer == ActiveDrawer::Murk);
    const bool showFb    = (activeDrawer == ActiveDrawer::Feedback);
    const bool showHt    = (activeDrawer == ActiveDrawer::HalfTime);

    sagMixSlider.setVisible (showSag);     sagMixLabel.setVisible (showSag);
    inputGainSlider.setVisible (showSag);  inputGainLabel.setVisible (showSag);
    sagAttackSlider.setVisible (showSag);  sagAttackLabel.setVisible (showSag);
    sagReleaseSlider.setVisible (showSag); sagReleaseLabel.setVisible (showSag);
    sagPitchSlider.setVisible (showSag);   sagPitchLabel.setVisible (showSag);
    sagChokeSlider.setVisible (showSag);   sagChokeLabel.setVisible (showSag);

    cloudMixSlider.setVisible (showCloud);     cloudMixLabel.setVisible (showCloud);
    cloudSizeSlider.setVisible (showCloud);    cloudSizeLabel.setVisible (showCloud);
    cloudDensitySlider.setVisible (showCloud); cloudDensityLabel.setVisible (showCloud);
    cloudSpreadSlider.setVisible (showCloud);  cloudSpreadLabel.setVisible (showCloud);
    cloudScatterSlider.setVisible (showCloud); cloudScatterLabel.setVisible (showCloud);
    cloudSmearSlider.setVisible (showCloud);   cloudSmearLabel.setVisible (showCloud);
    cloudSkipSlider.setVisible (showCloud);    cloudSkipLabel.setVisible (showCloud);
    cloudIntervalBox.setVisible (showCloud);   cloudIntervalLabel.setVisible (showCloud);
    cloudFreezeButton.setVisible (showCloud);

    driftMixSlider.setVisible (showDrift);          driftMixLabel.setVisible (showDrift);
    driftWowRateSlider.setVisible (showDrift);      driftWowRateLabel.setVisible (showDrift);
    driftWowDepthSlider.setVisible (showDrift);     driftWowDepthLabel.setVisible (showDrift);
    driftFlutterRateSlider.setVisible (showDrift);  driftFlutterRateLabel.setVisible (showDrift);
    driftFlutterDepthSlider.setVisible (showDrift); driftFlutterDepthLabel.setVisible (showDrift);
    driftPhaseSlider.setVisible (showDrift);        driftPhaseLabel.setVisible (showDrift);

    murkMixSlider.setVisible (showMurk);      murkMixLabel.setVisible (showMurk);
    murkCutoffSlider.setVisible (showMurk);   murkCutoffLabel.setVisible (showMurk);
    murkResSlider.setVisible (showMurk);      murkResLabel.setVisible (showMurk);
    murkDriveSlider.setVisible (showMurk);    murkDriveLabel.setVisible (showMurk);
    murkGritSlider.setVisible (showMurk);     murkGritLabel.setVisible (showMurk);
    murkLrOffsetSlider.setVisible (showMurk); murkLrOffsetLabel.setVisible (showMurk);

    fbMixSlider.setVisible (showFb);    fbMixLabel.setVisible (showFb);
    fbDelaySlider.setVisible (showFb);  fbDelayLabel.setVisible (showFb);
    fbAmountSlider.setVisible (showFb); fbAmountLabel.setVisible (showFb);
    fbHpfSlider.setVisible (showFb);    fbHpfLabel.setVisible (showFb);
    fbLpfSlider.setVisible (showFb);    fbLpfLabel.setVisible (showFb);

    halfTimeMixSlider.setVisible (showHt);    halfTimeMixLabel.setVisible (showHt);
    halfTimeRatioBox.setVisible (showHt);     halfTimeRatioLabel.setVisible (showHt);
    halfTimeWindowSlider.setVisible (showHt); halfTimeWindowLabel.setVisible (showHt);
    glideTimeSlider.setVisible (showHt);      glideTimeLabel.setVisible (showHt);
    halfTimeReverseButton.setVisible (showHt);

    scratchMixSlider.setVisible (showHt);   scratchMixLabel.setVisible (showHt);
    scratchPatternBox.setVisible (showHt);  scratchPatternLabel.setVisible (showHt);
    scratchSyncBox.setVisible (showHt);     scratchSyncLabel.setVisible (showHt);
    scratchRateSlider.setVisible (showHt);  scratchRateLabel.setVisible (showHt);
    scratchDepthSlider.setVisible (showHt); scratchDepthLabel.setVisible (showHt);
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
    audioProcessor.getScopeBuffer().copyLatestSamples (scopeSamples.data(), kScopePoints);

    const auto& tel = audioProcessor.getTelemetry();
    const float rawSag = tel.sagLevel.load (std::memory_order_relaxed);
    smoothedSagVisual = smoothedSagVisual * 0.70f + rawSag * 0.30f;

    smoothedDriftX = smoothedDriftX * 0.84f + tel.driftX.load (std::memory_order_relaxed) * 0.16f;
    smoothedDriftY = smoothedDriftY * 0.84f + tel.driftY.load (std::memory_order_relaxed) * 0.16f;

    currentGlideRatio     = tel.glideRatio.load (std::memory_order_relaxed);
    scratchActiveVisual   = tel.scratchActive.load (std::memory_order_relaxed);
    scratchVelocityVisual = tel.scratchVelocity.load (std::memory_order_relaxed);

    // Sync editable BPM readout when user is not typing
    if (! bpmValueEditor.isBeingEdited())
    {
        if (auto* p = audioProcessor.getAPVTS().getRawParameterValue ("manualBpm"))
        {
            const juce::String targetText (p->load (std::memory_order_relaxed), 1);
            if (bpmValueEditor.getText() != targetText)
                bpmValueEditor.setText (targetText, juce::dontSendNotification);
        }
    }

    // Advance rotating radar sweep arm:
    // - Smoothly ramps speed with Glide ratio (instead of snapping on Half-Time toggle)
    // - Slows down when Sag hits hard
    // - Snaps backward/forward in sync with Vinyl Scratch scrub velocity + matte #E6C384 flash
    constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
    const float prevSweep = sweepAngle;

    if (scratchActiveVisual)
    {
        sweepAngle += scratchVelocityVisual * 0.28f;
        scratchFlashAlpha = std::min (1.0f, scratchFlashAlpha + 0.45f);
    }
    else
    {
        float speedRadPerSec = 1.45f * std::clamp (currentGlideRatio, 0.20f, 1.0f);
        speedRadPerSec *= std::clamp (1.0f - smoothedSagVisual * 0.65f, 0.25f, 1.0f);
        sweepAngle += speedRadPerSec / static_cast<float> (kTimerHz);
        scratchFlashAlpha *= 0.82f;
    }

    while (sweepAngle >= kTwoPi) sweepAngle -= kTwoPi;
    while (sweepAngle < 0.0f)    sweepAngle += kTwoPi;

    jitterPhase += 0.11f;
    if (jitterPhase >= kTwoPi) jitterPhase -= kTwoPi;

    // Update Cloud grain radar blips
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainPos[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);

        const float blipAngle = std::fmod (static_cast<float> (i) * 1.0471975f + grainPos[i] * 0.9f, kTwoPi);

        bool crossed = false;
        if (sweepAngle >= prevSweep)
            crossed = (blipAngle >= prevSweep && blipAngle <= sweepAngle);
        else
            crossed = (blipAngle >= prevSweep || blipAngle <= sweepAngle);

        if (crossed && cloudMix > 0.02f && grainAmp[i] > 0.05f)
            blipBrightness[i] = std::clamp (0.45f + cloudMix * 0.55f, 0.0f, 1.0f);
        else
            blipBrightness[i] *= 0.94f;
    }

    // 2.0-second delayed hover tooltip tracker
    const auto& mouseSource = juce::Desktop::getInstance().getMainMouseSource();
    juce::Component* underMouse = mouseSource.getComponentUnderMouse();
    const bool isDragging = mouseSource.isDragging() || juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown();

    if (underMouse != nullptr && ! isDragging)
    {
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

    repaint (0, 38, getWidth(), 196);
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 38;

    // Header middle: [BPM] [120.0] [HOST]
    bpmTitleLabel.setBounds  (170, 8, 30, 22);
    bpmValueEditor.setBounds (204, 8, 56, 22);
    hostBpmButton.setBounds  (264, 8, 56, 22);

    // Header right: Preset Browser [<] [ComboBox] [>] [SAVE] [LOAD]
    int rx = getWidth() - pad;
    loadPresetBtn.setBounds (rx - 44, 8, 44, 22); rx -= 48;
    savePresetBtn.setBounds (rx - 44, 8, 44, 22); rx -= 52;
    nextPresetBtn.setBounds (rx - 22, 8, 22, 22); rx -= 24;
    presetBox.setBounds     (rx - 166, 8, 166, 22); rx -= 168;
    prevPresetBtn.setBounds (rx - 22, 8, 22, 22);

    // Top Center: 180 x 180 Round Retro Radar Scope
    constexpr float radarSize = 180.0f;
    radarArea = juce::Rectangle<float> ((static_cast<float> (getWidth()) - radarSize) * 0.5f,
                                        static_cast<float> (headerH + 8),
                                        radarSize, radarSize);

    // Control Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<float> (static_cast<float> (pad),
                                       radarArea.getBottom() + 12.0f,
                                       static_cast<float> (getWidth() - pad * 2),
                                       220.0f);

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

    // Row 2: Utility Strip ([ MIX ], [ FBK ] + [+], [ OUT ], [ HALF-TIME ] [ SCRATCH ] + [+])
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

    const int fbCx = deckX + 1 * colW + colW / 2;
    feedbackDrawerBtn.setBounds (fbCx - 14, row2Y + smallDial + 15, 28, 15);

    const int col3Cx = deckX + 3 * colW + colW / 2;
    halfTimeButton.setBounds    (col3Cx - 76, row2Y + 12, 82, 28);
    scratchButton.setBounds     (col3Cx + 10, row2Y + 12, 68, 28);
    halfTimeDrawerBtn.setBounds (col3Cx - 14, row2Y + smallDial + 15, 28, 15);

    // Expandable Telemetry Drawer Bay
    const float drawerH = isTwoRowDrawer() ? 172.0f : 100.0f;
    drawerArea = juce::Rectangle<float> (static_cast<float> (pad),
                                         deckArea.getBottom() + 10.0f,
                                         static_cast<float> (getWidth() - pad * 2),
                                         drawerH);

    const int dX = static_cast<int> (drawerArea.getX()) + 12;
    const int dY1 = static_cast<int> (drawerArea.getY()) + 22;
    const int dY2 = dY1 + 74;
    const int dW = static_cast<int> (drawerArea.getWidth()) - 24;
    const int dDial = 50;

    auto placeRowDial = [&] (int y, int idx, int totalCols, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 42, y + dDial, 84, 14);
    };

    // Drawer 1: SAG (6 dials)
    placeRowDial (dY1, 0, 6, sagMixSlider,     sagMixLabel);
    placeRowDial (dY1, 1, 6, inputGainSlider,  inputGainLabel);
    placeRowDial (dY1, 2, 6, sagAttackSlider,  sagAttackLabel);
    placeRowDial (dY1, 3, 6, sagReleaseSlider, sagReleaseLabel);
    placeRowDial (dY1, 4, 6, sagPitchSlider,   sagPitchLabel);
    placeRowDial (dY1, 5, 6, sagChokeSlider,   sagChokeLabel);

    // Drawer 2: CLOUD (2 rows)
    placeRowDial (dY1, 0, 5, cloudMixSlider,     cloudMixLabel);
    placeRowDial (dY1, 1, 5, cloudSizeSlider,    cloudSizeLabel);
    placeRowDial (dY1, 2, 5, cloudDensitySlider, cloudDensityLabel);
    placeRowDial (dY1, 3, 5, cloudSpreadSlider,  cloudSpreadLabel);
    placeRowDial (dY1, 4, 5, cloudScatterSlider, cloudScatterLabel);

    placeRowDial (dY2, 0, 4, cloudSmearSlider, cloudSmearLabel);
    placeRowDial (dY2, 1, 4, cloudSkipSlider,  cloudSkipLabel);
    {
        const int slotW = dW / 4;
        const int c2 = dX + 2 * slotW + slotW / 2;
        cloudIntervalBox.setBounds   (c2 - 58, dY2 + 12, 116, 24);
        cloudIntervalLabel.setBounds (c2 - 44, dY2 + dDial, 88, 14);

        const int c3 = dX + 3 * slotW + slotW / 2;
        cloudFreezeButton.setBounds (c3 - 48, dY2 + 10, 96, 28);
    }

    // Drawer 3: DRIFT (6 dials)
    placeRowDial (dY1, 0, 6, driftMixSlider,          driftMixLabel);
    placeRowDial (dY1, 1, 6, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dY1, 2, 6, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dY1, 3, 6, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dY1, 4, 6, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dY1, 5, 6, driftPhaseSlider,        driftPhaseLabel);

    // Drawer 4: MURK (6 dials)
    placeRowDial (dY1, 0, 6, murkMixSlider,      murkMixLabel);
    placeRowDial (dY1, 1, 6, murkCutoffSlider,   murkCutoffLabel);
    placeRowDial (dY1, 2, 6, murkResSlider,      murkResLabel);
    placeRowDial (dY1, 3, 6, murkDriveSlider,    murkDriveLabel);
    placeRowDial (dY1, 4, 6, murkGritSlider,     murkGritLabel);
    placeRowDial (dY1, 5, 6, murkLrOffsetSlider, murkLrOffsetLabel);

    // Drawer 5: FEEDBACK (5 dials)
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    // Drawer 6: HALF-TIME (Row 1) & VINYL SCRATCH (Row 2)
    placeRowDial (dY1, 0, 5, halfTimeMixSlider,    halfTimeMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = dX + 1 * slotW + slotW / 2;
        halfTimeRatioBox.setBounds   (c1 - 46, dY1 + 12, 92, 24);
        halfTimeRatioLabel.setBounds (c1 - 40, dY1 + dDial, 80, 14);
    }
    placeRowDial (dY1, 2, 5, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 5, glideTimeSlider,      glideTimeLabel);
    {
        const int slotW = dW / 5;
        const int c4 = dX + 4 * slotW + slotW / 2;
        halfTimeReverseButton.setBounds (c4 - 46, dY1 + 10, 92, 28);
    }

    placeRowDial (dY2, 0, 5, scratchMixSlider, scratchMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = dX + 1 * slotW + slotW / 2;
        scratchPatternBox.setBounds   (c1 - 54, dY2 + 12, 108, 24);
        scratchPatternLabel.setBounds (c1 - 44, dY2 + dDial, 88, 14);

        const int c2 = dX + 2 * slotW + slotW / 2;
        scratchSyncBox.setBounds      (c2 - 46, dY2 + 12, 92, 24);
        scratchSyncLabel.setBounds    (c2 - 40, dY2 + dDial, 80, 14);
    }
    placeRowDial (dY2, 3, 5, scratchRateSlider,  scratchRateLabel);
    placeRowDial (dY2, 4, 5, scratchDepthSlider, scratchDepthLabel);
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

    g.setColour (kanagawa::kSumiInk0);
    g.fillEllipse (area);
    g.setColour (kanagawa::kSumiInk4);
    g.drawEllipse (area.reduced (0.5f), 1.0f);
    g.drawEllipse (centre.x - glassR, centre.y - glassR, glassR * 2.0f, glassR * 2.0f, 1.0f);

    g.setFont (consoleLnf.makeMonoFont (8.5f));
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("000", static_cast<int> (centre.x - 14), static_cast<int> (area.getY() + 2), 28, 10, juce::Justification::centred);
    g.drawText ("180", static_cast<int> (centre.x - 14), static_cast<int> (area.getBottom() - 12), 28, 10, juce::Justification::centred);
    g.drawText ("270", static_cast<int> (area.getX() - 26), static_cast<int> (centre.y - 5), 24, 10, juce::Justification::centredRight);
    g.drawText ("090", static_cast<int> (area.getRight() + 2), static_cast<int> (centre.y - 5), 24, 10, juce::Justification::centredLeft);

    juce::Path clipCircle;
    clipCircle.addEllipse (centre.x - glassR + 0.5f, centre.y - glassR + 0.5f,
                           (glassR - 0.5f) * 2.0f, (glassR - 0.5f) * 2.0f);

    g.saveState();
    g.reduceClipRegion (clipCircle);

    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (area);

    // Concentric matte polar rings & crosshairs
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.35f));
    for (int ring = 1; ring <= 3; ++ring)
    {
        const float r = glassR * (static_cast<float> (ring) * 0.25f);
        g.drawEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    g.drawLine (centre.x - glassR, centre.y, centre.x + glassR, centre.y, 1.0f);
    g.drawLine (centre.x, centre.y - glassR, centre.x, centre.y + glassR, 1.0f);

    // Rotating radar sweep trailing wedge
    constexpr int kWedgeSlices = 14;
    constexpr float kTrailSpan = 0.72f;
    const float trailDir = (scratchActiveVisual && scratchVelocityVisual < 0.0f) ? -1.0f : 1.0f;
    for (int s = 0; s < kWedgeSlices; ++s)
    {
        const float t0 = static_cast<float> (s) / static_cast<float> (kWedgeSlices);
        const float t1 = static_cast<float> (s + 1) / static_cast<float> (kWedgeSlices);
        const float a0 = sweepAngle - trailDir * t0 * kTrailSpan;
        const float a1 = sweepAngle - trailDir * t1 * kTrailSpan;

        juce::Path slice;
        slice.startNewSubPath (centre);
        slice.lineTo (centre.x + std::sin (a0) * glassR, centre.y - std::cos (a0) * glassR);
        slice.lineTo (centre.x + std::sin (a1) * glassR, centre.y - std::cos (a1) * glassR);
        slice.closeSubPath();

        const float alpha = 0.14f * (1.0f - t0) * (1.0f - t0);
        g.setColour ((scratchActiveVisual ? kanagawa::kCarpYellow : kanagawa::kSpringGreen).withAlpha (alpha));
        g.fillPath (slice);
    }

    // Main matte sweep arm
    g.setColour ((scratchActiveVisual ? kanagawa::kCarpYellow : kanagawa::kSpringGreen).withAlpha (0.88f));
    g.drawLine (centre.x, centre.y,
                centre.x + std::sin (sweepAngle) * glassR,
                centre.y - std::cos (sweepAngle) * glassR,
                1.3f);

    // Quick matte #E6C384 blip flash during Vinyl Scratch scrub
    if (scratchFlashAlpha > 0.05f)
    {
        const float flashR = glassR * 0.62f;
        const float fx = centre.x + std::sin (sweepAngle) * flashR;
        const float fy = centre.y - std::cos (sweepAngle) * flashR;
        g.setColour (kanagawa::kCarpYellow.withAlpha (scratchFlashAlpha * 0.90f));
        g.fillEllipse (fx - 3.5f, fy - 3.5f, 7.0f, 7.0f);
    }

    // Cloud granular taps as matte #98BB6C radar blips (erratic drift scales with Scatter & Skip)
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    const float scatterVal = static_cast<float> (cloudScatterSlider.getValue());
    const float skipVal    = static_cast<float> (cloudSkipSlider.getValue());
    const float erraticAmt = std::clamp (scatterVal * 0.6f + skipVal * 0.7f, 0.0f, 1.0f);

    if (cloudMix > 0.01f)
    {
        constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
        for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
        {
            const float bright = blipBrightness[i];
            const float baseAlpha = std::max (bright, grainAmp[i] * cloudMix * 0.25f);
            if (baseAlpha <= 0.02f)
                continue;

            const float fi = static_cast<float> (i);
            const float angleJitter = erraticAmt * 0.24f * std::sin (jitterPhase * (1.3f + fi * 0.37f) + fi * 2.1f);
            const float radialJitter = erraticAmt * 0.14f * std::cos (jitterPhase * (1.7f + fi * 0.29f) + fi * 1.4f);

            const float blipAngle = std::fmod (fi * 1.0471975f + grainPos[i] * 0.9f + angleJitter + kTwoPi, kTwoPi);
            const float ringR = glassR * std::clamp (0.24f + 0.62f * grainPos[i] + radialJitter, 0.16f, 0.90f);
            const float bx = centre.x + std::sin (blipAngle) * ringR;
            const float by = centre.y - std::cos (blipAngle) * ringR;

            g.setColour (kanagawa::kSpringGreen.withAlpha (std::clamp (baseAlpha, 0.0f, 0.95f)));
            const float sz = 2.6f + bright * 2.0f;
            g.fillEllipse (bx - sz * 0.5f, by - sz * 0.5f, sz, sz);
        }
    }

    // Live stereo-summed horizontal waveform trace in matte #7E9CD8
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

    g.setColour (kanagawa::kSumiInk4);
    g.fillEllipse (centre.x - 2.0f, centre.y - 2.0f, 4.0f, 4.0f);

    g.restoreState();
}

void SagCloudAudioProcessorEditor::drawSideTelemetry (juce::Graphics& g) const
{
    auto font = consoleLnf.makeMonoFont (9.5f);
    font.setExtraKerningFactor (0.10f);
    g.setFont (font);

    const int leftX = 24;
    const int topY  = 64;
    auto drawReadout = [&] (int x, int y, const juce::String& key, const juce::String& val, juce::Colour valCol)
    {
        g.setColour (kanagawa::kFujiGray);
        g.drawText (key, x, y, 78, 15, juce::Justification::centredLeft);
        g.setColour (valCol);
        g.drawText (val, x + 78, y, 108, 15, juce::Justification::centredRight);
    };

    const bool freezeOn = cloudFreezeButton.getToggleState();
    const double inGainDb = inputGainSlider.getValue();
    const juce::String inTrimStr = (inGainDb >= 0.0 ? "+" : "") + juce::String (inGainDb, 1) + "dB";
    const double cutHz = murkCutoffSlider.getValue();
    const juce::String cutoffStr = cutHz >= 1000.0 ? (juce::String (cutHz / 1000.0, 1) + "k") : (juce::String (juce::roundToInt (cutHz)) + "Hz");

    const juce::String speedStr = scratchActiveVisual
        ? "SCRUBBING"
        : (juce::String (currentGlideRatio, 2) + "X MOTOR");
    const juce::Colour speedCol = scratchActiveVisual
        ? kanagawa::kCarpYellow
        : (currentGlideRatio < 0.98f ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);

    drawReadout (leftX, topY,      "SWEEP",    speedStr, speedCol);
    drawReadout (leftX, topY + 20, "SAG LOAD", juce::String (juce::roundToInt (smoothedSagVisual * 100.0f)) + "%",
                 smoothedSagVisual > 0.05f ? kanagawa::kSpringGreen : kanagawa::kFujiGray);
    drawReadout (leftX, topY + 40, "IN TRIM",  inTrimStr, kanagawa::kFujiWhite);
    drawReadout (leftX, topY + 60, "CEILING",  "-0.5 dBFS", kanagawa::kFujiGray);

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

    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (drawerArea);
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.75f));
    g.drawRect (drawerArea, 1.0f);
    drawCornerBrackets (g, drawerArea, 8.0f, kanagawa::kOniViolet);

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:      title = "SAG // TELEMETRY BAY";                break;
        case ActiveDrawer::Cloud:    title = "CLOUD // GRANULAR & ABSTRACT BAY";    break;
        case ActiveDrawer::Drift:    title = "DRIFT // WOW, FLUTTER & PHASE BAY";   break;
        case ActiveDrawer::Murk:     title = "MURK // TAPE & FILTER BAY";           break;
        case ActiveDrawer::Feedback: title = "FEEDBACK // LOOP DELAY & HAZE BAY";   break;
        case ActiveDrawer::HalfTime: title = "HALF-TIME // VARISPEED & SCRATCH BAY";break;
        case ActiveDrawer::None:     break;
    }

    auto font = consoleLnf.makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kOniViolet);
    g.drawText (title,
                static_cast<int> (drawerArea.getX()) + 10,
                static_cast<int> (drawerArea.getY()) + 4,
                340, 14, juce::Justification::centredLeft);

    // Subtle divider between Row 1 and Row 2 inside 2-row drawers
    if (isTwoRowDrawer())
    {
        const float midY = drawerArea.getY() + 92.0f;
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.40f));
        g.drawLine (drawerArea.getX() + 12.0f, midY, drawerArea.getRight() - 12.0f, midY, 1.0f);
    }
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
    g.fillAll (kanagawa::kSumiInk1);

    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);

    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (1, 1, getWidth() - 2, 37);
    g.setColour (kanagawa::kSumiInk4);
    g.drawLine (0.0f, 38.0f, static_cast<float> (getWidth()), 38.0f, 1.0f);

    g.setColour (kanagawa::kSpringGreen);
    g.fillEllipse (16.0f, 16.5f, 5.0f, 5.0f);

    auto titleFont = consoleLnf.makeMonoFont (13.0f, true);
    titleFont.setExtraKerningFactor (0.18f);
    g.setFont (titleFont);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText ("SAG // CLOUD", 28, 0, 200, 38, juce::Justification::centredLeft);

    drawSideTelemetry (g);
    drawRadarScope (g, radarArea);

    g.setColour (kanagawa::kSumiInk4.withAlpha (0.55f));
    g.drawRect (deckArea, 1.0f);
    drawCornerBrackets (g, deckArea, 9.0f, kanagawa::kSumiInk4);

    const float rowDividerY = deckArea.getY() + 124.0f;
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.45f));
    g.drawLine (deckArea.getX() + 14.0f, rowDividerY, deckArea.getRight() - 14.0f, rowDividerY, 1.0f);

    drawDrawerBay (g);
}

void SagCloudAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    drawHoverTooltip (g);
}
