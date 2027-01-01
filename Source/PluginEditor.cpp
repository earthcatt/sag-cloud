#include "PluginEditor.h"
#include "BinaryData.h"

#include <cmath>

namespace
{
constexpr int kPx = 2;
inline int snap2 (int v) noexcept { return (v / kPx) * kPx; }

juce::String resolveCrossPlatformMonoFont()
{
    const auto available = juce::Font::findAllTypefaceNames();
    const juce::StringArray preferred { "Inter", "SF Pro Display", "Helvetica Neue", "Avenir Next", "Segoe UI", "Arial" };
    for (const auto& name : preferred)
    {
        if (available.contains (name))
            return name;
    }
    return juce::Font::getDefaultSansSerifFontName();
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

        // Unified bold English + bold Bangla with 100% matched bold "(" and ")" brackets!
        // Drawn as 4 single-script calls so macOS CoreText Indic shaping never clips ")".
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
                                                    juce::Colour /*innerFrameCol*/,
                                                    juce::Colour /*cornerCol*/)
{
    auto r = bounds.toFloat().reduced (0.75f);
    if (r.getWidth() < 6.0f || r.getHeight() < 6.0f)
        return;

    const float radius = std::min (6.0f, std::min (r.getWidth(), r.getHeight()) * 0.28f);
    g.setColour (fillCol);
    g.fillRoundedRectangle (r, radius);

    if (! outerBorderCol.isTransparent())
    {
        g.setColour (outerBorderCol);
        g.drawRoundedRectangle (r, radius, 1.35f);
    }
}

void SunlitParchmentLookAndFeel::drawPixelCursor (juce::Graphics& g, int x, int y, juce::Colour col)
{
    // Subtle Dorothy-style small hollow status circle / dot
    g.setColour (col);
    g.fillEllipse (static_cast<float> (x), static_cast<float> (y + 2), 5.0f, 5.0f);
}

void SunlitParchmentLookAndFeel::drawPixelPadlock (juce::Graphics& g, int cx, int cy, bool locked, juce::Colour col)
{
    const float x = static_cast<float> (cx - 4);
    const float y = static_cast<float> (cy - 4);
    g.setColour (col);
    juce::Path shackle;
    shackle.addArc (x + 1.5f, y - 0.5f, 5.0f, 5.0f, -juce::MathConstants<float>::halfPi,
                    locked ? juce::MathConstants<float>::halfPi : 0.0f, true);
    g.strokePath (shackle, juce::PathStrokeType (1.25f));
    g.fillRoundedRectangle (x, y + 3.5f, 8.0f, 5.5f, 1.2f);
}

void SunlitParchmentLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                                   int x, int y, int width, int height,
                                                   float sliderPosProportional,
                                                   float rotaryStartAngle,
                                                   float rotaryEndAngle,
                                                   juce::Slider& slider)
{
    // Boutique CNC-Machined Anodized Kanagawa Hardware Encoder (zero cheap flat circles)
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float maxR = std::max (14.0f, std::min (static_cast<float> (width), static_cast<float> (height)) * 0.5f - 2.0f);
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const bool hovered = slider.isMouseOverOrDragging();
    const bool isBlue  = static_cast<bool> (slider.getProperties().getWithDefault ("blueAccent", false));
    const bool isLarge = (maxR >= 30.0f);

    const juce::Colour accentCol = isBlue ? vbloom::kCrystalBlue : vbloom::kSunlitGold;

    // 1. Graduated outer precision scale ticks + smooth value arc
    const float arcR = maxR - 1.5f;
    const int numTicks = isLarge ? 21 : 13;
    for (int i = 0; i < numTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const bool major = (i == 0 || i == numTicks - 1 || i == numTicks / 2);
        const bool lit   = (norm <= sliderPosProportional + 0.015f && sliderPosProportional > 0.005f);
        const float rIn  = arcR - (major ? 4.2f : 2.6f);
        g.setColour (lit ? accentCol.withAlpha (major ? 0.95f : 0.72f)
                         : vbloom::kBorderDark.withAlpha (major ? 0.85f : 0.45f));
        g.drawLine (cx + std::sin (a) * rIn,  cy - std::cos (a) * rIn,
                    cx + std::sin (a) * arcR, cy - std::cos (a) * arcR,
                    major ? 1.5f : 1.0f);
    }

    const float trackR = arcR - 5.5f;
    juce::Path bgTrack;
    bgTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (vbloom::kBorderMid.withAlpha (0.85f));
    g.strokePath (bgTrack, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (sliderPosProportional > 0.005f)
    {
        juce::Path valTrack;
        valTrack.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (hovered ? vbloom::kInkPrimary : accentCol);
        g.strokePath (valTrack, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Live internal modulation indicator bead on outer track
    if (slider.getProperties().contains ("liveMod"))
    {
        const float modOffset = static_cast<float> (slider.getProperties()["liveMod"]);
        if (std::abs (modOffset) > 0.01f)
        {
            const float modNorm = std::clamp (sliderPosProportional + modOffset, 0.0f, 1.0f);
            const float ma = rotaryStartAngle + modNorm * (rotaryEndAngle - rotaryStartAngle);
            g.setColour (vbloom::kSpringGreen);
            g.fillEllipse (cx + std::sin (ma) * trackR - 2.3f, cy - std::cos (ma) * trackR - 2.3f, 4.6f, 4.6f);
        }
    }

    // 2. Soft recessed shadow beneath machined skirt
    const float skirtR = std::max (8.0f, trackR - 3.5f);
    g.setColour (juce::Colour (0x8808080D));
    g.fillEllipse (cx - skirtR, cy - skirtR + 2.5f, skirtR * 2.0f, skirtR * 2.0f);

    // 3. CNC-chamfered anodized aluminum outer skirt with subtle knurling
    {
        juce::ColourGradient skirtGrad (juce::Colour (0xFF3E3E52), cx - skirtR * 0.7f, cy - skirtR * 0.7f,
                                        juce::Colour (0xFF12121A), cx + skirtR * 0.8f, cy + skirtR * 0.8f, false);
        g.setGradientFill (skirtGrad);
        g.fillEllipse (cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f);

        // Subtle machined knurl flutes around the skirt perimeter
        if (isLarge)
        {
            constexpr int kFlutes = 16;
            for (int f = 0; f < kFlutes; ++f)
            {
                const float fa = angle + static_cast<float> (f) * (juce::MathConstants<float>::twoPi / static_cast<float> (kFlutes));
                g.setColour (juce::Colour (0x330A0A10));
                g.drawLine (cx + std::sin (fa) * (skirtR - 2.6f), cy - std::cos (fa) * (skirtR - 2.6f),
                            cx + std::sin (fa) * (skirtR - 0.5f), cy - std::cos (fa) * (skirtR - 0.5f), 1.4f);
            }
        }
    }

    // 4. Concave brushed top cap with fine specular bevel rim
    const float capR = skirtR - (isLarge ? 3.5f : 2.2f);
    {
        juce::ColourGradient capGrad (juce::Colour (0xFF2B2B39), cx - capR * 0.6f, cy - capR * 0.6f,
                                      juce::Colour (0xFF171721), cx + capR * 0.7f, cy + capR * 0.7f, false);
        g.setGradientFill (capGrad);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Crisp top-left specular highlight arc
        juce::Path specRim;
        specRim.addCentredArc (cx, cy, capR - 0.5f, capR - 0.5f, 0.0f, -2.5f, 0.6f, true);
        g.setColour (hovered ? accentCol.withAlpha (0.75f) : vbloom::kInkPrimary.withAlpha (0.24f));
        g.strokePath (specRim, juce::PathStrokeType (1.1f));

        g.setColour (juce::Colour (0xAA0A0A10));
        g.drawEllipse (cx - skirtR, cy - skirtR, skirtR * 2.0f, skirtR * 2.0f, 1.0f);
    }

    // 5. Milled recessed indicator capsule (tapered gold/blue pointer groove)
    {
        const float sinA = std::sin (angle);
        const float cosA = -std::cos (angle);
        const float p0 = capR * 0.42f;
        const float p1 = capR * 0.90f;

        // Dark milled recess shadow
        g.setColour (juce::Colour (0xCC09090E));
        g.drawLine (cx + sinA * p0, cy + cosA * p0, cx + sinA * p1, cy + cosA * p1, isLarge ? 4.4f : 3.2f);
        // Illuminated matte lacquer inlay inside milled groove
        g.setColour (hovered ? vbloom::kInkPrimary : accentCol);
        g.drawLine (cx + sinA * (p0 + 0.6f), cy + cosA * (p0 + 0.6f),
                    cx + sinA * (p1 - 0.4f), cy + cosA * (p1 - 0.4f), isLarge ? 2.4f : 1.8f);
    }

    // 6. Clean numeric readout centered inside cap
    g.setFont (makeMonoFont (isLarge ? 10.2f : 8.4f, true));
    g.setColour (vbloom::kInkPrimary.withAlpha (0.92f));
    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (juce::roundToInt (cx - capR + 4.0f), juce::roundToInt (cy - 7.0f),
                                            juce::roundToInt ((capR - 4.0f) * 2.0f), 14),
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
        const bool onPeach = static_cast<bool> (button.getProperties().getWithDefault ("peachCard", false));
        const juce::Colour bg = on
            ? vbloom::kScreenWell
            : (onPeach ? vbloom::kScreenWell.withAlpha (0.14f) : vbloom::kParchment);
        const juce::Colour border = on
            ? vbloom::kScreenWell
            : (onPeach ? vbloom::kScreenWell.withAlpha (0.45f) : vbloom::kBorderDark);
        drawSteppedWindow (g, b, bg, border, border, border);
        drawPixelPadlock (g, b.getCentreX(), b.getCentreY(), on,
                          on ? vbloom::kSunlitGold : (onPeach ? vbloom::kScreenWell : vbloom::kInkPrimary));
        return;
    }

    const bool isBluePill = static_cast<bool> (button.getProperties().getWithDefault ("bluePill", false));
    const bool isRosePill = static_cast<bool> (button.getProperties().getWithDefault ("rosePill", false));
    const juce::Colour accent = isBluePill ? vbloom::kCrystalBlue : (isRosePill ? vbloom::kSakuraRose : vbloom::kSunlitGold);

    auto rf = b.toFloat().reduced (0.75f);
    const float rad = 5.0f;

    // Tactile machined hardware rocker key with embedded illuminated LED bar
    juce::ColourGradient keyGrad (on ? juce::Colour (0xFF2E2E3E) : (shouldDrawButtonAsHighlighted ? juce::Colour (0xFF282836) : juce::Colour (0xFF20202C)),
                                  rf.getX(), rf.getY(),
                                  juce::Colour (0xFF13131B), rf.getX(), rf.getBottom(), false);
    g.setGradientFill (keyGrad);
    g.fillRoundedRectangle (rf, rad);

    g.setColour (on ? accent : (shouldDrawButtonAsHighlighted ? vbloom::kBorderDark.brighter (0.25f) : vbloom::kBorderDark));
    g.drawRoundedRectangle (rf, rad, on ? 1.5f : 1.15f);

    // Embedded top hardware LED slit (lights up crisp Kanagawa blue / rose / gold when latched)
    if (b.getHeight() >= 24)
    {
        const float ledW = std::min (24.0f, rf.getWidth() * 0.35f);
        g.setColour (on ? accent : vbloom::kBorderMid);
        g.fillRoundedRectangle (rf.getCentreX() - ledW * 0.5f, rf.getY() + 4.0f, ledW, 2.5f, 1.2f);
    }

    auto font = makeMonoFont (9.6f, true);
    g.setFont (font);
    g.setColour (on ? accent : (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted));
    g.drawFittedText (button.getButtonText().toUpperCase(),
                      b.withTrimmedTop (b.getHeight() >= 24 ? 5 : 0).reduced (4, 0),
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

    const bool onPeach = static_cast<bool> (button.getProperties().getWithDefault ("peachCard", false));
    if (toggled)
    {
        drawSteppedWindow (g, b, onPeach ? vbloom::kScreenWell : vbloom::kSunlitGold,
                           onPeach ? vbloom::kScreenWell : vbloom::kSunlitGold,
                           vbloom::kBevelLight, vbloom::kInkPrimary);
    }
    else
    {
        drawSteppedWindow (g, b,
                           onPeach ? vbloom::kScreenWell.withAlpha (shouldDrawButtonAsHighlighted ? 0.22f : 0.12f)
                                   : (shouldDrawButtonAsHighlighted ? vbloom::kBevelLight : vbloom::kParchment),
                           onPeach ? vbloom::kScreenWell.withAlpha (0.55f)
                                   : (shouldDrawButtonAsHighlighted ? vbloom::kSunlitGold : vbloom::kBorderDark),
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
    const bool onPeach = static_cast<bool> (button.getProperties().getWithDefault ("peachCard", false));
    const auto b = button.getLocalBounds();

    const juce::Colour fgCol = onPeach
        ? (toggled ? vbloom::kSunlitGold : vbloom::kScreenWell)
        : (toggled ? vbloom::kScreenWell : (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted));

    auto font = makeMonoFont (9.4f, false);
    g.setFont (font);
    g.setColour (fgCol);
    g.drawFittedText (button.getButtonText().toLowerCase(), b.reduced (2, 0), juce::Justification::centred, 1);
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
    singerPortrait = juce::ImageCache::getFromMemory (BinaryData::singer_portrait_jpg, BinaryData::singer_portrait_jpgSize);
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

    // --- Primary Kanagawa Hardware Dials (Unified Bold English + Bold Bangla in ()) ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("SAG (\xe0\xa6\xad\xe0\xa6\xbe\xe0\xa6\x9f\xe0\xa6\xbe)"),   0.68,
               { "SAG", "POWER RAIL", "Dynamic power-rail droop. Loud hits dip pitch and apply soft-knee voltage choking.", "Hold Shift+Drag for 10x fine tune. Open SAG [+] for LR4 Cross-Band Starve.", 1 }, true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("CLOUD (\xe0\xa6\xae\xe0\xa7\x87\xe0\xa6\x98)"),            0.22,
               { "CLOUD", "GRANULAR", "Tonal granular halo reading a 1.0s circular buffer locked to musical intervals or MIDI.", "Open CLOUD [+] to latch MIDI Lock and play chords into RESONATE or CLOUD.", 3 }, true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("DRIFT (\xe0\xa6\xa6\xe0\xa7\x8b\xe0\xa6\xb2)"),            0.58,
               { "DRIFT", "TAPE WOW", "Slow tape capstan wow & flutter modulating both main delay and Cloud grain heads.", "Open DRIFT [+] to engage DIM Mode I/II for Dimension-D BBD widening.", 4 }, true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("MURK (\xe0\xa6\x9b\xe0\xa6\xbe\xe0\xa7\x9f\xe0\xa6\xbe)"), 0.62,
               { "MURK", "SAT + LPF", "Warm asymmetric tape saturation linked to a dark resonant 12/24 dB low-pass filter.", "When Cross-Band Starve is active, low hits bloom even-order harmonics here.", 5 }, true);

    cloudSlider.getProperties().set ("blueAccent", true);
    driftSlider.getProperties().set ("blueAccent", true);

    setupDrawerButton (sagDrawerBtn,      ActiveDrawer::Sag,      { "SAG BAY", "STAGE 01", "Calibrate Input Gain, Attack/Release, Pitch, Choke, Power Mode, and LR4 Cross-Band Starve.", "Green LED = active; Gold LED = special mode (Diode Glue / Tube Bloom / Cross-Band Starve).", 1 });
    setupDrawerButton (cloudDrawerBtn,    ActiveDrawer::Cloud,    { "CLOUD BAY", "STAGE 03", "Shape Grain Size, Density, Scatter, Smear, Skip, Engine Mode, Vintage 10, and MIDI Lock.", "Route a MIDI track to VOLTAGE BLOOM and latch MIDI for sympathetic chords.", 3 });
    setupDrawerButton (driftDrawerBtn,    ActiveDrawer::Drift,    { "DRIFT BAY", "STAGE 04", "Fine-tune Wow/Flutter rates, L/R Phase Offset, and Dimension-D BBD chorus.", "Set Phase to 120-180 deg for wide stereo tape swimming.", 4 });
    setupDrawerButton (murkDrawerBtn,     ActiveDrawer::Murk,     { "MURK BAY", "STAGE 05", "Dial Cutoff, Resonance Q, Drive, Grit, L/R Offset, Tape Bias, Wear, and 12/24 dB Slope.", "Under-bias (<40%) gets crispy; over-bias (>65%) gets thick and dark.", 5 });
    setupDrawerButton (feedbackDrawerBtn, ActiveDrawer::Feedback, { "FEEDBACK & PRE-ECHO", "STAGE 06", "Configure Delay Tap, Amount, Ping-Pong, loop HPF/LPF haze, and Magnetic Print-Through Pre-Echo.", "Enable MIX (120ms) in header, then raise PRE-BLEED for smeared pre-echoes.", 6 });
    setupDrawerButton (halfTimeDrawerBtn, ActiveDrawer::HalfTime, { "HALF-TIME & SCRATCH", "STAGE 02", "Control Speed Ratio, Glide, Reel Brake/Mass, Reverse, and Ableton Vinyl Scratch.", "Click & drag the center portrait stage to audition manual scratching live.", 2 });

    // --- Bottom Master Bus Strip (MIX, FBK, OUT) ---
    setupDial (mixSlider,      mixLabel,      juce::String::fromUTF8 ("MIX (\xe0\xa6\xae\xe0\xa6\xbf\xe0\xa6\xb6\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa3)"), 0.85,
               { "MASTER MIX", "MASTER", "Global parallel dry/wet blend across the entire Voltage Bloom signal chain.", "Click the padlock beside MIX to keep your wet/dry ratio locked across presets.", 7 }, false);
    setupDial (feedbackSlider, feedbackLabel, juce::String::fromUTF8 ("FBK (\xe0\xa6\xaa\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa4\xe0\xa6\xbf\xe0\xa6\xa7\xe0\xa7\x8d\xe0\xa6\xac\xe0\xa6\xa8\xe0\xa6\xbf)"), 0.24,
               { "FEEDBACK", "LOOP", "Feeds band-limited processed audio back before the Cloud and Murk stages.", "Combine with Ping-Pong and Cloud RESONATE for wide self-blooming tails.", 6 }, false);
    setupDial (outputSlider,   outputLabel,   juce::String::fromUTF8 ("OUT (\xe0\xa6\xae\xe0\xa6\xbe\xe0\xa6\xa4\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xbe)"), 0.00,
               { "OUTPUT TRIM", "MASTER", "Final output level (-18 to +12 dB) feeding the -0.5 dBFS soft safety limiter.", "Click the padlock beside OUT to preserve output gain while browsing presets.", 7 }, false);

    mixSlider.getProperties().set ("blueAccent", true);
    halfTimeButton.getProperties().set ("bluePill", true);
    scratchButton.getProperties().set ("rosePill", true);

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
    constexpr int gap = 10;

    // --- Top Console Header Rail (940 x 40) ---
    bpmTitleLabel.setBounds  (212, 10, 26, 22);
    bpmValueEditor.setBounds (240, 10, 48, 22);
    hostBpmButton.setBounds  (292, 10, 46, 22);
    latencyModeBtn.setBounds (342, 10, 44, 22);
    slotABtn.setBounds       (392, 10, 22, 22);
    slotBBtn.setBounds       (416, 10, 22, 22);

    int rx = kBaseWidth - pad;
    infoToggleBtn.setBounds (rx - 58, 10, 58, 22); rx -= 62;
    zoomBtn.setBounds       (rx - 44, 10, 44, 22); rx -= 48;
    loadPresetBtn.setBounds (rx - 38, 10, 38, 22); rx -= 42;
    savePresetBtn.setBounds (rx - 38, 10, 38, 22); rx -= 44;
    nextPresetBtn.setBounds (rx - 20, 10, 20, 22); rx -= 22;
    presetBox.setBounds     (rx - 156, 10, 156, 22); rx -= 158;
    prevPresetBtn.setBounds (rx - 20, 10, 20, 22);

    // =========================================================================
    // FLAGSHIP 940x524 KANAGAWA STUDIO CONSOLE LAYOUT
    // =========================================================================
    const int topY  = 48;
    const int col1X = pad;
    const int col1W = 278;
    const int col2X = col1X + col1W + gap; // 302
    const int col2W = 336;
    const int col3X = col2X + col2W + gap; // 648
    const int col3W = kBaseWidth - col3X - pad; // 278

    const int mainH = 374;
    deckArea = juce::Rectangle<int> (pad, topY, kBaseWidth - pad * 2, mainH + 92);

    // --- LEFT STAGE: SAG (top) & MURK (bottom) ---
    sagCardArea  = juce::Rectangle<int> (col1X, topY, col1W, 182);
    murkCardArea = juce::Rectangle<int> (col1X, sagCardArea.getBottom() + gap, col1W, 182);

    sagLabel.setBounds     (sagCardArea.getX() + 12, sagCardArea.getY() + 10, 168, 20);
    sagDrawerBtn.setBounds (sagCardArea.getRight() - 42, sagCardArea.getY() + 10, 26, 18);
    sagSlider.setBounds    (sagCardArea.getX() + 16, sagCardArea.getY() + 44, 112, 112);

    murkLabel.setBounds     (murkCardArea.getX() + 12, murkCardArea.getY() + 10, 168, 20);
    murkDrawerBtn.setBounds (murkCardArea.getRight() - 42, murkCardArea.getY() + 10, 26, 18);
    murkSlider.setBounds    (murkCardArea.getX() + 18, murkCardArea.getY() + 46, 104, 104);

    // --- CENTER SHOWCASE: BENGALI SINGER KANAGAWA PORTRAIT STAGE (336 x 374) ---
    lcdArea = juce::Rectangle<int> (col2X, topY, col2W, mainH);
    rebuildLcdGridCache();

    // Direct manipulation over the portrait stage (drag upper/mid to scratch, click bottom caption to freeze)
    leftReelHit   = juce::Rectangle<int> (lcdArea.getX() + 16,  lcdArea.getY() + 16, 152, 280);
    rightReelHit  = juce::Rectangle<int> (lcdArea.getX() + 168, lcdArea.getY() + 16, 152, 280);
    tapeRibbonHit = juce::Rectangle<int> (lcdArea.getX() + 16,  lcdArea.getBottom() - 62, 304, 48);

    // --- RIGHT STAGE: CLOUD+DRIFT (top), TRANSPORT (mid), METERS (bottom) ---
    cloudCardArea = juce::Rectangle<int> (col3X, topY, col3W, 182);
    modeCardArea  = juce::Rectangle<int> (col3X, cloudCardArea.getBottom() + gap, col3W, 82);
    telemetryArea = juce::Rectangle<int> (col3X, modeCardArea.getBottom() + gap, col3W, 90);
    driftCardArea = cloudCardArea; // shared dual-modulation deck

    // CLOUD (left half of R1) & DRIFT (right half of R1)
    {
        const int halfW = cloudCardArea.getWidth() / 2;
        const int c1 = cloudCardArea.getX() + halfW / 2;
        const int c2 = cloudCardArea.getX() + halfW + halfW / 2;

        cloudLabel.setBounds     (c1 - 66, cloudCardArea.getY() + 10, 132, 20);
        cloudSlider.setBounds    (c1 - 44, cloudCardArea.getY() + 34, 88, 88);
        cloudDrawerBtn.setBounds (c1 - 14, cloudCardArea.getY() + 126, 28, 17);

        driftLabel.setBounds     (c2 - 66, cloudCardArea.getY() + 10, 132, 20);
        driftSlider.setBounds    (c2 - 44, cloudCardArea.getY() + 34, 88, 88);
        driftDrawerBtn.setBounds (c2 - 14, cloudCardArea.getY() + 126, 28, 17);
    }

    // TRANSPORT Hardware Rocker Keys (HALF-TIME, SCRATCH + [+] drawer)
    halfTimeButton.setBounds    (modeCardArea.getX() + 12, modeCardArea.getY() + 24, 108, 42);
    scratchButton.setBounds     (modeCardArea.getX() + 128, modeCardArea.getY() + 24, 100, 42);
    halfTimeDrawerBtn.setBounds (modeCardArea.getRight() - 40, modeCardArea.getY() + 35, 28, 20);

    // Clickable meter hitboxes inside telemetry card
    outBarHit = juce::Rectangle<int> (telemetryArea.getX() + 10, telemetryArea.getY() + 22, telemetryArea.getWidth() - 20, 26);
    sagBarHit = juce::Rectangle<int> (telemetryArea.getX() + 10, telemetryArea.getY() + 50, telemetryArea.getWidth() - 20, 26);
    mixBarHit = juce::Rectangle<int> (0, 0, 0, 0);

    // --- FULL-WIDTH BOTTOM MASTER BUS STRIP (912 x 80) ---
    peachCardArea = juce::Rectangle<int> (pad, topY + mainH + gap, kBaseWidth - pad * 2, 80);
    {
        const int my = peachCardArea.getY();
        const int dialSz = 56;

        // MIX (left)
        mixSlider.setBounds  (peachCardArea.getX() + 20, my + 12, dialSz, dialSz);
        mixLabel.setBounds   (peachCardArea.getX() + 78, my + 18, 114, 20);
        mixLockBtn.setBounds (peachCardArea.getX() + 82, my + 44, 22, 18);

        // FBK (center-left)
        feedbackSlider.setBounds    (peachCardArea.getX() + 216, my + 12, dialSz, dialSz);
        feedbackLabel.setBounds     (peachCardArea.getX() + 274, my + 18, 134, 20);
        feedbackDrawerBtn.setBounds (peachCardArea.getX() + 278, my + 44, 28, 18);

        // OUT (center)
        outputSlider.setBounds (peachCardArea.getX() + 430, my + 12, dialSz, dialSz);
        outputLabel.setBounds  (peachCardArea.getX() + 488, my + 18, 114, 20);
        outLockBtn.setBounds   (peachCardArea.getX() + 492, my + 44, 22, 18);
    }

    // --- EXPANDABLE BOTTOM CALIBRATION DRAWER (912 x 166, hidden when collapsed) ---
    drawerArea = juce::Rectangle<int> (pad, peachCardArea.getBottom() + gap, kBaseWidth - pad * 2, 166);

    // --- RIGHT-SIDE DYNAMIC INSPECTOR PANEL ---
    inspectorArea = juce::Rectangle<int> (kBaseWidth + 4, 10, kInspectorWidth - 16, getLogicalHeight() - 20);

    const int dX  = drawerArea.getX() + 14;
    const int dY1 = drawerArea.getY() + 24;
    const int dY2 = dY1 + 68;
    const int dW  = drawerArea.getWidth() - 28;
    const int dDial = 46;

    auto placeRowDial = [&] (int y, int idx, int totalCols, PixelKnob& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 46, y + dDial + 1, 92, 14);
    };

    // Drawer 1: SAG
    placeRowDial (dY1, 0, 6, sagMixSlider,     sagMixLabel);
    placeRowDial (dY1, 1, 6, inputGainSlider,  inputGainLabel);
    placeRowDial (dY1, 2, 6, sagAttackSlider,  sagAttackLabel);
    placeRowDial (dY1, 3, 6, sagReleaseSlider, sagReleaseLabel);
    placeRowDial (dY1, 4, 6, sagPitchSlider,   sagPitchLabel);
    placeRowDial (dY1, 5, 6, sagChokeSlider,   sagChokeLabel);

    {
        const int slotW = dW / 3;
        const int c0 = dX + 0 * slotW + slotW / 2;
        sagPowerBox.setBounds   (c0 - 66, dY2 + 10, 132, 24);
        sagPowerLabel.setBounds (c0 - 48, dY2 + dDial + 1, 96, 14);
    }
    placeRowDial (dY2, 1, 3, sagSplitSlider,  sagSplitLabel);
    placeRowDial (dY2, 2, 3, sagStarveSlider, sagStarveLabel);

    // Drawer 2: CLOUD
    placeRowDial (dY1, 0, 6, cloudMixSlider,     cloudMixLabel);
    placeRowDial (dY1, 1, 6, cloudSizeSlider,    cloudSizeLabel);
    placeRowDial (dY1, 2, 6, cloudDensitySlider, cloudDensityLabel);
    placeRowDial (dY1, 3, 6, cloudSpreadSlider,  cloudSpreadLabel);
    placeRowDial (dY1, 4, 6, cloudScatterSlider, cloudScatterLabel);
    placeRowDial (dY1, 5, 6, cloudSmearSlider,   cloudSmearLabel);

    placeRowDial (dY2, 0, 6, cloudSkipSlider, cloudSkipLabel);
    {
        const int slotW = dW / 6;
        const int c1 = dX + 1 * slotW + slotW / 2;
        cloudIntervalBox.setBounds   (c1 - 58, dY2 + 10, 116, 24);
        cloudIntervalLabel.setBounds (c1 - 46, dY2 + dDial + 1, 92, 14);

        const int c2 = dX + 2 * slotW + slotW / 2;
        cloudEngineBox.setBounds   (c2 - 54, dY2 + 10, 108, 24);
        cloudEngineLabel.setBounds (c2 - 46, dY2 + dDial + 1, 92, 14);

        const int c3 = dX + 3 * slotW + slotW / 2;
        cloudBitBox.setBounds   (c3 - 52, dY2 + 10, 104, 24);
        cloudBitLabel.setBounds (c3 - 46, dY2 + dDial + 1, 92, 14);

        const int c4 = dX + 4 * slotW + slotW / 2;
        cloudMidiLockButton.setBounds (c4 - 44, dY2 + 8, 88, 28);

        const int c5 = dX + 5 * slotW + slotW / 2;
        cloudFreezeButton.setBounds (c5 - 46, dY2 + 8, 92, 28);
    }

    // Drawer 3: DRIFT
    const int dYMid = drawerArea.getY() + 50;
    placeRowDial (dYMid, 0, 7, driftMixSlider,          driftMixLabel);
    placeRowDial (dYMid, 1, 7, driftWowRateSlider,      driftWowRateLabel);
    placeRowDial (dYMid, 2, 7, driftWowDepthSlider,     driftWowDepthLabel);
    placeRowDial (dYMid, 3, 7, driftFlutterRateSlider,  driftFlutterRateLabel);
    placeRowDial (dYMid, 4, 7, driftFlutterDepthSlider, driftFlutterDepthLabel);
    placeRowDial (dYMid, 5, 7, driftPhaseSlider,        driftPhaseLabel);
    {
        const int slotW = dW / 7;
        const int cx = dX + 6 * slotW + slotW / 2;
        driftDimBox.setBounds   (cx - 44, dYMid + 10, 88, 24);
        driftDimLabel.setBounds (cx - 44, dYMid + dDial + 1, 88, 14);
    }

    // Drawer 4: MURK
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
        const int c4 = dX + 4 * slotW + slotW / 2;
        murkSlopeBox.setBounds   (c4 - 48, dY2 + 10, 96, 24);
        murkSlopeLabel.setBounds (c4 - 44, dY2 + dDial + 1, 88, 14);
    }

    // Drawer 5: FEEDBACK & PRINT-THROUGH
    placeRowDial (dY1, 0, 5, fbMixSlider,    fbMixLabel);
    placeRowDial (dY1, 1, 5, fbDelaySlider,  fbDelayLabel);
    placeRowDial (dY1, 2, 5, fbAmountSlider, fbAmountLabel);
    placeRowDial (dY1, 3, 5, fbHpfSlider,    fbHpfLabel);
    placeRowDial (dY1, 4, 5, fbLpfSlider,    fbLpfLabel);

    placeRowDial (dY2, 0, 3, preEchoBleedSlider, preEchoBleedLabel);
    placeRowDial (dY2, 1, 3, preEchoTimeSlider,  preEchoTimeLabel);
    {
        const int slotW = dW / 3;
        const int c2 = dX + 2 * slotW + slotW / 2;
        fbPingPongButton.setBounds (c2 - 58, dY2 + 8, 116, 28);
    }

    // Drawer 6: HALF-TIME, BRAKE & VINYL SCRATCH
    placeRowDial (dY1, 0, 7, halfTimeMixSlider, halfTimeMixLabel);
    {
        const int slotW = dW / 7;
        const int c1 = dX + 1 * slotW + slotW / 2;
        halfTimeRatioBox.setBounds   (c1 - 42, dY1 + 10, 84, 24);
        halfTimeRatioLabel.setBounds (c1 - 42, dY1 + dDial + 1, 84, 14);
    }
    placeRowDial (dY1, 2, 7, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 7, glideTimeSlider,      glideTimeLabel);
    placeRowDial (dY1, 4, 7, reelMassSlider,       reelMassLabel);
    {
        const int slotW = dW / 7;
        const int c5 = dX + 5 * slotW + slotW / 2;
        halfTimeReverseButton.setBounds (c5 - 42, dY1 + 8, 84, 28);
        const int c6 = dX + 6 * slotW + slotW / 2;
        reelBrakeButton.setBounds       (c6 - 46, dY1 + 8, 92, 28);
    }

    placeRowDial (dY2, 0, 5, scratchMixSlider, scratchMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = dX + 1 * slotW + slotW / 2;
        scratchPatternBox.setBounds   (c1 - 58, dY2 + 10, 116, 24);
        scratchPatternLabel.setBounds (c1 - 48, dY2 + dDial + 1, 96, 14);

        const int c2 = dX + 2 * slotW + slotW / 2;
        scratchSyncBox.setBounds      (c2 - 50, dY2 + 10, 100, 24);
        scratchSyncLabel.setBounds    (c2 - 44, dY2 + dDial + 1, 88, 14);
    }
    placeRowDial (dY2, 3, 5, scratchRateSlider,  scratchRateLabel);
    placeRowDial (dY2, 4, 5, scratchDepthSlider, scratchDepthLabel);
}
void VoltageBloomContent::drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Centerpiece Stage: Bespoke Kanagawa Bengali Singer Portrait + Audio-Reactive Studio Overlays
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, area, vbloom::kScreenWell,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    g.saveState();
    auto inner = area.toFloat().reduced (3.0f);
    juce::Path clipPath;
    clipPath.addRoundedRectangle (inner, 5.0f);
    g.reduceClipRegion (clipPath);

    // 1. Render embedded Bengali singer portrait with subtle DRIFT parallax & SCRATCH shake
    if (singerPortrait.isValid())
    {
        const float driftAmt = static_cast<float> (driftSlider.getValue());
        const float driftOffX = smoothedDriftX * (1.2f + driftAmt * 3.0f)
                              + ((scratchActiveVisual || isDraggingReel) ? (scratchVelocityVisual * 6.0f) : 0.0f);
        const float driftOffY = smoothedDriftY * (0.8f + driftAmt * 2.0f)
                              + smoothedSagVisual * 3.5f;

        const float imgBox = static_cast<float> (std::max (area.getWidth(), area.getHeight() - 32)) + 10.0f;
        const float ix = inner.getCentreX() - imgBox * 0.5f + driftOffX;
        const float iy = inner.getY() - 6.0f + driftOffY;

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (singerPortrait, juce::Rectangle<float> (ix, iy, imgBox, imgBox),
                     juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
    }

    // 2. Subtle SAG power-rail brownout vignette (deepens corners when SAG hits hard)
    if (smoothedSagVisual > 0.02f)
    {
        juce::ColourGradient vig (juce::Colours::transparentBlack, inner.getCentreX(), inner.getCentreY() - 20.0f,
                                  vbloom::kScreenWell.withAlpha (std::clamp (smoothedSagVisual * 0.58f, 0.0f, 0.55f)),
                                  inner.getX(), inner.getBottom(), true);
        g.setGradientFill (vig);
        g.fillRect (inner);
    }

    // 3. Subtle CLOUD floating bokeh/grain motes drifting around the portrait
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    if (cloudMix > 0.03f)
    {
        for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
        {
            const float amp = grainAmp[i] * cloudMix;
            if (amp <= 0.04f)
                continue;
            const float gx = inner.getX() + 24.0f + grainPos[i] * (inner.getWidth() - 48.0f);
            const float gy = inner.getY() + 28.0f + std::fmod (static_cast<float> (i) * 53.0f + skyCloudOffset * 0.8f, inner.getHeight() - 96.0f);
            const float r  = 2.0f + amp * 3.5f;
            g.setColour ((i % 2 == 0 ? vbloom::kCrystalBlue : vbloom::kSunlitGold).withAlpha (std::clamp (amp * 0.65f, 0.10f, 0.55f)));
            g.fillEllipse (gx - r, gy - r, r * 2.0f, r * 2.0f);
        }
    }

    // 4. FREEZE crystal-blue scan-shimmer & badge
    const bool freezeOn = cloudFreezeButton.getToggleState();
    if (freezeOn)
    {
        const float scanY = inner.getY() + std::fmod (freezeShimmerPhase * 42.0f, inner.getHeight() - 44.0f);
        g.setColour (vbloom::kCrystalBlue.withAlpha (0.28f));
        g.fillRect (inner.getX(), scanY, inner.getWidth(), 3.0f);

        g.setColour (vbloom::kScreenWell.withAlpha (0.80f));
        g.fillRoundedRectangle (inner.getRight() - 68.0f, inner.getY() + 10.0f, 58.0f, 18.0f, 4.0f);
        g.setColour (vbloom::kCrystalBlue);
        g.drawRoundedRectangle (inner.getRight() - 68.0f, inner.getY() + 10.0f, 58.0f, 18.0f, 4.0f, 1.1f);
        g.setFont (sunlitLnf.makeMonoFont (8.5f, true));
        g.drawText ("FROZEN", juce::roundToInt (inner.getRight() - 68.0f), juce::roundToInt (inner.getY() + 10.0f),
                    58, 18, juce::Justification::centred);
    }

    // 5. SCRATCH sakura-rose / gold glitch flash when scrubbing
    if (scratchFlashAlpha > 0.05f || isDraggingReel)
    {
        const float a = isDraggingReel ? 0.45f : (scratchFlashAlpha * 0.35f);
        g.setColour (vbloom::kSakuraRose.withAlpha (a));
        g.fillRect (inner.getX(), inner.getCentreY() - 18.0f, inner.getWidth(), 3.0f);
        g.setColour (vbloom::kSunlitGold.withAlpha (a));
        g.fillRect (inner.getX(), inner.getCentreY() + 26.0f, inner.getWidth(), 2.0f);
    }

    // 6. Bottom Gradient Caption Bar (Preset Name, Live Motor Speed & SAG Droop Rail)
    auto footerRect = inner.removeFromBottom (44.0f);
    juce::ColourGradient footGrad (juce::Colours::transparentBlack, footerRect.getX(), footerRect.getY() - 16.0f,
                                   vbloom::kScreenWell.withAlpha (0.94f), footerRect.getX(), footerRect.getBottom(), false);
    g.setGradientFill (footGrad);
    g.fillRect (footerRect.withTop (footerRect.getY() - 16.0f));

    // Thin live SAG voltage-rail bar along bottom edge
    const float sagW = std::clamp (smoothedSagVisual, 0.0f, 1.0f) * (footerRect.getWidth() - 24.0f);
    g.setColour (vbloom::kBorderMid.withAlpha (0.6f));
    g.fillRoundedRectangle (footerRect.getX() + 12.0f, footerRect.getBottom() - 8.0f, footerRect.getWidth() - 24.0f, 3.0f, 1.5f);
    if (sagW > 1.0f)
    {
        g.setColour (vbloom::kSunlitGold);
        g.fillRoundedRectangle (footerRect.getX() + 12.0f, footerRect.getBottom() - 8.0f, sagW, 3.0f, 1.5f);
    }

    const int presetIdx = audioProcessor.getCurrentProgram();
    const juce::String pNum  = "P" + juce::String (presetIdx + 1).paddedLeft ('0', 2);
    const juce::String pName = audioProcessor.getProgramName (presetIdx).toUpperCase();
    g.setFont (sunlitLnf.makeMonoFont (9.8f, true));
    g.setColour (vbloom::kSunlitGold);
    g.drawFittedText (pNum + " // " + pName,
                      juce::Rectangle<int> (juce::roundToInt (footerRect.getX() + 12.0f),
                                            juce::roundToInt (footerRect.getY() + 12.0f), 196, 16),
                      juce::Justification::centredLeft, 1);

    const juce::String motorStr = reelBrakeButton.getToggleState()
        ? "BRAKE"
        : ((scratchActiveVisual || isDraggingReel) ? "SCRUB" : (juce::String (currentGlideRatio, 2) + "X"));
    g.setFont (sunlitLnf.makeMonoFont (8.8f, true));
    g.setColour (vbloom::kInkPrimary.withAlpha (0.85f));
    g.drawText (motorStr + "  //  " + (freezeOn ? "HOLD" : "LIVE"),
                juce::roundToInt (footerRect.getRight() - 116.0f),
                juce::roundToInt (footerRect.getY() + 12.0f), 104, 16, juce::Justification::centredRight);

    // Subtle Kanagawa corner registration ticks
    g.setColour (vbloom::kSunlitGold.withAlpha (0.45f));
    const float cLen = 10.0f;
    const float lx = inner.getX() + 7.0f, rx = inner.getRight() - 7.0f;
    const float ty = inner.getY() + 7.0f;
    g.drawLine (lx, ty, lx + cLen, ty, 1.2f);
    g.drawLine (lx, ty, lx, ty + cLen, 1.2f);
    g.drawLine (rx - cLen, ty, rx, ty, 1.2f);
    g.drawLine (rx, ty, rx, ty + cLen, 1.2f);

    g.restoreState();
}

void VoltageBloomContent::drawTelemetryStrip (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Right-Bottom Card: Horizontal Kanagawa Precision Output & Rail Droop LED Meters
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, area, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    const int x = area.getX() + 12;
    const int w = area.getWidth() - 24;
    const int y = area.getY() + 8;

    g.setFont (sunlitLnf.makeMonoFont (8.8f, true));
    g.setColour (vbloom::kInkMuted);
    g.drawText ("METERS // RAIL & OUTPUT", x, y, 160, 12, juce::Justification::centredLeft);

    const bool mixLat = latencyModeBtn.getToggleState();
    const bool midiOn = cloudMidiLockButton.getToggleState();
    g.setFont (sunlitLnf.makeMonoFont (7.8f, true));
    g.setColour (midiOn ? vbloom::kCrystalBlue : (mixLat ? vbloom::kSunlitGold : vbloom::kInkMuted));
    g.drawText (juce::String (mixLat ? "120MS" : "0MS") + (midiOn ? " · MIDI" : ""),
                x + 150, y, w - 150, 12, juce::Justification::centredRight);

    auto drawHorizLedBar = [&] (int by, const juce::String& tag, const juce::String& valStr,
                                float normVal, juce::Colour tagCol, juce::Colour barCol, bool goldPeak, bool clipFlash)
    {
        g.setFont (sunlitLnf.makeMonoFont (8.4f, true));
        g.setColour (tagCol);
        g.drawText (tag, x, by, 38, 12, juce::Justification::centredLeft);
        g.setColour (vbloom::kInkPrimary);
        g.drawText (valStr, x + w - 54, by, 54, 12, juce::Justification::centredRight);

        const int barX = x + 38;
        const int barW = w - 96;
        const int numSegs = 22;
        const float segStep = static_cast<float> (barW) / static_cast<float> (numSegs);
        const int lit = juce::roundToInt (std::clamp (normVal, 0.0f, 1.0f) * static_cast<float> (numSegs));

        for (int i = 0; i < numSegs; ++i)
        {
            juce::Colour c = vbloom::kBorderMid.withAlpha (0.55f);
            if (i < lit)
            {
                if (clipFlash && i >= numSegs - 3)
                    c = vbloom::kSakuraRose;
                else if (goldPeak && i >= numSegs - 4)
                    c = vbloom::kSunlitGold;
                else
                    c = barCol;
            }
            g.setColour (c);
            g.fillRoundedRectangle (static_cast<float> (barX) + static_cast<float> (i) * segStep,
                                    static_cast<float> (by + 2), segStep - 2.0f, 8.0f, 1.5f);
        }
    };

    const float outDb   = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    const bool  limLit  = (limiterFlashAlpha > 0.15f);
    const float sagDb   = -smoothedSagVisual * 12.0f;

    drawHorizLedBar (y + 24, limLit ? "LIM!" : "OUT",
                     outDb <= -59.0f ? "-INF" : (juce::String (outDb, 1) + " dB"),
                     outNorm, limLit ? vbloom::kSakuraRose : vbloom::kCrystalBlue,
                     vbloom::kCrystalBlue, true, limLit);

    drawHorizLedBar (y + 50, "SAG",
                     juce::String (sagDb, 1) + " dB",
                     smoothedSagVisual, vbloom::kSpringGreen,
                     vbloom::kSpringGreen, true, false);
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
    // 1. Authentic Kanagawa Matte Sumi-Ink Chassis (#1F1F28) + Subtle Anodized Grain
    g.fillAll (vbloom::kSunlitCream);
    if (paperGrainImage.isValid())
    {
        g.setTiledImageFill (paperGrainImage, 0, 0, 0.020f);
        g.fillAll();
    }

    // Subtle top chassis specular edge
    g.setColour (vbloom::kBorderDark.withAlpha (0.40f));
    g.drawLine (0.0f, 1.0f, static_cast<float> (getWidth()), 1.0f, 1.0f);

    // 2. Top Console Header Rail — Custom Geometric Lotus/Bloom Emblem + Wordmark
    {
        const float ex = 26.0f, ey = 21.0f;
        g.setColour (vbloom::kSunlitGold);
        for (int p = 0; p < 6; ++p)
        {
            const float a = static_cast<float> (p) * (juce::MathConstants<float>::twoPi / 6.0f);
            g.drawLine (ex, ey, ex + std::cos (a) * 7.5f, ey + std::sin (a) * 7.5f, 1.5f);
        }
        g.setColour (vbloom::kSakuraRose);
        g.fillEllipse (ex - 2.2f, ey - 2.2f, 4.4f, 4.4f);

        auto titleFont = sunlitLnf.makeMonoFont (12.8f, true);
        titleFont.setExtraKerningFactor (0.08f);
        g.setFont (titleFont);
        g.setColour (vbloom::kInkPrimary);
        g.drawText ("VOLTAGE BLOOM", 40, 8, 152, 16, juce::Justification::centredLeft);

        auto subFont = sunlitLnf.makeMonoFont (7.6f, true);
        subFont.setExtraKerningFactor (0.08f);
        g.setFont (subFont);
        g.setColour (vbloom::kInkMuted);
        g.drawText ("DHAKA-SPEC // VB-01", 40, 23, 152, 12, juce::Justification::centredLeft);
    }

    auto drawStatusDot = [&] (int x, int y, ActiveDrawer d)
    {
        g.setColour (getModuleLedColour (d));
        g.fillEllipse (static_cast<float> (x), static_cast<float> (y), 6.0f, 6.0f);
    };

    // 3. LEFT STAGE — CARD L1: SAG + CUSTOM ANALOG VOLTAGE-RAIL VU ARC GAUGE
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, sagCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Sag ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawStatusDot (sagCardArea.getRight() - 14, sagCardArea.getY() + 16, ActiveDrawer::Sag);
    {
        // Analog Voltage-Rail Droop VU Meter on the right half of the SAG card
        auto vuBox = juce::Rectangle<float> (static_cast<float> (sagCardArea.getX() + 136),
                                             static_cast<float> (sagCardArea.getY() + 48), 128.0f, 96.0f);
        g.setColour (vbloom::kScreenWell);
        g.fillRoundedRectangle (vuBox, 5.0f);
        g.setColour (vbloom::kBorderMid);
        g.drawRoundedRectangle (vuBox, 5.0f, 1.1f);

        const float pivX = vuBox.getCentreX();
        const float pivY = vuBox.getBottom() - 14.0f;
        const float arcR = 54.0f;

        // Curved VU scale (-12 dB on left -> 0 dB on right)
        juce::Path vuScale;
        vuScale.addCentredArc (pivX, pivY, arcR, arcR, 0.0f, -0.82f, 0.82f, true);
        g.setColour (vbloom::kBorderDark);
        g.strokePath (vuScale, juce::PathStrokeType (1.2f));

        for (int t = 0; t <= 8; ++t)
        {
            const float a = -0.82f + (static_cast<float> (t) / 8.0f) * 1.64f;
            const bool redZone = (t <= 2);
            g.setColour (redZone ? vbloom::kSakuraRose : vbloom::kInkMuted);
            g.drawLine (pivX + std::sin (a) * (arcR - 5.0f), pivY - std::cos (a) * (arcR - 5.0f),
                        pivX + std::sin (a) * (arcR + 1.0f), pivY - std::cos (a) * (arcR + 1.0f),
                        (t % 2 == 0) ? 1.4f : 0.9f);
        }

        // Live physical VU needle dipping left from 0 dB as SAG engages!
        const float needleAngle = 0.72f - std::clamp (smoothedSagVisual, 0.0f, 1.0f) * 1.48f;
        g.setColour (vbloom::kSunlitGold);
        g.drawLine (pivX, pivY, pivX + std::sin (needleAngle) * (arcR - 3.0f),
                    pivY - std::cos (needleAngle) * (arcR - 3.0f), 1.8f);
        g.setColour (vbloom::kInkPrimary);
        g.fillEllipse (pivX - 3.5f, pivY - 3.5f, 7.0f, 7.0f);

        g.setFont (sunlitLnf.makeMonoFont (8.2f, true));
        g.setColour (vbloom::kInkMuted);
        g.drawText ("RAIL VU", juce::roundToInt (vuBox.getX()), juce::roundToInt (vuBox.getY() + 6.0f),
                    juce::roundToInt (vuBox.getWidth()), 12, juce::Justification::centred);
        g.setColour (vbloom::kSunlitGold);
        g.drawText (juce::String (-smoothedSagVisual * 12.0f, 1) + " dB",
                    juce::roundToInt (vuBox.getX()), juce::roundToInt (vuBox.getBottom() - 26.0f),
                    juce::roundToInt (vuBox.getWidth()), 12, juce::Justification::centred);
    }

    // 4. LEFT STAGE — CARD L2: MURK + REAL-TIME DUAL-SLOPE FILTER CURVE PLOT
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, murkCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Murk ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawStatusDot (murkCardArea.getRight() - 14, murkCardArea.getY() + 16, ActiveDrawer::Murk);
    {
        auto plotBox = juce::Rectangle<float> (static_cast<float> (murkCardArea.getX() + 132),
                                               static_cast<float> (murkCardArea.getY() + 48), 132.0f, 96.0f);
        g.setColour (vbloom::kScreenWell);
        g.fillRoundedRectangle (plotBox, 5.0f);
        g.setColour (vbloom::kBorderMid);
        g.drawRoundedRectangle (plotBox, 5.0f, 1.1f);

        // Subtle frequency grid
        g.setColour (vbloom::kBorderMid.withAlpha (0.45f));
        for (int gx = 1; gx < 4; ++gx)
            g.drawLine (plotBox.getX() + plotBox.getWidth() * (static_cast<float> (gx) / 4.0f), plotBox.getY() + 18.0f,
                        plotBox.getX() + plotBox.getWidth() * (static_cast<float> (gx) / 4.0f), plotBox.getBottom() - 14.0f, 0.8f);

        // Live resonant 12dB / 24dB low-pass curve driven by MURK + Resonance + Slope
        const float murkVal = static_cast<float> (murkSlider.getValue());
        const float resVal  = static_cast<float> (murkResSlider.getValue());
        const bool  is24dB  = (murkSlopeBox.getSelectedId() == 2);
        const float cutNorm = std::clamp (0.82f - murkVal * 0.56f, 0.16f, 0.86f);
        const float slope   = is24dB ? 3.8f : 2.1f;

        juce::Path curve;
        const float baseLineY = plotBox.getBottom() - 18.0f;
        const float passY     = plotBox.getY() + 34.0f;
        for (int i = 0; i <= 40; ++i)
        {
            const float nx = static_cast<float> (i) / 40.0f;
            const float ratio = nx / std::max (0.05f, cutNorm);
            const float mag = 1.0f / std::sqrt (1.0f + std::pow (ratio, slope * 2.0f));
            const float peakBump = std::exp (-std::pow ((nx - cutNorm) * 11.0f, 2.0f)) * std::clamp ((resVal - 0.7f) * 0.22f, 0.0f, 0.42f);
            const float yVal = std::clamp (baseLineY - (mag + peakBump) * (baseLineY - passY), plotBox.getY() + 18.0f, baseLineY);
            const float px = plotBox.getX() + 6.0f + nx * (plotBox.getWidth() - 12.0f);
            if (i == 0) curve.startNewSubPath (px, yVal);
            else        curve.lineTo (px, yVal);
        }

        // Subtle warm fill under filter curve
        juce::Path fillPath (curve);
        fillPath.lineTo (plotBox.getRight() - 6.0f, baseLineY);
        fillPath.lineTo (plotBox.getX() + 6.0f, baseLineY);
        fillPath.closeSubPath();
        g.setColour (vbloom::kSunlitGold.withAlpha (0.14f));
        g.fillPath (fillPath);

        g.setColour (vbloom::kSunlitGold);
        g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setFont (sunlitLnf.makeMonoFont (8.0f, true));
        g.setColour (vbloom::kInkMuted);
        g.drawText (is24dB ? "LPF 24dB + SAT" : "LPF 12dB + SAT",
                    juce::roundToInt (plotBox.getX()), juce::roundToInt (plotBox.getY() + 5.0f),
                    juce::roundToInt (plotBox.getWidth()), 12, juce::Justification::centred);
    }

    // 5. CENTER SHOWCASE: BENGALI SINGER KANAGAWA PORTRAIT STAGE
    drawTapeMachineLcd (g, lcdArea);

    // 6. RIGHT STAGE — CARD R1: DUAL MODULATION DECK (CLOUD + DRIFT)
    const bool modDrawerOpen = (activeDrawer == ActiveDrawer::Cloud || activeDrawer == ActiveDrawer::Drift);
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, cloudCardArea, vbloom::kParchment,
                                                   modDrawerOpen ? vbloom::kCrystalBlue : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawStatusDot (cloudCardArea.getX() + 12, cloudCardArea.getY() + 16, ActiveDrawer::Cloud);
    drawStatusDot (cloudCardArea.getRight() - 18, cloudCardArea.getY() + 16, ActiveDrawer::Drift);
    {
        // Vertical hairline separating CLOUD & DRIFT
        const int midX = cloudCardArea.getCentreX();
        g.setColour (vbloom::kBorderMid.withAlpha (0.65f));
        g.drawLine (static_cast<float> (midX), static_cast<float> (cloudCardArea.getY() + 14),
                    static_cast<float> (midX), static_cast<float> (cloudCardArea.getBottom() - 32), 1.0f);

        // Live Dual-LFO / Grain Orbital Modulation Strip along bottom of R1
        auto modBar = juce::Rectangle<float> (static_cast<float> (cloudCardArea.getX() + 12),
                                              static_cast<float> (cloudCardArea.getBottom() - 26),
                                              static_cast<float> (cloudCardArea.getWidth() - 24), 16.0f);
        g.setColour (vbloom::kScreenWell);
        g.fillRoundedRectangle (modBar, 4.0f);

        juce::Path wave;
        const float driftDepth = 0.25f + static_cast<float> (driftSlider.getValue()) * 0.75f;
        for (int i = 0; i <= 36; ++i)
        {
            const float nx = static_cast<float> (i) / 36.0f;
            const float wy = modBar.getCentreY() + std::sin (nx * 10.0f + freezeShimmerPhase * 1.3f) * (5.0f * driftDepth);
            const float wx = modBar.getX() + 4.0f + nx * (modBar.getWidth() - 8.0f);
            if (i == 0) wave.startNewSubPath (wx, wy);
            else        wave.lineTo (wx, wy);
        }
        g.setColour (vbloom::kCrystalBlue.withAlpha (0.85f));
        g.strokePath (wave, juce::PathStrokeType (1.3f));
    }

    // 7. RIGHT STAGE — CARD R2: TRANSPORT & PERFORMANCE ROCKER KEYS
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, modeCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::HalfTime ? vbloom::kCrystalBlue : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawStatusDot (modeCardArea.getRight() - 14, modeCardArea.getY() + 10, ActiveDrawer::HalfTime);
    g.setFont (sunlitLnf.makeMonoFont (8.2f, true));
    g.setColour (vbloom::kInkMuted);
    g.drawText ("TRANSPORT // VARISPEED & SCRATCH", modeCardArea.getX() + 12, modeCardArea.getY() + 7, 220, 12, juce::Justification::centredLeft);

    // 8. RIGHT STAGE — CARD R3: METERS & STATUS
    drawTelemetryStrip (g, telemetryArea);

    // 9. FULL-WIDTH BOTTOM MASTER BUS STRIP (MIX, FBK, OUT + LIVE SIGNAL FLOW)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, peachCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Feedback ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    // Subtle warm Kanagawa gold accent bar along top edge of Master Strip
    g.setColour (vbloom::kSunlitGold.withAlpha (0.45f));
    g.fillRect (peachCardArea.getX() + 10, peachCardArea.getY() + 1, peachCardArea.getWidth() - 20, 2);

    drawStatusDot (feedbackDrawerBtn.getRight() + 8, feedbackDrawerBtn.getBounds().getCentreY() - 3, ActiveDrawer::Feedback);

    // Live Signal-Flow Breadcrumb on right half of Master Strip
    {
        const int sx = peachCardArea.getX() + 616;
        const int sy = peachCardArea.getY() + 16;
        g.setFont (sunlitLnf.makeMonoFont (8.0f, true));
        g.setColour (vbloom::kInkMuted);
        g.drawText ("SIGNAL PATH // -0.5 dBFS SAFETY LIMITER", sx, sy, 280, 12, juce::Justification::centredLeft);

        static constexpr const char* kFlow[7] = { "SAG", "HALF", "CLD", "DRF", "MRK", "FBK", "OUT" };
        for (int i = 0; i < 7; ++i)
        {
            const int bx = sx + i * 40;
            const int by = sy + 20;
            bool isEngaged = true;
            if (i == 1) isEngaged = halfTimeButton.getToggleState() || scratchButton.getToggleState();
            if (i == 2) isEngaged = cloudSlider.getValue() > 0.02;
            if (i == 5) isEngaged = feedbackSlider.getValue() > 0.02;

            g.setColour (isEngaged ? vbloom::kBevelLight : vbloom::kScreenWell);
            g.fillRoundedRectangle (static_cast<float> (bx), static_cast<float> (by), 34.0f, 20.0f, 4.0f);
            g.setColour (isEngaged ? vbloom::kBorderDark : vbloom::kBorderMid);
            g.drawRoundedRectangle (static_cast<float> (bx), static_cast<float> (by), 34.0f, 20.0f, 4.0f, 1.0f);
            g.setFont (sunlitLnf.makeMonoFont (7.6f, true));
            g.setColour (isEngaged ? vbloom::kInkPrimary : vbloom::kInkMuted);
            g.drawText (kFlow[i], bx, by, 34, 20, juce::Justification::centred);
        }
    }

    // 10. Collapsible Bottom Calibration Bay (only drawn when expanded)
    drawDrawerBay (g);

    // 11. Expandable Right-Side Dynamic Inspector Panel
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
