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

juce::Font SunlitParchmentLookAndFeel::makeBanglaFont (float size, bool bold) const
{
    auto options = juce::FontOptions (banglaTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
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

        // Unified bold English + bold Bangla + matched bold "(" and ")" brackets
        if (openParen > 0 && closeParen > openParen && ! label.isEditable())
        {
            const auto engWord    = text.substring (0, openParen).trimEnd();
            const auto banglaWord = text.substring (openParen + 1, closeParen).trim();
            const auto baseFont   = label.getFont();
            const float pt        = baseFont.getHeight();
            auto engFont          = makeMonoFont (pt, true);
            auto bnFont           = makeBanglaFont (pt + 1.0f, true);

            const juce::String openStr  = " (";
            const juce::String closeStr = ")";

            const float wEng   = juce::GlyphArrangement::getStringWidth (engFont, engWord);
            const float wOpen  = juce::GlyphArrangement::getStringWidth (engFont, openStr);
            const float wBn    = juce::GlyphArrangement::getStringWidth (bnFont,  banglaWord);
            const float wClose = juce::GlyphArrangement::getStringWidth (engFont, closeStr);
            const float totalW = wEng + wOpen + wBn + 2.0f + wClose;
            const float startX = std::max (0.0f, (static_cast<float> (label.getWidth()) - totalW) * 0.5f);
            const int   h      = label.getHeight();

            const juce::Colour unifiedCol = vbloom::kInkPrimary;

            g.setFont (engFont);
            g.setColour (unifiedCol);
            g.drawText (engWord, juce::roundToInt (startX), 0, juce::roundToInt (std::ceil (wEng)) + 4, h,
                        juce::Justification::centredLeft, false);
            g.drawText (openStr, juce::roundToInt (startX + wEng), 0, juce::roundToInt (std::ceil (wOpen)) + 4, h,
                        juce::Justification::centredLeft, false);

            g.setFont (bnFont);
            g.setColour (unifiedCol);
            g.drawText (banglaWord, juce::roundToInt (startX + wEng + wOpen + 1.0f), 0,
                        juce::roundToInt (std::ceil (wBn)) + 10, h,
                        juce::Justification::centredLeft, false);

            g.setFont (engFont);
            g.setColour (unifiedCol);
            g.drawText (closeStr, juce::roundToInt (startX + wEng + wOpen + 2.0f + wBn), 0,
                        juce::roundToInt (std::ceil (wClose)) + 6, h,
                        juce::Justification::centredLeft, false);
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
                           on ? vbloom::kSunlitGold : vbloom::kBorderDark,
                           vbloom::kBevelLight,
                           vbloom::kBorderDark);
        drawPixelPadlock (g, b.getCentreX(), b.getCentreY(), on, on ? vbloom::kScreenWell : vbloom::kInkPrimary);
        return;
    }

    const bool showCursor = (b.getWidth() >= 52);
    if (on)
    {
        drawSteppedWindow (g, b, vbloom::kSunlitGold, vbloom::kSunlitGold, vbloom::kBevelLight, vbloom::kScreenWell);
        if (showCursor)
            drawPixelCursor (g, b.getX() + 6, b.getCentreY() - 5, vbloom::kScreenWell);
        g.setColour (vbloom::kScreenWell);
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
    const juce::Colour fgCol = toggled
        ? vbloom::kScreenWell
        : (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted);

    if (showCursor)
        drawPixelCursor (g, b.getX() + 5, b.getCentreY() - 5, fgCol);

    auto font = makeMonoFont (8.8f, true);
    font.setExtraKerningFactor (0.04f);
    g.setFont (font);
    g.setColour (fgCol);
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
        drawPixelCursor (g, area.getX() + 6, area.getCentreY() - 5, vbloom::kScreenWell);
    }

    g.setFont (makeMonoFont (9.8f, isTicked || isHighlighted));
    g.setColour ((isHighlighted && isActive) ? vbloom::kScreenWell : vbloom::kInkPrimary);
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

    // Bottom calibration bay starts collapsed; clicking any [ + ] button expands the window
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
    if (sizeChangedCallback)
        sizeChangedCallback();
    repaint();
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

        const float cloudSpeed = 0.09f * (0.4f + 0.6f * std::clamp (currentGlideRatio, 0.2f, 1.0f));
        skyCloudOffset += cloudSpeed;
        if (skyCloudOffset >= 280.0f)
            skyCloudOffset -= 280.0f;
    }

    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainPos[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);
    }

    // Repaint panoramic diorama + telemetry bar + primary knob rings + status LEDs
    repaint (lcdArea);
    repaint (telemetryArea);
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

    // Top Full-Width Panoramic FF6 GBA Diorama LCD (752 x 154 px)
    lcdArea = juce::Rectangle<int> (pad, headerH + 6, kBaseWidth - pad * 2, 154);
    rebuildLcdGridCache();

    // Dedicated Horizontal Telemetry & Meter Strip (752 x 32 px) directly below the panorama
    telemetryArea = juce::Rectangle<int> (pad, lcdArea.getBottom() + 6, kBaseWidth - pad * 2, 32);

    // Direct manipulation hitboxes inside panoramic LCD (centered 45-deg buried tape cassette)
    leftReelHit   = juce::Rectangle<int> (lcdArea.getX() + 318, lcdArea.getY() + 50, 56, 56);
    rightReelHit  = juce::Rectangle<int> (lcdArea.getX() + 374, lcdArea.getY() + 74, 56, 56);
    tapeRibbonHit = juce::Rectangle<int> (lcdArea.getX() + 340, lcdArea.getY() + 92, 68, 36);

    // Clickable meter hitboxes inside dedicated telemetry bar
    sagBarHit     = juce::Rectangle<int> (telemetryArea.getX() + 186, telemetryArea.getY() + 2, 166, 28);
    mixBarHit     = juce::Rectangle<int> (telemetryArea.getX() + 358, telemetryArea.getY() + 2, 150, 28);
    outBarHit     = juce::Rectangle<int> (telemetryArea.getX() + 514, telemetryArea.getY() + 2, 158, 28);

    // Main Command Deck (Row 1 + Row 2)
    deckArea = juce::Rectangle<int> (pad, telemetryArea.getBottom() + 8, kBaseWidth - pad * 2, 226);

    const int deckX = deckArea.getX() + 12;
    const int deckW = deckArea.getWidth() - 24;
    const int colW  = deckW / 4;

    const int row1Y = deckArea.getY() + 8;
    const int bigDial = 70;

    auto placePrimaryDial = [&] (int col, PixelKnob& s, juce::Label& l, juce::TextButton& b)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - bigDial / 2, row1Y, bigDial, bigDial);
        l.setBounds (cx - 88, row1Y + bigDial + 1, 176, 18);
        b.setBounds (cx - 14, row1Y + bigDial + 21, 28, 16);
    };

    placePrimaryDial (0, sagSlider,   sagLabel,   sagDrawerBtn);
    placePrimaryDial (1, cloudSlider, cloudLabel, cloudDrawerBtn);
    placePrimaryDial (2, driftSlider, driftLabel, driftDrawerBtn);
    placePrimaryDial (3, murkSlider,  murkLabel,  murkDrawerBtn);

    // Row 2: Utility Strip + Padlocks
    const int row2Y = row1Y + bigDial + 50;
    const int smallDial = 46;

    auto placeUtilityDial = [&] (int col, PixelKnob& s, juce::Label& l)
    {
        const int cx = snap2 (deckX + col * colW + colW / 2);
        s.setBounds (cx - smallDial / 2, row2Y, smallDial, smallDial);
        l.setBounds (cx - 84, row2Y + smallDial + 1, 168, 18);
    };

    placeUtilityDial (0, mixSlider,      mixLabel);
    placeUtilityDial (1, feedbackSlider, feedbackLabel);
    placeUtilityDial (2, outputSlider,   outputLabel);

    const int mixCx = snap2 (deckX + 0 * colW + colW / 2);
    mixLockBtn.setBounds (mixCx + 28, row2Y + 13, 18, 18);

    const int outCx = snap2 (deckX + 2 * colW + colW / 2);
    outLockBtn.setBounds (outCx + 28, row2Y + 13, 18, 18);

    const int fbCx = snap2 (deckX + 1 * colW + colW / 2);
    feedbackDrawerBtn.setBounds (fbCx - 14, row2Y + smallDial + 20, 28, 16);

    const int col3Cx = snap2 (deckX + 3 * colW + colW / 2);
    halfTimeButton.setBounds    (col3Cx - 80, row2Y + 10, 84, 28);
    scratchButton.setBounds     (col3Cx + 8,  row2Y + 10, 72, 28);
    halfTimeDrawerBtn.setBounds (col3Cx - 14, row2Y + smallDial + 20, 28, 16);

    // Expandable Accordion Calibration Bay (only visible when a [ + ] module button is active)
    drawerArea = juce::Rectangle<int> (pad, deckArea.getBottom() + 8, kBaseWidth - pad * 2, 164);

    // Right-Side Dynamic Inspector Panel (adapts cleanly to collapsed or expanded height)
    inspectorArea = juce::Rectangle<int> (kBaseWidth + 4, 10, kInspectorWidth - 16, getLogicalHeight() - 20);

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

    g.saveState();
    g.reduceClipRegion (area.reduced (2));

    constexpr int kPitch = 3;
    const int gx0  = area.getX() + 4;
    const int gy0  = area.getY() + 4;
    const int cols = (area.getWidth() - 8) / kPitch;  // ~248 virtual GBA pixels wide
    const int rows = (area.getHeight() - 8) / kPitch; // ~48 virtual GBA pixels tall

    auto setScenePx = [&] (int col, int row, juce::Colour colour)
    {
        if (col >= 0 && col < cols && row >= 0 && row < rows)
        {
            g.setColour (colour);
            g.fillRect (gx0 + col * kPitch, gy0 + row * kPitch, kPitch, kPitch);
        }
    };

    auto fillSceneRect = [&] (int c0, int r0, int wCols, int hRows, juce::Colour colour)
    {
        const int x0 = std::max (0, c0);
        const int y0 = std::max (0, r0);
        const int x1 = std::min (cols, c0 + wCols);
        const int y1 = std::min (rows, r0 + hRows);
        if (x1 > x0 && y1 > y0)
        {
            g.setColour (colour);
            g.fillRect (gx0 + x0 * kPitch, gy0 + y0 * kPitch,
                        (x1 - x0) * kPitch, (y1 - y0) * kPitch);
        }
    };

    // =========================================================================
    // FUTURISTIC DYSTOPIAN PANORAMA (FF6 WORLD-OF-RUIN / BLADE RUNNER GBA STYLE)
    // =========================================================================

    // --- 1a. Dystopian Copper Dust-Storm Sky with Ordered Bayer Dithering ---
    const juce::Colour kSkyTop     (0xff6b3e2e);
    const juce::Colour kSkyUpper   (0xff795644);
    const juce::Colour kSkyMid     (0xffa1785c);
    const juce::Colour kSkySmog    (0xffc38452);
    const juce::Colour kSkyHorizon (0xffe3c099);

    fillSceneRect (0,  0, cols,  9, kSkyTop);
    fillSceneRect (0,  9, cols,  8, kSkyUpper);
    fillSceneRect (0, 17, cols,  8, kSkyMid);
    fillSceneRect (0, 25, cols,  6, kSkySmog);
    fillSceneRect (0, 31, cols,  9, kSkyHorizon);

    auto drawDitherBand = [&] (int bandRow, juce::Colour upperCol, juce::Colour lowerCol)
    {
        for (int c = 0; c < cols; ++c)
        {
            if ((c & 1) == 0)
                setScenePx (c, bandRow - 1, lowerCol);
            else
                setScenePx (c, bandRow, upperCol);
        }
    };
    drawDitherBand ( 9, kSkyTop,   kSkyUpper);
    drawDitherBand (17, kSkyUpper, kSkyMid);
    drawDitherBand (25, kSkyMid,   kSkySmog);
    drawDitherBand (31, kSkySmog,  kSkyHorizon);

    // Veiled Pale Moon / Haze Sun Disc through smog (upper-left)
    const int moonCol = 28;
    const int moonRow = 9;
    for (int dy = -5; dy <= 5; ++dy)
    {
        for (int dx = -5; dx <= 5; ++dx)
        {
            const int d2 = dx * dx + dy * dy;
            if (d2 <= 6)
                setScenePx (moonCol + dx, moonRow + dy, vbloom::kScreenText.withAlpha (0.88f));
            else if (d2 <= 12)
                setScenePx (moonCol + dx, moonRow + dy, vbloom::kSunlitGold.withAlpha (0.42f));
            else if (d2 <= 22 && ((dx + dy) & 1) == 0)
                setScenePx (moonCol + dx, moonRow + dy, vbloom::kSunlitGold.withAlpha (0.20f));
        }
    }

    // --- 1b. Slow Drifting Dystopian Copper Dust / Storm Clouds ---
    const juce::Colour kCloudEdge (0xffe3c099);
    const juce::Colour kCloudBody (0xff795644);
    const juce::Colour kCloudDark (0xff6b3e2e);

    auto drawStormCloud = [&] (int baseX, int baseY, int scaleW)
    {
        int cx = ((baseX + juce::roundToInt (skyCloudOffset)) % 280) - 20;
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
                        juce::Colour col = kCloudBody;
                        if (dy >= ry - 1)
                            col = kCloudEdge; // backlit warm smog underside
                        else if (dy <= -ry / 2)
                            col = kCloudDark;
                        setScenePx (cx + ox + dx, baseY + oy + dy, col);
                    }
                }
            }
        };

        drawLobe (0,           0,  8 + scaleW, 3);
        drawLobe (-7 - scaleW, 1,  5 + scaleW / 2, 2);
        drawLobe (8 + scaleW,  1,  5 + scaleW / 2, 2);
        drawLobe (1,          -2,  5 + scaleW / 2, 2);
    };

    drawStormCloud ( 18, 10, 3);
    drawStormCloud ( 84,  6, 4);
    drawStormCloud (154,  9, 3);
    drawStormCloud (216,  5, 5);
    drawStormCloud (258, 13, 2);

    // --- 1c. Distant Futuristic Ruined Megastructure Skyline ---
    const juce::Colour kRuinFar  (0xff6b3e2e);
    const juce::Colour kRuinMid  (0xff42251b);
    const juce::Colour kRuinEdge (0xffc38452);
    const juce::Colour kBeaconRed(0xffe3c099);

    struct RuinTower { int x; int w; int top; bool farLayer; bool spire; bool broken; };
    static constexpr RuinTower kTowers[14] = {
        {   4, 14, 17, true,  true,  false },
        {  20, 18, 22, false, false, true  },
        {  42, 12, 14, true,  true,  false },
        {  56, 20, 24, false, false, true  },
        {  78, 11, 20, true,  false, false },
        {  91, 10, 27, true,  false, true  },
        { 148, 12, 26, true,  false, true  },
        { 162, 15, 19, true,  true,  false },
        { 179, 22, 23, false, false, true  },
        { 203, 14, 13, true,  true,  false },
        { 219, 16, 21, false, false, true  },
        { 237, 11, 16, true,  true,  false },
        {  34,  7, 27, false, false, false },
        { 196,  8, 26, false, false, false }
    };

    const bool beaconPulse = (std::sin (freezeShimmerPhase * 0.7f) > 0.15f);

    for (const auto& t : kTowers)
    {
        const juce::Colour body = t.farLayer ? kRuinFar : kRuinMid;
        fillSceneRect (t.x, t.top, t.w, 38 - t.top, body);
        // Thin rim light on left face
        fillSceneRect (t.x, t.top + 1, 1, 37 - t.top, kRuinEdge.withAlpha (t.farLayer ? 0.45f : 0.65f));

        // Broken jagged skyline silhouette
        if (t.broken)
        {
            fillSceneRect (t.x + t.w / 2, t.top, t.w - t.w / 2, 3, kSkyMid);
            setScenePx (t.x + t.w / 2 - 1, t.top + 1, kSkyMid);
        }

        // Tall antenna spire + slow blinking dystopian warning beacon
        if (t.spire)
        {
            const int sx = t.x + t.w / 2;
            fillSceneRect (sx, t.top - 5, 1, 5, kRuinEdge);
            if (beaconPulse)
                setScenePx (sx, t.top - 6, (t.x % 2 == 0) ? kBeaconRed : vbloom::kSunlitGold);
        }

        // Sparse dim lit windows in ruins
        for (int wy = t.top + 4; wy < 32; wy += 4)
            for (int wx = t.x + 3; wx < t.x + t.w - 3; wx += 4)
                if (((wx * 7 + wy * 3) % 11) == 0)
                    setScenePx (wx, wy, vbloom::kSunlitGold.withAlpha (0.45f));
    }

    // Broken elevated highway overpass silhouette in midground
    fillSceneRect (0, 31, 64, 2, kRuinMid);
    fillSceneRect (186, 30, 62, 2, kRuinMid);
    for (int px = 12; px < 60; px += 18)
        fillSceneRect (px, 33, 3, 6, kRuinMid);
    for (int px = 194; px < 244; px += 18)
        fillSceneRect (px, 32, 3, 7, kRuinMid);

    // --- 1d. SMALL ANCIENT TAPE CASSETTE BURIED HALFWAY AT A 45-DEGREE INCLINE ---
    // Centered at (124, 32) rotated +45 deg so the bottom-right half sinks into the wasteland soil
    // while the upper-left half juts dramatically out at 45 degrees!
    const int tapeCx = 124;
    const int tapeCy = 32;
    const float kInvSqrt2 = 0.70710678f;

    const juce::Colour kShellOutline (0xff2b1812);
    const juce::Colour kShellHi      (0xffe3c099);
    const juce::Colour kShellBody    (0xffa1785c);
    const juce::Colour kShellDark    (0xff6b3e2e);
    const juce::Colour kWindowDeep   (0xff2b1812);
    const juce::Colour kLabelStripe  (0xffc38452);

    const float wearAmt = static_cast<float> (murkWearSlider.getValue());
    const bool freezeOn = cloudFreezeButton.getToggleState();

    // Inverse-mapped 45-degree pixel-art cassette (zero rotation holes!)
    for (int dy = -26; dy <= 26; ++dy)
    {
        for (int dx = -26; dx <= 26; ++dx)
        {
            // Rotate screen delta into cassette-local (u = length, v = height) at 45 deg
            const float u = static_cast<float> (dx + dy) * kInvSqrt2;
            const float v = static_cast<float> (dy - dx) * kInvSqrt2;

            const float halfW = 20.5f;
            const float halfH = 12.5f;
            if (std::abs (u) > halfW || std::abs (v) > halfH)
                continue;

            // Chamfered cassette corners
            if (std::abs (u) + std::abs (v) > halfW + halfH - 2.2f)
                continue;

            juce::Colour col = kShellBody;

            // Outer 1-pixel stepped outline
            if (std::abs (u) > halfW - 1.2f || std::abs (v) > halfH - 1.2f)
            {
                col = kShellOutline;
            }
            // Top-left metallic highlight bevel
            else if (v < -halfH + 2.4f || u < -halfW + 2.4f)
            {
                col = kShellHi;
            }
            // Bottom-right shadow bevel
            else if (v > halfH - 2.4f || u > halfW - 2.4f)
            {
                col = kShellDark;
            }
            // Vintage weathered cassette label strip across top
            else if (v >= -9.2f && v <= -5.5f && std::abs (u) <= 15.5f)
            {
                col = (v < -7.6f) ? vbloom::kSunlitGold.withAlpha (0.78f) : kLabelStripe;
            }
            // Recessed center tape window & dual reels
            else if (v >= -3.8f && v <= 6.2f && std::abs (u) <= 14.2f)
            {
                col = kWindowDeep;

                // Subtle FREEZE shimmer inside tilted window
                if (freezeOn && std::abs (v - 1.2f) < 1.2f && (static_cast<int> (u + 20.0f) % 3) == 0)
                {
                    const float sh = 0.50f + 0.45f * std::sin (freezeShimmerPhase + u * 0.4f);
                    col = vbloom::kSpringGreen.withAlpha (sh);
                }

                // Two small spinning reels along the 45-degree axis: (-8, 1) and (+8, 1)
                auto sampleReel = [&] (float rcx, float rcy, float phaseOff)
                {
                    const float rx = u - rcx;
                    const float ry = v - rcy;
                    const float dist = std::sqrt (rx * rx + ry * ry);
                    if (dist <= 4.8f)
                    {
                        if (dist >= 3.7f)
                        {
                            col = (isDraggingReel || scratchActiveVisual) ? vbloom::kSunlitGold : kShellHi;
                        }
                        else if (dist <= 1.5f)
                        {
                            col = vbloom::kSunlitGold;
                        }
                        else
                        {
                            // Spinning 3-spoke flange
                            const float ang = std::atan2 (ry, rx) - (reelAngle + phaseOff);
                            const float spoke = std::abs (std::sin (ang * 1.5f));
                            col = (spoke > 0.86f)
                                ? ((isDraggingReel || scratchActiveVisual) ? vbloom::kSunlitGold : vbloom::kScreenText)
                                : juce::Colour (0xff23222d);
                        }
                    }
                };

                sampleReel (-8.0f, 1.2f, 0.0f);
                sampleReel ( 8.0f, 1.2f, 0.65f);
            }
            // Lower trapezoid tape-head bridge
            else if (v > 7.5f && std::abs (u) < 11.0f)
            {
                col = kShellDark;
                if (std::abs (u) < 2.2f && v > 9.0f)
                    col = kWindowDeep;
            }

            // Permanent weathered cracks across the tilted cassette shell
            const bool crack1 = (std::abs (u + 13.0f - v * 0.5f) < 0.75f && v < -2.0f);
            const bool crack2 = (std::abs (u - 3.0f + v * 0.6f) < 0.70f && v < -4.0f);
            const bool crack3 = (std::abs (u - 12.0f - v * 0.4f) < 0.75f && v > -8.0f && v < 2.0f);
            if (crack1 || crack2 || crack3)
            {
                const bool goldFlicker = (wearAmt > 0.15f && smoothedSagVisual > 0.18f
                                          && ((dx + dy + static_cast<int> (freezeShimmerPhase * 5.0f)) & 3) == 0);
                col = goldFlicker ? vbloom::kSunlitGold : kShellOutline;
            }

            // Extra reactive wear fractures on the tilted cassette
            if (wearAmt > 0.05f && std::abs (u + 4.0f - v * 0.8f) < 0.65f && v > 4.0f)
                col = (smoothedSagVisual > 0.25f) ? vbloom::kSunlitGold : kShellOutline;

            setScenePx (tapeCx + dx, tapeCy + dy, col);
        }
    }

    // Scratch gold spark right on the tilted tape when active
    if (scratchFlashAlpha > 0.05f || isDraggingReel)
    {
        const juce::Colour spark = vbloom::kSunlitGold.withAlpha (isDraggingReel ? 0.98f : scratchFlashAlpha);
        setScenePx (tapeCx - 4, tapeCy - 2, spark);
        setScenePx (tapeCx - 6, tapeCy - 4, spark);
        setScenePx (tapeCx - 2, tapeCy - 4, spark);
        setScenePx (tapeCx - 4, tapeCy - 6, spark);
    }

    // --- 1e. Cracked Desert Wasteland Earth & Rubble Burying the Lower Half of the 45° Tape ---
    const juce::Colour kAshTop    (0xffa1785c);
    const juce::Colour kAshMid    (0xff795644);
    const juce::Colour kAshDark   (0xff6b3e2e);
    const juce::Colour kAshDeep   (0xff3d2219);
    const juce::Colour kRubbleLit (0xffccb494);
    const juce::Colour kMossDim   (0xffa1785c);
    const juce::Colour kMossLit   (0xffccb494);

    auto getGroundRow = [] (int col) noexcept -> int
    {
        const float x = static_cast<float> (col);
        const float wave = std::sin (x * 0.042f) * 2.0f + std::cos (x * 0.095f) * 0.9f;
        // Slight mound around the buried base of the 45-deg tape (cols 108..146)
        const float mound = (col >= 106 && col <= 148) ? -1.8f * std::sin (static_cast<float> (col - 106) / 42.0f * juce::MathConstants<float>::pi) : 0.0f;
        return std::clamp (36 + juce::roundToInt (wave + mound), 33, 40);
    };

    for (int c = 0; c < cols; ++c)
    {
        const int gRow = getGroundRow (c);

        // Cracked concrete/ash ridge highlight
        setScenePx (c, gRow, ((c & 1) == 0) ? kAshTop : kAshMid);
        if (gRow + 1 < rows)
            fillSceneRect (c, gRow + 1, 1, rows - (gRow + 1), kAshMid);
        if (gRow + 4 < rows)
            fillSceneRect (c, gRow + 4, 1, rows - (gRow + 4), kAshDark);
        if (gRow + 8 < rows)
            fillSceneRect (c, gRow + 8, 1, rows - (gRow + 8), kAshDeep);

        // Ground cracks & scattered wasteland pebbles
        if (((c * 7) % 13) == 0 && gRow + 2 < rows)
        {
            setScenePx (c, gRow + 2, kAshDeep);
            setScenePx (c + 1, gRow + 3, kAshDeep);
        }
        if (((c * 5) % 17) == 0 && gRow + 1 < rows)
            setScenePx (c, gRow + 1, kRubbleLit);
    }

    // Scattered wasteland rubble chunks & bent rebar around the buried 45-deg tape
    auto drawRubble = [&] (int rx, int ry, int rw, int rh)
    {
        fillSceneRect (rx, ry, rw, rh, kAshDark);
        fillSceneRect (rx, ry, rw, 1, kRubbleLit);
    };
    drawRubble ( 98, 36, 6, 3);
    drawRubble (144, 35, 8, 3);
    drawRubble ( 52, 37, 7, 3);
    drawRubble (196, 36, 6, 3);

    // --- 1f. Hardy Wasteland Wildflowers Pushing Through Cracks & Overlapping the 45° Tape ---
    const int sagDroopPx = juce::roundToInt (smoothedSagVisual * 3.0f);

    struct WastelandFlower
    {
        int baseCol;
        int height;
        int style; // 0 = sunlit gold daisy, 1 = pale parchment bloom, 2 = small bud
        float phase;
        float swayMul;
    };

    static constexpr WastelandFlower kFlowers[7] = {
        {  30, 14, 2, 0.20f, 0.85f },
        {  82, 18, 1, 1.10f, 1.00f },
        { 108, 22, 0, 2.00f, 1.20f }, // growing right in front of the tilted 45-deg tape
        { 138, 17, 1, 2.95f, 1.05f }, // overlapping the buried right edge of the 45-deg tape
        { 164, 15, 2, 3.80f, 0.90f },
        { 204, 19, 0, 4.70f, 1.10f },
        { 228, 13, 2, 5.50f, 0.80f }
    };

    for (const auto& fl : kFlowers)
    {
        const int baseRow = std::min (rows - 1, getGroundRow (fl.baseCol) + 3);
        const int h = std::max (7, fl.height - sagDroopPx);
        const float swayPx = (flowerSwayState * 3.8f * fl.swayMul)
                           + std::sin (fl.phase) * flowerSwayState * 1.0f;

        int tipCol = fl.baseCol;
        int tipRow = baseRow - h;

        for (int s = 0; s < h; ++s)
        {
            const float frac = static_cast<float> (s) / static_cast<float> (std::max (1, h - 1));
            const int sc = fl.baseCol + juce::roundToInt (swayPx * frac * frac);
            const int sr = baseRow - s;

            if (s > 3)
                setScenePx (sc + 1, sr, kShellOutline.withAlpha (0.75f));
            setScenePx (sc, sr, (s < 4) ? kMossDim : kMossLit);

            if (s == h / 2)
            {
                const int dir = (fl.baseCol % 2 == 0) ? -1 : 1;
                setScenePx (sc + dir * 1, sr,     kMossLit);
                setScenePx (sc + dir * 2, sr - 1, kMossDim);
            }

            if (s == h - 1)
            {
                tipCol = sc;
                tipRow = sr;
            }
        }

        if (fl.style == 0)
        {
            for (int dy = -3; dy <= 3; ++dy)
                for (int dx = -3; dx <= 3; ++dx)
                    if (dx * dx + dy * dy <= 10)
                        setScenePx (tipCol + dx, tipRow + dy, kShellOutline.withAlpha (0.80f));

            for (int d = 1; d <= 2; ++d)
            {
                setScenePx (tipCol,     tipRow - d, vbloom::kSunlitGold);
                setScenePx (tipCol,     tipRow + d, vbloom::kSunlitGold);
                setScenePx (tipCol - d, tipRow,     vbloom::kSunlitGold);
                setScenePx (tipCol + d, tipRow,     vbloom::kSunlitGold);
            }
            setScenePx (tipCol - 2, tipRow - 2, vbloom::kScreenText);
            setScenePx (tipCol + 2, tipRow - 2, vbloom::kScreenText);
            setScenePx (tipCol - 2, tipRow + 2, vbloom::kScreenText);
            setScenePx (tipCol + 2, tipRow + 2, vbloom::kScreenText);
            setScenePx (tipCol, tipRow, kAshDeep);
        }
        else if (fl.style == 1)
        {
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                    if (dx * dx + dy * dy <= 5)
                        setScenePx (tipCol + dx, tipRow + dy, kShellOutline.withAlpha (0.78f));

            setScenePx (tipCol - 1, tipRow + 1, kMossLit);
            setScenePx (tipCol + 1, tipRow + 1, kMossLit);
            setScenePx (tipCol - 1, tipRow,     vbloom::kScreenText);
            setScenePx (tipCol,     tipRow,     vbloom::kSunlitGold);
            setScenePx (tipCol + 1, tipRow,     vbloom::kScreenText);
            setScenePx (tipCol - 1, tipRow - 1, vbloom::kScreenText);
            setScenePx (tipCol + 1, tipRow - 1, vbloom::kScreenText);
            setScenePx (tipCol,     tipRow - 2, vbloom::kScreenText);
        }
        else
        {
            setScenePx (tipCol - 1, tipRow,     vbloom::kSunlitGold);
            setScenePx (tipCol,     tipRow,     vbloom::kScreenText);
            setScenePx (tipCol + 1, tipRow,     vbloom::kSunlitGold);
            setScenePx (tipCol,     tipRow - 1, vbloom::kSunlitGold);
        }
    }

    // --- 1g. Subtle Drifting Ash / Ember Motes Across the Dystopian Sky ---
    for (int m = 0; m < 10; ++m)
    {
        const int mx = (m * 29 + juce::roundToInt (skyCloudOffset * (1.4f + static_cast<float> (m % 3) * 0.4f))) % cols;
        const int my = 6 + ((m * 11 + juce::roundToInt (std::sin (freezeShimmerPhase + static_cast<float> (m)) * 2.0f)) % 28);
        setScenePx (mx, my, (m % 3 == 0) ? vbloom::kSunlitGold.withAlpha (0.55f) : vbloom::kScreenText.withAlpha (0.35f));
    }

    g.restoreState();
}

void VoltageBloomContent::drawTelemetryStrip (juce::Graphics& g, juce::Rectangle<int> area) const
{
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, area,
                                                   vbloom::kScreenWell, vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    const int y = area.getY() + 4;
    const int h = area.getHeight() - 8;

    auto labelFont = sunlitLnf.makeMonoFont (8.6f, true);
    labelFont.setExtraKerningFactor (0.04f);
    g.setFont (labelFont);

    // 1. Preset Badge (left)
    SunlitParchmentLookAndFeel::drawPixelCursor (g, area.getX() + 10, area.getCentreY() - 5, vbloom::kSunlitGold);
    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum  = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setColour (vbloom::kSunlitGold);
    g.drawFittedText (pNum + " // " + pName,
                      juce::Rectangle<int> (area.getX() + 20, y, 160, h),
                      juce::Justification::centredLeft, 1);

    auto drawDivider = [&] (int xPos)
    {
        g.setColour (vbloom::kScreenFrame.withAlpha (0.55f));
        g.fillRect (snap2 (xPos), area.getY() + 6, kPx, area.getHeight() - 12);
    };

    auto drawCompactMeter = [&] (int x, int w, const juce::String& tag, const juce::String& valStr,
                                 float normValue, juce::Colour tagCol, juce::Colour barCol,
                                 bool goldPeak, bool forceGoldFlicker)
    {
        g.setFont (sunlitLnf.makeMonoFont (8.2f, true));
        g.setColour (tagCol);
        g.drawText (tag, x, y - 1, 34, 11, juce::Justification::centredLeft);
        g.setColour (vbloom::kScreenText);
        g.drawText (valStr, x + 34, y - 1, w - 34, 11, juce::Justification::centredRight);

        const int barX = x;
        const int barY = y + 13;
        const int numSegs = std::max (10, (w - 4) / 6);
        const int barW = numSegs * 6 + 2;

        g.setColour (vbloom::kScreenFrame.withAlpha (0.60f));
        g.drawRect (barX, barY, barW, 8, 1);

        const int lit = juce::roundToInt (std::clamp (normValue, 0.0f, 1.0f) * static_cast<float> (numSegs));
        for (int s = 0; s < numSegs; ++s)
        {
            juce::Colour c = vbloom::kScreenFrame.withAlpha (0.22f);
            if (s < lit)
            {
                if (forceGoldFlicker && s >= numSegs - 4)
                    c = vbloom::kSunlitGold;
                else if (goldPeak && s >= numSegs - 3)
                    c = vbloom::kSunlitGold;
                else
                    c = barCol;
            }
            g.setColour (c);
            g.fillRect (barX + 2 + s * 6, barY + 2, 4, 4);
        }
    };

    // 2. SAG Reduction Meter (clickable -> opens SAG bay)
    drawDivider (area.getX() + 182);
    const float sagDb = -smoothedSagVisual * 12.0f;
    drawCompactMeter (area.getX() + 190, 156, "SAG", juce::String (sagDb, 1) + " dB",
                      smoothedSagVisual, vbloom::kSpringGreen, vbloom::kSpringGreen, true, false);

    // 3. Master MIX Meter (clickable -> inspects MIX)
    drawDivider (area.getX() + 354);
    const float mixNorm = static_cast<float> (mixSlider.getValue());
    drawCompactMeter (area.getX() + 362, 142, "MIX", juce::String (juce::roundToInt (mixNorm * 100.0f)) + "%",
                      mixNorm, vbloom::kCrystalBlue, vbloom::kCrystalBlue, false, false);

    // 4. Output Peak / Limiter Meter (clickable -> inspects OUT)
    drawDivider (area.getX() + 510);
    const float outDb = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    const bool limLit = (limiterFlashAlpha > 0.15f);
    drawCompactMeter (area.getX() + 518, 148, limLit ? "LIM!" : "OUT",
                      outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB"),
                      outNorm, limLit ? vbloom::kSunlitGold : vbloom::kScreenText,
                      vbloom::kSpringGreen, true, limLit);

    // 5. Compact Status Pill (right)
    drawDivider (area.getX() + 672);
    g.setFont (sunlitLnf.makeMonoFont (7.8f, true));
    const juce::String latTxt = latencyModeBtn.getToggleState() ? "120MS" : "0MS";
    const bool midiOn = cloudMidiLockButton.getToggleState();
    g.setColour (latencyModeBtn.getToggleState() ? vbloom::kSunlitGold : vbloom::kScreenMuted);
    g.drawText ("LAT:" + latTxt, area.getX() + 678, y - 1, 66, 11, juce::Justification::centredLeft);
    g.setColour (midiOn ? vbloom::kSpringGreen : vbloom::kScreenMuted);
    g.drawText (midiOn ? "MIDI:ON" : "MIDI:OFF", area.getX() + 678, y + 11, 66, 11, juce::Justification::centredLeft);
}

void VoltageBloomContent::drawDrawerBay (juce::Graphics& g) const
{
    if (activeDrawer == ActiveDrawer::None)
        return;

    SunlitParchmentLookAndFeel::drawSteppedWindow (g, drawerArea, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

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

    // 3. Full-Width Panoramic FF6 GBA Diorama + Dedicated Horizontal Telemetry Strip
    drawTapeMachineLcd (g, lcdArea);
    drawTelemetryStrip (g, telemetryArea);

    // 4. Main Command Deck Window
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
