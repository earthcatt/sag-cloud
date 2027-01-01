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
// WeissRackLookAndFeel (Japanese Mastering Hardware x Kanagawa Wave Matte)
//==============================================================================
WeissRackLookAndFeel::WeissRackLookAndFeel()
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

juce::Font WeissRackLookAndFeel::makeMonoFont (float size, bool bold) const
{
    auto options = juce::FontOptions (monoTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (options);
}

void WeissRackLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPosProportional,
                                             float rotaryStartAngle,
                                             float rotaryEndAngle,
                                             juce::Slider& slider)
{
    // Weiss-Style Machined Aluminum Mastering Encoder (Zero Glow)
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height));
    const float maxR = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const bool isLarge = (maxR >= 29.0f);

    const float tickOuterR = maxR - 1.0f;
    const float tickInnerR = tickOuterR - (isLarge ? 4.5f : 3.2f);
    const float capR       = tickInnerR - (isLarge ? 3.5f : 2.4f);
    const float angle      = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Fine segmented radial tick marks (15 ticks around outer collar)
    constexpr int kNumTicks = 15;
    for (int i = 0; i < kNumTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (kNumTicks - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (a);
        const float cosA = -std::cos (a);
        const bool isLit = (norm <= sliderPosProportional + 0.008f && sliderPosProportional > 0.005f);

        g.setColour (isLit ? (isLarge ? kanagawa::kOniViolet : kanagawa::kSpringGreen) : kanagawa::kSumiInk4.withAlpha (0.75f));
        const bool major = (i == 0 || i == kNumTicks - 1 || i == kNumTicks / 2);
        const float inner = major ? (tickInnerR - 1.0f) : tickInnerR;
        g.drawLine (centre.x + sinA * inner, centre.y + cosA * inner,
                    centre.x + sinA * tickOuterR, centre.y + cosA * tickOuterR,
                    1.0f);
    }

    // Subtle dark drop shadow beneath machined aluminum cap
    g.setColour (kanagawa::kInnerShadow.withAlpha (0.65f));
    g.fillEllipse (centre.x - capR, centre.y - capR + 2.0f, capR * 2.0f, capR * 2.0f);

    // Clean vertical metallic gradient cap (#2A2A37 -> #16161D)
    juce::ColourGradient capGrad (kanagawa::kCapTop, centre.x, centre.y - capR,
                                  kanagawa::kCapBottom, centre.x, centre.y + capR, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    // Fine chamfered bezel rim (top micro-highlight + crisp hairline collar)
    g.setColour (slider.isMouseOverOrDragging() ? kanagawa::kOniViolet : kanagawa::kSumiInk4.withAlpha (0.85f));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    g.setColour (kanagawa::kFujiWhite.withAlpha (0.07f));
    g.drawEllipse (centre.x - capR + 1.5f, centre.y - capR + 1.5f, (capR - 1.5f) * 2.0f, (capR - 1.5f) * 2.0f, 0.8f);

    // Razor-sharp recessed index groove tipped in fujiWhite / oniViolet
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);

    const float grooveStart = capR * 0.44f;
    const float grooveMid   = capR * 0.72f;
    const float grooveEnd   = capR - 1.2f;

    // Dark recessed groove base
    g.setColour (kanagawa::kInnerShadow);
    g.drawLine (centre.x + sinA * grooveStart, centre.y + cosA * grooveStart,
                centre.x + sinA * grooveEnd,   centre.y + cosA * grooveEnd,
                isLarge ? 2.4f : 1.9f);

    // OniViolet inner fill + fujiWhite outer tip
    g.setColour (kanagawa::kOniViolet);
    g.drawLine (centre.x + sinA * grooveStart, centre.y + cosA * grooveStart,
                centre.x + sinA * grooveMid,   centre.y + cosA * grooveMid,
                isLarge ? 1.4f : 1.1f);

    g.setColour (kanagawa::kFujiWhite);
    g.drawLine (centre.x + sinA * grooveMid, centre.y + cosA * grooveMid,
                centre.x + sinA * grooveEnd, centre.y + cosA * grooveEnd,
                isLarge ? 1.5f : 1.2f);

    // Crisp monospace numeric readout inside the flat encoder face
    g.setFont (makeMonoFont (isLarge ? 10.0f : 8.5f, false));
    g.setColour (slider.isMouseOverOrDragging() ? kanagawa::kFujiWhite : kanagawa::kFujiWhite.withAlpha (0.86f));

    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (static_cast<int> (centre.x - capR + 3.0f),
                                            static_cast<int> (centre.y - 7.0f),
                                            static_cast<int> ((capR - 3.0f) * 2.0f),
                                            14),
                      juce::Justification::centred, 1);
}

void WeissRackLookAndFeel::drawToggleButton (juce::Graphics& g,
                                             juce::ToggleButton& button,
                                             bool shouldDrawButtonAsHighlighted,
                                             bool /*shouldDrawButtonAsDown*/)
{
    // Japanese Broadcast Push-Button with crisp micro-bevels & embedded horizontal LED slit
    const auto outer = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    // Recessed housing well
    g.setColour (kanagawa::kInnerShadow);
    g.fillRect (outer);

    // Inner keycap with subtle micro-bevel
    const auto key = outer.reduced (1.5f);
    juce::ColourGradient keyGrad (on ? kanagawa::kCapTop : (shouldDrawButtonAsHighlighted ? kanagawa::kCapTop : kanagawa::kSumiInk1),
                                  key.getX(), key.getY(),
                                  kanagawa::kCapBottom,
                                  key.getX(), key.getBottom(), false);
    g.setGradientFill (keyGrad);
    g.fillRect (key);

    // Top/Left crisp micro-bevel highlight + bottom shadow
    g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kOniViolet : kanagawa::kSumiInk4.withAlpha (0.75f));
    g.drawRect (key, 1.0f);
    g.setColour (kanagawa::kFujiWhite.withAlpha (0.06f));
    g.drawLine (key.getX() + 1.0f, key.getY() + 1.0f, key.getRight() - 1.0f, key.getY() + 1.0f, 1.0f);

    // Embedded horizontal LED slit (#E6C384 when latched, #121218 unlit)
    const float ledW = std::min (22.0f, key.getWidth() * 0.42f);
    const float ledX = key.getCentreX() - ledW * 0.5f;
    const float ledY = key.getY() + 3.5f;
    g.setColour (kanagawa::kInnerShadow);
    g.fillRect (ledX - 1.0f, ledY - 0.5f, ledW + 2.0f, 3.0f);
    g.setColour (on ? kanagawa::kCarpYellow : kanagawa::kSumiInk0);
    g.fillRect (ledX, ledY, ledW, 2.0f);

    auto font = makeMonoFont (9.0f, on);
    font.setExtraKerningFactor (0.10f);
    g.setFont (font);
    g.setColour (on ? kanagawa::kCarpYellow : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(),
                      key.toNearestInt().withTrimmedTop (6),
                      juce::Justification::centred, 1);
}

void WeissRackLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                 juce::Button& button,
                                                 const juce::Colour& /*backgroundColour*/,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = button.getToggleState();

    g.setColour (toggled ? kanagawa::kCapTop : (shouldDrawButtonAsDown ? kanagawa::kSumiInk0 : kanagawa::kCapBottom));
    g.fillRect (r);

    g.setColour (toggled ? kanagawa::kCarpYellow : (shouldDrawButtonAsHighlighted ? kanagawa::kOniViolet : kanagawa::kSumiInk4));
    g.drawRect (r, 1.0f);
}

void WeissRackLookAndFeel::drawButtonText (juce::Graphics& g,
                                           juce::TextButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool /*shouldDrawButtonAsDown*/)
{
    const bool toggled = button.getToggleState();
    auto font = makeMonoFont (9.5f, toggled);
    font.setExtraKerningFactor (0.08f);
    g.setFont (font);
    g.setColour (toggled ? kanagawa::kCarpYellow : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void WeissRackLookAndFeel::drawComboBox (juce::Graphics& g,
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

void WeissRackLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 20, box.getHeight() - 2);
    label.setFont (makeMonoFont (10.0f));
    label.setColour (juce::Label::textColourId, kanagawa::kFujiWhite);
}

void WeissRackLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (kanagawa::kSumiInk0);
    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (0, 0, width, height, 1);
}

void WeissRackLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g,
                                                       const juce::Rectangle<int>& area,
                                                       const juce::String& sectionName)
{
    auto font = makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kFujiGray);
    g.drawFittedText (sectionName.toUpperCase(), area.reduced (8, 0), juce::Justification::centredLeft, 1);
}

void WeissRackLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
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
    setLookAndFeel (&rackLnf);
    buildAnodizedGrainCache();
    setSize (kWidth, kCollapsedHeight);

    // --- Header: Editable BPM Input + Host Sync ---
    bpmTitleLabel.setText ("BPM", juce::dontSendNotification);
    bpmTitleLabel.setJustificationType (juce::Justification::centredRight);
    bpmTitleLabel.setFont (rackLnf.makeMonoFont (9.0f));
    bpmTitleLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addAndMakeVisible (bpmTitleLabel);

    bpmValueEditor.setEditable (true, true, false);
    bpmValueEditor.setJustificationType (juce::Justification::centred);
    bpmValueEditor.setFont (rackLnf.makeMonoFont (10.0f, true));
    bpmValueEditor.setColour (juce::Label::backgroundColourId, kanagawa::kSumiInk0);
    bpmValueEditor.setColour (juce::Label::outlineColourId, kanagawa::kSumiInk4);
    bpmValueEditor.setColour (juce::Label::textColourId, kanagawa::kFujiWhite);
    bpmValueEditor.setColour (juce::Label::backgroundWhenEditingColourId, kanagawa::kInnerShadow);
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

    // --- Row 1: Primary Machined Encoders with Japanese Industrial Legends ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("[ SAG // \xe3\x82\xb5\xe3\x82\xb0 ]"), 0.68, "SAG // loud hits drag pitch & choke battery", true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("[ CLOUD // \xe9\x9b\xb2 ]"),            0.22, "CLOUD // tonal granular halo locked to musical intervals", true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("[ DRIFT // \xe6\x8f\xba ]"),            0.58, "DRIFT // slow wow & flutter tape pitch wander", true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("[ MURK // \xe6\xbf\x81 ]"),             0.62, "MURK // warm tape saturation & dark resonant low-pass", true);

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

    // --- Drawer 1: SAG (6 encoders) ---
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
    cloudIntervalLabel.setFont (rackLnf.makeMonoFont (9.0f));
    cloudIntervalLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (cloudIntervalLabel);

    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    tooltipMap[&cloudIntervalBox] = "INTERVAL // locks grain pitch strictly to consonant intervals";

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    tooltipMap[&cloudFreezeButton] = "FREEZE // halts recording to loop current 1s buffer as a bed";

    // --- Drawer 3: DRIFT (6 encoders) ---
    setupDial (driftMixSlider,          driftMixLabel,          "MIX",     1.0,  "DRIFT MIX // parallel wet/dry blend for tape Drift stage", false);
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, "WOW RATE // speed of slow tape capstan pitch drift", false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, "WOW DEPTH // intensity of slow wow & random walk", false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, "FLUTTER RATE // speed of faster motor vibration wobble", false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, "FLUTTER DEPTH // intensity of high-rate tape flutter", false);
    setupDial (driftPhaseSlider,        driftPhaseLabel,        "PHASE",   60.0, "PHASE OFFSET // decouples L/R wow & flutter phases (0-180 deg)", false);

    // --- Drawer 4: MURK (6 encoders) ---
    setupDial (murkMixSlider,      murkMixLabel,      "MIX",     1.0,    "MURK MIX // parallel wet/dry blend for tape saturation & LPF", false);
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF",  12000.0,"CUTOFF // upper ceiling for the dark resonant low-pass", false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",   0.85,   "RESONANCE // filter peak emphasis at the cutoff edge", false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",   0.55,   "DRIVE // asymmetric tape saturation warmth & harmonics", false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",    0.35,   "GRIT // subtle upper-band sample-and-hold lo-fi dust", false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF", 0.50,   "L/R OFFSET // analog component mismatch for organic width", false);

    // --- Drawer 5: FEEDBACK (5 encoders) ---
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
    halfTimeRatioLabel.setFont (rackLnf.makeMonoFont (9.0f));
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
    scratchPatternLabel.setFont (rackLnf.makeMonoFont (9.0f));
    scratchPatternLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (scratchPatternLabel);

    scratchPatternBox.addItemList ({ "Rewind Dip", "Baby Scratch", "Drag Stop" }, 1);
    addChildComponent (scratchPatternBox);
    tooltipMap[&scratchPatternBox] = "PATTERN // scrub curve fired by automation scratchTrigger";

    scratchSyncLabel.setText ("SYNC", juce::dontSendNotification);
    scratchSyncLabel.setJustificationType (juce::Justification::centred);
    scratchSyncLabel.setFont (rackLnf.makeMonoFont (9.0f));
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

void SagCloudAudioProcessorEditor::buildAnodizedGrainCache()
{
    // Pre-generate 128x128 monochrome brushed anodized aluminum grain once (zero allocations in paint)
    anodizedGrainImage = juce::Image (juce::Image::ARGB, 128, 128, true);
    uint32_t seed = 0x5C01BEEFu;

    for (int y = 0; y < 128; ++y)
    {
        // Horizontal brushed streak bias
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        const int rowBias = static_cast<int> (seed & 0x3Fu);

        for (int x = 0; x < 128; ++x)
        {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            const int fine = static_cast<int> (seed & 0x7Fu);
            const uint8_t lum = static_cast<uint8_t> (std::clamp (90 + rowBias + fine / 2, 0, 255));
            anodizedGrainImage.setPixelAt (x, y, juce::Colour (lum, lum, lum, static_cast<uint8_t> (255)));
        }
    }
}

void SagCloudAudioProcessorEditor::rebuildLcdGridCache()
{
    if (lcdArea.isEmpty())
        return;

    const int w = lcdArea.getWidth();
    const int h = lcdArea.getHeight();
    lcdDotGridCache = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (lcdDotGridCache);

    // Recessed cavity base (#121218)
    g.fillAll (kanagawa::kSumiInk0);

    // Unlit physical LCD dot-matrix background (2x2 pixel cells with 1px gaps at 0.06 alpha)
    g.setColour (kanagawa::kFujiGray.withAlpha (0.065f));
    for (int y = 3; y < h - 3; y += 3)
        for (int x = 3; x < w - 3; x += 3)
            g.fillRect (x, y, 2, 2);

    // Subtle 1px inner cavity depth: dark top/left shadow (#0A0A0E) + subtle bottom/right lip (#2D2D3A)
    g.setColour (kanagawa::kInnerShadow);
    g.drawLine (0.0f, 0.5f, static_cast<float> (w), 0.5f, 1.0f);
    g.drawLine (0.5f, 0.0f, 0.5f, static_cast<float> (h), 1.0f);
    g.setColour (kanagawa::kBottomLip);
    g.drawLine (0.0f, static_cast<float> (h) - 0.5f, static_cast<float> (w), static_cast<float> (h) - 0.5f, 1.0f);
    g.drawLine (static_cast<float> (w) - 0.5f, 0.0f, static_cast<float> (w) - 0.5f, static_cast<float> (h), 1.0f);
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
    auto font = rackLnf.makeMonoFont (isLarge ? 9.5f : 9.0f, false);
    font.setExtraKerningFactor (0.08f);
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

    // Track output peak for the LCD telemetry bar
    float blockPeak = 0.0f;
    for (float s : scopeSamples)
        blockPeak = std::max (blockPeak, std::abs (s));
    smoothedOutPeak = (blockPeak > smoothedOutPeak)
                          ? (smoothedOutPeak * 0.35f + blockPeak * 0.65f)
                          : (smoothedOutPeak * 0.86f + blockPeak * 0.14f);

    const auto& tel = audioProcessor.getTelemetry();
    const float rawSag = tel.sagLevel.load (std::memory_order_relaxed);
    smoothedSagVisual = smoothedSagVisual * 0.70f + rawSag * 0.30f;

    smoothedDriftX = smoothedDriftX * 0.84f + tel.driftX.load (std::memory_order_relaxed) * 0.16f;
    smoothedDriftY = smoothedDriftY * 0.84f + tel.driftY.load (std::memory_order_relaxed) * 0.16f;

    currentGlideRatio     = tel.glideRatio.load (std::memory_order_relaxed);
    scratchActiveVisual   = tel.scratchActive.load (std::memory_order_relaxed);
    scratchVelocityVisual = tel.scratchVelocity.load (std::memory_order_relaxed);

    if (! bpmValueEditor.isBeingEdited())
    {
        if (auto* p = audioProcessor.getAPVTS().getRawParameterValue ("manualBpm"))
        {
            const juce::String targetText (p->load (std::memory_order_relaxed), 1);
            if (bpmValueEditor.getText() != targetText)
                bpmValueEditor.setText (targetText, juce::dontSendNotification);
        }
    }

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

    // Repaint only the recessed LCD window for low CPU usage
    repaint (lcdArea.expanded (2));
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 42;

    // Header middle: [BPM] [120.0] [HOST]
    bpmTitleLabel.setBounds  (214, 10, 28, 22);
    bpmValueEditor.setBounds (245, 10, 52, 22);
    hostBpmButton.setBounds  (301, 10, 52, 22);

    // Header right: Preset Browser [<] [ComboBox] [>] [SAVE] [LOAD]
    int rx = getWidth() - pad;
    loadPresetBtn.setBounds (rx - 44, 10, 44, 22); rx -= 48;
    savePresetBtn.setBounds (rx - 44, 10, 44, 22); rx -= 52;
    nextPresetBtn.setBounds (rx - 22, 10, 22, 22); rx -= 24;
    presetBox.setBounds     (rx - 154, 10, 154, 22); rx -= 156;
    prevPresetBtn.setBounds (rx - 22, 10, 22, 22);

    // Wide Recessed Bitmap LCD Bay across the top center (688 x 174 px)
    lcdArea = juce::Rectangle<int> (pad, headerH + 8, getWidth() - pad * 2, 174);
    rebuildLcdGridCache();

    // Control Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<float> (static_cast<float> (pad),
                                       static_cast<float> (lcdArea.getBottom() + 12),
                                       static_cast<float> (getWidth() - pad * 2),
                                       220.0f);

    const int deckX = static_cast<int> (deckArea.getX()) + 12;
    const int deckW = static_cast<int> (deckArea.getWidth()) - 24;
    const int colW  = deckW / 4;

    // Row 1: 4 Large Weiss-Style Machined Encoders + [ + ] Calibration Bay Toggles
    const int row1Y = static_cast<int> (deckArea.getY()) + 8;
    const int bigDial = 72;

    auto placePrimaryDial = [&] (int col, juce::Slider& s, juce::Label& l, juce::TextButton& b)
    {
        const int cx = deckX + col * colW + colW / 2;
        s.setBounds (cx - bigDial / 2, row1Y, bigDial, bigDial);
        l.setBounds (cx - 72, row1Y + bigDial - 1, 144, 15);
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
        l.setBounds (cx - 42, row2Y + smallDial - 1, 84, 14);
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

    // Expandable Calibration / Telemetry Bay
    const float drawerH = isTwoRowDrawer() ? 172.0f : 100.0f;
    drawerArea = juce::Rectangle<float> (static_cast<float> (pad),
                                         deckArea.getBottom() + 10.0f,
                                         static_cast<float> (getWidth() - pad * 2),
                                         drawerH);

    const int dX  = static_cast<int> (drawerArea.getX()) + 12;
    const int dY1 = static_cast<int> (drawerArea.getY()) + 22;
    const int dY2 = dY1 + 74;
    const int dW  = static_cast<int> (drawerArea.getWidth()) - 24;
    const int dDial = 50;

    auto placeRowDial = [&] (int y, int idx, int totalCols, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 42, y + dDial, 84, 14);
    };

    // Drawer 1: SAG (6 encoders)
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

    // Drawer 3: DRIFT (6 encoders)
    placeRowDial (dY1, 0, 6, driftMixSlider,          driftMixLabel);
    placeRowDial (dY1, 1, 6, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dY1, 2, 6, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dY1, 3, 6, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dY1, 4, 6, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dY1, 5, 6, driftPhaseSlider,        driftPhaseLabel);

    // Drawer 4: MURK (6 encoders)
    placeRowDial (dY1, 0, 6, murkMixSlider,      murkMixLabel);
    placeRowDial (dY1, 1, 6, murkCutoffSlider,   murkCutoffLabel);
    placeRowDial (dY1, 2, 6, murkResSlider,      murkResLabel);
    placeRowDial (dY1, 3, 6, murkDriveSlider,    murkDriveLabel);
    placeRowDial (dY1, 4, 6, murkGritSlider,     murkGritLabel);
    placeRowDial (dY1, 5, 6, murkLrOffsetSlider, murkLrOffsetLabel);

    // Drawer 5: FEEDBACK (5 encoders)
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    // Drawer 6: HALF-TIME & VINYL SCRATCH (2 rows)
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

void SagCloudAudioProcessorEditor::drawHardwareScrew (juce::Graphics& g, float cx, float cy) const
{
    g.setColour (kanagawa::kInnerShadow);
    g.fillEllipse (cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
    g.setColour (kanagawa::kCapTop);
    g.fillEllipse (cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.8f));
    g.drawEllipse (cx - 2.8f, cy - 2.8f, 5.6f, 5.6f, 0.8f);
    g.setColour (kanagawa::kInnerShadow);
    g.drawLine (cx - 1.8f, cy - 1.2f, cx + 1.8f, cy + 1.2f, 1.0f);
}

void SagCloudAudioProcessorEditor::drawBitmapLcdDisplay (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Crisp corner-screwed bezel frame around the recessed LCD bay
    const auto bezel = area.toFloat().expanded (2.0f);
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.65f));
    g.drawRect (bezel, 1.0f);

    // Draw pre-cached unlit dot-matrix LCD well (zero per-frame allocations)
    if (lcdDotGridCache.isValid())
        g.drawImageAt (lcdDotGridCache, area.getX(), area.getY());

    g.saveState();
    g.reduceClipRegion (area.reduced (2));

    // Helper: snap to the physical 3px pitch (2x2 lit pixel cell, 1px gap)
    constexpr int kPitch = 3;
    const int gx0 = area.getX() + 3;
    const int gy0 = area.getY() + 3;
    const int cols = (area.getWidth() - 6) / kPitch;
    const int rows = (area.getHeight() - 6) / kPitch;

    auto setPixel = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < cols && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, 2, 2);
        }
    };

    // Split LCD into:
    // - Left/Center: Pixelated Round Radar Scope + Stepped Bitmap Waveform (cols 0..136)
    // - Right: Weiss-Style Numeric Telemetry Column (cols 140..cols-1)
    const int dividerCol = 138;
    for (int r = 1; r < rows - 1; ++r)
        setPixel (dividerCol, r, kanagawa::kSumiInk4.withAlpha (0.45f));

    // --- 1. Pixelated Round Radar Scope (Left/Center of LCD) ---
    const int radarCenterCol = 32;
    const int radarCenterRow = rows / 2;
    const int radarMaxR = std::min (radarCenterRow - 3, 24);

    // Discrete dot-matrix polar rings (25%, 50%, 75%, 100%)
    const juce::Colour ringCol = kanagawa::kSumiInk4.withAlpha (0.42f);
    for (int ring = 1; ring <= 4; ++ring)
    {
        const float r = static_cast<float> (radarMaxR) * (static_cast<float> (ring) * 0.25f);
        const int steps = std::max (24, static_cast<int> (r * 6.5f));
        for (int s = 0; s < steps; ++s)
        {
            const float a = juce::MathConstants<float>::twoPi * (static_cast<float> (s) / static_cast<float> (steps));
            const int c = radarCenterCol + juce::roundToInt (std::sin (a) * r);
            const int rr = radarCenterRow - juce::roundToInt (std::cos (a) * r);
            setPixel (c, rr, ringCol);
        }
    }

    // Discrete crosshair axes inside radar circle
    for (int d = -radarMaxR; d <= radarMaxR; ++d)
    {
        setPixel (radarCenterCol + d, radarCenterRow, kanagawa::kSumiInk4.withAlpha (0.30f));
        setPixel (radarCenterCol, radarCenterRow + d, kanagawa::kSumiInk4.withAlpha (0.30f));
    }

    // Blocky rotating radar sweep arm + stepped fading trailing pixels
    const float trailDir = (scratchActiveVisual && scratchVelocityVisual < 0.0f) ? -1.0f : 1.0f;
    const juce::Colour sweepBaseCol = scratchActiveVisual ? kanagawa::kCarpYellow : kanagawa::kSpringGreen;

    for (int t = 6; t >= 0; --t)
    {
        const float a = sweepAngle - trailDir * (static_cast<float> (t) * 0.095f);
        const float alpha = (t == 0) ? 0.95f : (0.34f * (1.0f - static_cast<float> (t) / 7.0f));
        const juce::Colour col = sweepBaseCol.withAlpha (alpha);
        const float sa = std::sin (a);
        const float ca = -std::cos (a);

        for (int step = 1; step <= radarMaxR; ++step)
        {
            const int c = radarCenterCol + juce::roundToInt (sa * static_cast<float> (step));
            const int rr = radarCenterRow + juce::roundToInt (ca * static_cast<float> (step));
            setPixel (c, rr, col);
        }
    }

    // Quick matte #E6C384 scratch blip flash
    if (scratchFlashAlpha > 0.05f)
    {
        const float fr = static_cast<float> (radarMaxR) * 0.65f;
        const int fc = radarCenterCol + juce::roundToInt (std::sin (sweepAngle) * fr);
        const int frr = radarCenterRow - juce::roundToInt (std::cos (sweepAngle) * fr);
        const juce::Colour fCol = kanagawa::kCarpYellow.withAlpha (scratchFlashAlpha);
        setPixel (fc, frr, fCol);
        setPixel (fc + 1, frr, fCol);
        setPixel (fc, frr + 1, fCol);
        setPixel (fc + 1, frr + 1, fCol);
    }

    // Crisp square granular Cloud blips (#98BB6C) along polar rings
    const float cloudMix   = static_cast<float> (cloudSlider.getValue());
    const float scatterVal = static_cast<float> (cloudScatterSlider.getValue());
    const float skipVal    = static_cast<float> (cloudSkipSlider.getValue());
    const float erraticAmt = std::clamp (scatterVal * 0.6f + skipVal * 0.7f, 0.0f, 1.0f);

    if (cloudMix > 0.01f)
    {
        constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
        for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
        {
            const float bright = blipBrightness[i];
            const float baseAlpha = std::max (bright, grainAmp[i] * cloudMix * 0.30f);
            if (baseAlpha <= 0.04f)
                continue;

            const float fi = static_cast<float> (i);
            const float angleJitter  = erraticAmt * 0.24f * std::sin (jitterPhase * (1.3f + fi * 0.37f) + fi * 2.1f);
            const float radialJitter = erraticAmt * 0.14f * std::cos (jitterPhase * (1.7f + fi * 0.29f) + fi * 1.4f);

            const float blipAngle = std::fmod (fi * 1.0471975f + grainPos[i] * 0.9f + angleJitter + kTwoPi, kTwoPi);
            const float ringR = static_cast<float> (radarMaxR) * std::clamp (0.24f + 0.66f * grainPos[i] + radialJitter, 0.18f, 0.92f);

            const int bc = radarCenterCol + juce::roundToInt (std::sin (blipAngle) * ringR);
            const int br = radarCenterRow - juce::roundToInt (std::cos (blipAngle) * ringR);
            const juce::Colour bCol = kanagawa::kSpringGreen.withAlpha (std::clamp (baseAlpha, 0.0f, 0.95f));
            setPixel (bc, br, bCol);
            if (bright > 0.55f)
            {
                setPixel (bc + 1, br, bCol.withAlpha (baseAlpha * 0.6f));
                setPixel (bc, br + 1, bCol.withAlpha (baseAlpha * 0.6f));
            }
        }
    }

    // --- 2. Stepped Bitmap Live Waveform Trace (Center of LCD, cols 64..134) ---
    const int waveStartCol = 64;
    const int waveEndCol   = dividerCol - 4;
    const int waveCols     = waveEndCol - waveStartCol;
    const int waveCenterRow = rows / 2;

    // Horizontal center baseline dots
    for (int c = waveStartCol; c <= waveEndCol; c += 2)
        setPixel (c, waveCenterRow, kanagawa::kSumiInk4.withAlpha (0.35f));

    const float driftVal = static_cast<float> (driftSlider.getValue());
    const int sagPullRows = juce::roundToInt (smoothedSagVisual * 6.0f);
    const int driftRowOff = juce::roundToInt (smoothedDriftY * driftVal * 3.0f);
    const int driftColOff = juce::roundToInt (smoothedDriftX * driftVal * 2.0f);
    const int baseRow = waveCenterRow + sagPullRows + driftRowOff;
    const float ampRows = static_cast<float> (rows) * 0.36f;

    int prevRow = baseRow;
    for (int i = 0; i <= waveCols; ++i)
    {
        const uint32_t sampleIdx = static_cast<uint32_t> ((i * static_cast<int> (kScopePoints - 1)) / std::max (1, waveCols));
        const float sample = std::clamp (scopeSamples[sampleIdx], -1.0f, 1.0f);
        const int r = std::clamp (baseRow - juce::roundToInt (sample * ampRows), 2, rows - 3);
        const int c = waveStartCol + i + driftColOff;

        if (c >= waveStartCol && c <= waveEndCol)
        {
            // Connect stepped vertical jumps with crisp pixels
            const int rMin = std::min (prevRow, r);
            const int rMax = std::max (prevRow, r);
            for (int rr = rMin; rr <= rMax; ++rr)
                setPixel (c, rr, kanagawa::kCrystalBlue);
        }
        prevRow = r;
    }

    // --- 3. Weiss-Style Numeric Telemetry Column (Right Side of LCD) ---
    const int telX = gx0 + (dividerCol + 4) * kPitch;
    const int telW = area.getRight() - telX - 8;
    const int telTop = area.getY() + 10;

    auto drawPixelBar = [&] (int startCol, int row, int numSegments, float normValue, juce::Colour activeCol, bool yellowPeak)
    {
        const int lit = juce::roundToInt (std::clamp (normValue, 0.0f, 1.0f) * static_cast<float> (numSegments));
        for (int s = 0; s < numSegments; ++s)
        {
            const int col = startCol + s * 2;
            juce::Colour c = kanagawa::kFujiGray.withAlpha (0.20f);
            if (s < lit)
                c = (yellowPeak && s >= numSegments - 4) ? kanagawa::kCarpYellow : activeCol;

            setPixel (col, row, c);
            setPixel (col, row + 1, c);
        }
    };

    auto lcdFont = rackLnf.makeMonoFont (9.5f, false);
    lcdFont.setExtraKerningFactor (0.08f);
    g.setFont (lcdFont);

    // Preset Index & Name
    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setColour (kanagawa::kCarpYellow);
    g.drawText (pNum + " // " + pName, telX, telTop, telW, 14, juce::Justification::centredLeft);

    // SAG dB Reduction Meter + Segmented Pixel Bar
    const float sagDb = -smoothedSagVisual * 12.0f;
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("SAG GR", telX, telTop + 22, 60, 13, juce::Justification::centredLeft);
    g.setColour (smoothedSagVisual > 0.04f ? kanagawa::kSpringGreen : kanagawa::kFujiWhite);
    g.drawText (juce::String (sagDb, 1) + " dB", telX + 60, telTop + 22, telW - 60, 13, juce::Justification::centredRight);
    drawPixelBar (dividerCol + 4, 15, 36, smoothedSagVisual, kanagawa::kSpringGreen, true);

    // OUT Peak Meter + Segmented Pixel Bar
    const float outDb = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("OUT PK", telX, telTop + 54, 60, 13, juce::Justification::centredLeft);
    g.setColour (outDb > -1.5f ? kanagawa::kCarpYellow : kanagawa::kCrystalBlue);
    g.drawText ((outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB")), telX + 60, telTop + 54, telW - 60, 13, juce::Justification::centredRight);
    drawPixelBar (dividerCol + 4, 26, 36, outNorm, kanagawa::kCrystalBlue, true);

    // MIX % + Motor / Buffer Telemetry
    const int mixPct = juce::roundToInt (static_cast<float> (mixSlider.getValue()) * 100.0f);
    const bool freezeOn = cloudFreezeButton.getToggleState();

    g.setColour (kanagawa::kFujiGray);
    g.drawText ("MIX", telX, telTop + 92, 42, 13, juce::Justification::centredLeft);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText (juce::String (mixPct) + "%", telX + 42, telTop + 92, 54, 13, juce::Justification::centredLeft);

    g.setColour (kanagawa::kFujiGray);
    g.drawText ("MOTOR", telX + 106, telTop + 92, 48, 13, juce::Justification::centredLeft);
    g.setColour (scratchActiveVisual ? kanagawa::kCarpYellow : kanagawa::kSpringGreen);
    g.drawText (scratchActiveVisual ? "SCRUB" : (juce::String (currentGlideRatio, 2) + "X"),
                telX + 154, telTop + 92, telW - 154, 13, juce::Justification::centredRight);

    g.setColour (kanagawa::kFujiGray);
    g.drawText ("BUF", telX, telTop + 112, 42, 13, juce::Justification::centredLeft);
    g.setColour (freezeOn ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
    g.drawText (freezeOn ? "FREEZE" : "1.0S", telX + 42, telTop + 112, 58, 13, juce::Justification::centredLeft);

    g.setColour (kanagawa::kFujiGray);
    g.drawText ("LIM", telX + 106, telTop + 112, 48, 13, juce::Justification::centredLeft);
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("-0.5dB", telX + 154, telTop + 112, telW - 154, 13, juce::Justification::centredRight);

    // Subtle LCD glass reflection strip across the top edge (#DCD7BA at 3% opacity)
    juce::Path glassSheen;
    glassSheen.startNewSubPath (static_cast<float> (area.getX()), static_cast<float> (area.getY()));
    glassSheen.lineTo (static_cast<float> (area.getRight()), static_cast<float> (area.getY()));
    glassSheen.lineTo (static_cast<float> (area.getRight()), static_cast<float> (area.getY() + 18));
    glassSheen.quadraticTo (static_cast<float> (area.getCentreX()), static_cast<float> (area.getY() + 26),
                            static_cast<float> (area.getX()), static_cast<float> (area.getY() + 18));
    glassSheen.closeSubPath();
    g.setColour (kanagawa::kFujiWhite.withAlpha (0.03f));
    g.fillPath (glassSheen);

    g.restoreState();
}

void SagCloudAudioProcessorEditor::drawDrawerBay (juce::Graphics& g) const
{
    if (activeDrawer == ActiveDrawer::None)
        return;

    // Recessed hardware calibration bay (#121218) with inner shadow + bottom lip + corner registration marks
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (drawerArea);

    g.setColour (kanagawa::kInnerShadow);
    g.drawLine (drawerArea.getX(), drawerArea.getY() + 0.5f, drawerArea.getRight(), drawerArea.getY() + 0.5f, 1.0f);
    g.drawLine (drawerArea.getX() + 0.5f, drawerArea.getY(), drawerArea.getX() + 0.5f, drawerArea.getBottom(), 1.0f);

    g.setColour (kanagawa::kBottomLip);
    g.drawLine (drawerArea.getX(), drawerArea.getBottom() - 0.5f, drawerArea.getRight(), drawerArea.getBottom() - 0.5f, 1.0f);
    g.drawLine (drawerArea.getRight() - 0.5f, drawerArea.getY(), drawerArea.getRight() - 0.5f, drawerArea.getBottom(), 1.0f);

    drawCornerBrackets (g, drawerArea, 8.0f, kanagawa::kOniViolet);

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:      title = "CAL BAY 01 // SAG ENVELOPE & TRIM";       break;
        case ActiveDrawer::Cloud:    title = "CAL BAY 02 // CLOUD GRANULAR & ABSTRACT"; break;
        case ActiveDrawer::Drift:    title = "CAL BAY 03 // DRIFT WOW, FLUTTER & PHASE";break;
        case ActiveDrawer::Murk:     title = "CAL BAY 04 // MURK TAPE & RESONANT LPF";  break;
        case ActiveDrawer::Feedback: title = "CAL BAY 05 // FEEDBACK DELAY & HAZE";     break;
        case ActiveDrawer::HalfTime: title = "CAL BAY 06 // VARISPEED & VINYL SCRATCH"; break;
        case ActiveDrawer::None:     break;
    }

    auto font = rackLnf.makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kCarpYellow);
    g.drawText (title,
                static_cast<int> (drawerArea.getX()) + 10,
                static_cast<int> (drawerArea.getY()) + 4,
                380, 14, juce::Justification::centredLeft);

    if (isTwoRowDrawer())
    {
        const float midY = drawerArea.getY() + 92.0f;
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.38f));
        g.drawLine (drawerArea.getX() + 12.0f, midY, drawerArea.getRight() - 12.0f, midY, 1.0f);
    }
}

void SagCloudAudioProcessorEditor::drawHoverTooltip (juce::Graphics& g) const
{
    if (! tooltipVisible || activeTooltipText.isEmpty())
        return;

    auto font = rackLnf.makeMonoFont (10.0f);
    g.setFont (font);

    const int textW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, activeTooltipText)));
    const int boxW  = std::min (getWidth() - 24, textW + 18);
    const int boxH  = 24;

    int bx = tooltipAnchor.x - boxW / 2;
    int by = tooltipAnchor.y - boxH - 12;
    if (by < 46)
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
    // 1. Matte Kanagawa sumiInk1 rack faceplate + cached 128x128 anodized aluminum grain (~2.5% opacity)
    g.fillAll (kanagawa::kSumiInk1);

    if (anodizedGrainImage.isValid())
    {
        g.setTiledImageFill (anodizedGrainImage, 0, 0, 0.025f);
        g.fillAll();
    }

    // Outer rack bezel hairline + corner hardware screws
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.8f));
    g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);
    drawHardwareScrew (g, 9.0f, 9.0f);
    drawHardwareScrew (g, static_cast<float> (getWidth()) - 9.0f, 9.0f);
    drawHardwareScrew (g, 9.0f, static_cast<float> (getHeight()) - 9.0f);
    drawHardwareScrew (g, static_cast<float> (getWidth()) - 9.0f, static_cast<float> (getHeight()) - 9.0f);

    // 2. Top Rack Header Strip (42px tall)
    g.setColour (kanagawa::kSumiInk0.withAlpha (0.72f));
    g.fillRect (1, 1, getWidth() - 2, 41);
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.75f));
    g.drawLine (0.0f, 42.0f, static_cast<float> (getWidth()), 42.0f, 1.0f);

    // Left Bezel: Horizontal status LED slit + SAG // CLOUD + MODEL SC-01 // TOKYO-SPEC
    g.setColour (kanagawa::kInnerShadow);
    g.fillRect (19.0f, 12.0f, 5.0f, 18.0f);
    g.setColour (kanagawa::kSpringGreen);
    g.fillRect (20.0f, 13.0f, 3.0f, 16.0f);

    auto titleFont = rackLnf.makeMonoFont (12.5f, true);
    titleFont.setExtraKerningFactor (0.16f);
    g.setFont (titleFont);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText ("SAG // CLOUD", 30, 5, 178, 18, juce::Justification::centredLeft);

    auto modelFont = rackLnf.makeMonoFont (7.8f, false);
    modelFont.setExtraKerningFactor (0.14f);
    g.setFont (modelFont);
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("MODEL SC-01 // TOKYO-SPEC", 30, 22, 180, 14, juce::Justification::centredLeft);

    // 3. Recessed Weiss-Style Bitmap LCD Display
    drawBitmapLcdDisplay (g, lcdArea);

    // 4. Control Deck Architectural Grid + Corner Registration Marks
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.45f));
    g.drawRect (deckArea, 1.0f);
    drawCornerBrackets (g, deckArea, 9.0f, kanagawa::kSumiInk4);

    // Subtle hairline divider between Primary Encoders (Row 1) and Utility Strip (Row 2)
    const float rowDividerY = deckArea.getY() + 124.0f;
    g.setColour (kanagawa::kSumiInk4.withAlpha (0.40f));
    g.drawLine (deckArea.getX() + 12.0f, rowDividerY, deckArea.getRight() - 12.0f, rowDividerY, 1.0f);

    // Subtle vertical hairline column guides on Row 1 for architectural precision
    const float colW = (deckArea.getWidth() - 24.0f) * 0.25f;
    for (int c = 1; c < 4; ++c)
    {
        const float vx = deckArea.getX() + 12.0f + static_cast<float> (c) * colW;
        g.setColour (kanagawa::kSumiInk4.withAlpha (0.20f));
        g.drawLine (vx, deckArea.getY() + 8.0f, vx, rowDividerY - 6.0f, 1.0f);
    }

    // 5. Expandable Calibration Bay (when active)
    drawDrawerBay (g);
}

void SagCloudAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    drawHoverTooltip (g);
}
