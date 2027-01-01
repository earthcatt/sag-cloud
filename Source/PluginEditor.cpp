#include "PluginEditor.h"

#include <cmath>

namespace
{
constexpr int kPx = 2; // 2px virtual pixel grid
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
// SunlitParchmentLookAndFeel (Warm Japanese Parchment & Cream Pixel Hardware)
//==============================================================================
SunlitParchmentLookAndFeel::SunlitParchmentLookAndFeel()
    : monoTypefaceName (resolveCrossPlatformMonoFont())
{
    setColour (juce::ComboBox::backgroundColourId, vbloom::kParchment);
    setColour (juce::ComboBox::outlineColourId, vbloom::kBorderDark);
    setColour (juce::ComboBox::textColourId, vbloom::kInkPrimary);
    setColour (juce::ComboBox::arrowColourId, vbloom::kInkPrimary);

    setColour (juce::PopupMenu::backgroundColourId, vbloom::kParchment);
    setColour (juce::PopupMenu::textColourId, vbloom::kInkPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, vbloom::kSunlitGold);
    setColour (juce::PopupMenu::highlightedTextColourId, vbloom::kInkPrimary);
}

juce::Font SunlitParchmentLookAndFeel::makeMonoFont (float size, bool bold) const
{
    auto options = juce::FontOptions (monoTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (options);
}

void SunlitParchmentLookAndFeel::drawSteppedWindow (juce::Graphics& g,
                                                    juce::Rectangle<int> bounds,
                                                    juce::Colour fillCol,
                                                    juce::Colour outerBorderCol,
                                                    juce::Colour innerFrameCol,
                                                    juce::Colour cornerCol)
{
    const int x = snap2 (bounds.getX());
    const int y = snap2 (bounds.getY());
    const int w = snap2 (bounds.getWidth());
    const int h = snap2 (bounds.getHeight());
    if (w < 12 || h < 12)
        return;

    // Interior fill
    g.setColour (fillCol);
    g.fillRect (x + kPx * 2, y + kPx * 2, w - kPx * 4, h - kPx * 4);

    // Outer stepped outline (notched corners)
    g.setColour (outerBorderCol);
    g.fillRect (x + kPx, y, w - kPx * 2, kPx);
    g.fillRect (x + kPx, y + h - kPx, w - kPx * 2, kPx);
    g.fillRect (x, y + kPx, kPx, h - kPx * 2);
    g.fillRect (x + w - kPx, y + kPx, kPx, h - kPx * 2);

    // Inner bevel/parchment frame
    g.setColour (innerFrameCol);
    g.fillRect (x + kPx * 2, y + kPx, w - kPx * 4, kPx);
    g.fillRect (x + kPx * 2, y + h - kPx * 2, w - kPx * 4, kPx);
    g.fillRect (x + kPx, y + kPx * 2, kPx, h - kPx * 4);
    g.fillRect (x + w - kPx * 2, y + kPx * 2, kPx, h - kPx * 4);

    // Corner pixels
    g.setColour (cornerCol);
    g.fillRect (x + kPx, y + kPx, kPx, kPx);
    g.fillRect (x + w - kPx * 2, y + kPx, kPx, kPx);
    g.fillRect (x + kPx, y + h - kPx * 2, kPx, kPx);
    g.fillRect (x + w - kPx * 2, y + h - kPx * 2, kPx, kPx);
}

void SunlitParchmentLookAndFeel::drawPixelCursor (juce::Graphics& g, int x, int y, juce::Colour col)
{
    const int sx = snap2 (x);
    const int sy = snap2 (y);
    g.setColour (col);
    g.fillRect (sx,           sy,           kPx, kPx * 5);
    g.fillRect (sx + kPx,     sy + kPx,     kPx, kPx * 3);
    g.fillRect (sx + kPx * 2, sy + kPx * 2, kPx, kPx);
}

void SunlitParchmentLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                   int x, int y, int width, int height,
                                                   float sliderPosProportional,
                                                   float rotaryStartAngle,
                                                   float rotaryEndAngle,
                                                   juce::Slider& slider)
{
    // Cream / Parchment Pixel-Art Hardware Dial on 2px virtual grid
    const int cx = snap2 (x + width / 2);
    const int cy = snap2 (y + height / 2);
    const int maxCells = std::max (8, (std::min (width, height) / 2) / kPx);
    const bool isLarge = (maxCells >= 15);

    const int tickRCells = maxCells - 1;
    const int capRCells  = isLarge ? (maxCells - 4) : (maxCells - 3);
    const float angle    = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Crisp radial ticks (#1F1F28 unlit / #D4A94E sunlit gold active progress arc)
    constexpr int kNumSegments = 15;
    for (int i = 0; i < kNumSegments; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (kNumSegments - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const int gx = juce::roundToInt (std::sin (a) * static_cast<float> (tickRCells));
        const int gy = juce::roundToInt (-std::cos (a) * static_cast<float> (tickRCells));

        const bool isLit = (norm <= sliderPosProportional + 0.01f && sliderPosProportional > 0.005f);
        g.setColour (isLit ? vbloom::kDeepGold : vbloom::kBorderMid);
        g.fillRect (cx + gx * kPx, cy + gy * kPx, kPx, kPx);
    }

    // 2. Subtle drop shadow offset 1 virtual pixel down-right
    const int rSq = capRCells * capRCells;
    g.setColour (vbloom::kBorderDark.withAlpha (0.45f));
    for (int dy = -capRCells; dy <= capRCells; ++dy)
        for (int dx = -capRCells; dx <= capRCells; ++dx)
            if (dx * dx + dy * dy <= rSq)
                g.fillRect (cx + (dx + 1) * kPx, cy + (dy + 1) * kPx, kPx, kPx);

    // 3. Parchment/Cream stepped circular cap (#F2ECDA top-left -> #CFC6AA bottom-right)
    const int innerSq = (capRCells - 1) * (capRCells - 1);
    const bool hovered = slider.isMouseOverOrDragging();
    const juce::Colour rimTop = hovered ? vbloom::kInkPrimary : vbloom::kBorderDark;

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
                cellCol = (dx + dy <= 0) ? rimTop : vbloom::kInkPrimary;
            }
            else
            {
                const int diag = dx + dy;
                const bool checker = ((dx + dy) & 1) == 0;
                if (diag < -capRCells / 2)
                    cellCol = vbloom::kBevelLight;
                else if (diag < 0)
                    cellCol = checker ? vbloom::kParchment : vbloom::kSunlitCream;
                else if (diag < capRCells / 2)
                    cellCol = checker ? vbloom::kSunlitCream : vbloom::kCapShadow;
                else
                    cellCol = vbloom::kCapShadow;
            }

            g.setColour (cellCol);
            g.fillRect (cx + dx * kPx, cy + dy * kPx, kPx, kPx);
        }
    }

    // 4. Stepped dark #1F1F28 pointer needle tipped with sunlit gold
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);
    const int startStep = std::max (2, capRCells / 2);
    const int endStep   = capRCells - 1;

    for (int s = startStep; s <= endStep; ++s)
    {
        const int px = juce::roundToInt (sinA * static_cast<float> (s));
        const int py = juce::roundToInt (cosA * static_cast<float> (s));
        g.setColour (vbloom::kInkPrimary);
        g.fillRect (cx + px * kPx, cy + py * kPx, kPx, kPx);
    }

    // 5. Crisp dark ink numeric readout inside cap
    g.setFont (makeMonoFont (isLarge ? 9.5f : 8.5f, true));
    g.setColour (vbloom::kInkPrimary);
    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    const int textW = std::max (24, (capRCells * 2 - 2) * kPx);
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (cx - textW / 2, cy - 7, textW, 14),
                      juce::Justification::centred, 1);
}

void SunlitParchmentLookAndFeel::drawToggleButton (juce::Graphics& g,
                                                   juce::ToggleButton& button,
                                                   bool shouldDrawButtonAsHighlighted,
                                                   bool /*shouldDrawButtonAsDown*/)
{
    const auto b = button.getLocalBounds();
    const bool on = button.getToggleState();

    if (on)
    {
        // Latched sunlit gold (#E6C384) with crisp dark ink text & #1F1F28 stepped pixel border
        drawSteppedWindow (g, b, vbloom::kSunlitGold, vbloom::kInkPrimary, vbloom::kBevelLight, vbloom::kInkPrimary);
        drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, vbloom::kInkPrimary);
        g.setColour (vbloom::kInkPrimary);
    }
    else
    {
        drawSteppedWindow (g, b,
                           shouldDrawButtonAsHighlighted ? vbloom::kBevelLight : vbloom::kParchment,
                           shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kBorderDark,
                           vbloom::kBevelLight,
                           vbloom::kBorderDark);
        if (shouldDrawButtonAsHighlighted)
            drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, vbloom::kDeepGold);
        g.setColour (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted);
    }

    auto font = makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.05f);
    g.setFont (font);
    g.drawFittedText (button.getButtonText(), b.withTrimmedLeft (12).withTrimmedRight (4), juce::Justification::centred, 1);
}

void SunlitParchmentLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                       juce::Button& button,
                                                       const juce::Colour& /*backgroundColour*/,
                                                       bool shouldDrawButtonAsHighlighted,
                                                       bool /*shouldDrawButtonAsDown*/)
{
    const auto b = button.getLocalBounds();
    const bool toggled = button.getToggleState();

    if (toggled)
    {
        drawSteppedWindow (g, b, vbloom::kSunlitGold, vbloom::kInkPrimary, vbloom::kBevelLight, vbloom::kInkPrimary);
    }
    else
    {
        drawSteppedWindow (g, b,
                           shouldDrawButtonAsHighlighted ? vbloom::kBevelLight : vbloom::kParchment,
                           shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kBorderDark,
                           vbloom::kBevelLight,
                           vbloom::kBorderMid);
    }
}

void SunlitParchmentLookAndFeel::drawButtonText (juce::Graphics& g,
                                                 juce::TextButton& button,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool /*shouldDrawButtonAsDown*/)
{
    const bool toggled = button.getToggleState();
    const auto b = button.getLocalBounds();
    const bool showCursor = (b.getWidth() >= 44) && (shouldDrawButtonAsHighlighted || toggled);

    if (showCursor)
        drawPixelCursor (g, b.getX() + 5, b.getCentreY() - 5, vbloom::kInkPrimary);

    auto font = makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.05f);
    g.setFont (font);
    g.setColour (toggled || shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted);
    g.drawFittedText (button.getButtonText(),
                      showCursor ? b.withTrimmedLeft (11).withTrimmedRight (3) : b,
                      juce::Justification::centred, 1);
}

void SunlitParchmentLookAndFeel::drawComboBox (juce::Graphics& g,
                                               int width, int height,
                                               bool /*isButtonDown*/,
                                               int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                               juce::ComboBox& box)
{
    const bool hovered = box.isMouseOver() || box.isPopupActive();
    drawSteppedWindow (g, { 0, 0, width, height },
                       hovered ? vbloom::kBevelLight : vbloom::kParchment,
                       hovered ? vbloom::kInkPrimary : vbloom::kBorderDark,
                       vbloom::kBevelLight,
                       vbloom::kBorderMid);

    const int ax = snap2 (width - 14);
    const int ay = snap2 (height / 2 - 2);
    g.setColour (vbloom::kInkPrimary);
    g.fillRect (ax,       ay,       kPx * 3, kPx);
    g.fillRect (ax + kPx, ay + kPx, kPx,     kPx);
}

void SunlitParchmentLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 2, box.getWidth() - 24, box.getHeight() - 4);
    label.setFont (makeMonoFont (9.5f, true));
    label.setColour (juce::Label::textColourId, vbloom::kInkPrimary);
}

void SunlitParchmentLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    drawSteppedWindow (g, { 0, 0, width, height }, vbloom::kParchment, vbloom::kInkPrimary, vbloom::kBevelLight, vbloom::kBorderDark);
}

void SunlitParchmentLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g,
                                                             const juce::Rectangle<int>& area,
                                                             const juce::String& sectionName)
{
    auto font = makeMonoFont (8.5f, true);
    font.setExtraKerningFactor (0.12f);
    g.setFont (font);
    g.setColour (vbloom::kInkMuted);
    g.drawFittedText ("-- " + sectionName.toUpperCase() + " --", area.reduced (8, 0), juce::Justification::centredLeft, 1);
}

void SunlitParchmentLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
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
        g.setColour (vbloom::kBorderMid);
        g.fillRect (area.getX() + 8, snap2 (area.getCentreY()), area.getWidth() - 16, kPx);
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour (vbloom::kSunlitGold);
        g.fillRect (area.reduced (4, 1));
        drawPixelCursor (g, area.getX() + 6, area.getCentreY() - 5, vbloom::kInkPrimary);
    }

    g.setFont (makeMonoFont (10.0f, isTicked || isHighlighted));
    g.setColour (isTicked && ! isHighlighted ? vbloom::kBorderDark : vbloom::kInkPrimary);
    g.drawFittedText (text, area.withTrimmedLeft (16).withTrimmedRight (6), juce::Justification::centredLeft, 1);
}

//==============================================================================
// SagCloudAudioProcessorEditor — VOLTAGE BLOOM (VB-01 // TOKYO-SPEC)
//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&sunlitLnf);
    buildPaperGrainCache();
    addMouseListener (this, true); // Click-reactive inspector listener for all child controls

    // --- Header: Editable BPM Input + Host Sync + Preset Browser + [ ? INFO ] ---
    bpmTitleLabel.setText ("BPM", juce::dontSendNotification);
    bpmTitleLabel.setJustificationType (juce::Justification::centredRight);
    bpmTitleLabel.setFont (sunlitLnf.makeMonoFont (8.5f, true));
    bpmTitleLabel.setColour (juce::Label::textColourId, vbloom::kInkMuted);
    addAndMakeVisible (bpmTitleLabel);

    bpmValueEditor.setEditable (true, true, false);
    bpmValueEditor.setJustificationType (juce::Justification::centred);
    bpmValueEditor.setFont (sunlitLnf.makeMonoFont (9.5f, true));
    bpmValueEditor.setColour (juce::Label::backgroundColourId, vbloom::kParchment);
    bpmValueEditor.setColour (juce::Label::outlineColourId, vbloom::kBorderDark);
    bpmValueEditor.setColour (juce::Label::textColourId, vbloom::kInkPrimary);
    bpmValueEditor.setColour (juce::Label::backgroundWhenEditingColourId, vbloom::kBevelLight);
    bpmValueEditor.setColour (juce::Label::outlineWhenEditingColourId, vbloom::kInkPrimary);
    bpmValueEditor.setColour (juce::Label::textWhenEditingColourId, vbloom::kInkPrimary);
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
    registerInspector (&bpmValueEditor, { "TEMPO BPM", "テンポ", "Manual tempo (40-240 BPM) driving Scratch note divisions and Cloud Skip beat jumps.", "Type an exact BPM or latch HOST to track Ableton Live.", 2 });

    hostBpmButton.setClickingTogglesState (true);
    addAndMakeVisible (hostBpmButton);
    registerInspector (&hostBpmButton, { "HOST SYNC", "同期", "Locks internal tempo clock to your DAW's live project BPM instead of the manual BPM box.", "Leave OFF for standalone or custom polyrhythmic scratch speeds.", 2 });

    prevPresetBtn.onClick = [this] { cyclePreset (-1); };
    nextPresetBtn.onClick = [this] { cyclePreset (1); };
    savePresetBtn.onClick = [this] { saveUserPreset(); };
    loadPresetBtn.onClick = [this] { loadUserPreset(); };
    infoToggleBtn.onClick = [this]
    {
        inspectorOpen = ! inspectorOpen;
        infoToggleBtn.setToggleState (inspectorOpen, juce::dontSendNotification);
        updateEditorDimensions();
    };

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);
    addAndMakeVisible (loadPresetBtn);
    addAndMakeVisible (infoToggleBtn);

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

    // --- Row 1: Primary Bitmap Hardware Dials ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("SAG // \xe3\x82\xb5\xe3\x82\xb0"), 0.68,
               { "SAG", "サグ", "Dynamic power-rail droop. Loud hits dip global pitch and apply soft-knee voltage choking.", "Push IN GAIN inside SAG [+] to drive quiet guitars harder.", 1 }, true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("CLOUD // \xe9\x9b\xb2"),            0.22,
               { "CLOUD", "雲", "Tonal granular halo reading a 1.0s circular RAM buffer locked strictly to musical intervals.", "Open CLOUD [+] to try REVERSE swells, RESONATE combs, or VINTAGE 10-bit.", 3 }, true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("DRIFT // \xe6\x8f\xba"),            0.58,
               { "DRIFT", "揺", "Slow tape capstan wow & flutter modulating both the main delay line and Cloud grain heads.", "Open DRIFT [+] to engage DIM Mode I/II for Dimension-D BBD widening.", 4 }, true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("MURK // \xe6\xbf\x81"),             0.62,
               { "MURK", "濁", "Warm asymmetric tape saturation linked to a dark resonant 2-pole low-pass filter.", "Open MURK [+] to shape Tape Bias pre-emphasis and oxide Wear.", 5 }, true);

    setupDrawerButton (sagDrawerBtn,      ActiveDrawer::Sag,      { "SAG BAY", "電源回路", "Calibrate Input Gain, Attack/Release, Pitch Depth, Choke, and Power Mode.", "Try DIODE GLUE for punchy 60-120 Hz transformer low-mid bump.", 1 });
    setupDrawerButton (cloudDrawerBtn,    ActiveDrawer::Cloud,    { "CLOUD BAY", "粒状雲", "Shape Grain Size, Density, Scatter, Smear, Skip, Engine Mode, and 10-bit Tone.", "Latch FREEZE on a chord to lock an infinite ambient tape bed.", 3 });
    setupDrawerButton (driftDrawerBtn,    ActiveDrawer::Drift,    { "DRIFT BAY", "テープ揺", "Fine-tune Wow/Flutter rates, L/R Phase Offset, and Dimension-D BBD chorus.", "Set Phase to 120-180 deg for wide seasick stereo swimming.", 4 });
    setupDrawerButton (murkDrawerBtn,     ActiveDrawer::Murk,     { "MURK BAY", "磁気飽和", "Dial Cutoff, Resonance Q, Drive, Grit, L/R Analog Offset, Tape Bias, and Wear.", "Under-bias (<40%) gets crispy; over-bias (>65%) gets thick and dark.", 5 });
    setupDrawerButton (feedbackDrawerBtn, ActiveDrawer::Feedback, { "FEEDBACK BAY", "帰還回路", "Configure feedback Delay Tap, Amount, and dedicated loop HPF/LPF haze filters.", "Set HPF ~250 Hz and LPF ~3 kHz so repeats melt into warm midrange haze.", 6 });
    setupDrawerButton (halfTimeDrawerBtn, ActiveDrawer::HalfTime, { "HALF-TIME & SCRATCH", "変速・擦", "Control Speed Ratio, Glide, Reel Brake/Mass, Reverse, and Ableton Vinyl Scratch.", "Automate scratchTrigger for synced patterns or draw scratchPosition curves.", 2 });

    // --- Row 2: Utility Strip ---
    setupDial (mixSlider,      mixLabel,      "[ MIX ]", 0.85,
               { "MASTER MIX", "原音混合", "Global parallel dry/wet blend across the entire Voltage Bloom signal chain.", "Use 50-70% on drum buses to keep transient punch while adding tape glue.", 7 }, false);
    setupDial (feedbackSlider, feedbackLabel, "[ FBK ]", 0.24,
               { "FEEDBACK", "帰還量", "Feeds band-limited processed audio back before the Cloud and Murk stages.", "Combine with Cloud RESONATE and high HPF for self-blooming ambient tails.", 6 }, false);
    setupDial (outputSlider,   outputLabel,   "[ OUT ]", 0.00,
               { "OUTPUT TRIM", "出力", "Final output level (-18 to +12 dB) feeding the -0.5 dBFS soft safety limiter.", "Watch the OUT bar in the LCD: gold flicker indicates safety limiting.", 7 }, false);

    halfTimeButton.setClickingTogglesState (true);
    addAndMakeVisible (halfTimeButton);
    registerInspector (&halfTimeButton, { "HALF-TIME", "半速変速", "Engages dual-head Hann-windowed varispeed (0.5x / 0.75x / 0.25x) with cassette motor glide.", "Increase GLIDE in [+] for syrupy pitch dives on bar transitions.", 2 });

    scratchButton.setClickingTogglesState (true);
    addAndMakeVisible (scratchButton);
    registerInspector (&scratchButton, { "VINYL SCRATCH", "スクラッチ", "Momentary automation trigger firing click-free cosine-windowed buffer scrubs.", "In Ableton: draw a high step on scratchTrigger, or draw custom curves on scratchPosition.", 2 });

    // --- Drawer 1: SAG (6 dials + Power Mode) ---
    setupDial (sagMixSlider,     sagMixLabel,     "MIX",     1.0,  { "SAG MIX", "混合", "Parallel wet/dry blend solely for the Sag stage.", "Lower to 50% for parallel battery compression.", 1 }, false);
    setupDial (inputGainSlider,  inputGainLabel,  "IN GAIN", 0.0,  { "INPUT GAIN", "入力利得", "Pre-stage input trim (-12 to +12 dB) before the Sag envelope detector.", "Boost quiet synths/guitars here to make Sag engage harder.", 0 }, false);
    setupDial (sagAttackSlider,  sagAttackLabel,  "ATTACK",  12.0, { "SAG ATTACK", "立上", "Envelope attack time (2-80 ms) controlling how fast loud hits drag pitch down.", "Fast attack (4-8 ms) grabs drum transients; slower attack swells chords.", 1 }, false);
    setupDial (sagReleaseSlider, sagReleaseLabel, "RELEASE", 240.0,{ "SAG RELEASE", "復帰", "Battery recovery time (40-800 ms) returning pitch to nominal.", "Set 300-450 ms for lazy dying 4-track battery recovery.", 1 }, false);
    setupDial (sagPitchSlider,   sagPitchLabel,   "PITCH",   65.0, { "PITCH DEPTH", "音程低下", "Maximum downward Doppler pitch droop in cents (0-150 ct).", "Keep 40-70 ct for subtle warmth, or 110+ ct for broken motor warble.", 1 }, false);
    setupDial (sagChokeSlider,   sagChokeLabel,   "CHOKE",   0.50, { "CHOKE", "電圧圧縮", "Soft-knee voltage compression and power-starved saturation bite.", "Higher choke glues loud hits while letting quiet tails bloom up.", 1 }, false);

    sagPowerLabel.setText ("POWER", juce::dontSendNotification);
    sagPowerLabel.setJustificationType (juce::Justification::centred);
    sagPowerLabel.setFont (sunlitLnf.makeMonoFont (8.5f, true));
    sagPowerLabel.setColour (juce::Label::textColourId, vbloom::kInkMuted);
    addChildComponent (sagPowerLabel);
    sagPowerBox.addItemList ({ "BATTERY", "DIODE GLUE", "BROWNOUT AC" }, 1);
    addChildComponent (sagPowerBox);
    registerInspector (&sagPowerBox, { "POWER MODE", "電源方式", "BATTERY: syrupy droop. DIODE GLUE: fast leveling + 60-120 Hz transformer bump. BROWNOUT AC: asymmetric sag.", "Use DIODE GLUE on bass or drums for tight harmonic weight.", 1 });

    // --- Drawer 2: CLOUD (2 rows) ---
    setupDial (cloudMixSlider,     cloudMixLabel,     "MIX",     1.0,  { "CLOUD MIX", "混合", "Parallel wet/dry blend for the Cloud granular stage.", "Automate for subtle swell-ins without touching main CLOUD depth.", 3 }, false);
    setupDial (cloudSizeSlider,    cloudSizeLabel,    "SIZE",    260.0,{ "GRAIN SIZE", "粒長", "Duration of each overlapping granular window (60-500 ms).", "Short (80-140 ms) gives choppy micro-loops; long (350+ ms) creates lush pads.", 3 }, false);
    setupDial (cloudDensitySlider, cloudDensityLabel, "DENSITY", 6.0,  { "DENSITY", "密度", "Number of active simultaneous granular read heads (1 to 6).", "Drop to 2-3 grains with high SCATTER for sparse rhythmic droplets.", 3 }, false);
    setupDial (cloudSpreadSlider,  cloudSpreadLabel,  "SPREAD",  0.65, { "STEREO SPREAD", "拡がり", "Stereo panning width across the 6 granular taps.", "Push to 100% for wide enveloping halos around a mono lead.", 3 }, false);
    setupDial (cloudScatterSlider, cloudScatterLabel, "SCATTER", 0.30, { "SCATTER", "散乱", "Randomizes grain start position and timing for asymmetrical rhythmic droplets.", "Pair 60% SCATTER with low SMEAR for broken micro-loop textures.", 3 }, false);
    setupDial (cloudSmearSlider,   cloudSmearLabel,   "SMEAR",   0.80, { "SMEAR", "窓形状", "Morphs grain envelope from crisp clipped micro-chops (0%) to blurred Hann washes (100%).", "Lower SMEAR on rhythmic synths for percussive granular glitches.", 3 }, false);
    setupDial (cloudSkipSlider,    cloudSkipLabel,    "SKIP",    0.08, { "SKIP CHANCE", "跳躍", "Probability of BPM-synced 1/16 or 1/8 buffer slips while staying tonally locked.", "Set 25-45% with a custom BPM for rhythmic micro-loop stutters.", 3 }, false);

    auto initDrawerLabel = [this] (juce::Label& l, const char* txt)
    {
        l.setText (txt, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (sunlitLnf.makeMonoFont (8.5f, true));
        l.setColour (juce::Label::textColourId, vbloom::kInkMuted);
        addChildComponent (l);
    };

    initDrawerLabel (cloudIntervalLabel, "INTERVAL");
    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    registerInspector (&cloudIntervalBox, { "INTERVAL LOCK", "音程固定", "Locks grain pitch strictly to consonant musical intervals with smooth motor glide.", "Switching intervals mid-phrase bends smoothly using Glide Time.", 3 });

    initDrawerLabel (cloudEngineLabel, "ENGINE");
    cloudEngineBox.addItemList ({ "CLOUD", "REVERSE", "RESONATE" }, 1);
    addChildComponent (cloudEngineBox);
    registerInspector (&cloudEngineBox, { "ENGINE MODE", "機関方式", "CLOUD: forward granular halo. REVERSE: backwards shimmer swells. RESONATE: tuned 4-comb chordal body.", "Try RESONATE + high Feedback for dreamy acoustic chamber bloom.", 3 });

    initDrawerLabel (cloudBitLabel, "TONE");
    cloudBitBox.addItemList ({ "CLEAN 24", "VINTAGE 10" }, 1);
    addChildComponent (cloudBitBox);
    registerInspector (&cloudBitBox, { "BIT-DEPTH TONE", "量子化", "CLEAN 24: full-resolution buffer. VINTAGE 10: subtle H910-style 10-bit quantization/aliasing.", "VINTAGE 10 adds crystalline early-digital grit to octave-up shimmer.", 3 });

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    registerInspector (&cloudFreezeButton, { "FREEZE", "凍結", "Halts recording into the 1.0s buffer so the captured chord loops endlessly.", "Latch FREEZE while playing a chord, then sweep MURK cutoff over it.", 3 });

    // --- Drawer 3: DRIFT (6 dials + DIM Mode) ---
    setupDial (driftMixSlider,          driftMixLabel,          "MIX",     1.0,  { "DRIFT MIX", "混合", "Parallel wet/dry blend for tape Drift & DIM BBD stage.", "At 50% it creates a subtle vintage tape flanging/chorus sheen.", 4 }, false);
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, { "WOW RATE", "ワウ速度", "Slow capstan pitch drift rate (0.05-2.0 Hz).", "Keep 0.2-0.4 Hz for hypnotic lazy tape sway.", 4 }, false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, { "WOW DEPTH", "ワウ深度", "Intensity of slow sine wow and 2-pole filtered random walk.", "Combine with high PHASE for deep stereo pitch drift.", 4 }, false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, { "FLUTTER RATE", "フラッタ速度", "Faster motor vibration rate (1.5-10.0 Hz).", "5-7 Hz evokes worn cassette pinch rollers.", 4 }, false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, { "FLUTTER DEPTH", "フラッタ深度", "Intensity of high-rate tape flutter.", "Keep subtle (20-35%) on sustained pads to avoid seasickness.", 4 }, false);
    setupDial (driftPhaseSlider,        driftPhaseLabel,        "PHASE",   60.0, { "PHASE OFFSET", "位相差", "Decouples Left/Right wow & flutter LFO phases (0-180 deg).", "120-180 deg makes stereo guitars breathe and swim apart.", 4 }, false);

    initDrawerLabel (driftDimLabel, "DIM BBD");
    driftDimBox.addItemList ({ "OFF", "I", "II" }, 1);
    addChildComponent (driftDimBox);
    registerInspector (&driftDimBox, { "DIM MODE", "立体拡張", "Dual opposite-phase modulated 2-6 ms BBD delay lines (Dimension-D / Juno chorus widening).", "Mode I adds subtle width; Mode II blooms wide stereo dimension.", 4 });

    // --- Drawer 4: MURK (8 dials, 2 rows of 4) ---
    setupDial (murkMixSlider,      murkMixLabel,      "MIX",     1.0,    { "MURK MIX", "混合", "Parallel wet/dry blend for tape saturation, Bias, Wear & LPF.", "Blend at 65% to retain crisp high-end air alongside dark tape body.", 5 }, false);
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF",  12000.0,{ "LPF CUTOFF", "遮断周波数", "Upper frequency ceiling for the dark resonant 2-pole low-pass filter.", "Automate downward during transitions for submerged underwater builds.", 5 }, false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",   0.85,   { "RESONANCE Q", "共鳴", "Filter peak emphasis at the low-pass cutoff corner.", "1.2-1.8 Q gives a warm vocal hollowness on Rhodes and guitar.", 5 }, false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",   0.55,   { "TAPE DRIVE", "飽和量", "Asymmetric tanh tape saturation drive.", "Pair high DRIVE with over-biased TAPE BIAS for syrupy compression.", 5 }, false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",    0.35,   { "HIGH-SHELF GRIT", "粒子感", "Subtle upper-band (>2.6 kHz) sample-and-hold aliasing sheen.", "Adds dusty SP-1200/sampler texture without any hiss floor.", 5 }, false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF", 0.50,   { "L/R OFFSET", "左右誤差", "Analog component tolerance offset between Left and Right filter/drift circuits.", "50% gives natural ±3% vintage stereo spread without chorus.", 5 }, false);
    setupDial (murkBiasSlider,     murkBiasLabel,     "BIAS",    0.50,   { "TAPE BIAS", "バイアス", "Pre/de-emphasis around tape saturation: <40% under-biased crispy, >65% over-biased thick/dark.", "Under-bias wakes up dull stems; over-bias tames harsh transients.", 5 }, false);
    setupDial (murkWearSlider,     murkWearLabel,     "WEAR",    0.15,   { "TAPE WEAR", "劣化", "Dynamic high-frequency roll-off and subtle oxide dropout dips (zero noise floor).", "25-45% gives aged cassette fragility while staying dead-silent between notes.", 5 }, false);

    // --- Drawer 5: FEEDBACK (5 dials) ---
    setupDial (fbMixSlider,    fbMixLabel,    "MIX",    1.0,    { "FEEDBACK MIX", "混合", "Parallel wet/dry blend for the feedback loop return.", "Modulate to throw dub-like haze swells on snare hits.", 6 }, false);
    setupDial (fbDelaySlider,  fbDelayLabel,  "DELAY",  210.0,  { "TAP DELAY", "遅延", "Feedback loop delay tap offset (10-800 ms).", "Short (30-80 ms) creates metallic rooms; 200-350 ms gives warm tape echoes.", 6 }, false);
    setupDial (fbAmountSlider, fbAmountLabel, "AMOUNT", 0.24,   { "FBK AMOUNT", "帰還量", "Regeneration amount (synced with main [ FBK ] dial).", "Safe soft saturation inside the loop keeps high feedback musical.", 6 }, false);
    setupDial (fbHpfSlider,    fbHpfLabel,    "HPF",    180.0,  { "LOOP HPF", "低域遮断", "High-pass filter (60-800 Hz) inside the feedback loop only.", "Raise to 300-500 Hz so low-end mud never builds up in long tails.", 6 }, false);
    setupDial (fbLpfSlider,    fbLpfLabel,    "LPF",    3800.0, { "LOOP LPF", "高域遮断", "Low-pass filter (1.2-12 kHz) inside the feedback loop only.", "Lower to 2.2-3.5 kHz so each repeat dissolves into dark midrange haze.", 6 }, false);

    // --- Drawer 6: HALF-TIME, REEL BRAKE & VINYL SCRATCH (2 rows) ---
    setupDial (halfTimeMixSlider,    halfTimeMixLabel,    "MIX",    1.0,   { "HALF-TIME MIX", "混合", "Parallel wet/dry blend for the Varispeed stage.", "At 50% it layers an octave-down shadow under the original track.", 2 }, false);
    setupDial (halfTimeWindowSlider, halfTimeWindowLabel, "WINDOW", 400.0, { "CROSSFADE WIN", "窓長", "Dual-head Hann crossfade length (80-600 ms).", "Longer windows (400+ ms) preserve phrases; short windows chop rhythmically.", 2 }, false);
    setupDial (glideTimeSlider,      glideTimeLabel,      "GLIDE",  240.0, { "GLIDE TIME", "滑走時間", "Exponential motor slew on Half-Time switches and Cloud Interval changes.", "Set 350-600 ms for dramatic cassette motor speed ramps.", 2 }, false);
    setupDial (reelMassSlider,       reelMassLabel,       "MASS",   0.45,  { "REEL MASS", "慣性質量", "Physical flywheel inertia governing Reel Brake stop/start coasting time.", "High MASS (75%+) creates slow, heavy tape-stop coasts when BRAKE fires.", 2 }, false);

    initDrawerLabel (halfTimeRatioLabel, "RATIO");
    halfTimeRatioBox.addItemList ({ "0.5x", "0.75x", "0.25x" }, 1);
    addChildComponent (halfTimeRatioBox);
    registerInspector (&halfTimeRatioBox, { "SPEED RATIO", "変速比", "Selects 0.5x (-12 st), 0.75x (-5 st), or 0.25x (-24 st) varispeed.", "0.75x creates lush fourth-down chords on pads and guitars.", 2 });

    halfTimeReverseButton.setClickingTogglesState (true);
    addChildComponent (halfTimeReverseButton);
    registerInspector (&halfTimeReverseButton, { "REVERSE", "逆再生", "Flips Varispeed read heads backward through the circular buffer.", "The LCD reels physically reverse direction when latched.", 2 });

    reelBrakeButton.setClickingTogglesState (true);
    addChildComponent (reelBrakeButton);
    registerInspector (&reelBrakeButton, { "REEL BRAKE", "停止制動", "Engages physical tape-stop coasting to 0.0x governed by Reel Mass.", "Automate reelBrake in Ableton right before a drop for an on-command tape stop.", 2 });

    setupDial (scratchMixSlider,   scratchMixLabel,   "SCR MIX", 1.0,   { "SCRATCH MIX", "混合", "Parallel wet/dry blend for Vinyl Scratch.", "Keep 100% for full tape-jerk cuts or 50% for ghosted doubles.", 2 }, false);
    setupDial (scratchRateSlider,  scratchRateLabel,  "RATE",    1.5,   { "SCRATCH RATE", "速度", "Free-running scrub velocity (Hz) used when SYNC is set to Free (Hz).", "Switch SYNC to 1/8 or 1/16 to lock rate to your BPM instead.", 2 }, false);
    setupDial (scratchDepthSlider, scratchDepthLabel, "DEPTH",   120.0, { "SCRATCH DEPTH", "深さ", "Circular buffer slice length (20-250 ms) scrubbed during Scratch.", "Short (40-80 ms) gives tight turntable chirps; 180+ ms gives deep rewinds.", 2 }, false);

    initDrawerLabel (scratchPatternLabel, "PATTERN");
    scratchPatternBox.addItemList ({ "Rewind Dip", "Baby Scratch", "Drag Stop" }, 1);
    addChildComponent (scratchPatternBox);
    registerInspector (&scratchPatternBox, { "SCRATCH PATTERN", "軌跡", "Scrub curve fired by automation scratchTrigger: Rewind Dip, Baby Scratch, or Drag Stop.", "Draw a short automation gate on scratchTrigger in Ableton to fire on the beat.", 2 });

    initDrawerLabel (scratchSyncLabel, "SYNC");
    scratchSyncBox.addItemList ({ "Free (Hz)", "1/2", "1/4", "1/8", "1/16", "1/8T" }, 1);
    addChildComponent (scratchSyncBox);
    registerInspector (&scratchSyncBox, { "SCRATCH SYNC", "拍同期", "Locks scratch pattern cycle to note divisions of your header BPM or Free Hz.", "1/8 and 1/16 lock tight to Ableton drum grooves.", 2 });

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

    sagMixAttach     = std::make_unique<SliderAttach> (apvts, "sagMix",       sagMixSlider);
    inputGainAttach  = std::make_unique<SliderAttach> (apvts, "inputGain",    inputGainSlider);
    sagAttackAttach  = std::make_unique<SliderAttach> (apvts, "sagAttack",    sagAttackSlider);
    sagReleaseAttach = std::make_unique<SliderAttach> (apvts, "sagRelease",   sagReleaseSlider);
    sagPitchAttach   = std::make_unique<SliderAttach> (apvts, "sagPitch",     sagPitchSlider);
    sagChokeAttach   = std::make_unique<SliderAttach> (apvts, "sagChoke",     sagChokeSlider);
    sagPowerAttach   = std::make_unique<ComboAttach>  (apvts, "sagPowerMode", sagPowerBox);

    cloudMixAttach      = std::make_unique<SliderAttach> (apvts, "cloudMix",        cloudMixSlider);
    cloudSizeAttach     = std::make_unique<SliderAttach> (apvts, "cloudSize",       cloudSizeSlider);
    cloudDensityAttach  = std::make_unique<SliderAttach> (apvts, "cloudDensity",    cloudDensitySlider);
    cloudSpreadAttach   = std::make_unique<SliderAttach> (apvts, "cloudSpread",     cloudSpreadSlider);
    cloudScatterAttach  = std::make_unique<SliderAttach> (apvts, "cloudScatter",    cloudScatterSlider);
    cloudSmearAttach    = std::make_unique<SliderAttach> (apvts, "cloudSmear",      cloudSmearSlider);
    cloudSkipAttach     = std::make_unique<SliderAttach> (apvts, "cloudSkip",       cloudSkipSlider);
    cloudIntervalAttach = std::make_unique<ComboAttach>  (apvts, "cloudInterval",   cloudIntervalBox);
    cloudEngineAttach   = std::make_unique<ComboAttach>  (apvts, "cloudEngineMode", cloudEngineBox);
    cloudBitAttach      = std::make_unique<ComboAttach>  (apvts, "cloudBitDepth",   cloudBitBox);
    cloudFreezeAttach   = std::make_unique<ButtonAttach> (apvts, "cloudFreeze",     cloudFreezeButton);

    driftMixAttach          = std::make_unique<SliderAttach> (apvts, "driftMix",          driftMixSlider);
    driftWowRateAttach      = std::make_unique<SliderAttach> (apvts, "driftWowRate",      driftWowRateSlider);
    driftWowDepthAttach     = std::make_unique<SliderAttach> (apvts, "driftWowDepth",     driftWowDepthSlider);
    driftFlutterRateAttach  = std::make_unique<SliderAttach> (apvts, "driftFlutterRate",  driftFlutterRateSlider);
    driftFlutterDepthAttach = std::make_unique<SliderAttach> (apvts, "driftFlutterDepth", driftFlutterDepthSlider);
    driftPhaseAttach        = std::make_unique<SliderAttach> (apvts, "driftPhase",        driftPhaseSlider);
    driftDimAttach          = std::make_unique<ComboAttach>  (apvts, "driftDimMode",      driftDimBox);

    murkMixAttach      = std::make_unique<SliderAttach> (apvts, "murkMix",       murkMixSlider);
    murkCutoffAttach   = std::make_unique<SliderAttach> (apvts, "murkCutoff",    murkCutoffSlider);
    murkResAttach      = std::make_unique<SliderAttach> (apvts, "murkResonance", murkResSlider);
    murkDriveAttach    = std::make_unique<SliderAttach> (apvts, "murkDrive",     murkDriveSlider);
    murkGritAttach     = std::make_unique<SliderAttach> (apvts, "murkGrit",      murkGritSlider);
    murkLrOffsetAttach = std::make_unique<SliderAttach> (apvts, "murkLrOffset",  murkLrOffsetSlider);
    murkBiasAttach     = std::make_unique<SliderAttach> (apvts, "murkTapeBias",  murkBiasSlider);
    murkWearAttach     = std::make_unique<SliderAttach> (apvts, "murkTapeWear",  murkWearSlider);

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
    reelBrakeAttach       = std::make_unique<ButtonAttach> (apvts, "reelBrake",       reelBrakeButton);
    reelMassAttach        = std::make_unique<SliderAttach> (apvts, "reelMass",        reelMassSlider);

    scratchMixAttach     = std::make_unique<SliderAttach> (apvts, "scratchMix",     scratchMixSlider);
    scratchPatternAttach = std::make_unique<ComboAttach>  (apvts, "scratchPattern", scratchPatternBox);
    scratchSyncAttach    = std::make_unique<ComboAttach>  (apvts, "scratchSync",    scratchSyncBox);
    scratchRateAttach    = std::make_unique<SliderAttach> (apvts, "scratchRate",    scratchRateSlider);
    scratchDepthAttach   = std::make_unique<SliderAttach> (apvts, "scratchDepth",   scratchDepthSlider);
    hostBpmAttach        = std::make_unique<ButtonAttach> (apvts, "hostBpmSync",    hostBpmButton);

    scopeSamples.fill (0.0f);
    grainPos.fill (0.5f);
    grainAmp.fill (0.0f);

    updateEditorDimensions();
    startTimerHz (kTimerHz);
}

SagCloudAudioProcessorEditor::~SagCloudAudioProcessorEditor()
{
    stopTimer();
    removeMouseListener (this);
    setLookAndFeel (nullptr);
}

void SagCloudAudioProcessorEditor::buildPaperGrainCache()
{
    // Pre-generate 128x128 monochrome warm paper / anodized aluminum grain (~2.5% opacity)
    paperGrainImage = juce::Image (juce::Image::ARGB, 128, 128, true);
    uint32_t seed = 0x7B01CAFEu;

    for (int y = 0; y < 128; ++y)
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        const int rowBias = static_cast<int> (seed & 0x3Fu);
        for (int x = 0; x < 128; ++x)
        {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            const int fine = static_cast<int> (seed & 0x7Fu);
            const uint8_t lum = static_cast<uint8_t> (std::clamp (70 + rowBias + fine / 2, 0, 255));
            paperGrainImage.setPixelAt (x, y, juce::Colour (lum, lum, lum, static_cast<uint8_t> (255)));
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

    // Dark recessed screen cavity (#181820) with #101016 top/left shadow & #2D2D3A bottom lip
    g.fillAll (vbloom::kScreenWell);

    // Subtle 2x2 unlit LCD dot-matrix grid at ~0.06 alpha
    g.setColour (vbloom::kScreenMuted.withAlpha (0.065f));
    for (int y = 4; y < h - 4; y += 3)
        for (int x = 4; x < w - 4; x += 3)
            g.fillRect (x, y, 2, 2);

    g.setColour (vbloom::kScreenShadow);
    g.fillRect (0, 0, w, 2);
    g.fillRect (0, 0, 2, h);
    g.setColour (vbloom::kScreenLip);
    g.fillRect (0, h - 2, w, 2);
    g.fillRect (w - 2, 0, 2, h);
}

void SagCloudAudioProcessorEditor::updateEditorDimensions()
{
    const int targetW = kBaseWidth + (inspectorOpen ? kInspectorWidth : 0);
    const int targetH = (activeDrawer == ActiveDrawer::None)
                            ? kCollapsedHeight
                            : (isTwoRowDrawer() ? kDrawer2RowHeight : kDrawer1RowHeight);
    setSize (targetW, targetH);
    repaint();
}

void SagCloudAudioProcessorEditor::registerInspector (juce::Component* comp, const InspectorEntry& entry)
{
    inspectorMap[comp] = entry;
}

void SagCloudAudioProcessorEditor::selectInspectedComponent (juce::Component* comp)
{
    if (comp == nullptr)
        return;

    juce::Component* cur = comp;
    while (cur != nullptr && cur != this && inspectorMap.find (cur) == inspectorMap.end())
        cur = cur->getParentComponent();

    if (inspectorMap.find (cur) != inspectorMap.end())
    {
        selectedInspectedComp = cur;
        if (inspectorOpen)
            repaint (inspectorArea);
    }
}

void SagCloudAudioProcessorEditor::mouseDown (const juce::MouseEvent& event)
{
    selectInspectedComponent (event.originalComponent);
}

juce::String SagCloudAudioProcessorEditor::getLiveValueString (juce::Component* comp) const
{
    if (auto* s = dynamic_cast<juce::Slider*> (comp))
        return s->getTextFromValue (s->getValue());
    if (auto* cb = dynamic_cast<juce::ComboBox*> (comp))
        return cb->getText();
    if (auto* tb = dynamic_cast<juce::ToggleButton*> (comp))
        return tb->getToggleState() ? "ON" : "OFF";
    if (comp == &bpmValueEditor)
        return bpmValueEditor.getText() + " BPM";
    return {};
}

void SagCloudAudioProcessorEditor::setupDial (juce::Slider& slider,
                                              juce::Label& label,
                                              const juce::String& text,
                                              double defaultVal,
                                              const InspectorEntry& info,
                                              bool isLarge)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f,
                                true);
    slider.setDoubleClickReturnValue (true, defaultVal);
    addAndMakeVisible (slider);
    registerInspector (&slider, info);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    auto font = sunlitLnf.makeMonoFont (isLarge ? 9.5f : 8.5f, true);
    font.setExtraKerningFactor (0.05f);
    label.setFont (font);
    label.setColour (juce::Label::textColourId, isLarge ? vbloom::kInkPrimary : vbloom::kInkMuted);
    addAndMakeVisible (label);
}

void SagCloudAudioProcessorEditor::setupDrawerButton (juce::TextButton& btn,
                                                      ActiveDrawer target,
                                                      const InspectorEntry& info)
{
    btn.onClick = [this, target, &btn]
    {
        selectInspectedComponent (&btn);
        toggleDrawer (target);
    };
    addAndMakeVisible (btn);
    registerInspector (&btn, info);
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
    updateEditorDimensions();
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
    sagPowerBox.setVisible (showSag);      sagPowerLabel.setVisible (showSag);

    cloudMixSlider.setVisible (showCloud);     cloudMixLabel.setVisible (showCloud);
    cloudSizeSlider.setVisible (showCloud);    cloudSizeLabel.setVisible (showCloud);
    cloudDensitySlider.setVisible (showCloud); cloudDensityLabel.setVisible (showCloud);
    cloudSpreadSlider.setVisible (showCloud);  cloudSpreadLabel.setVisible (showCloud);
    cloudScatterSlider.setVisible (showCloud); cloudScatterLabel.setVisible (showCloud);
    cloudSmearSlider.setVisible (showCloud);   cloudSmearLabel.setVisible (showCloud);
    cloudSkipSlider.setVisible (showCloud);    cloudSkipLabel.setVisible (showCloud);
    cloudIntervalBox.setVisible (showCloud);   cloudIntervalLabel.setVisible (showCloud);
    cloudEngineBox.setVisible (showCloud);     cloudEngineLabel.setVisible (showCloud);
    cloudBitBox.setVisible (showCloud);        cloudBitLabel.setVisible (showCloud);
    cloudFreezeButton.setVisible (showCloud);

    driftMixSlider.setVisible (showDrift);          driftMixLabel.setVisible (showDrift);
    driftWowRateSlider.setVisible (showDrift);      driftWowRateLabel.setVisible (showDrift);
    driftWowDepthSlider.setVisible (showDrift);     driftWowDepthLabel.setVisible (showDrift);
    driftFlutterRateSlider.setVisible (showDrift);  driftFlutterRateLabel.setVisible (showDrift);
    driftFlutterDepthSlider.setVisible (showDrift); driftFlutterDepthLabel.setVisible (showDrift);
    driftPhaseSlider.setVisible (showDrift);        driftPhaseLabel.setVisible (showDrift);
    driftDimBox.setVisible (showDrift);             driftDimLabel.setVisible (showDrift);

    murkMixSlider.setVisible (showMurk);      murkMixLabel.setVisible (showMurk);
    murkCutoffSlider.setVisible (showMurk);   murkCutoffLabel.setVisible (showMurk);
    murkResSlider.setVisible (showMurk);      murkResLabel.setVisible (showMurk);
    murkDriveSlider.setVisible (showMurk);    murkDriveLabel.setVisible (showMurk);
    murkGritSlider.setVisible (showMurk);     murkGritLabel.setVisible (showMurk);
    murkLrOffsetSlider.setVisible (showMurk); murkLrOffsetLabel.setVisible (showMurk);
    murkBiasSlider.setVisible (showMurk);     murkBiasLabel.setVisible (showMurk);
    murkWearSlider.setVisible (showMurk);     murkWearLabel.setVisible (showMurk);

    fbMixSlider.setVisible (showFb);    fbMixLabel.setVisible (showFb);
    fbDelaySlider.setVisible (showFb);  fbDelayLabel.setVisible (showFb);
    fbAmountSlider.setVisible (showFb); fbAmountLabel.setVisible (showFb);
    fbHpfSlider.setVisible (showFb);    fbHpfLabel.setVisible (showFb);
    fbLpfSlider.setVisible (showFb);    fbLpfLabel.setVisible (showFb);

    halfTimeMixSlider.setVisible (showHt);    halfTimeMixLabel.setVisible (showHt);
    halfTimeRatioBox.setVisible (showHt);     halfTimeRatioLabel.setVisible (showHt);
    halfTimeWindowSlider.setVisible (showHt); halfTimeWindowLabel.setVisible (showHt);
    glideTimeSlider.setVisible (showHt);      glideTimeLabel.setVisible (showHt);
    reelMassSlider.setVisible (showHt);       reelMassLabel.setVisible (showHt);
    halfTimeReverseButton.setVisible (showHt);
    reelBrakeButton.setVisible (showHt);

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
                   .getChildFile ("VOLTAGE_BLOOM_Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

void SagCloudAudioProcessorEditor::saveUserPreset()
{
    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Save VOLTAGE BLOOM Preset",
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
        "Load VOLTAGE BLOOM Preset",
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

    if (tel.limiterEngaged.load (std::memory_order_relaxed))
        limiterFlashAlpha = 1.0f;
    else
        limiterFlashAlpha *= 0.78f;

    if (! bpmValueEditor.isBeingEdited())
    {
        if (auto* p = audioProcessor.getAPVTS().getRawParameterValue ("manualBpm"))
        {
            const juce::String targetText (p->load (std::memory_order_relaxed), 1);
            if (bpmValueEditor.getText() != targetText)
                bpmValueEditor.setText (targetText, juce::dontSendNotification);
        }
    }

    // Advance pixel-art tape reel rotation:
    // - Pauses when FREEZE is latched
    // - Jerks forward/backward with SCRATCH velocity (+ gold spark flash)
    // - Smoothly ramps with HALF-TIME / GLIDE / BRAKE and flips on REVERSE
    // - Bogs down slightly when SAG hits hard
    constexpr float kTwoPi = juce::MathConstants<float>::twoPi;
    const bool freezeOn = cloudFreezeButton.getToggleState();

    if (scratchActiveVisual)
    {
        reelAngle += scratchVelocityVisual * 0.34f;
        scratchFlashAlpha = std::min (1.0f, scratchFlashAlpha + 0.48f);
    }
    else if (! freezeOn)
    {
        const float dir = halfTimeReverseButton.getToggleState() ? -1.0f : 1.0f;
        float speedRadPerSec = 2.15f * std::clamp (currentGlideRatio, 0.0f, 1.0f);
        speedRadPerSec *= std::clamp (1.0f - smoothedSagVisual * 0.68f, 0.22f, 1.0f);
        reelAngle += dir * (speedRadPerSec / static_cast<float> (kTimerHz));
        scratchFlashAlpha *= 0.80f;
    }
    else
    {
        scratchFlashAlpha *= 0.80f;
    }

    while (reelAngle >= kTwoPi) reelAngle -= kTwoPi;
    while (reelAngle < 0.0f)    reelAngle += kTwoPi;

    freezeShimmerPhase += 0.14f;
    if (freezeShimmerPhase >= kTwoPi) freezeShimmerPhase -= kTwoPi;

    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainPos[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);
    }

    repaint (lcdArea);
    if (inspectorOpen && selectedInspectedComp != nullptr)
        repaint (inspectorArea.withHeight (56)); // keep live value readout crisp while dragging
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 44;

    // Header layout stays anchored within kBaseWidth (720px)
    bpmTitleLabel.setBounds  (186, 12, 24, 22);
    bpmValueEditor.setBounds (212, 12, 46, 22);
    hostBpmButton.setBounds  (262, 12, 52, 22);

    int rx = kBaseWidth - pad;
    infoToggleBtn.setBounds (rx - 62, 12, 62, 22); rx -= 66;
    loadPresetBtn.setBounds (rx - 42, 12, 42, 22); rx -= 45;
    savePresetBtn.setBounds (rx - 42, 12, 42, 22); rx -= 47;
    nextPresetBtn.setBounds (rx - 20, 12, 20, 22); rx -= 22;
    presetBox.setBounds     (rx - 134, 12, 134, 22); rx -= 136;
    prevPresetBtn.setBounds (rx - 20, 12, 20, 22);

    // Top Center Recessed Bitmap Tape Machine LCD Bay (688 x 172 px)
    lcdArea = juce::Rectangle<int> (pad, headerH + 6, kBaseWidth - pad * 2, 172);
    rebuildLcdGridCache();

    // Main Command Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<int> (pad, lcdArea.getBottom() + 10, kBaseWidth - pad * 2, 224);

    const int deckX = deckArea.getX() + 12;
    const int deckW = deckArea.getWidth() - 24;
    const int colW  = deckW / 4;

    // Row 1: 4 Primary Bitmap Hardware Dials + [ + ] Drawer Toggles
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

    // Expandable Calibration Drawer Bay
    const int drawerH = isTwoRowDrawer() ? 172 : 100;
    drawerArea = juce::Rectangle<int> (pad, deckArea.getBottom() + 10, kBaseWidth - pad * 2, drawerH);

    // Right-Side Dynamic Inspector Panel ([ ? INFO ])
    inspectorArea = juce::Rectangle<int> (kBaseWidth + 6, 10, kInspectorWidth - 18, getHeight() - 20);

    const int dX  = drawerArea.getX() + 10;
    const int dY1 = drawerArea.getY() + 22;
    const int dY2 = dY1 + 74;
    const int dW  = drawerArea.getWidth() - 20;
    const int dDial = 48;

    auto placeRowDial = [&] (int y, int idx, int totalCols, juce::Slider& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = snap2 (dX + idx * slotW + slotW / 2);
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 40, y + dDial, 80, 14);
    };

    // Drawer 1: SAG (6 dials + Power Mode ComboBox = 7 slots)
    placeRowDial (dY1, 0, 7, sagMixSlider,     sagMixLabel);
    placeRowDial (dY1, 1, 7, inputGainSlider,  inputGainLabel);
    placeRowDial (dY1, 2, 7, sagAttackSlider,  sagAttackLabel);
    placeRowDial (dY1, 3, 7, sagReleaseSlider, sagReleaseLabel);
    placeRowDial (dY1, 4, 7, sagPitchSlider,   sagPitchLabel);
    placeRowDial (dY1, 5, 7, sagChokeSlider,   sagChokeLabel);
    {
        const int slotW = dW / 7;
        const int cx = snap2 (dX + 6 * slotW + slotW / 2);
        sagPowerBox.setBounds   (cx - 46, dY1 + 12, 92, 24);
        sagPowerLabel.setBounds (cx - 40, dY1 + dDial, 80, 14);
    }

    // Drawer 2: CLOUD (2 rows)
    placeRowDial (dY1, 0, 6, cloudMixSlider,     cloudMixLabel);
    placeRowDial (dY1, 1, 6, cloudSizeSlider,    cloudSizeLabel);
    placeRowDial (dY1, 2, 6, cloudDensitySlider, cloudDensityLabel);
    placeRowDial (dY1, 3, 6, cloudSpreadSlider,  cloudSpreadLabel);
    placeRowDial (dY1, 4, 6, cloudScatterSlider, cloudScatterLabel);
    placeRowDial (dY1, 5, 6, cloudSmearSlider,   cloudSmearLabel);

    placeRowDial (dY2, 0, 5, cloudSkipSlider, cloudSkipLabel);
    {
        const int slotW = dW / 5;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        cloudIntervalBox.setBounds   (c1 - 56, dY2 + 12, 112, 24);
        cloudIntervalLabel.setBounds (c1 - 44, dY2 + dDial, 88, 14);

        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        cloudEngineBox.setBounds   (c2 - 50, dY2 + 12, 100, 24);
        cloudEngineLabel.setBounds (c2 - 44, dY2 + dDial, 88, 14);

        const int c3 = snap2 (dX + 3 * slotW + slotW / 2);
        cloudBitBox.setBounds   (c3 - 50, dY2 + 12, 100, 24);
        cloudBitLabel.setBounds (c3 - 44, dY2 + dDial, 88, 14);

        const int c4 = snap2 (dX + 4 * slotW + slotW / 2);
        cloudFreezeButton.setBounds (c4 - 46, dY2 + 10, 92, 28);
    }

    // Drawer 3: DRIFT (6 dials + DIM Mode = 7 slots)
    placeRowDial (dY1, 0, 7, driftMixSlider,          driftMixLabel);
    placeRowDial (dY1, 1, 7, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dY1, 2, 7, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dY1, 3, 7, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dY1, 4, 7, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dY1, 5, 7, driftPhaseSlider,        driftPhaseLabel);
    {
        const int slotW = dW / 7;
        const int cx = snap2 (dX + 6 * slotW + slotW / 2);
        driftDimBox.setBounds   (cx - 38, dY1 + 12, 76, 24);
        driftDimLabel.setBounds (cx - 40, dY1 + dDial, 80, 14);
    }

    // Drawer 4: MURK (8 dials across 2 rows of 4)
    placeRowDial (dY1, 0, 4, murkMixSlider,      murkMixLabel);
    placeRowDial (dY1, 1, 4, murkCutoffSlider,   murkCutoffLabel);
    placeRowDial (dY1, 2, 4, murkResSlider,      murkResLabel);
    placeRowDial (dY1, 3, 4, murkDriveSlider,    murkDriveLabel);

    placeRowDial (dY2, 0, 4, murkGritSlider,     murkGritLabel);
    placeRowDial (dY2, 1, 4, murkLrOffsetSlider, murkLrOffsetLabel);
    placeRowDial (dY2, 2, 4, murkBiasSlider,     murkBiasLabel);
    placeRowDial (dY2, 3, 4, murkWearSlider,     murkWearLabel);

    // Drawer 5: FEEDBACK (5 dials)
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    // Drawer 6: HALF-TIME, REEL BRAKE & VINYL SCRATCH (2 rows)
    placeRowDial (dY1, 0, 7, halfTimeMixSlider, halfTimeMixLabel);
    {
        const int slotW = dW / 7;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        halfTimeRatioBox.setBounds   (c1 - 38, dY1 + 12, 76, 24);
        halfTimeRatioLabel.setBounds (c1 - 38, dY1 + dDial, 76, 14);
    }
    placeRowDial (dY1, 2, 7, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 7, glideTimeSlider,      glideTimeLabel);
    placeRowDial (dY1, 4, 7, reelMassSlider,       reelMassLabel);
    {
        const int slotW = dW / 7;
        const int c5 = snap2 (dX + 5 * slotW + slotW / 2);
        halfTimeReverseButton.setBounds (c5 - 38, dY1 + 10, 76, 28);
        const int c6 = snap2 (dX + 6 * slotW + slotW / 2);
        reelBrakeButton.setBounds       (c6 - 42, dY1 + 10, 84, 28);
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

void SagCloudAudioProcessorEditor::drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);

    // Outer stepped parchment/ink frame around dark recessed LCD well
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, area.expanded (2),
                                                   vbloom::kScreenWell, vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    if (lcdDotGridCache.isValid())
        g.drawImageAt (lcdDotGridCache, area.getX(), area.getY());

    g.saveState();
    g.reduceClipRegion (area.reduced (2));

    constexpr int kPitch = 3;
    const int gx0 = area.getX() + 4;
    const int gy0 = area.getY() + 4;
    const int cols = (area.getWidth() - 8) / kPitch;
    const int rows = (area.getHeight() - 8) / kPitch;

    auto setPixel = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < cols && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, 2, 2);
        }
    };

    // Vertical divider separating Tape Transport (left/center) and Telemetry (right)
    const int dividerCol = 136;
    for (int r = 1; r < rows - 1; ++r)
        setPixel (dividerCol, r, vbloom::kScreenFrame.withAlpha (0.55f));

    // --- 1. Running Pixel-Art Reel-to-Reel Tape Transport (Cols 0..134) ---
    const int reelY = 20;
    const int leftReelX  = 30;
    const int rightReelX = 104;
    const int outerR = 16;
    const int tapeSpoolR = 11;
    const int hubR = 4;

    auto drawPixelReel = [&] (int cx, int cy, float angleOffset)
    {
        const float a = reelAngle + angleOffset;

        // Outer metallic flange ring + dark magnetic tape spool
        for (int dy = -outerR; dy <= outerR; ++dy)
        {
            for (int dx = -outerR; dx <= outerR; ++dx)
            {
                const int d2 = dx * dx + dy * dy;
                if (d2 > outerR * outerR)
                    continue;

                if (d2 >= (outerR - 1) * (outerR - 1))
                {
                    setPixel (cx + dx, cy + dy, vbloom::kScreenText.withAlpha (0.85f));
                }
                else if (d2 <= hubR * hubR)
                {
                    setPixel (cx + dx, cy + dy, (d2 <= 2) ? vbloom::kSunlitGold : vbloom::kScreenFrame);
                }
                else if (d2 <= tapeSpoolR * tapeSpoolR)
                {
                    // Tape pack rings
                    if ((d2 % 7) == 0)
                        setPixel (cx + dx, cy + dy, vbloom::kScreenFrame.withAlpha (0.55f));
                }
            }
        }

        // 3 rotating NAB reel spokes
        for (int s = 0; s < 3; ++s)
        {
            const float sa = a + static_cast<float> (s) * (juce::MathConstants<float>::twoPi / 3.0f);
            const float sinA = std::sin (sa);
            const float cosA = -std::cos (sa);
            const juce::Colour spokeCol = scratchActiveVisual ? vbloom::kSunlitGold : vbloom::kScreenText;

            for (int step = hubR + 1; step <= outerR - 2; ++step)
            {
                const int px = cx + juce::roundToInt (sinA * static_cast<float> (step));
                const int py = cy + juce::roundToInt (cosA * static_cast<float> (step));
                setPixel (px, py, spokeCol);
            }
        }
    };

    drawPixelReel (leftReelX,  reelY, 0.0f);
    drawPixelReel (rightReelX, reelY, 0.55f);

    // Pinch rollers & tape head guides below the reels
    const int headRow = 43;
    const int leftGuideCol = 18;
    const int rightGuideCol = 116;
    const int headCenterCol = 67;

    auto drawRoller = [&] (int cx, int cy)
    {
        for (int dy = -2; dy <= 2; ++dy)
            for (int dx = -2; dx <= 2; ++dx)
                if (dx * dx + dy * dy <= 4)
                    setPixel (cx + dx, cy + dy, (dx == 0 && dy == 0) ? vbloom::kSunlitGold : vbloom::kScreenFrame);
    };
    drawRoller (leftGuideCol, headRow);
    drawRoller (rightGuideCol, headRow);

    // Center magnetic record/play head block
    for (int c = headCenterCol - 4; c <= headCenterCol + 4; ++c)
    {
        setPixel (c, headRow + 2, vbloom::kScreenText);
        setPixel (c, headRow + 3, vbloom::kScreenFrame);
    }

    // Diagonal tape paths from reels down to guides
    for (int i = 0; i <= 14; ++i)
    {
        const float t = static_cast<float> (i) / 14.0f;
        setPixel (juce::roundToInt (static_cast<float> (leftReelX - outerR + 1) + t * static_cast<float> (leftGuideCol - (leftReelX - outerR + 1))),
                  juce::roundToInt (static_cast<float> (reelY + 4) + t * static_cast<float> (headRow - (reelY + 4))),
                  vbloom::kScreenMuted);
        setPixel (juce::roundToInt (static_cast<float> (rightReelX + outerR - 1) + t * static_cast<float> (rightGuideCol - (rightReelX + outerR - 1))),
                  juce::roundToInt (static_cast<float> (reelY + 4) + t * static_cast<float> (headRow - (reelY + 4))),
                  vbloom::kScreenMuted);
    }

    // Horizontal tape ribbon carrying the blocky #7E9CD8 live stereo waveform trace
    const float driftVal = static_cast<float> (driftSlider.getValue());
    const int sagDropRows = juce::roundToInt (smoothedSagVisual * 4.0f);
    const int driftRowOff = juce::roundToInt (smoothedDriftY * driftVal * 2.5f);
    const int ribbonBaseRow = headRow - 2 + sagDropRows + driftRowOff;
    const int waveSpanCols = rightGuideCol - leftGuideCol;

    // Subtle unlit tape baseline
    for (int c = leftGuideCol; c <= rightGuideCol; c += 2)
        setPixel (c, ribbonBaseRow, vbloom::kScreenFrame.withAlpha (0.45f));

    // Stepped #7E9CD8 waveform trace across the horizontal tape ribbon
    int prevRow = ribbonBaseRow;
    for (int i = 0; i <= waveSpanCols; ++i)
    {
        const uint32_t sampleIdx = static_cast<uint32_t> ((i * static_cast<int> (kScopePoints - 1)) / std::max (1, waveSpanCols));
        const float sample = std::clamp (scopeSamples[sampleIdx], -1.0f, 1.0f);
        const int r = std::clamp (ribbonBaseRow - juce::roundToInt (sample * 8.5f), 28, rows - 3);
        const int c = leftGuideCol + i;

        const int rMin = std::min (prevRow, r);
        const int rMax = std::max (prevRow, r);
        for (int rr = rMin; rr <= rMax; ++rr)
            setPixel (c, rr, vbloom::kCrystalBlue);
        prevRow = r;
    }

    // FREEZE Sync: shimmering #98BB6C pixelated tape-loop bar across the head path
    const bool freezeOn = cloudFreezeButton.getToggleState();
    if (freezeOn)
    {
        for (int c = leftGuideCol + 4; c <= rightGuideCol - 4; c += 2)
        {
            const float shimmer = 0.45f + 0.50f * std::sin (freezeShimmerPhase + static_cast<float> (c) * 0.25f);
            setPixel (c, headRow + 1, vbloom::kSpringGreen.withAlpha (shimmer));
        }
    }
    else
    {
        // Active Cloud granular head sparks dancing along the tape ribbon
        const float cloudMix = static_cast<float> (cloudSlider.getValue());
        if (cloudMix > 0.02f)
        {
            for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
            {
                const float amp = grainAmp[i] * cloudMix;
                if (amp <= 0.05f)
                    continue;
                const int gc = leftGuideCol + 4 + juce::roundToInt (grainPos[i] * static_cast<float> (waveSpanCols - 8));
                setPixel (gc, headRow + 1, vbloom::kSpringGreen.withAlpha (std::clamp (amp * 1.1f, 0.15f, 0.95f)));
            }
        }
    }

    // SCRATCH Sync: quick matte #E6C384 gold spark flash at the magnetic head
    if (scratchFlashAlpha > 0.05f)
    {
        const juce::Colour spark = vbloom::kSunlitGold.withAlpha (scratchFlashAlpha);
        setPixel (headCenterCol, headRow, spark);
        setPixel (headCenterCol - 2, headRow - 1, spark);
        setPixel (headCenterCol + 2, headRow - 1, spark);
        setPixel (headCenterCol, headRow - 2, spark);
    }

    // --- 2. Weiss-Style Right Telemetry Column ---
    const int telX   = gx0 + (dividerCol + 4) * kPitch;
    const int telW   = area.getRight() - telX - 8;
    const int telTop = area.getY() + 9;

    auto drawPixelMeter = [&] (int startCol, int row, int numSegments, float normValue, juce::Colour fillCol, bool goldPeak, bool forceGoldFlicker)
    {
        const int barX = gx0 + startCol * kPitch - 2;
        const int barY = gy0 + row * kPitch - 2;
        const int barW = numSegments * 2 * kPitch + 3;
        const int barH = 2 * kPitch + 3;

        g.setColour (vbloom::kScreenFrame.withAlpha (0.65f));
        g.fillRect (barX, barY, barW, 2);
        g.fillRect (barX, barY + barH - 2, barW, 2);
        g.fillRect (barX, barY, 2, barH);
        g.fillRect (barX + barW - 2, barY, 2, barH);

        const int lit = juce::roundToInt (std::clamp (normValue, 0.0f, 1.0f) * static_cast<float> (numSegments));
        for (int s = 0; s < numSegments; ++s)
        {
            const int col = startCol + s * 2;
            juce::Colour c = vbloom::kScreenFrame.withAlpha (0.25f);
            if (s < lit)
            {
                if (forceGoldFlicker && s >= numSegments - 6)
                    c = vbloom::kSunlitGold;
                else if (goldPeak && s >= numSegments - 4)
                    c = vbloom::kSunlitGold;
                else
                    c = fillCol;
            }
            setPixel (col, row, c);
            setPixel (col, row + 1, c);
        }
    };

    auto lcdFont = sunlitLnf.makeMonoFont (9.5f, true);
    lcdFont.setExtraKerningFactor (0.05f);
    g.setFont (lcdFont);

    // Preset Header
    SunlitParchmentLookAndFeel::drawPixelCursor (g, telX, telTop + 2, vbloom::kSunlitGold);
    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setColour (vbloom::kSunlitGold);
    g.drawText (pNum + " // " + pName, telX + 10, telTop, telW - 10, 14, juce::Justification::centredLeft);

    // SAG dB Bar (#98BB6C)
    const float sagDb = -smoothedSagVisual * 12.0f;
    g.setColour (vbloom::kSpringGreen);
    g.drawText ("SAG", telX, telTop + 20, 42, 12, juce::Justification::centredLeft);
    g.setColour (vbloom::kScreenText);
    g.drawText (juce::String (sagDb, 1) + " dB", telX + 42, telTop + 20, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 13, 35, smoothedSagVisual, vbloom::kSpringGreen, true, false);

    // MIX % Bar (#7E9CD8)
    const float mixNorm = static_cast<float> (mixSlider.getValue());
    g.setColour (vbloom::kCrystalBlue);
    g.drawText ("MIX", telX, telTop + 52, 42, 12, juce::Justification::centredLeft);
    g.setColour (vbloom::kScreenText);
    g.drawText (juce::String (juce::roundToInt (mixNorm * 100.0f)) + "%", telX + 42, telTop + 52, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 24, 35, mixNorm, vbloom::kCrystalBlue, false, false);

    // OUT Peak Bar (flickers #E6C384 when -0.5 dBFS safety limiter engages)
    const float outDb = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    const bool limLit = (limiterFlashAlpha > 0.15f);
    g.setColour (limLit ? vbloom::kSunlitGold : vbloom::kScreenText);
    g.drawText (limLit ? "LIM!" : "OUT", telX, telTop + 84, 42, 12, juce::Justification::centredLeft);
    g.drawText ((outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB")), telX + 42, telTop + 84, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 35, 35, outNorm, vbloom::kSpringGreen, true, limLit);

    // Bottom Transport Readout
    g.setFont (sunlitLnf.makeMonoFont (8.5f, true));
    g.setColour (vbloom::kScreenMuted);
    const juce::String motorStr = reelBrakeButton.getToggleState()
        ? "BRAKE"
        : (scratchActiveVisual ? "SCRUB" : (juce::String (currentGlideRatio, 2) + "X"));
    g.drawText ("MTR:" + motorStr
                + "  BUF:" + (freezeOn ? "FRZ" : "1.0S")
                + "  PWR:" + sagPowerBox.getText().substring (0, 4),
                telX, telTop + 124, telW, 12, juce::Justification::centredLeft);

    g.restoreState();
}

void SagCloudAudioProcessorEditor::drawDrawerBay (juce::Graphics& g) const
{
    if (activeDrawer == ActiveDrawer::None)
        return;

    SunlitParchmentLookAndFeel::drawSteppedWindow (g, drawerArea, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:      title = "BAY 01 // SAG & POWER RAIL";            break;
        case ActiveDrawer::Cloud:    title = "BAY 02 // CLOUD ENGINE & MICRO-LOOP";   break;
        case ActiveDrawer::Drift:    title = "BAY 03 // DRIFT WOW & DIM BBD";         break;
        case ActiveDrawer::Murk:     title = "BAY 04 // MURK BIAS, WEAR & LPF";       break;
        case ActiveDrawer::Feedback: title = "BAY 05 // FEEDBACK DELAY & HAZE";       break;
        case ActiveDrawer::HalfTime: title = "BAY 06 // VARISPEED, BRAKE & SCRATCH";  break;
        case ActiveDrawer::None:     break;
    }

    SunlitParchmentLookAndFeel::drawPixelCursor (g, drawerArea.getX() + 10, drawerArea.getY() + 7, vbloom::kInkPrimary);

    auto font = sunlitLnf.makeMonoFont (9.0f, true);
    font.setExtraKerningFactor (0.08f);
    g.setFont (font);
    g.setColour (vbloom::kInkPrimary);
    g.drawText (title, drawerArea.getX() + 20, drawerArea.getY() + 5, 420, 14, juce::Justification::centredLeft);

    if (isTwoRowDrawer())
    {
        const int midY = snap2 (drawerArea.getY() + 92);
        g.setColour (vbloom::kBorderMid.withAlpha (0.55f));
        g.fillRect (drawerArea.getX() + 12, midY, drawerArea.getWidth() - 24, kPx);
    }
}

void SagCloudAudioProcessorEditor::drawInspectorPanel (juce::Graphics& g) const
{
    if (! inspectorOpen)
        return;

    // Dark recessed JRPG Inspector panel (#181820) with double-line stepped #DCD7BA / #54546D border
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, inspectorArea,
                                                   vbloom::kScreenWell, vbloom::kScreenFrame,
                                                   vbloom::kScreenText, vbloom::kSunlitGold);

    const int x = inspectorArea.getX() + 12;
    const int w = inspectorArea.getWidth() - 24;
    int y = inspectorArea.getY() + 12;

    auto headFont = sunlitLnf.makeMonoFont (10.0f, true);
    auto bodyFont = sunlitLnf.makeMonoFont (9.0f, false);
    auto subFont  = sunlitLnf.makeMonoFont (8.5f, true);

    auto it = (selectedInspectedComp != nullptr) ? inspectorMap.find (selectedInspectedComp) : inspectorMap.end();

    if (it != inspectorMap.end())
    {
        const auto& info = it->second;

        // 1. ▸ Control Name + Japanese sub-label + live current value
        SunlitParchmentLookAndFeel::drawPixelCursor (g, x, y + 2, vbloom::kSunlitGold);
        g.setFont (headFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText (info.title, x + 10, y, w - 10, 14, juce::Justification::centredLeft);
        y += 16;

        g.setFont (subFont);
        g.setColour (vbloom::kScreenMuted);
        g.drawText (info.jpSub, x + 10, y, 90, 13, juce::Justification::centredLeft);

        const juce::String liveVal = getLiveValueString (selectedInspectedComp);
        if (liveVal.isNotEmpty())
        {
            g.setColour (vbloom::kSpringGreen);
            g.drawText (liveVal, x + 96, y, w - 96, 13, juce::Justification::centredRight);
        }
        y += 20;

        // Divider
        g.setColour (vbloom::kScreenFrame);
        g.fillRect (x, y, w, kPx);
        y += 10;

        // 2. Concise 2-3 line DSP explanation
        g.setFont (subFont);
        g.setColour (vbloom::kCrystalBlue);
        g.drawText ("DSP FUNCTION", x, y, w, 12, juce::Justification::centredLeft);
        y += 15;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText);
        g.drawFittedText (info.description, x, y, w, 64, juce::Justification::topLeft, 5, 1.0f);
        y += 70;

        // 3. Musical / Ableton Automation Tip
        g.setFont (subFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText ("STUDIO / ABLETON TIP", x, y, w, 12, juce::Justification::centredLeft);
        y += 15;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText.withAlpha (0.90f));
        g.drawFittedText (info.tip, x, y, w, 64, juce::Justification::topLeft, 5, 1.0f);
        y += 76;

        // 4. Compact Stepped Signal-Flow Readout highlighting active stage
        g.setColour (vbloom::kScreenFrame);
        g.fillRect (x, y, w, kPx);
        y += 10;

        g.setFont (subFont);
        g.setColour (vbloom::kScreenMuted);
        g.drawText ("SIGNAL PATH", x, y, w, 12, juce::Justification::centredLeft);
        y += 16;

        static constexpr const char* kStages[8] = { "IN", "SAG", "HALF", "CLOUD", "DRIFT", "MURK", "FBK", "OUT" };
        for (int s = 0; s < 8; ++s)
        {
            const bool active = (s == info.stageIndex);
            const int row = s / 4;
            const int col = s % 4;
            const int bx = x + col * 52;
            const int by = y + row * 22;

            g.setColour (active ? vbloom::kSpringGreen : vbloom::kScreenFrame.withAlpha (0.5f));
            g.fillRect (bx, by, 44, 16);
            g.setColour (active ? vbloom::kScreenWell : vbloom::kScreenWell);
            if (! active)
                g.fillRect (bx + 2, by + 2, 40, 12);

            g.setFont (sunlitLnf.makeMonoFont (8.0f, true));
            g.setColour (active ? vbloom::kScreenWell : vbloom::kScreenMuted);
            g.drawText (kStages[s], bx, by, 44, 16, juce::Justification::centred);
        }
    }
    else
    {
        // Default Idle State: VB-01 Overview + 3 Quick Starting Recipes
        SunlitParchmentLookAndFeel::drawPixelCursor (g, x, y + 2, vbloom::kSunlitGold);
        g.setFont (headFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText ("VB-01 // VOLTAGE BLOOM", x + 10, y, w - 10, 14, juce::Justification::centredLeft);
        y += 18;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText);
        g.drawFittedText ("Click or drag any dial, button, or [+] bay to inspect its DSP behavior and Ableton tips.",
                          x, y, w, 46, juce::Justification::topLeft, 4, 1.0f);
        y += 54;

        g.setColour (vbloom::kScreenFrame);
        g.fillRect (x, y, w, kPx);
        y += 10;

        auto drawRecipe = [&] (const char* name, const char* body)
        {
            g.setFont (subFont);
            g.setColour (vbloom::kSpringGreen);
            g.drawText (name, x, y, w, 13, juce::Justification::centredLeft);
            y += 14;
            g.setFont (bodyFont);
            g.setColour (vbloom::kScreenText.withAlpha (0.88f));
            g.drawFittedText (body, x, y, w, 42, juce::Justification::topLeft, 3, 1.0f);
            y += 48;
        };

        drawRecipe ("1. DYING 4-TRACK GUITAR",
                    "SAG 65% (BATTERY), DRF 45% (DIM I), MRK 58% (BIAS 65%, WEAR 25%).");
        drawRecipe ("2. AMBER GRANULAR CLOUD",
                    "CLD 75% (OCT+5TH, SCATTER 60%, SKIP 30%, VINTAGE 10), FBK 45% (HPF 260).");
        drawRecipe ("3. ON-COMMAND TAPE BRAKE",
                    "Open HALF-TIME [+], set MASS 70%, automate BRAKE on bar 4 drops.");
    }

    // Bottom Inspector footer
    g.setFont (sunlitLnf.makeMonoFont (8.0f, true));
    g.setColour (vbloom::kScreenMuted);
    g.drawText ("CLICK ANY CONTROL TO INSPECT", x, inspectorArea.getBottom() - 20, w, 12, juce::Justification::centred);
}

void SagCloudAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);

    // 1. Sunlit Japanese Parchment & Cream Dominant Faceplate (#E8E1C8) + cached paper/anodized grain (~2.5%)
    g.fillAll (vbloom::kSunlitCream);

    if (paperGrainImage.isValid())
    {
        g.setTiledImageFill (paperGrainImage, 0, 0, 0.025f);
        g.fillAll();
    }

    // Outer stepped hardware frame
    g.setColour (vbloom::kInkPrimary);
    g.drawRect (getLocalBounds(), kPx);
    g.setColour (vbloom::kBevelLight);
    g.drawLine (2.0f, 3.0f, static_cast<float> (getWidth() - 2), 3.0f, 2.0f);

    // 2. Top Header Strip (within base 720px rack)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, { 10, 6, kBaseWidth - 20, 34 },
                                                   vbloom::kParchment, vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    // Left Badge: Sunlit gold status lamp + VOLTAGE BLOOM + VB-01 // TOKYO-SPEC
    g.setColour (vbloom::kInkPrimary);
    g.fillRect (19, 13, 8, 20);
    g.setColour (vbloom::kSunlitGold);
    g.fillRect (21, 15, 4, 16);

    auto titleFont = sunlitLnf.makeMonoFont (11.5f, true);
    titleFont.setExtraKerningFactor (0.08f);
    g.setFont (titleFont);
    g.setColour (vbloom::kInkPrimary);
    g.drawText ("VOLTAGE BLOOM", 32, 9, 152, 15, juce::Justification::centredLeft);

    auto subFont = sunlitLnf.makeMonoFont (7.5f, true);
    subFont.setExtraKerningFactor (0.08f);
    g.setFont (subFont);
    g.setColour (vbloom::kInkMuted);
    g.drawText ("VB-01 // TOKYO-SPEC", 32, 24, 152, 12, juce::Justification::centredLeft);

    // 3. Recessed Bitmap Tape Machine LCD
    drawTapeMachineLcd (g, lcdArea);

    // 4. Main Command Deck Window (Warm Parchment #F2ECDA)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, deckArea, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    const int rowDividerY = snap2 (deckArea.getY() + 126);
    g.setColour (vbloom::kBorderMid.withAlpha (0.55f));
    g.fillRect (deckArea.getX() + 12, rowDividerY, deckArea.getWidth() - 24, kPx);

    const int colW = (deckArea.getWidth() - 24) / 4;
    for (int c = 1; c < 4; ++c)
    {
        const int vx = snap2 (deckArea.getX() + 12 + c * colW);
        g.setColour (vbloom::kBorderMid.withAlpha (0.35f));
        g.fillRect (vx, deckArea.getY() + 10, kPx, rowDividerY - deckArea.getY() - 16);
    }

    // 5. Expandable Calibration Bay (when open)
    drawDrawerBay (g);

    // 6. Expandable Right-Side Dynamic Inspector Panel (when [ ? INFO ] is active)
    drawInspectorPanel (g);
}
