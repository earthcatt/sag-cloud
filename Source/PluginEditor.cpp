#include "PluginEditor.h"

#include <cmath>

namespace
{
constexpr int kPx = 2; // 2px virtual pixel grid for crisp retro JRPG snapping

inline int snap2 (int v) noexcept { return (v / kPx) * kPx; }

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
// JrpgHardwareLookAndFeel (PC-98 / SFC Pixel-Snapped JRPG Console x Kanagawa)
//==============================================================================
JrpgHardwareLookAndFeel::JrpgHardwareLookAndFeel()
    : monoTypefaceName (resolveCrossPlatformMonoFont())
{
    setColour (juce::ComboBox::backgroundColourId, kanagawa::kSumiInk0);
    setColour (juce::ComboBox::outlineColourId, kanagawa::kSumiInk4);
    setColour (juce::ComboBox::textColourId, kanagawa::kFujiWhite);
    setColour (juce::ComboBox::arrowColourId, kanagawa::kCarpYellow);

    setColour (juce::PopupMenu::backgroundColourId, kanagawa::kSumiInk0);
    setColour (juce::PopupMenu::textColourId, kanagawa::kFujiWhite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kanagawa::kSumiInk1);
    setColour (juce::PopupMenu::highlightedTextColourId, kanagawa::kCarpYellow);
}

juce::Font JrpgHardwareLookAndFeel::makeMonoFont (float size, bool bold) const
{
    auto options = juce::FontOptions (monoTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (options);
}

void JrpgHardwareLookAndFeel::drawSteppedWindow (juce::Graphics& g,
                                                 juce::Rectangle<int> bounds,
                                                 juce::Colour fillCol,
                                                 juce::Colour frameCol,
                                                 juce::Colour cornerCol)
{
    const int x = snap2 (bounds.getX());
    const int y = snap2 (bounds.getY());
    const int w = snap2 (bounds.getWidth());
    const int h = snap2 (bounds.getHeight());
    if (w < 12 || h < 12)
        return;

    // 1. Interior fill (stepped inside outer notched border)
    g.setColour (fillCol);
    g.fillRect (x + kPx * 2, y + kPx * 2, w - kPx * 4, h - kPx * 4);

    // 2. Outer #121218 stepped outline (notched 1 virtual pixel at all 4 corners)
    g.setColour (kanagawa::kSumiInk0);
    g.fillRect (x + kPx, y, w - kPx * 2, kPx);                 // top
    g.fillRect (x + kPx, y + h - kPx, w - kPx * 2, kPx);       // bottom
    g.fillRect (x, y + kPx, kPx, h - kPx * 2);                 // left
    g.fillRect (x + w - kPx, y + kPx, kPx, h - kPx * 2);       // right

    // 3. Classic JRPG parchment / slate inner frame
    g.setColour (frameCol);
    g.fillRect (x + kPx * 2, y + kPx, w - kPx * 4, kPx);           // top
    g.fillRect (x + kPx * 2, y + h - kPx * 2, w - kPx * 4, kPx);   // bottom
    g.fillRect (x + kPx, y + kPx * 2, kPx, h - kPx * 4);           // left
    g.fillRect (x + w - kPx * 2, y + kPx * 2, kPx, h - kPx * 4);   // right

    // 4. Stepped corner accent rivets
    g.setColour (cornerCol);
    g.fillRect (x + kPx, y + kPx, kPx, kPx);
    g.fillRect (x + w - kPx * 2, y + kPx, kPx, kPx);
    g.fillRect (x + kPx, y + h - kPx * 2, kPx, kPx);
    g.fillRect (x + w - kPx * 2, y + h - kPx * 2, kPx, kPx);
}

void JrpgHardwareLookAndFeel::drawPixelCursor (juce::Graphics& g, int x, int y, juce::Colour col)
{
    // Crisp 5x3 virtual-pixel JRPG command arrow (▸) snapped to 2px blocks
    const int sx = snap2 (x);
    const int sy = snap2 (y);
    g.setColour (col);
    g.fillRect (sx,           sy,           kPx, kPx * 5);
    g.fillRect (sx + kPx,     sy + kPx,     kPx, kPx * 3);
    g.fillRect (sx + kPx * 2, sy + kPx * 2, kPx, kPx);
}

void JrpgHardwareLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                int x, int y, int width, int height,
                                                float sliderPosProportional,
                                                float rotaryStartAngle,
                                                float rotaryEndAngle,
                                                juce::Slider& slider)
{
    // Pixel-Art Bitmap Hardware Dial on strict 2px virtual grid (zero smooth curves)
    const int cx = snap2 (x + width / 2);
    const int cy = snap2 (y + height / 2);
    const int maxCells = std::max (8, (std::min (width, height) / 2) / kPx);
    const bool isLarge = (maxCells >= 15);

    const int tickRCells = maxCells - 1;
    const int capRCells  = isLarge ? (maxCells - 4) : (maxCells - 3);
    const float angle    = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Discrete blocky radial arc segments around the outside (#54546D -> #7E9CD8 / #DCD7BA)
    constexpr int kNumSegments = 15;
    for (int i = 0; i < kNumSegments; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (kNumSegments - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const int gx = juce::roundToInt (std::sin (a) * static_cast<float> (tickRCells));
        const int gy = juce::roundToInt (-std::cos (a) * static_cast<float> (tickRCells));

        const bool isLit = (norm <= sliderPosProportional + 0.01f && sliderPosProportional > 0.005f);
        const bool isLead = isLit && (norm + (1.0f / static_cast<float> (kNumSegments)) > sliderPosProportional);

        if (isLead)
            g.setColour (kanagawa::kFujiWhite);
        else if (isLit)
            g.setColour (kanagawa::kCrystalBlue);
        else
            g.setColour (kanagawa::kSumiInk4);

        g.fillRect (cx + gx * kPx, cy + gy * kPx, kPx, kPx);
    }

    // 2. Chunky dark #121218 drop shadow offset 1 virtual pixel down-right
    const int rSq = capRCells * capRCells;
    g.setColour (kanagawa::kSumiInk0);
    for (int dy = -capRCells; dy <= capRCells; ++dy)
    {
        for (int dx = -capRCells; dx <= capRCells; ++dx)
        {
            if (dx * dx + dy * dy <= rSq)
                g.fillRect (cx + (dx + 1) * kPx, cy + (dy + 1) * kPx, kPx, kPx);
        }
    }

    // 3. Pixel-art circular dial cap with dithered/beveled metallic shading & stepped outline
    const int innerSq = (capRCells - 1) * (capRCells - 1);
    const bool hovered = slider.isMouseOverOrDragging();
    const juce::Colour rimCol = hovered ? kanagawa::kCarpYellow : kanagawa::kFujiWhite;

    for (int dy = -capRCells; dy <= capRCells; ++dy)
    {
        for (int dx = -capRCells; dx <= capRCells; ++dx)
        {
            const int d2 = dx * dx + dy * dy;
            if (d2 > rSq)
                continue;

            juce::Colour cellCol;
            if (d2 > innerSq)
            {
                // Stepped outer pixel ring (top-left brighter parchment/gold, bottom-right slate)
                cellCol = (dx + dy <= 0) ? rimCol : kanagawa::kSumiInk4;
            }
            else
            {
                // Dithered metallic cap bevel (#2A2A37 top-left -> #1F1F28 mid -> #16161D bottom-right)
                const int diag = dx + dy;
                const bool checker = ((dx + dy) & 1) == 0;
                if (diag < -capRCells / 2)
                    cellCol = kanagawa::kCapHighlight;
                else if (diag < 0)
                    cellCol = checker ? kanagawa::kCapHighlight : kanagawa::kSumiInk1;
                else if (diag < capRCells / 2)
                    cellCol = checker ? kanagawa::kSumiInk1 : kanagawa::kCapShadow;
                else
                    cellCol = kanagawa::kCapShadow;
            }

            g.setColour (cellCol);
            g.fillRect (cx + dx * kPx, cy + dy * kPx, kPx, kPx);
        }
    }

    // 4. Chunky pixel-stepped pointer needle in #DCD7BA tipped with #E6C384
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);
    const int startStep = std::max (2, capRCells / 2);
    const int endStep   = capRCells - 1;

    for (int s = startStep; s <= endStep; ++s)
    {
        const int px = juce::roundToInt (sinA * static_cast<float> (s));
        const int py = juce::roundToInt (cosA * static_cast<float> (s));
        g.setColour (s == endStep ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
        g.fillRect (cx + px * kPx, cy + py * kPx, kPx, kPx);
    }

    // 5. Crisp monospace numeric readout inside cap
    g.setFont (makeMonoFont (isLarge ? 10.0f : 8.5f, true));
    g.setColour (hovered ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    const int textW = std::max (24, (capRCells * 2 - 2) * kPx);
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (cx - textW / 2, cy - 7, textW, 14),
                      juce::Justification::centred, 1);
}

void JrpgHardwareLookAndFeel::drawToggleButton (juce::Graphics& g,
                                                juce::ToggleButton& button,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool /*shouldDrawButtonAsDown*/)
{
    const auto b = button.getLocalBounds();
    const bool on = button.getToggleState();

    // Stepped pixel command button; inverts cleanly to matte #E6C384 when latched
    if (on)
    {
        drawSteppedWindow (g, b, kanagawa::kCarpYellow, kanagawa::kFujiWhite, kanagawa::kCarpYellow);
        drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, kanagawa::kSumiInk0);
        g.setColour (kanagawa::kSumiInk0);
    }
    else
    {
        const juce::Colour frame = shouldDrawButtonAsHighlighted ? kanagawa::kCarpYellow : kanagawa::kSumiInk4;
        const juce::Colour corner = shouldDrawButtonAsHighlighted ? kanagawa::kCarpYellow : kanagawa::kFujiWhite;
        drawSteppedWindow (g, b, kanagawa::kSumiInk0, frame, corner);
        if (shouldDrawButtonAsHighlighted)
            drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, kanagawa::kCarpYellow);
        g.setColour (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray);
    }

    auto font = makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.06f);
    g.setFont (font);
    g.drawFittedText (button.getButtonText(), b.withTrimmedLeft (12).withTrimmedRight (4), juce::Justification::centred, 1);
}

void JrpgHardwareLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                    juce::Button& button,
                                                    const juce::Colour& /*backgroundColour*/,
                                                    bool shouldDrawButtonAsHighlighted,
                                                    bool /*shouldDrawButtonAsDown*/)
{
    const auto b = button.getLocalBounds();
    const bool toggled = button.getToggleState();

    if (toggled)
    {
        drawSteppedWindow (g, b, kanagawa::kCarpYellow, kanagawa::kFujiWhite, kanagawa::kCarpYellow);
    }
    else
    {
        const juce::Colour frame = shouldDrawButtonAsHighlighted ? kanagawa::kCarpYellow : kanagawa::kSumiInk4;
        drawSteppedWindow (g, b, kanagawa::kSumiInk0, frame, shouldDrawButtonAsHighlighted ? kanagawa::kCarpYellow : kanagawa::kOldWhite);
    }
}

void JrpgHardwareLookAndFeel::drawButtonText (juce::Graphics& g,
                                              juce::TextButton& button,
                                              bool shouldDrawButtonAsHighlighted,
                                              bool /*shouldDrawButtonAsDown*/)
{
    const bool toggled = button.getToggleState();
    const auto b = button.getLocalBounds();
    const bool wideEnoughForCursor = (b.getWidth() >= 38);

    if (wideEnoughForCursor && (shouldDrawButtonAsHighlighted || toggled))
        drawPixelCursor (g, b.getX() + 5, b.getCentreY() - 5, toggled ? kanagawa::kSumiInk0 : kanagawa::kCarpYellow);

    auto font = makeMonoFont (9.5f, true);
    font.setExtraKerningFactor (0.06f);
    g.setFont (font);
    g.setColour (toggled ? kanagawa::kSumiInk0 : (shouldDrawButtonAsHighlighted ? kanagawa::kFujiWhite : kanagawa::kFujiGray));
    g.drawFittedText (button.getButtonText(),
                      wideEnoughForCursor ? b.withTrimmedLeft (10).withTrimmedRight (2) : b,
                      juce::Justification::centred, 1);
}

void JrpgHardwareLookAndFeel::drawComboBox (juce::Graphics& g,
                                            int width, int height,
                                            bool /*isButtonDown*/,
                                            int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                            juce::ComboBox& box)
{
    const bool hovered = box.isMouseOver() || box.isPopupActive();
    drawSteppedWindow (g, { 0, 0, width, height }, kanagawa::kSumiInk0,
                       hovered ? kanagawa::kCarpYellow : kanagawa::kSumiInk4,
                       hovered ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);

    // Pixel-art downward arrow (▾) on right
    const int ax = snap2 (width - 14);
    const int ay = snap2 (height / 2 - 2);
    g.setColour (hovered ? kanagawa::kCarpYellow : kanagawa::kFujiGray);
    g.fillRect (ax,           ay,       kPx * 3, kPx);
    g.fillRect (ax + kPx,     ay + kPx, kPx,     kPx);
}

void JrpgHardwareLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 2, box.getWidth() - 24, box.getHeight() - 4);
    label.setFont (makeMonoFont (10.0f, true));
    label.setColour (juce::Label::textColourId, kanagawa::kFujiWhite);
}

void JrpgHardwareLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    drawSteppedWindow (g, { 0, 0, width, height }, kanagawa::kSumiInk0, kanagawa::kFujiWhite, kanagawa::kCarpYellow);
}

void JrpgHardwareLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g,
                                                          const juce::Rectangle<int>& area,
                                                          const juce::String& sectionName)
{
    auto font = makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.14f);
    g.setFont (font);
    g.setColour (kanagawa::kFujiGray);
    g.drawFittedText ("-- " + sectionName.toUpperCase() + " --", area.reduced (8, 0), juce::Justification::centredLeft, 1);
}

void JrpgHardwareLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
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
        g.setColour (kanagawa::kSumiInk3);
        g.fillRect (area.getX() + 8, snap2 (area.getCentreY()), area.getWidth() - 16, kPx);
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour (kanagawa::kSumiInk1);
        g.fillRect (area.reduced (4, 1));
        drawPixelCursor (g, area.getX() + 6, area.getCentreY() - 5, kanagawa::kCarpYellow);
    }

    g.setFont (makeMonoFont (10.0f, isTicked || isHighlighted));
    g.setColour (isTicked ? kanagawa::kCarpYellow : (isHighlighted ? kanagawa::kFujiWhite : kanagawa::kOldWhite));
    g.drawFittedText (text, area.withTrimmedLeft (16).withTrimmedRight (6), juce::Justification::centredLeft, 1);
}

//==============================================================================
// SagCloudAudioProcessorEditor
//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&jrpgLnf);
    buildDitherPatternCache();
    setSize (kWidth, kCollapsedHeight);

    // --- Header: Editable BPM Input + Host Sync ---
    bpmTitleLabel.setText ("BPM", juce::dontSendNotification);
    bpmTitleLabel.setJustificationType (juce::Justification::centredRight);
    bpmTitleLabel.setFont (jrpgLnf.makeMonoFont (9.0f, true));
    bpmTitleLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addAndMakeVisible (bpmTitleLabel);

    bpmValueEditor.setEditable (true, true, false);
    bpmValueEditor.setJustificationType (juce::Justification::centred);
    bpmValueEditor.setFont (jrpgLnf.makeMonoFont (10.0f, true));
    bpmValueEditor.setColour (juce::Label::backgroundColourId, kanagawa::kSumiInk0);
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

    // --- Row 1: Primary Bitmap Hardware Dials with Dual Japanese/English Tags ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("SAG // \xe3\x82\xb5\xe3\x82\xb0"),   0.68, "SAG // loud hits drag pitch & choke battery", true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("CLOUD // \xe9\x9b\xb2"),              0.22, "CLOUD // tonal granular halo locked to musical intervals", true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("DRIFT // \xe6\x8f\xba"),              0.58, "DRIFT // slow wow & flutter tape pitch wander", true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("MURK // \xe6\xbf\x81"),               0.62, "MURK // warm tape saturation & dark resonant low-pass", true);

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

    // --- Drawer 1: SAG ---
    setupDial (sagMixSlider,     sagMixLabel,     "MIX",     1.0,  "SAG MIX // parallel wet/dry blend for Sag stage", false);
    setupDial (inputGainSlider,  inputGainLabel,  "IN GAIN", 0.0,  "IN GAIN // push quiet tracks into Sag or pull back hot buses", false);
    setupDial (sagAttackSlider,  sagAttackLabel,  "ATTACK",  12.0, "ATTACK // how quickly loud transients pull pitch down", false);
    setupDial (sagReleaseSlider, sagReleaseLabel, "RELEASE", 240.0,"RELEASE // battery recovery time back to true pitch", false);
    setupDial (sagPitchSlider,   sagPitchLabel,   "PITCH",   65.0, "PITCH DEPTH // maximum downward pitch droop in cents", false);
    setupDial (sagChokeSlider,   sagChokeLabel,   "CHOKE",   0.50, "CHOKE // soft-knee voltage compression & saturation bite", false);

    // --- Drawer 2: CLOUD ---
    setupDial (cloudMixSlider,     cloudMixLabel,     "MIX",     1.0,  "CLOUD MIX // parallel wet/dry blend for Cloud stage", false);
    setupDial (cloudSizeSlider,    cloudSizeLabel,    "SIZE",    260.0,"GRAIN SIZE // length of each overlapping granular window", false);
    setupDial (cloudDensitySlider, cloudDensityLabel, "DENSITY", 6.0,  "DENSITY // active simultaneous granular read heads (1-6)", false);
    setupDial (cloudSpreadSlider,  cloudSpreadLabel,  "SPREAD",  0.65, "SPREAD // stereo width of scattered tonal grains", false);
    setupDial (cloudScatterSlider, cloudScatterLabel, "SCATTER", 0.30, "SCATTER // randomizes grain start & timing for broken droplets", false);
    setupDial (cloudSmearSlider,   cloudSmearLabel,   "SMEAR",   0.80, "SMEAR // morphs crisp micro-chops into blurred ambient washes", false);
    setupDial (cloudSkipSlider,    cloudSkipLabel,    "SKIP",    0.08, "SKIP // probability of beat-like tonal buffer jumps", false);

    cloudIntervalLabel.setText ("INTERVAL", juce::dontSendNotification);
    cloudIntervalLabel.setJustificationType (juce::Justification::centred);
    cloudIntervalLabel.setFont (jrpgLnf.makeMonoFont (9.0f, true));
    cloudIntervalLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (cloudIntervalLabel);

    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    tooltipMap[&cloudIntervalBox] = "INTERVAL // locks grain pitch strictly to consonant intervals";

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    tooltipMap[&cloudFreezeButton] = "FREEZE // halts recording to loop current 1s buffer as a bed";

    // --- Drawer 3: DRIFT ---
    setupDial (driftMixSlider,          driftMixLabel,          "MIX",     1.0,  "DRIFT MIX // parallel wet/dry blend for tape Drift stage", false);
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, "WOW RATE // speed of slow tape capstan pitch drift", false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, "WOW DEPTH // intensity of slow wow & random walk", false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, "FLUTTER RATE // speed of faster motor vibration wobble", false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, "FLUTTER DEPTH // intensity of high-rate tape flutter", false);
    setupDial (driftPhaseSlider,        driftPhaseLabel,        "PHASE",   60.0, "PHASE OFFSET // decouples L/R wow & flutter phases (0-180 deg)", false);

    // --- Drawer 4: MURK ---
    setupDial (murkMixSlider,      murkMixLabel,      "MIX",     1.0,    "MURK MIX // parallel wet/dry blend for tape saturation & LPF", false);
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF",  12000.0,"CUTOFF // upper ceiling for the dark resonant low-pass", false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",   0.85,   "RESONANCE // filter peak emphasis at the cutoff edge", false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",   0.55,   "DRIVE // asymmetric tape saturation warmth & harmonics", false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",    0.35,   "GRIT // subtle upper-band sample-and-hold lo-fi dust", false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF", 0.50,   "L/R OFFSET // analog component mismatch for organic width", false);

    // --- Drawer 5: FEEDBACK ---
    setupDial (fbMixSlider,    fbMixLabel,    "MIX",    1.0,    "FEEDBACK MIX // parallel wet/dry blend for feedback return", false);
    setupDial (fbDelaySlider,  fbDelayLabel,  "DELAY",  210.0,  "DELAY TAP // feedback loop tap offset in milliseconds", false);
    setupDial (fbAmountSlider, fbAmountLabel, "AMOUNT", 0.24,   "AMOUNT // feedback loop regeneration intensity", false);
    setupDial (fbHpfSlider,    fbHpfLabel,    "HPF",    180.0,  "LOOP HPF // cuts muddy lows inside feedback for warm haze", false);
    setupDial (fbLpfSlider,    fbLpfLabel,    "LPF",    3800.0, "LOOP LPF // rolls off highs inside feedback so repeats melt", false);

    // --- Drawer 6: HALF-TIME & VINYL SCRATCH ---
    setupDial (halfTimeMixSlider,    halfTimeMixLabel,    "MIX",    1.0,   "HALF-TIME MIX // parallel wet/dry blend for Varispeed stage", false);
    setupDial (halfTimeWindowSlider, halfTimeWindowLabel, "WINDOW", 400.0, "WINDOW // dual-head Hann crossfade grain length (ms)", false);
    setupDial (glideTimeSlider,      glideTimeLabel,      "GLIDE",  240.0, "GLIDE TIME // cassette-motor pitch slew on Half-Time & Intervals", false);

    halfTimeRatioLabel.setText ("RATIO", juce::dontSendNotification);
    halfTimeRatioLabel.setJustificationType (juce::Justification::centred);
    halfTimeRatioLabel.setFont (jrpgLnf.makeMonoFont (9.0f, true));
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
    scratchPatternLabel.setFont (jrpgLnf.makeMonoFont (9.0f, true));
    scratchPatternLabel.setColour (juce::Label::textColourId, kanagawa::kFujiGray);
    addChildComponent (scratchPatternLabel);

    scratchPatternBox.addItemList ({ "Rewind Dip", "Baby Scratch", "Drag Stop" }, 1);
    addChildComponent (scratchPatternBox);
    tooltipMap[&scratchPatternBox] = "PATTERN // scrub curve fired by automation scratchTrigger";

    scratchSyncLabel.setText ("SYNC", juce::dontSendNotification);
    scratchSyncLabel.setJustificationType (juce::Justification::centred);
    scratchSyncLabel.setFont (jrpgLnf.makeMonoFont (9.0f, true));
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

void SagCloudAudioProcessorEditor::buildDitherPatternCache()
{
    // Pre-render 64x64 2px Bayer ordered-dither shading tile (PC-98 / SFC matte aesthetic)
    ditherPatternImage = juce::Image (juce::Image::ARGB, 64, 64, true);
    juce::Graphics g (ditherPatternImage);
    g.fillAll (kanagawa::kSumiInk1);

    // 4x4 ordered Bayer dither dots snapped strictly to 2px cells
    for (int y = 0; y < 64; y += 2)
    {
        for (int x = 0; x < 64; x += 2)
        {
            const int bx = (x / 2) & 3;
            const int by = (y / 2) & 3;
            if ((bx == 0 && by == 0) || (bx == 2 && by == 2))
            {
                g.setColour (kanagawa::kSumiInk0.withAlpha (0.28f));
                g.fillRect (x, y, 2, 2);
            }
            else if ((bx == 2 && by == 0) || (bx == 0 && by == 2))
            {
                g.setColour (kanagawa::kSumiInk3.withAlpha (0.16f));
                g.fillRect (x, y, 2, 2);
            }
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

    // Double-bordered stepped JRPG window framing the recessed LCD well
    JrpgHardwareLookAndFeel::drawSteppedWindow (g, { 0, 0, w, h }, kanagawa::kSumiInk0, kanagawa::kFujiWhite, kanagawa::kCarpYellow);

    // Unlit physical dot-matrix grid inside window (2x2 pixel cells with 1px gaps)
    g.setColour (kanagawa::kFujiGray.withAlpha (0.07f));
    for (int y = 6; y < h - 6; y += 3)
        for (int x = 6; x < w - 6; x += 3)
            g.fillRect (x, y, 2, 2);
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
    auto font = jrpgLnf.makeMonoFont (isLarge ? 9.5f : 9.0f, true);
    font.setExtraKerningFactor (0.06f);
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

    repaint (lcdArea);
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 44;

    // Header middle: [BPM] [120.0] [HOST] (snapped to 2px grid)
    bpmTitleLabel.setBounds  (212, 12, 28, 22);
    bpmValueEditor.setBounds (242, 12, 52, 22);
    hostBpmButton.setBounds  (298, 12, 56, 22);

    // Header right: Preset Browser [<] [ComboBox] [>] [SAVE] [LOAD]
    int rx = getWidth() - pad;
    loadPresetBtn.setBounds (rx - 46, 12, 46, 22); rx -= 50;
    savePresetBtn.setBounds (rx - 46, 12, 46, 22); rx -= 52;
    nextPresetBtn.setBounds (rx - 22, 12, 22, 22); rx -= 24;
    presetBox.setBounds     (rx - 150, 12, 150, 22); rx -= 152;
    prevPresetBtn.setBounds (rx - 22, 12, 22, 22);

    // Top Center JRPG Window Bitmap LCD Bay (688 x 172 px)
    lcdArea = juce::Rectangle<int> (pad, headerH + 6, getWidth() - pad * 2, 172);
    rebuildLcdGridCache();

    // Main Command Deck Window (Row 1 + Row 2)
    deckArea = juce::Rectangle<int> (pad, lcdArea.getBottom() + 10, getWidth() - pad * 2, 224);

    const int deckX = deckArea.getX() + 12;
    const int deckW = deckArea.getWidth() - 24;
    const int colW  = deckW / 4;

    // Row 1: 4 Large Bitmap Hardware Dials + [ + ] Drawer Toggles
    const int row1Y = deckArea.getY() + 10;
    const int bigDial = 72;

    auto placePrimaryDial = [&] (int col, juce::Slider& s, juce::Label& l, juce::TextButton& b)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - bigDial / 2, row1Y, bigDial, bigDial);
        l.setBounds (cx - 72, row1Y + bigDial, 144, 14);
        b.setBounds (cx - 14, row1Y + bigDial + 16, 28, 16);
    };

    placePrimaryDial (0, sagSlider,   sagLabel,   sagDrawerBtn);
    placePrimaryDial (1, cloudSlider, cloudLabel, cloudDrawerBtn);
    placePrimaryDial (2, driftSlider, driftLabel, driftDrawerBtn);
    placePrimaryDial (3, murkSlider,  murkLabel,  murkDrawerBtn);

    // Row 2: Utility Strip
    const int row2Y = row1Y + bigDial + 46;
    const int smallDial = 48;

    auto placeUtilityDial = [&] (int col, juce::Slider& s, juce::Label& l)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - smallDial / 2, row2Y, smallDial, smallDial);
        l.setBounds (cx - 42, row2Y + smallDial, 84, 14);
    };

    placeUtilityDial (0, mixSlider,      mixLabel);
    placeUtilityDial (1, feedbackSlider, feedbackLabel);
    placeUtilityDial (2, outputSlider,   outputLabel);

    const int fbCx = snap2 (deckX + 1 * colW + colW / 2);
    feedbackDrawerBtn.setBounds (fbCx - 14, row2Y + smallDial + 16, 28, 16);

    const int col3Cx = snap2 (deckX + 3 * colW + colW / 2);
    halfTimeButton.setBounds    (col3Cx - 78, row2Y + 12, 84, 28);
    scratchButton.setBounds     (col3Cx + 10, row2Y + 12, 70, 28);
    halfTimeDrawerBtn.setBounds (col3Cx - 14, row2Y + smallDial + 16, 28, 16);

    // Expandable JRPG Calibration Drawer Window
    const int drawerH = isTwoRowDrawer() ? 172 : 100;
    drawerArea = juce::Rectangle<int> (pad, deckArea.getBottom() + 10, getWidth() - pad * 2, drawerH);

    const int dX  = drawerArea.getX() + 12;
    const int dY1 = drawerArea.getY() + 22;
    const int dY2 = dY1 + 74;
    const int dW  = drawerArea.getWidth() - 24;
    const int dDial = 50;

    auto placeRowDial = [&] (int y, int idx, int totalCols, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = snap2 (dX + idx * slotW + slotW / 2);
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 42, y + dDial, 84, 14);
    };

    // Drawer 1: SAG
    placeRowDial (dY1, 0, 6, sagMixSlider,     sagMixLabel);
    placeRowDial (dY1, 1, 6, inputGainSlider,  inputGainLabel);
    placeRowDial (dY1, 2, 6, sagAttackSlider,  sagAttackLabel);
    placeRowDial (dY1, 3, 6, sagReleaseSlider, sagReleaseLabel);
    placeRowDial (dY1, 4, 6, sagPitchSlider,   sagPitchLabel);
    placeRowDial (dY1, 5, 6, sagChokeSlider,   sagChokeLabel);

    // Drawer 2: CLOUD
    placeRowDial (dY1, 0, 5, cloudMixSlider,     cloudMixLabel);
    placeRowDial (dY1, 1, 5, cloudSizeSlider,    cloudSizeLabel);
    placeRowDial (dY1, 2, 5, cloudDensitySlider, cloudDensityLabel);
    placeRowDial (dY1, 3, 5, cloudSpreadSlider,  cloudSpreadLabel);
    placeRowDial (dY1, 4, 5, cloudScatterSlider, cloudScatterLabel);

    placeRowDial (dY2, 0, 4, cloudSmearSlider, cloudSmearLabel);
    placeRowDial (dY2, 1, 4, cloudSkipSlider,  cloudSkipLabel);
    {
        const int slotW = dW / 4;
        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        cloudIntervalBox.setBounds   (c2 - 58, dY2 + 12, 116, 24);
        cloudIntervalLabel.setBounds (c2 - 44, dY2 + dDial, 88, 14);

        const int c3 = snap2 (dX + 3 * slotW + slotW / 2);
        cloudFreezeButton.setBounds (c3 - 48, dY2 + 10, 96, 28);
    }

    // Drawer 3: DRIFT
    placeRowDial (dY1, 0, 6, driftMixSlider,          driftMixLabel);
    placeRowDial (dY1, 1, 6, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dY1, 2, 6, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dY1, 3, 6, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dY1, 4, 6, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dY1, 5, 6, driftPhaseSlider,        driftPhaseLabel);

    // Drawer 4: MURK
    placeRowDial (dY1, 0, 6, murkMixSlider,      murkMixLabel);
    placeRowDial (dY1, 1, 6, murkCutoffSlider,   murkCutoffLabel);
    placeRowDial (dY1, 2, 6, murkResSlider,      murkResLabel);
    placeRowDial (dY1, 3, 6, murkDriveSlider,    murkDriveLabel);
    placeRowDial (dY1, 4, 6, murkGritSlider,     murkGritLabel);
    placeRowDial (dY1, 5, 6, murkLrOffsetSlider, murkLrOffsetLabel);

    // Drawer 5: FEEDBACK
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    // Drawer 6: HALF-TIME & VINYL SCRATCH
    placeRowDial (dY1, 0, 5, halfTimeMixSlider,    halfTimeMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        halfTimeRatioBox.setBounds   (c1 - 46, dY1 + 12, 92, 24);
        halfTimeRatioLabel.setBounds (c1 - 40, dY1 + dDial, 80, 14);
    }
    placeRowDial (dY1, 2, 5, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 5, glideTimeSlider,      glideTimeLabel);
    {
        const int slotW = dW / 5;
        const int c4 = snap2 (dX + 4 * slotW + slotW / 2);
        halfTimeReverseButton.setBounds (c4 - 48, dY1 + 10, 96, 28);
    }

    placeRowDial (dY2, 0, 5, scratchMixSlider, scratchMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        scratchPatternBox.setBounds   (c1 - 54, dY2 + 12, 108, 24);
        scratchPatternLabel.setBounds (c1 - 44, dY2 + dDial, 88, 14);

        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        scratchSyncBox.setBounds      (c2 - 46, dY2 + 12, 92, 24);
        scratchSyncLabel.setBounds    (c2 - 40, dY2 + dDial, 80, 14);
    }
    placeRowDial (dY2, 3, 5, scratchRateSlider,  scratchRateLabel);
    placeRowDial (dY2, 4, 5, scratchDepthSlider, scratchDepthLabel);
}

void SagCloudAudioProcessorEditor::drawBitmapLcdDisplay (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    if (lcdDotGridCache.isValid())
        g.drawImageAt (lcdDotGridCache, area.getX(), area.getY());

    g.saveState();
    g.reduceClipRegion (area.reduced (4));

    constexpr int kPitch = 3;
    const int gx0 = area.getX() + 6;
    const int gy0 = area.getY() + 6;
    const int cols = (area.getWidth() - 12) / kPitch;
    const int rows = (area.getHeight() - 12) / kPitch;

    auto setPixel = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < cols && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, 2, 2);
        }
    };

    const int dividerCol = 136;
    for (int r = 1; r < rows - 1; ++r)
        setPixel (dividerCol, r, kanagawa::kSumiInk4.withAlpha (0.55f));

    // --- 1. Pixelated Round Radar Scope (Left of LCD) ---
    const int radarCenterCol = 31;
    const int radarCenterRow = rows / 2;
    const int radarMaxR = std::min (radarCenterRow - 2, 23);

    const juce::Colour ringCol = kanagawa::kSumiInk4.withAlpha (0.45f);
    for (int ring = 1; ring <= 4; ++ring)
    {
        const float r = static_cast<float> (radarMaxR) * (static_cast<float> (ring) * 0.25f);
        const int steps = std::max (24, static_cast<int> (r * 6.5f));
        for (int s = 0; s < steps; ++s)
        {
            const float a = juce::MathConstants<float>::twoPi * (static_cast<float> (s) / static_cast<float> (steps));
            setPixel (radarCenterCol + juce::roundToInt (std::sin (a) * r),
                      radarCenterRow - juce::roundToInt (std::cos (a) * r),
                      ringCol);
        }
    }

    for (int d = -radarMaxR; d <= radarMaxR; ++d)
    {
        setPixel (radarCenterCol + d, radarCenterRow, kanagawa::kSumiInk4.withAlpha (0.30f));
        setPixel (radarCenterCol, radarCenterRow + d, kanagawa::kSumiInk4.withAlpha (0.30f));
    }

    // Stepped #98BB6C sweep arm + trailing pixels
    const float trailDir = (scratchActiveVisual && scratchVelocityVisual < 0.0f) ? -1.0f : 1.0f;
    const juce::Colour sweepBaseCol = scratchActiveVisual ? kanagawa::kCarpYellow : kanagawa::kSpringGreen;

    for (int t = 6; t >= 0; --t)
    {
        const float a = sweepAngle - trailDir * (static_cast<float> (t) * 0.095f);
        const float alpha = (t == 0) ? 0.96f : (0.36f * (1.0f - static_cast<float> (t) / 7.0f));
        const juce::Colour col = sweepBaseCol.withAlpha (alpha);
        const float sa = std::sin (a);
        const float ca = -std::cos (a);

        for (int step = 1; step <= radarMaxR; ++step)
            setPixel (radarCenterCol + juce::roundToInt (sa * static_cast<float> (step)),
                      radarCenterRow + juce::roundToInt (ca * static_cast<float> (step)),
                      col);
    }

    if (scratchFlashAlpha > 0.05f)
    {
        const float fr = static_cast<float> (radarMaxR) * 0.65f;
        const int fc = radarCenterCol + juce::roundToInt (std::sin (sweepAngle) * fr);
        const int frr = radarCenterRow - juce::roundToInt (std::cos (sweepAngle) * fr);
        const juce::Colour fCol = kanagawa::kCarpYellow.withAlpha (scratchFlashAlpha);
        setPixel (fc, frr, fCol); setPixel (fc + 1, frr, fCol);
        setPixel (fc, frr + 1, fCol); setPixel (fc + 1, frr + 1, fCol);
    }

    // Square granular Cloud blips (#98BB6C)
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

    // --- 2. Blocky MP-Style Stepped Waveform Trace (#7E9CD8) ---
    const int waveStartCol  = 62;
    const int waveEndCol    = dividerCol - 4;
    const int waveCols      = waveEndCol - waveStartCol;
    const int waveCenterRow = rows / 2;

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
            const int rMin = std::min (prevRow, r);
            const int rMax = std::max (prevRow, r);
            for (int rr = rMin; rr <= rMax; ++rr)
                setPixel (c, rr, kanagawa::kCrystalBlue);
        }
        prevRow = r;
    }

    // --- 3. JRPG HP/MP-Style Segmented Status Bars (Right Side of LCD) ---
    const int telX   = gx0 + (dividerCol + 4) * kPitch;
    const int telW   = area.getRight() - telX - 10;
    const int telTop = area.getY() + 10;

    auto drawJrpgStatusBar = [&] (int startCol, int row, int numSegments, float normValue, juce::Colour fillCol, bool goldPeak)
    {
        // Framed pixel bar track
        const int barX = gx0 + startCol * kPitch - 2;
        const int barY = gy0 + row * kPitch - 2;
        const int barW = numSegments * 2 * kPitch + 3;
        const int barH = 2 * kPitch + 3;

        g.setColour (kanagawa::kSumiInk3);
        g.fillRect (barX, barY, barW, 2);
        g.fillRect (barX, barY + barH - 2, barW, 2);
        g.fillRect (barX, barY, 2, barH);
        g.fillRect (barX + barW - 2, barY, 2, barH);

        const int lit = juce::roundToInt (std::clamp (normValue, 0.0f, 1.0f) * static_cast<float> (numSegments));
        for (int s = 0; s < numSegments; ++s)
        {
            const int col = startCol + s * 2;
            juce::Colour c = kanagawa::kSumiInk3.withAlpha (0.45f);
            if (s < lit)
                c = (goldPeak && s >= numSegments - 4) ? kanagawa::kCarpYellow : fillCol;

            setPixel (col, row, c);
            setPixel (col, row + 1, c);
        }
    };

    auto lcdFont = jrpgLnf.makeMonoFont (9.5f, true);
    lcdFont.setExtraKerningFactor (0.06f);
    g.setFont (lcdFont);

    // Preset Header with tiny pixel cursor ▸
    JrpgHardwareLookAndFeel::drawPixelCursor (g, telX, telTop + 2, kanagawa::kCarpYellow);
    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setColour (kanagawa::kCarpYellow);
    g.drawText (pNum + " // " + pName, telX + 10, telTop, telW - 10, 14, juce::Justification::centredLeft);

    // HP-Style SAG Reduction Bar (#98BB6C)
    const float sagDb = -smoothedSagVisual * 12.0f;
    g.setColour (kanagawa::kSpringGreen);
    g.drawText ("SAG", telX, telTop + 20, 42, 12, juce::Justification::centredLeft);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText (juce::String (sagDb, 1) + " dB", telX + 42, telTop + 20, telW - 42, 12, juce::Justification::centredRight);
    drawJrpgStatusBar (dividerCol + 4, 13, 35, smoothedSagVisual, kanagawa::kSpringGreen, true);

    // MP-Style MIX % Bar (#7E9CD8)
    const float mixNorm = static_cast<float> (mixSlider.getValue());
    g.setColour (kanagawa::kCrystalBlue);
    g.drawText ("MIX", telX, telTop + 52, 42, 12, juce::Justification::centredLeft);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText (juce::String (juce::roundToInt (mixNorm * 100.0f)) + "%", telX + 42, telTop + 52, telW - 42, 12, juce::Justification::centredRight);
    drawJrpgStatusBar (dividerCol + 4, 24, 35, mixNorm, kanagawa::kCrystalBlue, false);

    // OUT Peak Bar (#98BB6C -> #E6C384 limiter peak)
    const float outDb = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    g.setColour (outDb > -1.5f ? kanagawa::kCarpYellow : kanagawa::kOldWhite);
    g.drawText ("OUT", telX, telTop + 84, 42, 12, juce::Justification::centredLeft);
    g.setColour (outDb > -1.5f ? kanagawa::kCarpYellow : kanagawa::kFujiWhite);
    g.drawText ((outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB")), telX + 42, telTop + 84, telW - 42, 12, juce::Justification::centredRight);
    drawJrpgStatusBar (dividerCol + 4, 35, 35, outNorm, kanagawa::kSpringGreen, true);

    // Compact bottom status line
    const bool freezeOn = cloudFreezeButton.getToggleState();
    g.setFont (jrpgLnf.makeMonoFont (8.5f, true));
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("MTR:" + (scratchActiveVisual ? juce::String ("SCRUB") : (juce::String (currentGlideRatio, 2) + "X"))
                + "  BUF:" + (freezeOn ? "FRZ" : "1.0S")
                + "  LIM:-0.5",
                telX, telTop + 124, telW, 12, juce::Justification::centredLeft);

    g.restoreState();
}

void SagCloudAudioProcessorEditor::drawDrawerBay (juce::Graphics& g) const
{
    if (activeDrawer == ActiveDrawer::None)
        return;

    // Classic stepped JRPG sub-window for calibration drawer
    JrpgHardwareLookAndFeel::drawSteppedWindow (g, drawerArea, kanagawa::kSumiInk0, kanagawa::kFujiWhite, kanagawa::kCarpYellow);

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:      title = "CMD 01 // SAG ENVELOPE & TRIM";        break;
        case ActiveDrawer::Cloud:    title = "CMD 02 // CLOUD GRANULAR & ABSTRACT";  break;
        case ActiveDrawer::Drift:    title = "CMD 03 // DRIFT WOW, FLUTTER & PHASE"; break;
        case ActiveDrawer::Murk:     title = "CMD 04 // MURK TAPE & RESONANT LPF";   break;
        case ActiveDrawer::Feedback: title = "CMD 05 // FEEDBACK DELAY & HAZE";      break;
        case ActiveDrawer::HalfTime: title = "CMD 06 // VARISPEED & VINYL SCRATCH";  break;
        case ActiveDrawer::None:     break;
    }

    JrpgHardwareLookAndFeel::drawPixelCursor (g, drawerArea.getX() + 10, drawerArea.getY() + 7, kanagawa::kCarpYellow);

    auto font = jrpgLnf.makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.10f);
    g.setFont (font);
    g.setColour (kanagawa::kCarpYellow);
    g.drawText (title, drawerArea.getX() + 20, drawerArea.getY() + 5, 380, 14, juce::Justification::centredLeft);

    if (isTwoRowDrawer())
    {
        const int midY = snap2 (drawerArea.getY() + 92);
        g.setColour (kanagawa::kSumiInk3);
        g.fillRect (drawerArea.getX() + 12, midY, drawerArea.getWidth() - 24, kPx);
    }
}

void SagCloudAudioProcessorEditor::drawHoverTooltip (juce::Graphics& g) const
{
    if (! tooltipVisible || activeTooltipText.isEmpty())
        return;

    auto font = jrpgLnf.makeMonoFont (9.5f, true);
    g.setFont (font);

    const int textW = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, activeTooltipText)));
    const int boxW  = snap2 (std::min (getWidth() - 24, textW + 26));
    const int boxH  = 26;

    int bx = snap2 (tooltipAnchor.x - boxW / 2);
    int by = snap2 (tooltipAnchor.y - boxH - 12);
    if (by < 48)
        by = snap2 (tooltipAnchor.y + 18);

    bx = std::clamp (bx, 12, getWidth() - boxW - 12);
    by = std::clamp (by, 12, getHeight() - boxH - 12);

    const juce::Rectangle<int> box (bx, by, boxW, boxH);
    JrpgHardwareLookAndFeel::drawSteppedWindow (g, box, kanagawa::kSumiInk0, kanagawa::kFujiWhite, kanagawa::kCarpYellow);
    JrpgHardwareLookAndFeel::drawPixelCursor (g, bx + 8, by + 8, kanagawa::kCarpYellow);

    g.setColour (kanagawa::kFujiWhite);
    g.drawFittedText (activeTooltipText, box.withTrimmedLeft (18).withTrimmedRight (6), juce::Justification::centredLeft, 1);
}

void SagCloudAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);

    // 1. Pre-rendered 2px Bayer dithered Kanagawa sumiInk1 chassis (zero allocations)
    if (ditherPatternImage.isValid())
    {
        g.setTiledImageFill (ditherPatternImage, 0, 0, 1.0f);
        g.fillAll();
    }
    else
    {
        g.fillAll (kanagawa::kSumiInk1);
    }

    // Outer stepped JRPG chassis border
    g.setColour (kanagawa::kSumiInk0);
    g.drawRect (getLocalBounds(), kPx);
    g.setColour (kanagawa::kSumiInk4);
    g.drawRect (getLocalBounds().reduced (kPx), kPx);

    // 2. Top Header Command Strip (44px tall)
    JrpgHardwareLookAndFeel::drawSteppedWindow (g, { 10, 6, getWidth() - 20, 34 },
                                                kanagawa::kSumiInk0, kanagawa::kSumiInk4, kanagawa::kOldWhite);

    // Left Badge: Pixel status lamp + SAG // CLOUD + MODEL SC-01
    g.setColour (kanagawa::kSpringGreen);
    g.fillRect (20, 14, 6, 18);

    auto titleFont = jrpgLnf.makeMonoFont (12.0f, true);
    titleFont.setExtraKerningFactor (0.12f);
    g.setFont (titleFont);
    g.setColour (kanagawa::kFujiWhite);
    g.drawText ("SAG // CLOUD", 32, 9, 174, 16, juce::Justification::centredLeft);

    auto subFont = jrpgLnf.makeMonoFont (7.8f, true);
    subFont.setExtraKerningFactor (0.10f);
    g.setFont (subFont);
    g.setColour (kanagawa::kFujiGray);
    g.drawText ("SC-01 // TOKYO-SPEC", 32, 24, 174, 12, juce::Justification::centredLeft);

    // 3. Top Center Recessed Bitmap LCD Window
    drawBitmapLcdDisplay (g, lcdArea);

    // 4. Main Command Deck Double-Bordered JRPG Window
    JrpgHardwareLookAndFeel::drawSteppedWindow (g, deckArea, kanagawa::kSumiInk1, kanagawa::kFujiWhite, kanagawa::kCarpYellow);

    // Stepped 2px horizontal divider between Primary Dials (Row 1) and Utility Strip (Row 2)
    const int rowDividerY = snap2 (deckArea.getY() + 126);
    g.setColour (kanagawa::kSumiInk3);
    g.fillRect (deckArea.getX() + 12, rowDividerY, deckArea.getWidth() - 24, kPx);

    // Stepped 2px column dividers on Row 1
    const int colW = (deckArea.getWidth() - 24) / 4;
    for (int c = 1; c < 4; ++c)
    {
        const int vx = snap2 (deckArea.getX() + 12 + c * colW);
        g.setColour (kanagawa::kSumiInk3.withAlpha (0.7f));
        g.fillRect (vx, deckArea.getY() + 10, kPx, rowDividerY - deckArea.getY() - 16);
    }

    // 5. Expandable Calibration Bay Window (when active)
    drawDrawerBay (g);
}

void SagCloudAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    drawHoverTooltip (g);
}
