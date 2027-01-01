#include "PluginEditor.h"

#include <cmath>

namespace
{
constexpr int kPx = 2;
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

juce::String resolveBanglaFont()
{
    const auto available = juce::Font::findAllTypefaceNames();
    const juce::StringArray preferred { "Hind Siliguri", "Kohinoor Bangla", "Nirmala UI", "Bangla Sangam MN", "Bangla MN", "Noto Sans Bengali" };
    for (const auto& name : preferred)
    {
        if (available.contains (name))
            return name;
    }
    return juce::Font::getDefaultSansSerifFontName();
}
} // namespace

//==============================================================================
// SunlitParchmentLookAndFeel
//==============================================================================
SunlitParchmentLookAndFeel::SunlitParchmentLookAndFeel()
    : monoTypefaceName (resolveCrossPlatformMonoFont()),
      banglaTypefaceName (resolveBanglaFont())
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

juce::Font SunlitParchmentLookAndFeel::makeBanglaFont (float size) const
{
    auto options = juce::FontOptions (banglaTypefaceName, size, juce::Font::plain);
    return juce::Font (options);
}

void SunlitParchmentLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.fillAll (label.findColour (juce::Label::backgroundColourId));

    if (! label.isBeingEdited())
    {
        const auto text = label.getText();
        const int openParen = text.indexOfChar ('(');
        const int closeParen = text.lastIndexOfChar (')');

        // Render dual English monospace + Bangla-capable font for main knob labels like "SAG (ভাটা)"
        if (openParen > 0 && closeParen > openParen && ! label.isEditable())
        {
            const auto engPart = text.substring (0, openParen);
            const auto bnPart  = text.substring (openParen, closeParen + 1);
            const auto baseFont = label.getFont();
            const auto bnFont   = makeBanglaFont (baseFont.getHeight() + 1.0f);

            juce::AttributedString attr;
            attr.setJustification (label.getJustificationType());
            attr.append (engPart, baseFont, label.findColour (juce::Label::textColourId));
            attr.append (bnPart,  bnFont,   vbloom::kInkMuted);

            juce::TextLayout layout;
            layout.createLayout (attr, static_cast<float> (label.getWidth()));
            const float yOff = std::max (0.0f, (static_cast<float> (label.getHeight()) - layout.getHeight()) * 0.5f);
            layout.draw (g, label.getLocalBounds().toFloat().withY (yOff));
        }
        else
        {
            juce::LookAndFeel_V4::drawLabel (g, label);
        }
    }

    const auto outlineCol = label.findColour (juce::Label::outlineColourId);
    if (! outlineCol.isTransparent())
    {
        g.setColour (outlineCol);
        g.drawRect (label.getLocalBounds(), 1);
    }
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
    if (w < 10 || h < 10)
        return;

    g.setColour (fillCol);
    g.fillRect (x + kPx * 2, y + kPx * 2, w - kPx * 4, h - kPx * 4);

    g.setColour (outerBorderCol);
    g.fillRect (x + kPx, y, w - kPx * 2, kPx);
    g.fillRect (x + kPx, y + h - kPx, w - kPx * 2, kPx);
    g.fillRect (x, y + kPx, kPx, h - kPx * 2);
    g.fillRect (x + w - kPx, y + kPx, kPx, h - kPx * 2);

    g.setColour (innerFrameCol);
    g.fillRect (x + kPx * 2, y + kPx, w - kPx * 4, kPx);
    g.fillRect (x + kPx * 2, y + h - kPx * 2, w - kPx * 4, kPx);
    g.fillRect (x + kPx, y + kPx * 2, kPx, h - kPx * 4);
    g.fillRect (x + w - kPx * 2, y + kPx * 2, kPx, h - kPx * 4);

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

void SunlitParchmentLookAndFeel::drawPixelPadlock (juce::Graphics& g, int cx, int cy, bool locked, juce::Colour col)
{
    const int x = snap2 (cx - 4);
    const int y = snap2 (cy - 5);
    g.setColour (col);
    // Shackle
    g.fillRect (x + 2, y, 4, 2);
    g.fillRect (x + 2, y + 2, 2, 2);
    if (locked)
        g.fillRect (x + 4, y + 2, 2, 2);
    // Body
    g.fillRect (x, y + 4, 8, 6);
}

void SunlitParchmentLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                   int x, int y, int width, int height,
                                                   float sliderPosProportional,
                                                   float rotaryStartAngle,
                                                   float rotaryEndAngle,
                                                   juce::Slider& slider)
{
    const int cx = snap2 (x + width / 2);
    const int cy = snap2 (y + height / 2);
    const int maxCells = std::max (8, (std::min (width, height) / 2) / kPx);
    const bool isLarge = (maxCells >= 15);

    const int tickRCells = maxCells - 1;
    const int capRCells  = isLarge ? (maxCells - 4) : (maxCells - 3);
    const float angle    = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Crisp radial ticks (#8A8575 unlit -> #D4A94E sunlit gold active arc)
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

    // Live internal modulation pixel tick around outer ring (for SAG / DRF / MRK)
    if (slider.getProperties().contains ("liveMod"))
    {
        const float modOffset = static_cast<float> (slider.getProperties()["liveMod"]);
        if (std::abs (modOffset) > 0.01f)
        {
            const float modNorm = std::clamp (sliderPosProportional + modOffset, 0.0f, 1.0f);
            const float ma = rotaryStartAngle + modNorm * (rotaryEndAngle - rotaryStartAngle);
            const int mgx = juce::roundToInt (std::sin (ma) * static_cast<float> (tickRCells));
            const int mgy = juce::roundToInt (-std::cos (ma) * static_cast<float> (tickRCells));
            g.setColour (vbloom::kSpringGreen);
            g.fillRect (cx + mgx * kPx, cy + mgy * kPx, kPx, kPx);
        }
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
                cellCol = (dx + dy <= 0) ? rimTop : vbloom::kInkPrimary;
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

    // 4. Stepped dark #1F1F28 pointer needle
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);
    const int startStep = std::max (2, capRCells / 2);
    const int endStep   = capRCells - 1;
    g.setColour (vbloom::kInkPrimary);
    for (int s = startStep; s <= endStep; ++s)
    {
        const int px = juce::roundToInt (sinA * static_cast<float> (s));
        const int py = juce::roundToInt (cosA * static_cast<float> (s));
        g.fillRect (cx + px * kPx, cy + py * kPx, kPx, kPx);
    }

    // 5. Crisp dark ink numeric readout inside cap
    g.setFont (makeMonoFont (isLarge ? 9.5f : 8.2f, true));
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

    // Compact padlock icon mode for preset LOCK buttons ("L")
    if (button.getButtonText() == "L")
    {
        drawSteppedWindow (g, b,
                           on ? vbloom::kSunlitGold : (shouldDrawButtonAsHighlighted ? vbloom::kBevelLight : vbloom::kParchment),
                           on ? vbloom::kInkPrimary : vbloom::kBorderDark,
                           vbloom::kBevelLight,
                           vbloom::kInkPrimary);
        drawPixelPadlock (g, b.getCentreX(), b.getCentreY(), on, vbloom::kInkPrimary);
        return;
    }

    const bool showCursor = (b.getWidth() >= 52);
    if (on)
    {
        drawSteppedWindow (g, b, vbloom::kSunlitGold, vbloom::kInkPrimary, vbloom::kBevelLight, vbloom::kInkPrimary);
        if (showCursor)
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
        if (showCursor && shouldDrawButtonAsHighlighted)
            drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, vbloom::kInkPrimary);
        g.setColour (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted);
    }

    auto font = makeMonoFont (8.8f, true);
    font.setExtraKerningFactor (0.04f);
    g.setFont (font);
    g.drawFittedText (button.getButtonText(),
                      showCursor ? b.withTrimmedLeft (12).withTrimmedRight (4) : b,
                      juce::Justification::centred, 1);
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
    const bool showCursor = (b.getWidth() >= 48) && (shouldDrawButtonAsHighlighted || toggled);

    if (showCursor)
        drawPixelCursor (g, b.getX() + 5, b.getCentreY() - 5, vbloom::kInkPrimary);

    auto font = makeMonoFont (8.8f, true);
    font.setExtraKerningFactor (0.04f);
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

    const int ax = snap2 (width - 13);
    const int ay = snap2 (height / 2 - 2);
    g.setColour (vbloom::kInkPrimary);
    g.fillRect (ax,       ay,       kPx * 3, kPx);
    g.fillRect (ax + kPx, ay + kPx, kPx,     kPx);
}

void SunlitParchmentLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (7, 2, box.getWidth() - 22, box.getHeight() - 4);
    label.setFont (makeMonoFont (9.2f, true));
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
    font.setExtraKerningFactor (0.10f);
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

    g.setFont (makeMonoFont (9.8f, isTicked || isHighlighted));
    g.setColour (vbloom::kInkPrimary);
    g.drawFittedText (text, area.withTrimmedLeft (16).withTrimmedRight (6), juce::Justification::centredLeft, 1);
}

//==============================================================================
// VoltageBloomContent
//==============================================================================
VoltageBloomContent::VoltageBloomContent (SagCloudAudioProcessor& p, std::function<void()> onSizeChanged)
    : audioProcessor (p),
      sizeChangedCallback (std::move (onSizeChanged))
{
    setLookAndFeel (&sunlitLnf);
    setWantsKeyboardFocus (true);
    buildPaperGrainCache();
    addMouseListener (this, true);

    // Initialize A/B snapshots from current APVTS state
    slotAState = audioProcessor.getAPVTS().copyState();
    slotBState = audioProcessor.getAPVTS().copyState();
    slotABtn.setToggleState (true, juce::dontSendNotification);

    // --- Header Controls ---
    bpmTitleLabel.setText ("BPM", juce::dontSendNotification);
    bpmTitleLabel.setJustificationType (juce::Justification::centredRight);
    bpmTitleLabel.setFont (sunlitLnf.makeMonoFont (8.2f, true));
    bpmTitleLabel.setColour (juce::Label::textColourId, vbloom::kInkMuted);
    addAndMakeVisible (bpmTitleLabel);

    bpmValueEditor.setEditable (true, true, false);
    bpmValueEditor.setJustificationType (juce::Justification::centred);
    bpmValueEditor.setFont (sunlitLnf.makeMonoFont (9.0f, true));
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
    registerInspector (&bpmValueEditor, { "TEMPO BPM", "CLOCK", "Manual tempo (40-240 BPM) driving Scratch note divisions and Cloud Skip beat jumps.", "Type an exact BPM or latch HOST to track Ableton Live.", 2 });

    hostBpmButton.setClickingTogglesState (true);
    addAndMakeVisible (hostBpmButton);
    registerInspector (&hostBpmButton, { "HOST SYNC", "CLOCK", "Locks internal tempo clock to your DAW's live project BPM instead of the manual BPM box.", "Leave OFF for standalone or custom polyrhythmic scratch speeds.", 2 });

    latencyModeBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter ("latencyMode"))
        {
            const bool toMix = param->getValue() < 0.5f;
            param->setValueNotifyingHost (toMix ? 1.0f : 0.0f);
            latencyModeBtn.setToggleState (toMix, juce::dontSendNotification);
            latencyModeBtn.setButtonText (toMix ? "MIX" : "TRK");
        }
        selectInspectedComponent (&latencyModeBtn);
    };
    addAndMakeVisible (latencyModeBtn);
    registerInspector (&latencyModeBtn, { "TRACK / MIX MODE", "LATENCY", "TRK: 0 ms zero-latency tracking. MIX: 120 ms lookahead enabling Magnetic Print-Through Pre-Echo with DAW PDC.", "Switch to MIX and raise PRE-BLEED in FBK [+] for eerie pre-transient tape ghosts.", 0 });

    slotABtn.onClick = [this] { switchAbSlot (false); };
    slotBBtn.onClick = [this] { switchAbSlot (true); };
    addAndMakeVisible (slotABtn);
    addAndMakeVisible (slotBBtn);
    registerInspector (&slotABtn, { "A/B COMPARE", "UTILITY", "Instantaneously toggles between two UI-side state snapshots (Slot A and Slot B).", "Tweak freely in Slot B, then click A to verify your mix didn't lose punch.", 7 });
    registerInspector (&slotBBtn, { "A/B COMPARE", "UTILITY", "Instantaneously toggles between two UI-side state snapshots (Slot A and Slot B).", "Use Cmd+Z / Ctrl+Z anytime to Undo/Redo parameter edits.", 7 });

    prevPresetBtn.onClick = [this] { cyclePreset (-1); };
    nextPresetBtn.onClick = [this] { cyclePreset (1); };
    savePresetBtn.onClick = [this] { saveUserPreset(); };
    loadPresetBtn.onClick = [this] { loadUserPreset(); };
    zoomBtn.onClick       = [this] { cycleZoom(); };
    infoToggleBtn.onClick = [this]
    {
        inspectorOpen = ! inspectorOpen;
        infoToggleBtn.setToggleState (inspectorOpen, juce::dontSendNotification);
        if (sizeChangedCallback)
            sizeChangedCallback();
    };

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (savePresetBtn);
    addAndMakeVisible (loadPresetBtn);
    addAndMakeVisible (zoomBtn);
    addAndMakeVisible (infoToggleBtn);
    registerInspector (&zoomBtn, { "PIXEL ZOOM", "DISPLAY", "Steps the integer pixel scale cleanly across 100%, 125%, and 150% with zero blur.", "Keeps the 2px virtual pixel grid razor-sharp on Retina/HiDPI displays.", 7 });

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

    // --- Row 1: Primary Bitmap Hardware Dials (Bangla sub-labels strictly in ()) ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("SAG (\xe0\xa6\xad\xe0\xa6\xbe\xe0\xa6\x9f\xe0\xa6\xbe)"),   0.68,
               { "SAG", "POWER RAIL", "Dynamic power-rail droop. Loud hits dip pitch and apply soft-knee voltage choking.", "Hold Shift+Drag for 10x fine tune. Open SAG [+] for LR4 Cross-Band Starve.", 1 }, true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("CLOUD (\xe0\xa6\xae\xe0\xa7\x87\xe0\xa6\x98)"),            0.22,
               { "CLOUD", "GRANULAR", "Tonal granular halo reading a 1.0s circular buffer locked to musical intervals or MIDI.", "Open CLOUD [+] to latch MIDI Lock and play chords into RESONATE or CLOUD.", 3 }, true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("DRIFT (\xe0\xa6\xa6\xe0\xa7\x8b\xe0\xa6\xb2)"),            0.58,
               { "DRIFT", "TAPE WOW", "Slow tape capstan wow & flutter modulating both main delay and Cloud grain heads.", "Open DRIFT [+] to engage DIM Mode I/II for Dimension-D BBD widening.", 4 }, true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("MURK (\xe0\xa6\x9b\xe0\xa6\xbe\xe0\xa7\x9f\xe0\xa6\xbe)"), 0.62,
               { "MURK", "SAT + LPF", "Warm asymmetric tape saturation linked to a dark resonant 12/24 dB low-pass filter.", "When Cross-Band Starve is active, low hits bloom even-order harmonics here.", 5 }, true);

    setupDrawerButton (sagDrawerBtn,      ActiveDrawer::Sag,      { "SAG BAY", "STAGE 01", "Calibrate Input Gain, Attack/Release, Pitch, Choke, Power Mode, and LR4 Cross-Band Starve.", "Green LED = active; Gold LED = special mode (Diode Glue / Tube Bloom / Cross-Band Starve).", 1 });
    setupDrawerButton (cloudDrawerBtn,    ActiveDrawer::Cloud,    { "CLOUD BAY", "STAGE 03", "Shape Grain Size, Density, Scatter, Smear, Skip, Engine Mode, Vintage 10, and MIDI Lock.", "Route a MIDI track to VOLTAGE BLOOM and latch MIDI for sympathetic chords.", 3 });
    setupDrawerButton (driftDrawerBtn,    ActiveDrawer::Drift,    { "DRIFT BAY", "STAGE 04", "Fine-tune Wow/Flutter rates, L/R Phase Offset, and Dimension-D BBD chorus.", "Set Phase to 120-180 deg for wide stereo tape swimming.", 4 });
    setupDrawerButton (murkDrawerBtn,     ActiveDrawer::Murk,     { "MURK BAY", "STAGE 05", "Dial Cutoff, Resonance Q, Drive, Grit, L/R Offset, Tape Bias, Wear, and 12/24 dB Slope.", "Under-bias (<40%) gets crispy; over-bias (>65%) gets thick and dark.", 5 });
    setupDrawerButton (feedbackDrawerBtn, ActiveDrawer::Feedback, { "FEEDBACK & PRE-ECHO", "STAGE 06", "Configure Delay Tap, Amount, Ping-Pong, loop HPF/LPF haze, and Magnetic Print-Through Pre-Echo.", "Enable MIX (120ms) in header, then raise PRE-BLEED for smeared pre-echoes.", 6 });
    setupDrawerButton (halfTimeDrawerBtn, ActiveDrawer::HalfTime, { "HALF-TIME & SCRATCH", "STAGE 02", "Control Speed Ratio, Glide, Reel Brake/Mass, Reverse, and Ableton Vinyl Scratch.", "Click & drag either LCD tape reel to audition manual scratching live.", 2 });

    // --- Row 2: Utility Strip + Preset Locks (Bangla sub-labels strictly in ()) ---
    setupDial (mixSlider,      mixLabel,      juce::String::fromUTF8 ("MIX (\xe0\xa6\xae\xe0\xa6\xbf\xe0\xa6\xb6\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa3)"), 0.85,
               { "MASTER MIX", "MASTER", "Global parallel dry/wet blend across the entire Voltage Bloom signal chain.", "Click the padlock beside MIX to keep your wet/dry ratio locked across presets.", 7 }, false);
    setupDial (feedbackSlider, feedbackLabel, juce::String::fromUTF8 ("FBK (\xe0\xa6\xaa\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa4\xe0\xa6\xbf\xe0\xa6\xa7\xe0\xa7\x8d\xe0\xa6\xac\xe0\xa6\xa8\xe0\xa6\xbf)"), 0.24,
               { "FEEDBACK", "LOOP", "Feeds band-limited processed audio back before the Cloud and Murk stages.", "Combine with Ping-Pong and Cloud RESONATE for wide self-blooming tails.", 6 }, false);
    setupDial (outputSlider,   outputLabel,   juce::String::fromUTF8 ("OUT (\xe0\xa6\xae\xe0\xa6\xbe\xe0\xa6\xa4\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xbe)"), 0.00,
               { "OUTPUT TRIM", "MASTER", "Final output level (-18 to +12 dB) feeding the -0.5 dBFS soft safety limiter.", "Click the padlock beside OUT to preserve output gain while browsing presets.", 7 }, false);

    mixLockBtn.setClickingTogglesState (true);
    mixLockBtn.onClick = [this] { audioProcessor.setLockMix (mixLockBtn.getToggleState()); };
    addAndMakeVisible (mixLockBtn);
    registerInspector (&mixLockBtn, { "LOCK MIX", "PRESET LOCK", "Locks Master MIX so browsing the 16 factory presets will not overwrite your blend.", "Ideal when auditioning presets on a parallel return bus (100% wet).", 7 });

    outLockBtn.setClickingTogglesState (true);
    outLockBtn.onClick = [this] { audioProcessor.setLockOut (outLockBtn.getToggleState()); };
    addAndMakeVisible (outLockBtn);
    registerInspector (&outLockBtn, { "LOCK OUTPUT", "PRESET LOCK", "Locks Output Trim so browsing presets preserves your exact gain staging.", "Keeps levels consistent when cycling from Init to Heavy Sag.", 7 });

    halfTimeButton.setClickingTogglesState (true);
    addAndMakeVisible (halfTimeButton);
    registerInspector (&halfTimeButton, { "HALF-TIME", "VARISPEED", "Engages dual-head Hann-windowed varispeed (0.5x / 0.75x / 0.25x) with cassette motor glide.", "Increase GLIDE in [+] for syrupy pitch dives on bar transitions.", 2 });

    scratchButton.setClickingTogglesState (true);
    addAndMakeVisible (scratchButton);
    registerInspector (&scratchButton, { "VINYL SCRATCH", "AUTOMATION", "Momentary automation trigger firing click-free cosine-windowed buffer scrubs.", "Automate scratchTrigger for synced patterns, or drag the LCD tape reels directly.", 2 });

    auto initDrawerLabel = [this] (juce::Label& l, const char* txt, juce::Component* targetComp, const InspectorEntry& info)
    {
        l.setText (txt, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (sunlitLnf.makeMonoFont (8.2f, true));
        l.setColour (juce::Label::textColourId, vbloom::kInkMuted);
        addChildComponent (l);
        registerInspector (&l, info, targetComp);
    };

    // --- Drawer 1: SAG (2 rows) ---
    setupDial (sagMixSlider,     sagMixLabel,     "MIX",     1.0,  { "SAG MIX", "STAGE 01", "Parallel wet/dry blend solely for the Sag stage.", "Lower to 50% for parallel battery compression.", 1 }, false);
    setupDial (inputGainSlider,  inputGainLabel,  "IN GAIN", 0.0,  { "INPUT GAIN", "STAGE 00", "Pre-stage input trim (-12 to +12 dB) before the Sag envelope detector.", "Boost quiet synths/guitars here to make Sag engage harder.", 0 }, false);
    setupDial (sagAttackSlider,  sagAttackLabel,  "ATTACK",  12.0, { "SAG ATTACK", "STAGE 01", "Envelope attack time (2-80 ms) controlling how fast loud hits drag pitch down.", "Fast attack (4-8 ms) grabs drum transients; slower attack swells chords.", 1 }, false);
    setupDial (sagReleaseSlider, sagReleaseLabel, "RELEASE", 240.0,{ "SAG RELEASE", "STAGE 01", "Battery recovery time (40-800 ms) returning pitch to nominal.", "Set 300-450 ms for lazy dying 4-track battery recovery.", 1 }, false);
    setupDial (sagPitchSlider,   sagPitchLabel,   "PITCH",   65.0, { "PITCH DEPTH", "STAGE 01", "Maximum downward Doppler pitch droop in cents (0-150 ct).", "Keep 40-70 ct for subtle warmth, or 110+ ct for broken motor warble.", 1 }, false);
    setupDial (sagChokeSlider,   sagChokeLabel,   "CHOKE",   0.50, { "CHOKE", "STAGE 01", "Soft-knee voltage compression and power-starved saturation bite.", "Higher choke glues loud hits while letting quiet tails bloom up.", 1 }, false);
    setupDial (sagSplitSlider,   sagSplitLabel,   "SPLIT",   180.0,{ "LR4 RAIL SPLIT", "STAGE 01", "Phase-coherent 4th-order Linkwitz-Riley crossover (80-500 Hz) for Coupled Power-Rail Starvation.", "Set ~140-220 Hz so kick/sub-bass drives V_rail without detuning the low end.", 1 }, false);
    setupDial (sagStarveSlider,  sagStarveLabel,  "STARVE",  0.0,  { "CROSS-BAND STARVE", "STAGE 01", "Uses Low-Band RMS current draw to starve ONLY the Upper Band's pitch and bloom Murk's even harmonics.", "Raise to 60-100% on full mixes: kicks make upper chords sag & bloom while sub stays rock-solid.", 1 }, false);

    const InspectorEntry powerInfo { "POWER MODE", "STAGE 01", "CLASSIC BATTERY: syrupy droop. DIODE GLUE: fast leveling + 60-120 Hz transformer thump. TUBE BLOOM: warm even-order swell.", "Use DIODE GLUE on bass/drums or TUBE BLOOM for warm harmonic richness.", 1 };
    initDrawerLabel (sagPowerLabel, "POWER", &sagPowerBox, powerInfo);
    sagPowerBox.addItemList ({ "CLASSIC BATTERY", "DIODE GLUE", "TUBE BLOOM" }, 1);
    addChildComponent (sagPowerBox);
    registerInspector (&sagPowerBox, powerInfo);

    // --- Drawer 2: CLOUD (2 rows) ---
    setupDial (cloudMixSlider,     cloudMixLabel,     "MIX",     1.0,  { "CLOUD MIX", "STAGE 03", "Parallel wet/dry blend for the Cloud granular stage.", "Automate for subtle swell-ins without touching main CLOUD depth.", 3 }, false);
    setupDial (cloudSizeSlider,    cloudSizeLabel,    "SIZE",    260.0,{ "GRAIN SIZE", "STAGE 03", "Duration of each overlapping granular window (60-500 ms).", "Short (80-140 ms) gives choppy micro-loops; long (350+ ms) creates lush pads.", 3 }, false);
    setupDial (cloudDensitySlider, cloudDensityLabel, "DENSITY", 6.0,  { "DENSITY", "STAGE 03", "Number of active simultaneous granular read heads (1 to 6).", "Drop to 2-3 grains with high SCATTER for sparse rhythmic droplets.", 3 }, false);
    setupDial (cloudSpreadSlider,  cloudSpreadLabel,  "SPREAD",  0.65, { "STEREO SPREAD", "STAGE 03", "Stereo panning width across the 6 granular taps.", "Push to 100% for wide enveloping halos around a mono lead.", 3 }, false);
    setupDial (cloudScatterSlider, cloudScatterLabel, "SCATTER", 0.30, { "SCATTER", "STAGE 03", "Randomizes grain start position and timing for asymmetrical rhythmic droplets.", "Pair 60% SCATTER with low SMEAR for broken micro-loop textures.", 3 }, false);
    setupDial (cloudSmearSlider,   cloudSmearLabel,   "SMEAR",   0.80, { "SMEAR", "STAGE 03", "Morphs grain envelope from crisp clipped micro-chops (0%) to blurred Hann washes (100%).", "Lower SMEAR on rhythmic synths for percussive granular glitches.", 3 }, false);
    setupDial (cloudSkipSlider,    cloudSkipLabel,    "SKIP",    0.08, { "SKIP CHANCE", "STAGE 03", "Probability of BPM-synced 1/16 or 1/8 buffer slips while staying tonally locked.", "Set 25-45% with a custom BPM for rhythmic micro-loop stutters.", 3 }, false);

    const InspectorEntry intInfo { "INTERVAL LOCK", "STAGE 03", "Locks grain pitch strictly to consonant musical intervals with smooth motor glide.", "Ignored while MIDI Lock is active with held MIDI notes.", 3 };
    initDrawerLabel (cloudIntervalLabel, "INTERVAL", &cloudIntervalBox, intInfo);
    cloudIntervalBox.addItemList ({ "Unison", "Octaves +/-12", "Fifth +7", "Oct + Fifth" }, 1);
    addChildComponent (cloudIntervalBox);
    registerInspector (&cloudIntervalBox, intInfo);

    const InspectorEntry engInfo { "ENGINE MODE", "STAGE 03", "CLASSIC CLOUD: forward halo. REVERSE SWELL: backwards ambient swells. RESONATE: Thiran allpass comb resonator.", "In RESONATE + MIDI Lock, transients ring out as the exact held MIDI chord.", 3 };
    initDrawerLabel (cloudEngineLabel, "ENGINE", &cloudEngineBox, engInfo);
    cloudEngineBox.addItemList ({ "CLASSIC CLOUD", "REVERSE SWELL", "RESONATE" }, 1);
    addChildComponent (cloudEngineBox);
    registerInspector (&cloudEngineBox, engInfo);

    const InspectorEntry bitInfo { "BIT-DEPTH TONE", "STAGE 03", "CLEAN 24: full-resolution buffer. VINTAGE 10: subtle H910-style 10-bit quantization/aliasing.", "VINTAGE 10 adds crystalline early-digital grit to octave-up shimmer.", 3 };
    initDrawerLabel (cloudBitLabel, "TONE", &cloudBitBox, bitInfo);
    cloudBitBox.addItemList ({ "CLEAN 24", "VINTAGE 10" }, 1);
    addChildComponent (cloudBitBox);
    registerInspector (&cloudBitBox, bitInfo);

    cloudMidiLockButton.setClickingTogglesState (true);
    addChildComponent (cloudMidiLockButton);
    registerInspector (&cloudMidiLockButton, { "MIDI LOCK", "STAGE 03", "Sympathetic 6-voice MIDI pool: tunes RESONATE combs (D=fs/f_midi) or CLOUD grain rates (relative to C3) to held chords.", "Route a MIDI track to VOLTAGE BLOOM in Ableton and hold chords while drums or guitar play.", 3 });

    cloudFreezeButton.setClickingTogglesState (true);
    addChildComponent (cloudFreezeButton);
    registerInspector (&cloudFreezeButton, { "FREEZE", "STAGE 03", "Halts recording into the 1.0s buffer so the captured chord loops endlessly.", "Tip: click directly on the horizontal tape ribbon in the LCD to toggle FREEZE anytime.", 3 });

    // --- Drawer 3: DRIFT ---
    setupDial (driftMixSlider,          driftMixLabel,          "MIX",     1.0,  { "DRIFT MIX", "STAGE 04", "Parallel wet/dry blend for tape Drift & DIM BBD stage.", "At 50% it creates a subtle vintage tape flanging/chorus sheen.", 4 }, false);
    setupDial (driftWowRateSlider,      driftWowRateLabel,      "WOW HZ",  0.34, { "WOW RATE", "STAGE 04", "Slow capstan pitch drift rate (0.05-2.0 Hz).", "Keep 0.2-0.4 Hz for hypnotic lazy tape sway.", 4 }, false);
    setupDial (driftWowDepthSlider,     driftWowDepthLabel,     "WOW AMT", 0.75, { "WOW DEPTH", "STAGE 04", "Intensity of slow sine wow and 2-pole filtered random walk.", "Combine with high PHASE for deep stereo pitch drift.", 4 }, false);
    setupDial (driftFlutterRateSlider,  driftFlutterRateLabel,  "FLT HZ",  3.15, { "FLUTTER RATE", "STAGE 04", "Faster motor vibration rate (1.5-10.0 Hz).", "5-7 Hz evokes worn cassette pinch rollers.", 4 }, false);
    setupDial (driftFlutterDepthSlider, driftFlutterDepthLabel, "FLT AMT", 0.30, { "FLUTTER DEPTH", "STAGE 04", "Intensity of high-rate tape flutter.", "Keep subtle (20-35%) on sustained pads to avoid seasickness.", 4 }, false);
    setupDial (driftPhaseSlider,        driftPhaseLabel,        "PHASE",   60.0, { "PHASE OFFSET", "STAGE 04", "Decouples Left/Right wow & flutter LFO phases (0-180 deg).", "120-180 deg makes stereo guitars breathe and swim apart.", 4 }, false);

    const InspectorEntry dimInfo { "DIM MODE", "STAGE 04", "Dual opposite-phase modulated 2-6 ms BBD delay lines (Dimension-D / Juno chorus widening).", "Mode I adds subtle width; Mode II blooms wide stereo dimension & widens LCD flower sway.", 4 };
    initDrawerLabel (driftDimLabel, "DIM BBD", &driftDimBox, dimInfo);
    driftDimBox.addItemList ({ "OFF", "I", "II" }, 1);
    addChildComponent (driftDimBox);
    registerInspector (&driftDimBox, dimInfo);

    // --- Drawer 4: MURK ---
    setupDial (murkMixSlider,      murkMixLabel,      "MIX",     1.0,    { "MURK MIX", "STAGE 05", "Parallel wet/dry blend for tape saturation, Bias, Wear & LPF.", "Blend at 65% to retain crisp high-end air alongside dark tape body.", 5 }, false);
    setupDial (murkCutoffSlider,   murkCutoffLabel,   "CUTOFF",  12000.0,{ "LPF CUTOFF", "STAGE 05", "Upper frequency ceiling for the dark resonant low-pass filter.", "Automate downward during transitions for submerged underwater builds.", 5 }, false);
    setupDial (murkResSlider,      murkResLabel,      "RES Q",   0.85,   { "RESONANCE Q", "STAGE 05", "Filter peak emphasis at the low-pass cutoff corner.", "1.2-1.8 Q gives a warm vocal hollowness on Rhodes and guitar.", 5 }, false);
    setupDial (murkDriveSlider,    murkDriveLabel,    "DRIVE",   0.55,   { "TAPE DRIVE", "STAGE 05", "Asymmetric tanh tape saturation drive.", "Pair high DRIVE with over-biased TAPE BIAS for syrupy compression.", 5 }, false);
    setupDial (murkGritSlider,     murkGritLabel,     "GRIT",    0.35,   { "HIGH-SHELF GRIT", "STAGE 05", "Subtle upper-band (>2.6 kHz) sample-and-hold aliasing sheen.", "Adds dusty sampler texture without any hiss floor.", 5 }, false);
    setupDial (murkLrOffsetSlider, murkLrOffsetLabel, "L/R OFF", 0.50,   { "L/R OFFSET", "STAGE 05", "Analog component tolerance offset between Left and Right filter/drift circuits.", "50% gives natural ±3% vintage stereo spread without chorus.", 5 }, false);
    setupDial (murkBiasSlider,     murkBiasLabel,     "BIAS",    0.50,   { "TAPE BIAS", "STAGE 05", "Pre/de-emphasis around tape saturation: <40% under-biased crispy, >65% over-biased thick/dark.", "Under-bias wakes up dull stems; over-bias tames harsh transients.", 5 }, false);
    setupDial (murkWearSlider,     murkWearLabel,     "WEAR",    0.00,   { "TAPE WEAR", "STAGE 05", "Dynamic high-frequency roll-off and subtle oxide dropout dips (zero noise floor).", "Raises reactive tape cracks on the LCD; 0% wear keeps tape pristine.", 5 }, false);

    const InspectorEntry slopeInfo { "FILTER SLOPE", "STAGE 05", "Switches Murk low-pass filter between classic 12 dB/oct SVF and steep 24 dB/oct resonant ladder.", "Use 24 dB/oct for deep dark synth-style filter sweeps.", 5 };
    initDrawerLabel (murkSlopeLabel, "SLOPE", &murkSlopeBox, slopeInfo);
    murkSlopeBox.addItemList ({ "12 dB", "24 dB" }, 1);
    addChildComponent (murkSlopeBox);
    registerInspector (&murkSlopeBox, slopeInfo);

    // --- Drawer 5: FEEDBACK & PRINT-THROUGH PRE-ECHO ---
    setupDial (fbMixSlider,        fbMixLabel,        "MIX",      1.0,    { "FEEDBACK MIX", "STAGE 06", "Parallel wet/dry blend for the feedback loop return.", "Modulate to throw dub-like haze swells on snare hits.", 6 }, false);
    setupDial (fbDelaySlider,      fbDelayLabel,      "DELAY",    210.0,  { "TAP DELAY", "STAGE 06", "Feedback loop delay tap offset (10-800 ms).", "Short (30-80 ms) creates metallic rooms; 200-350 ms gives warm tape echoes.", 6 }, false);
    setupDial (fbAmountSlider,     fbAmountLabel,     "AMOUNT",   0.24,   { "FBK AMOUNT", "STAGE 06", "Regeneration amount (synced with main FBK dial).", "Safe soft saturation inside the loop keeps high feedback musical.", 6 }, false);
    setupDial (fbHpfSlider,        fbHpfLabel,        "HPF",      180.0,  { "LOOP HPF", "STAGE 06", "High-pass filter (60-800 Hz) inside the feedback loop only.", "Raise to 300-500 Hz so low-end mud never builds up in long tails.", 6 }, false);
    setupDial (fbLpfSlider,        fbLpfLabel,        "LPF",      3800.0, { "LOOP LPF", "STAGE 06", "Low-pass filter (1.2-12 kHz) inside the feedback loop only.", "Lower to 2.2-3.5 kHz so each repeat dissolves into dark midrange haze.", 6 }, false);
    setupDial (preEchoBleedSlider, preEchoBleedLabel, "PRE-BLEED",0.0,    { "PRE-ECHO BLEED", "STAGE 06", "Magnetic Print-Through: smears sharp transients through a 1.8 kHz LPF + 3 allpass diffusers BEFORE the main hit.", "Switch header TRK -> MIX (120ms lookahead) to activate lookahead pre-echo.", 6 }, false);
    setupDial (preEchoTimeSlider,  preEchoTimeLabel,  "PRE-TIME", 75.0,   { "PRE-ECHO TIME", "STAGE 06", "How early (30-120 ms) the smeared magnetic print-through ghost arrives ahead of the main transient.", "65-95 ms creates classic vintage reel-to-reel pre-echo on vocals and snares.", 6 }, false);

    fbPingPongButton.setClickingTogglesState (true);
    addChildComponent (fbPingPongButton);
    registerInspector (&fbPingPongButton, { "PING-PONG", "STAGE 06", "Alternates feedback delay taps Left <-> Right for wide Tape-201 style stereo echoes.", "Great on guitars and plucked synths with HPF ~240 Hz and LPF ~3.5 kHz.", 6 });

    // --- Drawer 6: HALF-TIME, BRAKE & VINYL SCRATCH ---
    setupDial (halfTimeMixSlider,    halfTimeMixLabel,    "MIX",    1.0,   { "HALF-TIME MIX", "STAGE 02", "Parallel wet/dry blend for the Varispeed stage.", "At 50% it layers an octave-down shadow under the original track.", 2 }, false);
    setupDial (halfTimeWindowSlider, halfTimeWindowLabel, "WINDOW", 400.0, { "CROSSFADE WIN", "STAGE 02", "Dual-head Hann crossfade length (80-600 ms).", "Longer windows (400+ ms) preserve phrases; short windows chop rhythmically.", 2 }, false);
    setupDial (glideTimeSlider,      glideTimeLabel,      "GLIDE",  240.0, { "GLIDE TIME", "STAGE 02", "Exponential motor slew on Half-Time switches and Cloud Interval changes.", "Set 350-600 ms for dramatic cassette motor speed ramps.", 2 }, false);
    setupDial (reelMassSlider,       reelMassLabel,       "MASS",   0.00,  { "REEL MASS", "STAGE 02", "Physical flywheel inertia governing Reel Brake stop/start coasting time (0% = pure Glide).", "Raise to 70%+ for slow, heavy tape-stop coasts when BRAKE fires.", 2 }, false);

    const InspectorEntry ratioInfo { "SPEED RATIO", "STAGE 02", "Selects 0.5x (-12 st), 0.75x (-5 st), or 0.25x (-24 st) varispeed.", "0.75x creates lush fourth-down chords on pads and guitars.", 2 };
    initDrawerLabel (halfTimeRatioLabel, "RATIO", &halfTimeRatioBox, ratioInfo);
    halfTimeRatioBox.addItemList ({ "0.5x", "0.75x", "0.25x" }, 1);
    addChildComponent (halfTimeRatioBox);
    registerInspector (&halfTimeRatioBox, ratioInfo);

    halfTimeReverseButton.setClickingTogglesState (true);
    addChildComponent (halfTimeReverseButton);
    registerInspector (&halfTimeReverseButton, { "REVERSE", "STAGE 02", "Flips Varispeed read heads backward through the circular buffer.", "The LCD reels physically reverse direction when latched.", 2 });

    reelBrakeButton.setClickingTogglesState (true);
    addChildComponent (reelBrakeButton);
    registerInspector (&reelBrakeButton, { "REEL BRAKE", "STAGE 02", "Engages physical tape-stop coasting to 0.0x governed by Reel Mass.", "Automate reelBrake in Ableton right before a drop for an on-command tape stop.", 2 });

    setupDial (scratchMixSlider,   scratchMixLabel,   "SCR MIX", 1.0,   { "SCRATCH MIX", "STAGE 02", "Parallel wet/dry blend for Vinyl Scratch.", "Keep 100% for full tape-jerk cuts or 50% for ghosted doubles.", 2 }, false);
    setupDial (scratchRateSlider,  scratchRateLabel,  "RATE",    1.5,   { "SCRATCH RATE", "STAGE 02", "Free-running scrub velocity (Hz) used when SYNC is set to Free (Hz).", "Switch SYNC to 1/8 or 1/16 to lock rate to your BPM instead.", 2 }, false);
    setupDial (scratchDepthSlider, scratchDepthLabel, "DEPTH",   120.0, { "SCRATCH DEPTH", "STAGE 02", "Circular buffer slice length (20-250 ms) scrubbed during Scratch.", "Short (40-80 ms) gives tight turntable chirps; 180+ ms gives deep rewinds.", 2 }, false);

    const InspectorEntry patInfo { "SCRATCH PATTERN", "STAGE 02", "Scrub curve fired by automation scratchTrigger: Rewind Dip, Baby Scratch, or Drag Stop.", "Draw a short automation gate on scratchTrigger in Ableton to fire on the beat.", 2 };
    initDrawerLabel (scratchPatternLabel, "PATTERN", &scratchPatternBox, patInfo);
    scratchPatternBox.addItemList ({ "Rewind Dip", "Baby Scratch", "Drag Stop" }, 1);
    addChildComponent (scratchPatternBox);
    registerInspector (&scratchPatternBox, patInfo);

    const InspectorEntry syncInfo { "SCRATCH SYNC", "STAGE 02", "Locks scratch pattern cycle to note divisions of your header BPM or Free Hz.", "1/8 and 1/16 lock tight to Ableton drum grooves.", 2 };
    initDrawerLabel (scratchSyncLabel, "SYNC", &scratchSyncBox, syncInfo);
    scratchSyncBox.addItemList ({ "Free (Hz)", "1/2", "1/4", "1/8", "1/16", "1/8T" }, 1);
    addChildComponent (scratchSyncBox);
    registerInspector (&scratchSyncBox, syncInfo);

    // Default SAG drawer open in the fixed accordion bay
    sagDrawerBtn.setToggleState (true, juce::dontSendNotification);
    sagDrawerBtn.setButtonText ("-");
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

    sagMixAttach     = std::make_unique<SliderAttach> (apvts, "sagMix",         sagMixSlider);
    inputGainAttach  = std::make_unique<SliderAttach> (apvts, "inputGain",      inputGainSlider);
    sagAttackAttach  = std::make_unique<SliderAttach> (apvts, "sagAttack",      sagAttackSlider);
    sagReleaseAttach = std::make_unique<SliderAttach> (apvts, "sagRelease",     sagReleaseSlider);
    sagPitchAttach   = std::make_unique<SliderAttach> (apvts, "sagPitch",       sagPitchSlider);
    sagChokeAttach   = std::make_unique<SliderAttach> (apvts, "sagChoke",       sagChokeSlider);
    sagSplitAttach   = std::make_unique<SliderAttach> (apvts, "sagSplitHz",     sagSplitSlider);
    sagStarveAttach  = std::make_unique<SliderAttach> (apvts, "sagCrossStarve", sagStarveSlider);
    sagPowerAttach   = std::make_unique<ComboAttach>  (apvts, "sagPowerMode",   sagPowerBox);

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
    cloudMidiLockAttach = std::make_unique<ButtonAttach> (apvts, "cloudMidiLock",   cloudMidiLockButton);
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
    murkBiasAttach     = std::make_unique<SliderAttach> (apvts, "murkTapeBias",    murkBiasSlider);
    murkWearAttach     = std::make_unique<SliderAttach> (apvts, "murkTapeWear",    murkWearSlider);
    murkSlopeAttach    = std::make_unique<ComboAttach>  (apvts, "murkFilterSlope", murkSlopeBox);

    fbMixAttach        = std::make_unique<SliderAttach> (apvts, "fbMix",        fbMixSlider);
    fbDelayAttach      = std::make_unique<SliderAttach> (apvts, "fbDelay",      fbDelaySlider);
    fbAmountAttach     = std::make_unique<SliderAttach> (apvts, "feedback",     fbAmountSlider);
    fbHpfAttach        = std::make_unique<SliderAttach> (apvts, "fbHpf",        fbHpfSlider);
    fbLpfAttach        = std::make_unique<SliderAttach> (apvts, "fbLpf",        fbLpfSlider);
    preEchoBleedAttach = std::make_unique<SliderAttach> (apvts, "preEchoBleed", preEchoBleedSlider);
    preEchoTimeAttach  = std::make_unique<SliderAttach> (apvts, "preEchoTime",  preEchoTimeSlider);
    fbPingPongAttach   = std::make_unique<ButtonAttach> (apvts, "fbPingPong",   fbPingPongButton);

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

    startTimerHz (kTimerHz);
}

VoltageBloomContent::~VoltageBloomContent()
{
    stopTimer();
    removeMouseListener (this);
    setLookAndFeel (nullptr);
}

void VoltageBloomContent::buildPaperGrainCache()
{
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

void VoltageBloomContent::rebuildLcdGridCache()
{
    if (lcdArea.isEmpty())
        return;

    const int w = lcdArea.getWidth();
    const int h = lcdArea.getHeight();
    lcdDotGridCache = juce::Image (juce::Image::ARGB, w, h, true);
    juce::Graphics g (lcdDotGridCache);

    g.fillAll (vbloom::kScreenWell);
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

void VoltageBloomContent::registerInspector (juce::Component* comp, const InspectorEntry& entry, juce::Component* valueSource)
{
    inspectorMap[comp] = entry;
    if (valueSource != nullptr)
        inspectorValueSourceMap[comp] = valueSource;
}

void VoltageBloomContent::selectInspectedComponent (juce::Component* comp)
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

juce::String VoltageBloomContent::getLiveValueString (juce::Component* comp) const
{
    if (auto it = inspectorValueSourceMap.find (comp); it != inspectorValueSourceMap.end())
        comp = it->second;

    if (auto* s = dynamic_cast<juce::Slider*> (comp))
        return s->getTextFromValue (s->getValue());
    if (auto* cb = dynamic_cast<juce::ComboBox*> (comp))
        return cb->getText();
    if (auto* tb = dynamic_cast<juce::ToggleButton*> (comp))
        return tb->getToggleState() ? "ON" : "OFF";
    if (comp == &bpmValueEditor)
        return bpmValueEditor.getText() + " BPM";
    if (comp == &latencyModeBtn)
        return latencyModeBtn.getToggleState() ? "MIX (120ms)" : "TRACK (0ms)";
    return {};
}

bool VoltageBloomContent::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown())
    {
        if (key.getKeyCode() == 'z' || key.getKeyCode() == 'Z')
        {
            if (mods.isShiftDown())
                audioProcessor.getUndoManager().redo();
            else
                audioProcessor.getUndoManager().undo();
            return true;
        }
        if (key.getKeyCode() == 'y' || key.getKeyCode() == 'Y')
        {
            audioProcessor.getUndoManager().redo();
            return true;
        }
    }
    return false;
}

void VoltageBloomContent::mouseDown (const juce::MouseEvent& event)
{
    // Direct manipulation inside the Bitmap Tape LCD
    if (event.originalComponent == this)
    {
        const auto pos = event.getPosition();

        // 1. Click & drag either tape reel -> live manual scratching
        if (leftReelHit.contains (pos) || rightReelHit.contains (pos))
        {
            isDraggingReel = true;
            reelDragStartX = pos.x;
            selectInspectedComponent (&scratchButton);
            return;
        }

        // 2. Click horizontal tape ribbon -> toggle FREEZE immediately
        if (tapeRibbonHit.contains (pos))
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter ("cloudFreeze"))
                param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
            selectInspectedComponent (&cloudFreezeButton);
            return;
        }

        // 3. Click telemetry bars -> open corresponding accordion drawer + update inspector
        if (sagBarHit.contains (pos))
        {
            if (activeDrawer != ActiveDrawer::Sag)
                toggleDrawer (ActiveDrawer::Sag);
            selectInspectedComponent (&sagSlider);
            return;
        }
        if (mixBarHit.contains (pos))
        {
            if (activeDrawer != ActiveDrawer::Feedback)
                toggleDrawer (ActiveDrawer::Feedback);
            selectInspectedComponent (&mixSlider);
            return;
        }
        if (outBarHit.contains (pos))
        {
            if (activeDrawer != ActiveDrawer::Murk)
                toggleDrawer (ActiveDrawer::Murk);
            selectInspectedComponent (&outputSlider);
            return;
        }
    }

    selectInspectedComponent (event.originalComponent);
}

void VoltageBloomContent::mouseDrag (const juce::MouseEvent& event)
{
    if (isDraggingReel && event.originalComponent == this)
    {
        const float deltaNorm = std::clamp (static_cast<float> (event.getPosition().x - reelDragStartX) / 70.0f, -1.0f, 1.0f);
        if (auto* param = audioProcessor.getAPVTS().getParameter ("scratchPosition"))
            param->setValueNotifyingHost (param->convertTo0to1 (deltaNorm));
    }
}

void VoltageBloomContent::mouseUp (const juce::MouseEvent& event)
{
    if (isDraggingReel && event.originalComponent == this)
    {
        isDraggingReel = false;
        if (auto* param = audioProcessor.getAPVTS().getParameter ("scratchPosition"))
            param->setValueNotifyingHost (param->convertTo0to1 (0.0f));
    }
}

void VoltageBloomContent::setupDial (PixelKnob& slider,
                                     juce::Label& label,
                                     const juce::String& text,
                                     double defaultVal,
                                     const InspectorEntry& info,
                                     bool isLarge)
{
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f,
                                true);
    slider.setDoubleClickReturnValue (true, defaultVal);
    addAndMakeVisible (slider);
    registerInspector (&slider, info);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    auto font = sunlitLnf.makeMonoFont (isLarge ? 9.5f : 8.2f, true);
    font.setExtraKerningFactor (0.04f);
    label.setFont (font);
    label.setColour (juce::Label::textColourId, isLarge ? vbloom::kInkPrimary : vbloom::kInkMuted);
    addAndMakeVisible (label);

    // Click-Label-to-Inspect without nudging the knob's value
    registerInspector (&label, info, &slider);
}

void VoltageBloomContent::setupDrawerButton (juce::TextButton& btn,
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

void VoltageBloomContent::toggleDrawer (ActiveDrawer target)
{
    // Strict mutually-exclusive accordion (fixed window height, never balloons)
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
    repaint (drawerArea.expanded (4));
}

void VoltageBloomContent::updateDrawerVisibility()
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
    sagSplitSlider.setVisible (showSag);   sagSplitLabel.setVisible (showSag);
    sagStarveSlider.setVisible (showSag);  sagStarveLabel.setVisible (showSag);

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
    cloudMidiLockButton.setVisible (showCloud);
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
    murkSlopeBox.setVisible (showMurk);       murkSlopeLabel.setVisible (showMurk);

    fbMixSlider.setVisible (showFb);        fbMixLabel.setVisible (showFb);
    fbDelaySlider.setVisible (showFb);      fbDelayLabel.setVisible (showFb);
    fbAmountSlider.setVisible (showFb);     fbAmountLabel.setVisible (showFb);
    fbHpfSlider.setVisible (showFb);        fbHpfLabel.setVisible (showFb);
    fbLpfSlider.setVisible (showFb);        fbLpfLabel.setVisible (showFb);
    preEchoBleedSlider.setVisible (showFb); preEchoBleedLabel.setVisible (showFb);
    preEchoTimeSlider.setVisible (showFb);  preEchoTimeLabel.setVisible (showFb);
    fbPingPongButton.setVisible (showFb);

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

void VoltageBloomContent::switchAbSlot (bool toSlotB)
{
    if (toSlotB == isSlotB)
        return;

    auto& apvts = audioProcessor.getAPVTS();
    if (isSlotB)
        slotBState = apvts.copyState();
    else
        slotAState = apvts.copyState();

    isSlotB = toSlotB;
    const auto& restoreTree = isSlotB ? slotBState : slotAState;
    if (restoreTree.isValid())
        apvts.replaceState (restoreTree.createCopy());

    slotABtn.setToggleState (! isSlotB, juce::dontSendNotification);
    slotBBtn.setToggleState (isSlotB, juce::dontSendNotification);
    repaint();
}

void VoltageBloomContent::cycleZoom()
{
    zoomStep = (zoomStep + 1) % 3;
    static constexpr float kScales[3] = { 1.0f, 1.25f, 1.50f };
    static constexpr const char* kLabels[3] = { "100%", "125%", "150%" };
    zoomFactor = kScales[zoomStep];
    zoomBtn.setButtonText (kLabels[zoomStep]);
    if (sizeChangedCallback)
        sizeChangedCallback();
}

void VoltageBloomContent::cyclePreset (int delta)
{
    int idx = audioProcessor.getCurrentProgram() + delta;
    if (idx < 0)
        idx = SagCloudAudioProcessor::kNumPresets - 1;
    else if (idx >= SagCloudAudioProcessor::kNumPresets)
        idx = 0;

    audioProcessor.applyPreset (idx);
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
}

juce::File VoltageBloomContent::getUserPresetDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("VOLTAGE_BLOOM_Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

void VoltageBloomContent::saveUserPreset()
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

void VoltageBloomContent::loadUserPreset()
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

juce::Colour VoltageBloomContent::getModuleLedColour (ActiveDrawer drawer) const noexcept
{
    switch (drawer)
    {
        case ActiveDrawer::Sag:
        {
            if (sagMixSlider.getValue() < 0.01 || sagSlider.getValue() < 0.01)
                return vbloom::kBorderMid;
            if (sagPowerBox.getSelectedId() > 1 || sagStarveSlider.getValue() > 0.02)
                return vbloom::kSunlitGold;
            return vbloom::kSpringGreen;
        }
        case ActiveDrawer::Cloud:
        {
            if (cloudMixSlider.getValue() < 0.01 || cloudSlider.getValue() < 0.01)
                return vbloom::kBorderMid;
            if (cloudEngineBox.getSelectedId() > 1 || cloudBitBox.getSelectedId() > 1
                || cloudMidiLockButton.getToggleState() || cloudFreezeButton.getToggleState())
                return vbloom::kSunlitGold;
            return vbloom::kSpringGreen;
        }
        case ActiveDrawer::Drift:
        {
            if (driftMixSlider.getValue() < 0.01 || (driftSlider.getValue() < 0.01 && driftDimBox.getSelectedId() <= 1))
                return vbloom::kBorderMid;
            if (driftDimBox.getSelectedId() > 1)
                return vbloom::kSunlitGold;
            return vbloom::kSpringGreen;
        }
        case ActiveDrawer::Murk:
        {
            if (murkMixSlider.getValue() < 0.01 || murkSlider.getValue() < 0.01)
                return vbloom::kBorderMid;
            if (murkWearSlider.getValue() > 0.02 || std::abs (murkBiasSlider.getValue() - 0.5) > 0.08 || murkSlopeBox.getSelectedId() > 1)
                return vbloom::kSunlitGold;
            return vbloom::kSpringGreen;
        }
        case ActiveDrawer::Feedback:
        {
            const bool preOn = (latencyModeBtn.getToggleState() && preEchoBleedSlider.getValue() > 0.02);
            if (preOn || fbPingPongButton.getToggleState())
                return vbloom::kSunlitGold;
            if (fbMixSlider.getValue() < 0.01 || feedbackSlider.getValue() < 0.01)
                return vbloom::kBorderMid;
            return vbloom::kSpringGreen;
        }
        case ActiveDrawer::HalfTime:
        {
            if (reelBrakeButton.getToggleState() || halfTimeReverseButton.getToggleState() || scratchButton.getToggleState())
                return vbloom::kSunlitGold;
            if (halfTimeButton.getToggleState() && halfTimeMixSlider.getValue() > 0.01)
                return vbloom::kSpringGreen;
            return vbloom::kBorderMid;
        }
        case ActiveDrawer::None:
        default:
            return vbloom::kBorderMid;
    }
}

void VoltageBloomContent::timerCallback()
{
    audioProcessor.getScopeBuffer().copyLatestSamples (scopeSamples.data(), kScopePoints);

    float blockPeak = 0.0f;
    for (float s : scopeSamples)
        blockPeak = std::max (blockPeak, std::abs (s));
    smoothedOutPeak = (blockPeak > smoothedOutPeak)
                          ? (smoothedOutPeak * 0.35f + blockPeak * 0.65f)
                          : (smoothedOutPeak * 0.86f + blockPeak * 0.14f);

    const auto& tel = audioProcessor.getTelemetry();
    smoothedSagVisual  = smoothedSagVisual * 0.70f + tel.sagLevel.load (std::memory_order_relaxed) * 0.30f;
    smoothedRailStarve = smoothedRailStarve * 0.70f + tel.railStarve.load (std::memory_order_relaxed) * 0.30f;
    smoothedDriftX     = smoothedDriftX * 0.84f + tel.driftX.load (std::memory_order_relaxed) * 0.16f;
    smoothedDriftY     = smoothedDriftY * 0.84f + tel.driftY.load (std::memory_order_relaxed) * 0.16f;

    currentGlideRatio     = tel.glideRatio.load (std::memory_order_relaxed);
    scratchActiveVisual   = tel.scratchActive.load (std::memory_order_relaxed);
    scratchVelocityVisual = tel.scratchVelocity.load (std::memory_order_relaxed);

    if (tel.limiterEngaged.load (std::memory_order_relaxed))
        limiterFlashAlpha = 1.0f;
    else
        limiterFlashAlpha *= 0.78f;

    // Sync TRK / MIX button with APVTS
    if (auto* lp = audioProcessor.getAPVTS().getRawParameterValue ("latencyMode"))
    {
        const bool isMix = juce::roundToInt (lp->load (std::memory_order_relaxed)) == 1;
        if (latencyModeBtn.getToggleState() != isMix)
        {
            latencyModeBtn.setToggleState (isMix, juce::dontSendNotification);
            latencyModeBtn.setButtonText (isMix ? "MIX" : "TRK");
        }
    }

    if (! bpmValueEditor.isBeingEdited())
    {
        if (auto* p = audioProcessor.getAPVTS().getRawParameterValue ("manualBpm"))
        {
            const juce::String targetText (p->load (std::memory_order_relaxed), 1);
            if (bpmValueEditor.getText() != targetText)
                bpmValueEditor.setText (targetText, juce::dontSendNotification);
        }
    }

    // Push live modulation pixel offsets onto SAG, DRF, and MRK bitmap knobs
    sagSlider.getProperties().set   ("liveMod", -smoothedSagVisual * 0.32f);
    driftSlider.getProperties().set ("liveMod", smoothedDriftX * static_cast<float> (driftSlider.getValue()) * 0.25f);
    murkSlider.getProperties().set  ("liveMod", smoothedRailStarve * 0.35f);

    // Advance tape reel rotation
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

    // Update flower sway & daytime sky cloud drift (pause when FREEZE is latched)
    if (! freezeOn)
    {
        const float dimBoost = (driftDimBox.getSelectedId() > 1) ? 1.65f : 1.0f;
        const float targetSway = smoothedDriftX * (0.25f + static_cast<float> (driftSlider.getValue()) * 0.75f) * dimBoost;
        flowerSwayState = flowerSwayState * 0.80f + targetSway * 0.20f;

        const float cloudSpeed = 0.08f * (0.4f + 0.6f * std::clamp (currentGlideRatio, 0.2f, 1.0f));
        skyCloudOffset += cloudSpeed;
        if (skyCloudOffset >= 160.0f)
            skyCloudOffset -= 160.0f;
    }

    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainPos[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);
    }

    // Repaint LCD + primary knob rings + glanceable status LEDs
    repaint (lcdArea);
    repaint (deckArea);
    if (inspectorOpen && selectedInspectedComp != nullptr)
        repaint (inspectorArea.withHeight (56));
}

void VoltageBloomContent::resized()
{
    constexpr int pad = 14;
    constexpr int headerH = 44;

    // Header Bar (anchored within kBaseWidth = 780)
    bpmTitleLabel.setBounds  (154, 12, 24, 22);
    bpmValueEditor.setBounds (180, 12, 44, 22);
    hostBpmButton.setBounds  (227, 12, 40, 22);
    latencyModeBtn.setBounds (271, 12, 38, 22);
    slotABtn.setBounds       (314, 12, 20, 22);
    slotBBtn.setBounds       (336, 12, 20, 22);

    int rx = kBaseWidth - pad;
    infoToggleBtn.setBounds (rx - 58, 12, 58, 22); rx -= 61;
    zoomBtn.setBounds       (rx - 40, 12, 40, 22); rx -= 43;
    loadPresetBtn.setBounds (rx - 34, 12, 34, 22); rx -= 37;
    savePresetBtn.setBounds (rx - 34, 12, 34, 22); rx -= 38;
    nextPresetBtn.setBounds (rx - 18, 12, 18, 22); rx -= 20;
    presetBox.setBounds     (rx - 134, 12, 134, 22); rx -= 136;
    prevPresetBtn.setBounds (rx - 18, 12, 18, 22);

    // Top Recessed Bitmap Tape Machine LCD Bay (752 x 168 px)
    lcdArea = juce::Rectangle<int> (pad, headerH + 6, kBaseWidth - pad * 2, 168);
    rebuildLcdGridCache();

    // Direct manipulation hitboxes inside LCD (aligned to giant buried tape reels & ribbon)
    leftReelHit   = juce::Rectangle<int> (lcdArea.getX() + 86,  lcdArea.getY() + 26, 92, 92);
    rightReelHit  = juce::Rectangle<int> (lcdArea.getX() + 236, lcdArea.getY() + 26, 92, 92);
    tapeRibbonHit = juce::Rectangle<int> (lcdArea.getX() + 84,  lcdArea.getY() + 98, 248, 36);
    sagBarHit     = juce::Rectangle<int> (lcdArea.getX() + 422, lcdArea.getY() + 28, 316, 30);
    mixBarHit     = juce::Rectangle<int> (lcdArea.getX() + 422, lcdArea.getY() + 60, 316, 30);
    outBarHit     = juce::Rectangle<int> (lcdArea.getX() + 422, lcdArea.getY() + 92, 316, 30);

    // Main Command Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<int> (pad, lcdArea.getBottom() + 10, kBaseWidth - pad * 2, 222);

    const int deckX = deckArea.getX() + 12;
    const int deckW = deckArea.getWidth() - 24;
    const int colW  = deckW / 4;

    const int row1Y = deckArea.getY() + 8;
    const int bigDial = 72;

    auto placePrimaryDial = [&] (int col, PixelKnob& s, juce::Label& l, juce::TextButton& b)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - bigDial / 2, row1Y, bigDial, bigDial);
        l.setBounds (cx - 76, row1Y + bigDial, 152, 14);
        b.setBounds (cx - 14, row1Y + bigDial + 16, 28, 16);
    };

    placePrimaryDial (0, sagSlider,   sagLabel,   sagDrawerBtn);
    placePrimaryDial (1, cloudSlider, cloudLabel, cloudDrawerBtn);
    placePrimaryDial (2, driftSlider, driftLabel, driftDrawerBtn);
    placePrimaryDial (3, murkSlider,  murkLabel,  murkDrawerBtn);

    // Row 2: Utility Strip + Padlocks
    const int row2Y = row1Y + bigDial + 46;
    const int smallDial = 48;

    auto placeUtilityDial = [&] (int col, PixelKnob& s, juce::Label& l)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - smallDial / 2, row2Y, smallDial, smallDial);
        l.setBounds (cx - 64, row2Y + smallDial, 128, 15);
    };

    placeUtilityDial (0, mixSlider,      mixLabel);
    placeUtilityDial (1, feedbackSlider, feedbackLabel);
    placeUtilityDial (2, outputSlider,   outputLabel);

    const int mixCx = snap2 (deckX + 0 * colW + colW / 2);
    mixLockBtn.setBounds (mixCx + 28, row2Y + 14, 18, 18);

    const int outCx = snap2 (deckX + 2 * colW + colW / 2);
    outLockBtn.setBounds (outCx + 28, row2Y + 14, 18, 18);

    const int fbCx = snap2 (deckX + 1 * colW + colW / 2);
    feedbackDrawerBtn.setBounds (fbCx - 14, row2Y + smallDial + 16, 28, 16);

    const int col3Cx = snap2 (deckX + 3 * colW + colW / 2);
    halfTimeButton.setBounds    (col3Cx - 80, row2Y + 12, 84, 28);
    scratchButton.setBounds     (col3Cx + 8,  row2Y + 12, 72, 28);
    halfTimeDrawerBtn.setBounds (col3Cx - 14, row2Y + smallDial + 16, 28, 16);

    // Fixed-Height Accordion Calibration Bay (always 164px tall, never changes window height)
    drawerArea = juce::Rectangle<int> (pad, deckArea.getBottom() + 10, kBaseWidth - pad * 2, 164);

    // Right-Side Dynamic Inspector Panel
    inspectorArea = juce::Rectangle<int> (kBaseWidth + 4, 10, kInspectorWidth - 16, kFixedHeight - 20);

    const int dX  = drawerArea.getX() + 10;
    const int dY1 = drawerArea.getY() + 20;
    const int dY2 = dY1 + 70;
    const int dW  = drawerArea.getWidth() - 20;
    const int dDial = 46;

    auto placeRowDial = [&] (int y, int idx, int totalCols, PixelKnob& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = snap2 (dX + idx * slotW + slotW / 2);
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 42, y + dDial, 84, 13);
    };

    // Drawer 1: SAG (2 rows: 6 dials top + Power/Split/Starve bottom)
    placeRowDial (dY1, 0, 6, sagMixSlider,     sagMixLabel);
    placeRowDial (dY1, 1, 6, inputGainSlider,  inputGainLabel);
    placeRowDial (dY1, 2, 6, sagAttackSlider,  sagAttackLabel);
    placeRowDial (dY1, 3, 6, sagReleaseSlider, sagReleaseLabel);
    placeRowDial (dY1, 4, 6, sagPitchSlider,   sagPitchLabel);
    placeRowDial (dY1, 5, 6, sagChokeSlider,   sagChokeLabel);

    {
        const int slotW = dW / 3;
        const int c0 = snap2 (dX + 0 * slotW + slotW / 2);
        sagPowerBox.setBounds   (c0 - 58, dY2 + 12, 116, 24);
        sagPowerLabel.setBounds (c0 - 44, dY2 + dDial, 88, 13);
    }
    placeRowDial (dY2, 1, 3, sagSplitSlider,  sagSplitLabel);
    placeRowDial (dY2, 2, 3, sagStarveSlider, sagStarveLabel);

    // Drawer 2: CLOUD (2 rows)
    placeRowDial (dY1, 0, 6, cloudMixSlider,     cloudMixLabel);
    placeRowDial (dY1, 1, 6, cloudSizeSlider,    cloudSizeLabel);
    placeRowDial (dY1, 2, 6, cloudDensitySlider, cloudDensityLabel);
    placeRowDial (dY1, 3, 6, cloudSpreadSlider,  cloudSpreadLabel);
    placeRowDial (dY1, 4, 6, cloudScatterSlider, cloudScatterLabel);
    placeRowDial (dY1, 5, 6, cloudSmearSlider,   cloudSmearLabel);

    placeRowDial (dY2, 0, 6, cloudSkipSlider, cloudSkipLabel);
    {
        const int slotW = dW / 6;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        cloudIntervalBox.setBounds   (c1 - 54, dY2 + 12, 108, 24);
        cloudIntervalLabel.setBounds (c1 - 44, dY2 + dDial, 88, 13);

        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        cloudEngineBox.setBounds   (c2 - 48, dY2 + 12, 96, 24);
        cloudEngineLabel.setBounds (c2 - 44, dY2 + dDial, 88, 13);

        const int c3 = snap2 (dX + 3 * slotW + slotW / 2);
        cloudBitBox.setBounds   (c3 - 48, dY2 + 12, 96, 24);
        cloudBitLabel.setBounds (c3 - 44, dY2 + dDial, 88, 13);

        const int c4 = snap2 (dX + 4 * slotW + slotW / 2);
        cloudMidiLockButton.setBounds (c4 - 40, dY2 + 10, 80, 26);

        const int c5 = snap2 (dX + 5 * slotW + slotW / 2);
        cloudFreezeButton.setBounds (c5 - 42, dY2 + 10, 84, 26);
    }

    // Drawer 3: DRIFT (centered single row in accordion bay)
    const int dYMid = drawerArea.getY() + 50;
    placeRowDial (dYMid, 0, 7, driftMixSlider,          driftMixLabel);
    placeRowDial (dYMid, 1, 7, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dYMid, 2, 7, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dYMid, 3, 7, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dYMid, 4, 7, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dYMid, 5, 7, driftPhaseSlider,        driftPhaseLabel);
    {
        const int slotW = dW / 7;
        const int cx = snap2 (dX + 6 * slotW + slotW / 2);
        driftDimBox.setBounds   (cx - 40, dYMid + 12, 80, 24);
        driftDimLabel.setBounds (cx - 40, dYMid + dDial, 80, 13);
    }

    // Drawer 4: MURK (Row 1: 4 dials; Row 2: 4 dials + Filter Slope)
    placeRowDial (dY1, 0, 4, murkMixSlider,      murkMixLabel);
    placeRowDial (dY1, 1, 4, murkCutoffSlider,   murkCutoffLabel);
    placeRowDial (dY1, 2, 4, murkResSlider,      murkResLabel);
    placeRowDial (dY1, 3, 4, murkDriveSlider,    murkDriveLabel);

    placeRowDial (dY2, 0, 5, murkGritSlider,     murkGritLabel);
    placeRowDial (dY2, 1, 5, murkLrOffsetSlider, murkLrOffsetLabel);
    placeRowDial (dY2, 2, 5, murkBiasSlider,     murkBiasLabel);
    placeRowDial (dY2, 3, 5, murkWearSlider,     murkWearLabel);
    {
        const int slotW = dW / 5;
        const int c4 = snap2 (dX + 4 * slotW + slotW / 2);
        murkSlopeBox.setBounds   (c4 - 44, dY2 + 12, 88, 24);
        murkSlopeLabel.setBounds (c4 - 40, dY2 + dDial, 80, 13);
    }

    // Drawer 5: FEEDBACK & PRINT-THROUGH PRE-ECHO (2 rows)
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    placeRowDial (dY2, 0, 3, preEchoBleedSlider, preEchoBleedLabel);
    placeRowDial (dY2, 1, 3, preEchoTimeSlider,  preEchoTimeLabel);
    {
        const int slotW = dW / 3;
        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        fbPingPongButton.setBounds (c2 - 52, dY2 + 10, 104, 28);
    }

    // Drawer 6: HALF-TIME, BRAKE & VINYL SCRATCH (2 rows)
    placeRowDial (dY1, 0, 7, halfTimeMixSlider, halfTimeMixLabel);
    {
        const int slotW = dW / 7;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        halfTimeRatioBox.setBounds   (c1 - 38, dY1 + 12, 76, 24);
        halfTimeRatioLabel.setBounds (c1 - 38, dY1 + dDial, 76, 13);
    }
    placeRowDial (dY1, 2, 7, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 7, glideTimeSlider,      glideTimeLabel);
    placeRowDial (dY1, 4, 7, reelMassSlider,       reelMassLabel);
    {
        const int slotW = dW / 7;
        const int c5 = snap2 (dX + 5 * slotW + slotW / 2);
        halfTimeReverseButton.setBounds (c5 - 38, dY1 + 10, 76, 26);
        const int c6 = snap2 (dX + 6 * slotW + slotW / 2);
        reelBrakeButton.setBounds       (c6 - 42, dY1 + 10, 84, 26);
    }

    placeRowDial (dY2, 0, 5, scratchMixSlider, scratchMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = snap2 (dX + 1 * slotW + slotW / 2);
        scratchPatternBox.setBounds   (c1 - 54, dY2 + 12, 108, 24);
        scratchPatternLabel.setBounds (c1 - 44, dY2 + dDial, 88, 13);

        const int c2 = snap2 (dX + 2 * slotW + slotW / 2);
        scratchSyncBox.setBounds      (c2 - 46, dY2 + 12, 92, 24);
        scratchSyncLabel.setBounds    (c2 - 40, dY2 + dDial, 80, 13);
    }
    placeRowDial (dY2, 3, 5, scratchRateSlider,  scratchRateLabel);
    placeRowDial (dY2, 4, 5, scratchDepthSlider, scratchDepthLabel);
}

void VoltageBloomContent::drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);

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
    const int dividerCol = 136;

    // 2x2 dot-matrix pixel helper (used for the right-hand dark telemetry HUD)
    auto setPixel = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < cols && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, 2, 2);
        }
    };

    // Full 3x3 GBA pixel block helper (used for the left cinematic FF6 GBA diorama)
    auto setScenePx = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < dividerCol && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, kPitch, kPitch);
        }
    };

    auto fillSceneRect = [&] (int c0, int r0, int wCols, int hRows, juce::Colour colour)
    {
        const int x0 = std::max (0, c0);
        const int y0 = std::max (0, r0);
        const int x1 = std::min (dividerCol, c0 + wCols);
        const int y1 = std::min (rows, r0 + hRows);
        if (x1 > x0 && y1 > y0)
        {
            g.setColour (colour);
            g.fillRect (gx0 + x0 * kPitch, gy0 + y0 * kPitch,
                        (x1 - x0) * kPitch, (y1 - y0) * kPitch);
        }
    };

    // =========================================================================
    // 1. CINEMATIC FF6 GBA DAYTIME PIXEL-ART DIORAMA (cols 0 .. dividerCol - 1)
    // =========================================================================

    // --- 1a. Daytime Sky with Classic GBA Ordered Bayer Dither Bands ---
    const juce::Colour kSkyTop     (0xff5a8fc9);
    const juce::Colour kSkyMid     (0xff7eb0de);
    const juce::Colour kSkyLight   (0xffa9cce8);
    const juce::Colour kSkyHorizon (0xffdce3ce);
    const juce::Colour kSkyGlow    (0xfff2ebd1);

    fillSceneRect (0,  0, dividerCol, 10, kSkyTop);
    fillSceneRect (0, 10, dividerCol,  9, kSkyMid);
    fillSceneRect (0, 19, dividerCol,  9, kSkyLight);
    fillSceneRect (0, 28, dividerCol,  6, kSkyHorizon);
    fillSceneRect (0, 34, dividerCol,  8, kSkyGlow);

    // Checkerboard pixel dither strips between sky bands (pure 16-bit GBA look)
    auto drawDitherBand = [&] (int bandRow, juce::Colour upperCol, juce::Colour lowerCol)
    {
        for (int c = 0; c < dividerCol; ++c)
        {
            if ((c & 1) == 0)
                setScenePx (c, bandRow - 1, lowerCol);
            else
                setScenePx (c, bandRow, upperCol);
        }
    };
    drawDitherBand (10, kSkyTop,     kSkyMid);
    drawDitherBand (19, kSkyMid,     kSkyLight);
    drawDitherBand (28, kSkyLight,   kSkyHorizon);
    drawDitherBand (34, kSkyHorizon, kSkyGlow);

    // Warm Pixel Sun in upper-left sky
    const int sunCol = 14;
    const int sunRow = 7;
    for (int dy = -4; dy <= 4; ++dy)
    {
        for (int dx = -4; dx <= 4; ++dx)
        {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= 5)
                setScenePx (sunCol + dx, sunRow + dy, vbloom::kBevelLight);
            else if (d2 <= 10)
                setScenePx (sunCol + dx, sunRow + dy, vbloom::kSunlitGold.withAlpha (0.85f));
            else if (d2 <= 18 && ((dx + dy) & 1) == 0)
                setScenePx (sunCol + dx, sunRow + dy, vbloom::kSunlitGold.withAlpha (0.45f));
        }
    }

    // --- 1b. Slowly Drifting GBA Cumulus Clouds ---
    const juce::Colour kCloudHi  (0xfffaf6ea);
    const juce::Colour kCloudMid (0xffe8e2ce);
    const juce::Colour kCloudShd (0xff9db4cc);

    auto drawPixelCloud = [&] (int baseX, int baseY, int scaleW)
    {
        // Wrap seamlessly across sky width (160 cols)
        int cx = ((baseX + juce::roundToInt (skyCloudOffset)) % 160) - 22;
        auto drawLobe = [&] (int ox, int oy, int rx, int ry)
        {
            for (int dy = -ry; dy <= ry; ++dy)
            {
                for (int dx = -rx; dx <= rx; ++dx)
                {
                    const float nx = static_cast<float> (dx) / static_cast<float> (std::max (1, rx));
                    const float ny = static_cast<float> (dy) / static_cast<float> (std::max (1, ry));
                    if (nx * nx + ny * ny <= 1.0f)
                    {
                        juce::Colour col = kCloudMid;
                        if (dy <= -ry / 2)
                            col = kCloudHi;
                        else if (dy >= ry - 1)
                            col = kCloudShd;
                        setScenePx (cx + ox + dx, baseY + oy + dy, col);
                    }
                }
            }
        };

        drawLobe (0,           0,  6 + scaleW, 3);
        drawLobe (-5 - scaleW, 1,  4 + scaleW / 2, 2);
        drawLobe (6 + scaleW,  1,  5 + scaleW / 2, 2);
        drawLobe (1,          -2,  4 + scaleW / 2, 2);
    };

    drawPixelCloud (18,  9, 3);
    drawPixelCloud (78,  5, 4);
    drawPixelCloud (126, 13, 2);

    // --- 1c. Distant Atmospheric Mountains & Haze Hills (FF6 overworld depth) ---
    const juce::Colour kMtnLit  (0xff8da8bd);
    const juce::Colour kMtnShd  (0xff6b879e);
    const juce::Colour kHillFar (0xff789680);

    for (int c = 0; c < dividerCol; ++c)
    {
        // Twin distant mountain ranges peeking on left & right of the giant tape
        const int peak1 = 27 + std::abs (c - 16) / 2;
        const int peak2 = 25 + std::abs (c - 122) / 2;
        const int ridgeRow = std::min ({ peak1, peak2, 36 });
        if (ridgeRow < 38)
        {
            const bool sunlitSlope = (c < 16) || (c > 85 && c < 122);
            fillSceneRect (c, ridgeRow, 1, 39 - ridgeRow, sunlitSlope ? kMtnLit : kMtnShd);
        }

        // Softer midground sage foothills
        const int hillRow = 33 + juce::roundToInt (std::sin (static_cast<float> (c) * 0.075f) * 2.5f);
        fillSceneRect (c, hillRow, 1, 40 - hillRow, kHillFar);
    }

    // --- 1d. THE GIANT ANCIENT TAPE MONOLITH BURIED HALFWAY IN THE EARTH ---
    // Monumental weathered cassette/reel deck rising from the meadow soil (cols 20..116, rows 7..46)
    const int tapeLeft   = 20;
    const int tapeRight  = 116;
    const int tapeTop    = 7;
    const int tapeBottom = 46; // Bottom half gets buried by the foreground meadow hill!

    const juce::Colour kTapeOutline (0xff232229);
    const juce::Colour kTapeLit     (0xffeae2c8);
    const juce::Colour kTapeFace    (0xffc7bfa3);
    const juce::Colour kTapeShd     (0xff8f8872);
    const juce::Colour kTapeRecess  (0xff272733);
    const juce::Colour kTapeDeep    (0xff171720);
    const juce::Colour kTapeMoss    (0xff5f874b);

    // Outer stepped silhouette + top bevels
    fillSceneRect (tapeLeft + 2, tapeTop,     (tapeRight - tapeLeft) - 4, 1, kTapeOutline);
    fillSceneRect (tapeLeft + 1, tapeTop + 1, (tapeRight - tapeLeft) - 2, 1, kTapeOutline);
    fillSceneRect (tapeLeft,     tapeTop + 2, (tapeRight - tapeLeft),     tapeBottom - tapeTop - 2, kTapeOutline);

    // Main weathered monolithic cream-stone tape faceplate
    fillSceneRect (tapeLeft + 2, tapeTop + 2, (tapeRight - tapeLeft) - 4, tapeBottom - tapeTop - 2, kTapeFace);
    // Sunlit top & left highlight edge
    fillSceneRect (tapeLeft + 2, tapeTop + 2, (tapeRight - tapeLeft) - 4, 2, kTapeLit);
    fillSceneRect (tapeLeft + 2, tapeTop + 2, 2, tapeBottom - tapeTop - 3, kTapeLit);
    // Weathered right shadow bevel
    fillSceneRect (tapeRight - 4, tapeTop + 3, 2, tapeBottom - tapeTop - 3, kTapeShd);

    // Subtle dithered weathering across the giant tape casing
    for (int r = tapeTop + 4; r < tapeBottom - 2; r += 2)
        for (int c = tapeLeft + 4; c < tapeRight - 4; c += 4)
            if (((c + r) & 3) == 0)
                setScenePx (c, r, kTapeShd.withAlpha (0.35f));

    // Top vintage cassette header stripe & rivets
    fillSceneRect (tapeLeft + 8, tapeTop + 5, (tapeRight - tapeLeft) - 16, 3, kTapeRecess);
    fillSceneRect (tapeLeft + 10, tapeTop + 6, (tapeRight - tapeLeft) - 20, 1, vbloom::kSunlitGold.withAlpha (0.75f));
    setScenePx (tapeLeft + 4,  tapeTop + 4, kTapeOutline);
    setScenePx (tapeRight - 5, tapeTop + 4, kTapeOutline);

    // Deep recessed mechanical reel bay & tape window
    fillSceneRect (tapeLeft + 6, tapeTop + 9, (tapeRight - tapeLeft) - 12, 29, kTapeDeep);
    fillSceneRect (tapeLeft + 7, tapeTop + 10, (tapeRight - tapeLeft) - 14, 27, kTapeRecess);
    // Inner top shadow inside bay
    fillSceneRect (tapeLeft + 7, tapeTop + 10, (tapeRight - tapeLeft) - 14, 2, kTapeDeep);

    // Center vintage bridge pillar between the two giant reels
    fillSceneRect (63, tapeTop + 10, 10, 21, kTapeShd);
    fillSceneRect (64, tapeTop + 10, 8,  20, kTapeFace);
    fillSceneRect (66, tapeTop + 13, 4,  10, kTapeDeep); // center meter window slit

    // --- 1e. Giant Spinning Pixel Tape Reels (Interactive — click & drag to scratch!) ---
    const int reelY      = 23;
    const int leftReelX  = 43;
    const int rightReelX = 93;
    const int outerR     = 13;
    const int tapeSpoolR = 9;
    const int hubR       = 3;

    auto drawGiantPixelReel = [&] (int cx, int cy, float angleOffset)
    {
        const float a = reelAngle + angleOffset;
        for (int dy = -outerR; dy <= outerR; ++dy)
        {
            for (int dx = -outerR; dx <= outerR; ++dx)
            {
                const int d2 = dx * dx + dy * dy;
                if (d2 > outerR * outerR)
                    continue;

                if (d2 >= (outerR - 1) * (outerR - 1))
                {
                    const juce::Colour rimCol = isDraggingReel
                        ? vbloom::kSunlitGold
                        : ((dx + dy < 0) ? vbloom::kBevelLight : kTapeShd);
                    setScenePx (cx + dx, cy + dy, rimCol);
                }
                else if (d2 <= hubR * hubR)
                {
                    setScenePx (cx + dx, cy + dy, (d2 <= 2) ? vbloom::kSunlitGold : kTapeShd);
                }
                else if (d2 <= tapeSpoolR * tapeSpoolR)
                {
                    // Dark coiled magnetic tape pack with subtle ring texture
                    setScenePx (cx + dx, cy + dy, ((d2 % 7) == 0) ? juce::Colour (0xff3e3a47) : kTapeDeep);
                }
                else
                {
                    setScenePx (cx + dx, cy + dy, kTapeRecess);
                }
            }
        }

        // 3 spinning metallic reel spokes
        for (int s = 0; s < 3; ++s)
        {
            const float sa = a + static_cast<float> (s) * (juce::MathConstants<float>::twoPi / 3.0f);
            const float sinA = std::sin (sa);
            const float cosA = -std::cos (sa);
            const juce::Colour spokeCol = (scratchActiveVisual || isDraggingReel)
                ? vbloom::kSunlitGold
                : vbloom::kBevelLight;

            for (int step = hubR + 1; step <= outerR - 2; ++step)
                setScenePx (cx + juce::roundToInt (sinA * static_cast<float> (step)),
                            cy + juce::roundToInt (cosA * static_cast<float> (step)),
                            spokeCol);
        }
    };

    drawGiantPixelReel (leftReelX,  reelY, 0.0f);
    drawGiantPixelReel (rightReelX, reelY, 0.55f);

    // Exposed tape ribbon & live waveform across the lower window (just above ground line!)
    const int headRow = 37;
    const int leftGuideCol = 29;
    const int rightGuideCol = 107;
    const int headCenterCol = 68;

    // Guide rollers + center playback head
    for (int dy = -1; dy <= 1; ++dy)
        for (int dx = -1; dx <= 1; ++dx)
        {
            setScenePx (leftGuideCol + dx,  headRow + dy, (dx == 0 && dy == 0) ? vbloom::kSunlitGold : kTapeLit);
            setScenePx (rightGuideCol + dx, headRow + dy, (dx == 0 && dy == 0) ? vbloom::kSunlitGold : kTapeLit);
        }
    fillSceneRect (headCenterCol - 3, headRow + 1, 7, 2, kTapeLit);

    const float driftVal = static_cast<float> (driftSlider.getValue());
    const int sagDropRows = juce::roundToInt (smoothedSagVisual * 3.0f);
    const int driftRowOff = juce::roundToInt (smoothedDriftY * driftVal * 2.0f);
    const int ribbonBaseRow = headRow - 2 + sagDropRows + driftRowOff;
    const int waveSpanCols = rightGuideCol - leftGuideCol;

    for (int c = leftGuideCol; c <= rightGuideCol; c += 2)
        setScenePx (c, ribbonBaseRow, vbloom::kCrystalBlue.withAlpha (0.35f));

    int prevRow = ribbonBaseRow;
    for (int i = 0; i <= waveSpanCols; ++i)
    {
        const uint32_t sampleIdx = static_cast<uint32_t> ((i * static_cast<int> (kScopePoints - 1)) / std::max (1, waveSpanCols));
        const float sample = std::clamp (scopeSamples[sampleIdx], -1.0f, 1.0f);
        const int r = std::clamp (ribbonBaseRow - juce::roundToInt (sample * 6.0f), 28, 41);
        const int c = leftGuideCol + i;

        const int rMin = std::min (prevRow, r);
        const int rMax = std::max (prevRow, r);
        for (int rr = rMin; rr <= rMax; ++rr)
            setScenePx (c, rr, vbloom::kCrystalBlue);
        prevRow = r;
    }

    const bool freezeOn = cloudFreezeButton.getToggleState();
    if (freezeOn)
    {
        for (int c = leftGuideCol + 3; c <= rightGuideCol - 3; c += 2)
        {
            const float shimmer = 0.50f + 0.45f * std::sin (freezeShimmerPhase + static_cast<float> (c) * 0.25f);
            setScenePx (c, headRow, vbloom::kSpringGreen.withAlpha (shimmer));
        }
    }
    else
    {
        const float cloudMix = static_cast<float> (cloudSlider.getValue());
        if (cloudMix > 0.02f)
        {
            for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
            {
                const float amp = grainAmp[i] * cloudMix;
                if (amp <= 0.05f)
                    continue;
                const int gc = leftGuideCol + 3 + juce::roundToInt (grainPos[i] * static_cast<float> (waveSpanCols - 6));
                setScenePx (gc, headRow, vbloom::kSpringGreen.withAlpha (std::clamp (amp * 1.1f, 0.25f, 1.0f)));
            }
        }
    }

    if (scratchFlashAlpha > 0.05f || isDraggingReel)
    {
        const juce::Colour spark = vbloom::kSunlitGold.withAlpha (isDraggingReel ? 0.98f : scratchFlashAlpha);
        setScenePx (headCenterCol,     headRow - 1, spark);
        setScenePx (headCenterCol - 2, headRow - 2, spark);
        setScenePx (headCenterCol + 2, headRow - 2, spark);
        setScenePx (headCenterCol,     headRow - 3, spark);
    }

    // --- 1f. Deep Ancient Monolith Cracks + Reactive Wear/Sag Fractures on the Giant Tape ---
    auto drawJaggedCrack = [&] (int sx, int sy, int len, int dirX, juce::Colour mainCol, juce::Colour edgeCol)
    {
        int x = sx;
        int y = sy;
        for (int i = 0; i < len; ++i)
        {
            setScenePx (x, y, mainCol);
            setScenePx (x + 1, y, edgeCol);
            y += 1;
            if ((i % 2) == 0)
                x += dirX;
            if ((i % 5) == 3)
                setScenePx (x - dirX, y, mainCol);
        }
    };

    // Permanent ancient weathered cracks carved into the giant tape casing
    drawJaggedCrack (26,  8, 10,  1, kTapeOutline, kTapeLit);
    drawJaggedCrack (66,  7,  9, -1, kTapeOutline, kTapeLit);
    drawJaggedCrack (108, 9, 11, -1, kTapeOutline, kTapeLit);
    drawJaggedCrack (22, 26,  8,  1, kTapeOutline, kTapeLit);
    drawJaggedCrack (112, 25, 9, -1, kTapeOutline, kTapeLit);

    // Moss creeping along the ancient tape's top edge and cracks
    fillSceneRect (23, 7, 5, 2, kTapeMoss);
    setScenePx (25, 9, kTapeMoss);
    fillSceneRect (103, 7, 6, 2, kTapeMoss);
    setScenePx (106, 9, kTapeMoss);
    setScenePx (65, 11, kTapeMoss);

    // Extra reactive voltage-bloom stress cracks when MURK Wear > 0
    const float wearAmt = static_cast<float> (murkWearSlider.getValue());
    if (wearAmt > 0.01f)
    {
        const float crackStress = std::clamp (wearAmt * (0.65f + smoothedSagVisual * 0.75f), 0.0f, 1.0f);
        const int numExtra = std::clamp (static_cast<int> (std::ceil (crackStress * 4.0f)), 1, 4);
        static constexpr int kExtraX[4] = { 48, 84, 34, 96 };
        static constexpr int kExtraY[4] = { 13, 14, 29, 28 };
        for (int k = 0; k < numExtra; ++k)
        {
            const bool flicker = (smoothedSagVisual > 0.20f && ((k + static_cast<int> (freezeShimmerPhase * 4.0f)) & 1) == 0);
            drawJaggedCrack (kExtraX[k], kExtraY[k], 5 + (k % 3), (k % 2 == 0) ? 1 : -1,
                             flicker ? vbloom::kSunlitGold : kTapeOutline,
                             flicker ? vbloom::kBevelLight : kTapeShd);
        }
    }

    // --- 1g. Rolling Pixel Meadow Earth Burying the Bottom Half of the Giant Tape ---
    const juce::Colour kGrassHi   (0xffa6c975);
    const juce::Colour kGrassMid  (0xff729c57);
    const juce::Colour kGrassDark (0xff496b3e);
    const juce::Colour kSoilMid   (0xff5e4b3a);
    const juce::Colour kSoilDark  (0xff3c3026);
    const juce::Colour kCastShd   (0xff2e4529);

    auto getGroundRow = [] (int col) noexcept -> int
    {
        // Undulating hill: slightly higher on the sides, gently cradling the buried giant tape
        const float x = static_cast<float> (col);
        const float wave = std::sin (x * 0.048f) * 2.2f + std::cos (x * 0.11f) * 1.1f;
        const float edgeLift = (col < 26 || col > 110) ? -2.0f : 0.0f;
        return std::clamp (39 + juce::roundToInt (wave + edgeLift), 36, 43);
    };

    for (int c = 0; c < dividerCol; ++c)
    {
        const int gRow = getGroundRow (c);

        // Top sunlit grass crest
        setScenePx (c, gRow, kGrassHi);
        setScenePx (c, gRow + 1, ((c & 1) == 0) ? kGrassHi : kGrassMid);

        // Cast ground shadow & upturned earth right where the giant tape sinks into the soil
        if (c >= tapeLeft - 2 && c <= tapeRight + 2)
        {
            setScenePx (c, gRow + 1, kCastShd);
            setScenePx (c, gRow + 2, ((c & 1) == 0) ? kSoilMid : kGrassDark);
            setScenePx (c, gRow + 3, ((c % 3) == 0) ? kSoilDark : kGrassDark);
        }

        // Lush meadow body down to bottom of viewport
        if (gRow + 2 < rows)
            fillSceneRect (c, gRow + 2, 1, rows - (gRow + 2), kGrassMid);
        if (gRow + 5 < rows)
            fillSceneRect (c, gRow + 5, 1, rows - (gRow + 5), kGrassDark);
        if (gRow + 10 < rows)
            fillSceneRect (c, gRow + 10, 1, rows - (gRow + 10), kSoilDark);

        // Dithered soil/grass transition & tiny pixel stones
        if (((c * 5) % 7) == 0 && gRow + 4 < rows)
            setScenePx (c, gRow + 4, kGrassDark);
        if (((c * 3) % 11) == 0 && gRow + 7 < rows)
            setScenePx (c, gRow + 7, kSoilMid);

        // Little swaying grass tufts along the ridge
        if ((c % 4) == 0)
        {
            const int tuftLean = juce::roundToInt (flowerSwayState * 1.2f);
            setScenePx (c + tuftLean, gRow - 1, kGrassHi);
            if ((c % 8) == 0)
                setScenePx (c + tuftLean, gRow - 2, kGrassMid);
        }
    }

    // --- 1h. Big Swaying Pixel Wildflowers Overlapping the Buried Tape & Sky ---
    // Drawn in the foreground so the giant buried tape sits inside a living GBA meadow scenery!
    const int sagDroopPx = juce::roundToInt (smoothedSagVisual * 3.5f);

    struct SceneryFlower
    {
        int baseCol;
        int height;
        int style;     // 0 = large sunlit daisy, 1 = tall parchment wildflower, 2 = medium bud
        float phase;
        float swayMul;
    };

    static constexpr SceneryFlower kFlowers[7] = {
        {  11, 22, 1, 0.00f, 1.05f }, // left foreground rising into the sky & overlapping tape edge
        {  26, 17, 2, 0.90f, 0.75f }, // overlapping lower-left buried corner
        {  44, 27, 0, 1.55f, 1.25f }, // tall hero daisy overlapping left reel & tape ribbon
        {  66, 19, 1, 2.30f, 0.95f }, // center bloom overlapping tape head & waveform
        {  89, 26, 0, 3.10f, 1.20f }, // tall hero daisy overlapping right reel & tape ribbon
        { 109, 16, 2, 4.00f, 0.80f }, // overlapping lower-right buried corner
        { 124, 21, 1, 4.85f, 1.00f }  // right foreground framing the buried monolith
    };

    for (const auto& fl : kFlowers)
    {
        const int baseRow = std::min (rows - 1, getGroundRow (fl.baseCol) + 5);
        const int h = std::max (8, fl.height - sagDroopPx);
        const float swayPx = (flowerSwayState * 4.0f * fl.swayMul)
                           + std::sin (fl.phase) * flowerSwayState * 1.1f;

        int tipCol = fl.baseCol;
        int tipRow = baseRow - h;

        for (int s = 0; s < h; ++s)
        {
            const float frac = static_cast<float> (s) / static_cast<float> (std::max (1, h - 1));
            const int sc = fl.baseCol + juce::roundToInt (swayPx * frac * frac);
            const int sr = baseRow - s;

            // Subtle dark outline pixel beside stem so it pops cleanly over sky & tape
            if (s > 4)
                setScenePx (sc + 1, sr, kTapeOutline.withAlpha (0.65f));

            setScenePx (sc, sr, (s < 5) ? kGrassDark : kGrassHi);
            if (fl.height >= 24 && s < 6)
                setScenePx (sc - 1, sr, kGrassMid);

            // Pixel leaves branching off the stem
            if (s == h / 3)
            {
                const int dir = (fl.baseCol % 2 == 0) ? -1 : 1;
                setScenePx (sc + dir * 1, sr,     kGrassHi);
                setScenePx (sc + dir * 2, sr - 1, kGrassHi);
                setScenePx (sc + dir * 3, sr - 1, kGrassMid);
                setScenePx (sc + dir * 2, sr,     kGrassDark);
            }
            if (fl.height >= 20 && s == (h * 2) / 3)
            {
                const int dir = (fl.baseCol % 2 == 0) ? 1 : -1;
                setScenePx (sc + dir * 1, sr,     kGrassHi);
                setScenePx (sc + dir * 2, sr - 1, kGrassHi);
                setScenePx (sc + dir * 3, sr - 2, kGrassMid);
                setScenePx (sc + dir * 1, sr - 1, kGrassMid);
            }

            if (s == h - 1)
            {
                tipCol = sc;
                tipRow = sr;
            }
        }

        // Big multi-pixel blossom head with crisp GBA dark outline
        if (fl.style == 0)
        {
            for (int dy = -4; dy <= 4; ++dy)
                for (int dx = -4; dx <= 4; ++dx)
                    if (dx * dx + dy * dy <= 16)
                        setScenePx (tipCol + dx, tipRow + dy, kTapeOutline.withAlpha (0.75f));

            const juce::Colour outerPetal = vbloom::kSunlitGold;
            const juce::Colour innerPetal = vbloom::kBevelLight;

            for (int d = 1; d <= 3; ++d)
            {
                const juce::Colour pc = (d == 1) ? innerPetal : outerPetal;
                setScenePx (tipCol,     tipRow - d, pc);
                setScenePx (tipCol,     tipRow + d, pc);
                setScenePx (tipCol - d, tipRow,     pc);
                setScenePx (tipCol + d, tipRow,     pc);
            }
            setScenePx (tipCol - 1, tipRow - 2, outerPetal);
            setScenePx (tipCol + 1, tipRow - 2, outerPetal);
            setScenePx (tipCol - 1, tipRow + 2, outerPetal);
            setScenePx (tipCol + 1, tipRow + 2, outerPetal);
            setScenePx (tipCol - 2, tipRow - 1, outerPetal);
            setScenePx (tipCol - 2, tipRow + 1, outerPetal);
            setScenePx (tipCol + 2, tipRow - 1, outerPetal);
            setScenePx (tipCol + 2, tipRow + 1, outerPetal);
            setScenePx (tipCol - 2, tipRow - 2, innerPetal);
            setScenePx (tipCol + 2, tipRow - 2, innerPetal);
            setScenePx (tipCol - 2, tipRow + 2, innerPetal);
            setScenePx (tipCol + 2, tipRow + 2, innerPetal);
            setScenePx (tipCol - 3, tipRow - 3, outerPetal);
            setScenePx (tipCol + 3, tipRow - 3, outerPetal);
            setScenePx (tipCol - 3, tipRow + 3, outerPetal);
            setScenePx (tipCol + 3, tipRow + 3, outerPetal);

            setScenePx (tipCol,     tipRow,     kSoilDark);
            setScenePx (tipCol - 1, tipRow - 1, vbloom::kSunlitGold);
            setScenePx (tipCol + 1, tipRow + 1, vbloom::kSunlitGold);
        }
        else if (fl.style == 1)
        {
            for (int dy = -3; dy <= 3; ++dy)
                for (int dx = -3; dx <= 3; ++dx)
                    if (dx * dx + dy * dy <= 10)
                        setScenePx (tipCol + dx, tipRow + dy, kTapeOutline.withAlpha (0.75f));

            setScenePx (tipCol - 1, tipRow + 2, kGrassMid);
            setScenePx (tipCol,     tipRow + 2, kGrassHi);
            setScenePx (tipCol + 1, tipRow + 2, kGrassMid);

            for (int dx = -2; dx <= 2; ++dx)
                setScenePx (tipCol + dx, tipRow + 1, vbloom::kBevelLight);
            for (int dx = -2; dx <= 2; ++dx)
                setScenePx (tipCol + dx, tipRow, (std::abs (dx) <= 1) ? vbloom::kSunlitGold : vbloom::kBevelLight);
            setScenePx (tipCol - 2, tipRow - 1, vbloom::kBevelLight);
            setScenePx (tipCol,     tipRow - 1, vbloom::kSunlitGold);
            setScenePx (tipCol + 2, tipRow - 1, vbloom::kBevelLight);
            setScenePx (tipCol - 2, tipRow - 2, vbloom::kBevelLight);
            setScenePx (tipCol,     tipRow - 2, vbloom::kBevelLight);
            setScenePx (tipCol + 2, tipRow - 2, vbloom::kBevelLight);
        }
        else
        {
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                    if (dx * dx + dy * dy <= 5)
                        setScenePx (tipCol + dx, tipRow + dy, kTapeOutline.withAlpha (0.72f));

            setScenePx (tipCol - 1, tipRow + 1, kGrassMid);
            setScenePx (tipCol,     tipRow + 1, kGrassHi);
            setScenePx (tipCol + 1, tipRow + 1, kGrassMid);
            setScenePx (tipCol - 1, tipRow,     vbloom::kSunlitGold);
            setScenePx (tipCol,     tipRow,     vbloom::kBevelLight);
            setScenePx (tipCol + 1, tipRow,     vbloom::kSunlitGold);
            setScenePx (tipCol - 1, tipRow - 1, vbloom::kSunlitGold);
            setScenePx (tipCol,     tipRow - 2, vbloom::kBevelLight);
            setScenePx (tipCol + 1, tipRow - 1, vbloom::kSunlitGold);
        }
    }

    // Crisp GBA divider frame between the daytime diorama and the dark JRPG telemetry HUD
    g.setColour (vbloom::kBorderDark);
    g.fillRect (gx0 + dividerCol * kPitch, area.getY() + 2, kPitch, area.getHeight() - 4);
    g.setColour (vbloom::kBevelLight.withAlpha (0.45f));
    g.fillRect (gx0 + (dividerCol - 1) * kPitch + 2, area.getY() + 2, 1, area.getHeight() - 4);

    // --- 2. Right Telemetry Column ---
    const int telX   = gx0 + (dividerCol + 4) * kPitch;
    const int telW   = area.getRight() - telX - 8;
    const int telTop = area.getY() + 8;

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

    auto lcdFont = sunlitLnf.makeMonoFont (9.2f, true);
    lcdFont.setExtraKerningFactor (0.04f);
    g.setFont (lcdFont);

    SunlitParchmentLookAndFeel::drawPixelCursor (g, telX, telTop + 2, vbloom::kSunlitGold);
    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setColour (vbloom::kSunlitGold);
    g.drawText (pNum + " // " + pName, telX + 10, telTop, telW - 10, 14, juce::Justification::centredLeft);

    const float sagDb = -smoothedSagVisual * 12.0f;
    g.setColour (vbloom::kSpringGreen);
    g.drawText ("SAG", telX, telTop + 20, 42, 12, juce::Justification::centredLeft);
    g.setColour (vbloom::kScreenText);
    g.drawText (juce::String (sagDb, 1) + " dB", telX + 42, telTop + 20, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 13, 46, smoothedSagVisual, vbloom::kSpringGreen, true, false);

    const float mixNorm = static_cast<float> (mixSlider.getValue());
    g.setColour (vbloom::kCrystalBlue);
    g.drawText ("MIX", telX, telTop + 51, 42, 12, juce::Justification::centredLeft);
    g.setColour (vbloom::kScreenText);
    g.drawText (juce::String (juce::roundToInt (mixNorm * 100.0f)) + "%", telX + 42, telTop + 51, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 24, 46, mixNorm, vbloom::kCrystalBlue, false, false);

    const float outDb = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    const bool limLit = (limiterFlashAlpha > 0.15f);
    g.setColour (limLit ? vbloom::kSunlitGold : vbloom::kScreenText);
    g.drawText (limLit ? "LIM!" : "OUT", telX, telTop + 82, 42, 12, juce::Justification::centredLeft);
    g.drawText ((outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB")), telX + 42, telTop + 82, telW - 42, 12, juce::Justification::centredRight);
    drawPixelMeter (dividerCol + 4, 34, 46, outNorm, vbloom::kSpringGreen, true, limLit);

    g.setFont (sunlitLnf.makeMonoFont (8.2f, true));
    g.setColour (vbloom::kScreenMuted);
    const juce::String motorStr = reelBrakeButton.getToggleState()
        ? "BRAKE"
        : ((scratchActiveVisual || isDraggingReel) ? "SCRUB" : (juce::String (currentGlideRatio, 2) + "X"));
    g.drawText ("MTR:" + motorStr
                + "  LAT:" + (latencyModeBtn.getToggleState() ? "120MS" : "0MS")
                + "  MIDI:" + (cloudMidiLockButton.getToggleState() ? "LOCK" : "OFF"),
                telX, telTop + 122, telW, 12, juce::Justification::centredLeft);

    g.restoreState();
}

void VoltageBloomContent::drawDrawerBay (juce::Graphics& g) const
{
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, drawerArea, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    if (activeDrawer == ActiveDrawer::None)
    {
        auto font = sunlitLnf.makeMonoFont (9.5f, true);
        font.setExtraKerningFactor (0.08f);
        g.setFont (font);
        g.setColour (vbloom::kInkMuted);
        g.drawText ("CALIBRATION BAY STANDBY // CLICK ANY [+] MODULE BUTTON TO EXPAND",
                    drawerArea, juce::Justification::centred);
        return;
    }

    juce::String title;
    switch (activeDrawer)
    {
        case ActiveDrawer::Sag:      title = "BAY 01 // SAG, POWER RAIL & LR4 CROSS-BAND STARVE"; break;
        case ActiveDrawer::Cloud:    title = "BAY 02 // SYMPATHETIC CLOUD, MIDI LOCK & VINTAGE 10";break;
        case ActiveDrawer::Drift:    title = "BAY 03 // DRIFT WOW, FLUTTER & DIM BBD";            break;
        case ActiveDrawer::Murk:     title = "BAY 04 // MURK TAPE BIAS, WEAR & RESONANT LPF";     break;
        case ActiveDrawer::Feedback: title = "BAY 05 // FEEDBACK HAZE & MAGNETIC PRINT-THROUGH";  break;
        case ActiveDrawer::HalfTime: title = "BAY 06 // VARISPEED, REEL BRAKE & VINYL SCRATCH";   break;
        case ActiveDrawer::None:     break;
    }

    SunlitParchmentLookAndFeel::drawPixelCursor (g, drawerArea.getX() + 10, drawerArea.getY() + 6, vbloom::kInkPrimary);

    auto font = sunlitLnf.makeMonoFont (8.8f, true);
    font.setExtraKerningFactor (0.06f);
    g.setFont (font);
    g.setColour (vbloom::kInkPrimary);
    g.drawText (title, drawerArea.getX() + 20, drawerArea.getY() + 4, 520, 14, juce::Justification::centredLeft);

    if (activeDrawer != ActiveDrawer::Drift)
    {
        const int midY = snap2 (drawerArea.getY() + 86);
        g.setColour (vbloom::kBorderMid.withAlpha (0.45f));
        g.fillRect (drawerArea.getX() + 12, midY, drawerArea.getWidth() - 24, kPx);
    }

    // Subtle helper note inside Feedback bay for Print-Through lookahead status
    if (activeDrawer == ActiveDrawer::Feedback)
    {
        g.setFont (sunlitLnf.makeMonoFont (8.2f, true));
        g.setColour (vbloom::kInkMuted);
        const juce::String modeTxt = latencyModeBtn.getToggleState()
            ? "PRINT-THROUGH ACTIVE (MIX 120MS LOOKAHEAD)"
            : "SWITCH HEADER [TRK] -> [MIX] FOR 120MS PRE-ECHO";
        g.drawText (modeTxt, drawerArea.getX() + 18, drawerArea.getBottom() - 20, 340, 12, juce::Justification::centredLeft);
    }
}

void VoltageBloomContent::drawInspectorPanel (juce::Graphics& g) const
{
    if (! inspectorOpen)
        return;

    SunlitParchmentLookAndFeel::drawSteppedWindow (g, inspectorArea,
                                                   vbloom::kScreenWell, vbloom::kScreenFrame,
                                                   vbloom::kScreenText, vbloom::kSunlitGold);

    const int x = inspectorArea.getX() + 12;
    const int w = inspectorArea.getWidth() - 24;
    int y = inspectorArea.getY() + 12;

    auto headFont = sunlitLnf.makeMonoFont (10.0f, true);
    auto bodyFont = sunlitLnf.makeMonoFont (8.8f, false);
    auto subFont  = sunlitLnf.makeMonoFont (8.2f, true);

    auto it = (selectedInspectedComp != nullptr) ? inspectorMap.find (selectedInspectedComp) : inspectorMap.end();

    if (it != inspectorMap.end())
    {
        const auto& info = it->second;

        SunlitParchmentLookAndFeel::drawPixelCursor (g, x, y + 2, vbloom::kSunlitGold);
        g.setFont (headFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText (info.title, x + 10, y, w - 10, 14, juce::Justification::centredLeft);
        y += 16;

        g.setFont (subFont);
        g.setColour (vbloom::kScreenMuted);
        g.drawText (info.categoryTag, x + 10, y, 90, 13, juce::Justification::centredLeft);

        const juce::String liveVal = getLiveValueString (selectedInspectedComp);
        if (liveVal.isNotEmpty())
        {
            g.setColour (vbloom::kSpringGreen);
            g.drawText (liveVal, x + 96, y, w - 96, 13, juce::Justification::centredRight);
        }
        y += 20;

        g.setColour (vbloom::kScreenFrame);
        g.fillRect (x, y, w, kPx);
        y += 10;

        g.setFont (subFont);
        g.setColour (vbloom::kCrystalBlue);
        g.drawText ("DSP FUNCTION", x, y, w, 12, juce::Justification::centredLeft);
        y += 15;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText);
        g.drawFittedText (info.description, x, y, w, 72, juce::Justification::topLeft, 6, 1.0f);
        y += 78;

        g.setFont (subFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText ("STUDIO / ABLETON TIP", x, y, w, 12, juce::Justification::centredLeft);
        y += 15;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText.withAlpha (0.90f));
        g.drawFittedText (info.tip, x, y, w, 72, juce::Justification::topLeft, 6, 1.0f);
        y += 82;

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
            if (! active)
            {
                g.setColour (vbloom::kScreenWell);
                g.fillRect (bx + 2, by + 2, 40, 12);
            }

            g.setFont (sunlitLnf.makeMonoFont (8.0f, true));
            g.setColour (active ? vbloom::kScreenWell : vbloom::kScreenMuted);
            g.drawText (kStages[s], bx, by, 44, 16, juce::Justification::centred);
        }
    }
    else
    {
        SunlitParchmentLookAndFeel::drawPixelCursor (g, x, y + 2, vbloom::kSunlitGold);
        g.setFont (headFont);
        g.setColour (vbloom::kSunlitGold);
        g.drawText ("VB-01 // VOLTAGE BLOOM", x + 10, y, w - 10, 14, juce::Justification::centredLeft);
        y += 18;

        g.setFont (bodyFont);
        g.setColour (vbloom::kScreenText);
        g.drawFittedText ("Click any label, dial, or [+] bay to inspect. Drag LCD reels to scratch; click tape ribbon to FREEZE.",
                          x, y, w, 52, juce::Justification::topLeft, 4, 1.0f);
        y += 58;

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
            g.drawFittedText (body, x, y, w, 46, juce::Justification::topLeft, 3, 1.0f);
            y += 52;
        };

        drawRecipe ("1. COUPLED RAIL SAG",
                    "SAG 70%, SPLIT 180Hz, STARVE 80%: kicks sag upper chords & bloom Murk.");
        drawRecipe ("2. SYMPATHETIC CHORD",
                    "CLOUD -> RESONATE + MIDI LOCK: hold MIDI chords while drums play.");
        drawRecipe ("3. PRINT-THROUGH GHOST",
                    "Header [MIX 120ms], FBK [+] -> PRE-BLEED 65%, PRE-TIME 85ms.");
    }

    g.setFont (sunlitLnf.makeMonoFont (7.8f, true));
    g.setColour (vbloom::kScreenMuted);
    g.drawText ("SHIFT+DRAG: FINE  |  CMD+Z: UNDO", x, inspectorArea.getBottom() - 20, w, 12, juce::Justification::centred);
}

void VoltageBloomContent::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);

    // 1. Sunlit Cream Faceplate (#E8E1C8) + cached paper/anodized grain (~2.5%)
    g.fillAll (vbloom::kSunlitCream);
    if (paperGrainImage.isValid())
    {
        g.setTiledImageFill (paperGrainImage, 0, 0, 0.025f);
        g.fillAll();
    }

    g.setColour (vbloom::kInkPrimary);
    g.drawRect (getLocalBounds(), kPx);
    g.setColour (vbloom::kBevelLight);
    g.drawLine (2.0f, 3.0f, static_cast<float> (getWidth() - 2), 3.0f, 2.0f);

    // 2. Top Header Strip
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, { 10, 6, kBaseWidth - 20, 34 },
                                                   vbloom::kParchment, vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    g.setColour (vbloom::kInkPrimary);
    g.fillRect (18, 13, 8, 20);
    g.setColour (vbloom::kSunlitGold);
    g.fillRect (20, 15, 4, 16);

    auto titleFont = sunlitLnf.makeMonoFont (10.8f, true);
    titleFont.setExtraKerningFactor (0.05f);
    g.setFont (titleFont);
    g.setColour (vbloom::kInkPrimary);
    g.drawText ("VOLTAGE BLOOM", 30, 9, 126, 15, juce::Justification::centredLeft);

    auto subFont = sunlitLnf.makeMonoFont (7.0f, true);
    subFont.setExtraKerningFactor (0.04f);
    g.setFont (subFont);
    g.setColour (vbloom::kInkMuted);
    g.drawText ("VB-01 (DHAKA-SPEC)", 30, 24, 126, 12, juce::Justification::centredLeft);

    // 3. Recessed Interactive Bitmap Tape Machine LCD
    drawTapeMachineLcd (g, lcdArea);

    // 4. Main Command Deck Window
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, deckArea, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    const int rowDividerY = snap2 (deckArea.getY() + 124);
    g.setColour (vbloom::kBorderMid.withAlpha (0.55f));
    g.fillRect (deckArea.getX() + 12, rowDividerY, deckArea.getWidth() - 24, kPx);

    const int colW = (deckArea.getWidth() - 24) / 4;
    for (int c = 1; c < 4; ++c)
    {
        const int vx = snap2 (deckArea.getX() + 12 + c * colW);
        g.setColour (vbloom::kBorderMid.withAlpha (0.35f));
        g.fillRect (vx, deckArea.getY() + 10, kPx, rowDividerY - deckArea.getY() - 16);
    }

    // Glanceable 4x4 pixel status LEDs right beside each [ + ] drawer button
    auto drawModuleLed = [&] (const juce::TextButton& btn, ActiveDrawer d)
    {
        const int lx = snap2 (btn.getRight() + 6);
        const int ly = snap2 (btn.getBounds().getCentreY() - 3);
        g.setColour (vbloom::kInkPrimary);
        g.fillRect (lx - 1, ly - 1, 6, 6);
        g.setColour (getModuleLedColour (d));
        g.fillRect (lx, ly, 4, 4);
    };

    drawModuleLed (sagDrawerBtn,      ActiveDrawer::Sag);
    drawModuleLed (cloudDrawerBtn,    ActiveDrawer::Cloud);
    drawModuleLed (driftDrawerBtn,    ActiveDrawer::Drift);
    drawModuleLed (murkDrawerBtn,     ActiveDrawer::Murk);
    drawModuleLed (feedbackDrawerBtn, ActiveDrawer::Feedback);
    drawModuleLed (halfTimeDrawerBtn, ActiveDrawer::HalfTime);

    // 5. Fixed-Height Accordion Calibration Bay
    drawDrawerBay (g);

    // 6. Expandable Right-Side Dynamic Inspector Panel
    drawInspectorPanel (g);
}

//==============================================================================
// SagCloudAudioProcessorEditor (Stepped Integer Zoom Wrapper)
//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      content (p, [this] { applyZoomAndSize(); })
{
    setResizable (false, false);
    addAndMakeVisible (content);
    applyZoomAndSize();
}

void SagCloudAudioProcessorEditor::applyZoomAndSize()
{
    const float z = content.getZoomFactor();
    const int lw = content.getLogicalWidth();
    const int lh = content.getLogicalHeight();

    content.setBounds (0, 0, lw, lh);
    content.setTransform (juce::AffineTransform::scale (z));
    setSize (juce::roundToInt (static_cast<float> (lw) * z),
             juce::roundToInt (static_cast<float> (lh) * z));
}

void SagCloudAudioProcessorEditor::resized()
{
    content.setBounds (0, 0, content.getLogicalWidth(), content.getLogicalHeight());
}
