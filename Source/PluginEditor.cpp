#include "PluginEditor.h"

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

        // Render dual English monospace + Bangla-capable font for main knob labels like "DRIFT (দোল)"
        // Drawn as 3 independent single-script drawText calls so macOS CoreText Indic split-vowel
        // shaping (e.g. ো in দোল) never drops or clips the closing ")" bracket.
        if (openParen > 0 && closeParen > openParen && ! label.isEditable())
        {
            const auto engPart    = text.substring (0, openParen) + "(";
            const auto banglaWord = text.substring (openParen + 1, closeParen);
            const auto closeStr   = juce::String (")");
            const auto baseFont   = label.getFont();
            auto engFont          = makeMonoFont (baseFont.getHeight(), true);
            auto parenFont        = makeMonoFont (baseFont.getHeight(), false);
            auto bnFont           = makeBanglaFont (baseFont.getHeight() + 1.5f);

            const float wEng   = juce::GlyphArrangement::getStringWidth (engFont,   engPart);
            const float wBn    = juce::GlyphArrangement::getStringWidth (bnFont,    banglaWord) + 2.0f;
            const float wClose = juce::GlyphArrangement::getStringWidth (parenFont, closeStr);
            const float totalW = wEng + wBn + wClose;
            const float startX = std::max (0.0f, (static_cast<float> (label.getWidth()) - totalW) * 0.5f);
            const int   h      = label.getHeight();

            const bool onPeach    = static_cast<bool> (label.getProperties().getWithDefault ("peachCard", false));
            const auto engCol     = onPeach ? vbloom::kScreenWell : label.findColour (juce::Label::textColourId);
            const auto subCol     = onPeach ? vbloom::kScreenWell.withAlpha (0.78f) : vbloom::kInkMuted;

            g.setFont (engFont);
            g.setColour (engCol);
            g.drawText (engPart, juce::roundToInt (startX), 0, juce::roundToInt (std::ceil (wEng)) + 4, h,
                        juce::Justification::centredLeft, false);

            g.setFont (bnFont);
            g.setColour (subCol);
            g.drawText (banglaWord, juce::roundToInt (startX + wEng), 0, juce::roundToInt (std::ceil (wBn)) + 10, h,
                        juce::Justification::centredLeft, false);

            g.setFont (parenFont);
            g.setColour (subCol);
            g.drawText (closeStr, juce::roundToInt (startX + wEng + wBn), 0, juce::roundToInt (std::ceil (wClose)) + 6, h,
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
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float maxR = std::max (12.0f, std::min (static_cast<float> (width), static_cast<float> (height)) * 0.5f - 2.0f);
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const bool hovered = slider.isMouseOverOrDragging();
    const bool isHero  = static_cast<bool> (slider.getProperties().getWithDefault ("heroDial", false));
    const bool onPeach = static_cast<bool> (slider.getProperties().getWithDefault ("peachCard", false));

    if (isHero)
    {
        // Dorothy "morph"-style Hero Tactile Knob: radial ticks + silver-grey cap + white bar + peach center dot
        const float tickOuter = maxR;
        const float tickInner = maxR - 5.5f;
        constexpr int kTicks = 21;
        for (int i = 0; i < kTicks; ++i)
        {
            const float norm = static_cast<float> (i) / static_cast<float> (kTicks - 1);
            const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
            const bool lit = (norm <= sliderPosProportional + 0.01f && sliderPosProportional > 0.005f);
            g.setColour (lit ? vbloom::kSunlitGold : vbloom::kBorderDark.withAlpha (0.75f));
            g.drawLine (cx + std::sin (a) * tickInner, cy - std::cos (a) * tickInner,
                        cx + std::sin (a) * tickOuter, cy - std::cos (a) * tickOuter,
                        (i % 5 == 0) ? 1.6f : 1.0f);
        }

        // Live modulation tick dot
        if (slider.getProperties().contains ("liveMod"))
        {
            const float modOffset = static_cast<float> (slider.getProperties()["liveMod"]);
            if (std::abs (modOffset) > 0.01f)
            {
                const float modNorm = std::clamp (sliderPosProportional + modOffset, 0.0f, 1.0f);
                const float ma = rotaryStartAngle + modNorm * (rotaryEndAngle - rotaryStartAngle);
                g.setColour (vbloom::kCrystalBlue);
                g.fillEllipse (cx + std::sin (ma) * (tickOuter - 2.0f) - 2.2f,
                               cy - std::cos (ma) * (tickOuter - 2.0f) - 2.2f, 4.4f, 4.4f);
            }
        }

        const float capR = maxR - 8.5f;
        // Soft shadow
        g.setColour (vbloom::kScreenWell.withAlpha (0.65f));
        g.fillEllipse (cx - capR, cy - capR + 2.0f, capR * 2.0f, capR * 2.0f);
        // Brushed silver-grey body
        g.setColour (vbloom::kKnobSilver);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        // Subtle inner machined groove
        g.setColour (vbloom::kBorderDark.withAlpha (0.50f));
        g.drawEllipse (cx - capR + 4.0f, cy - capR + 4.0f, (capR - 4.0f) * 2.0f, (capR - 4.0f) * 2.0f, 1.2f);
        if (hovered)
        {
            g.setColour (vbloom::kSunlitGold);
            g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.5f);
        }

        // Signature Dorothy thick white pointer bar spanning across cap
        const float sinA = std::sin (angle);
        const float cosA = -std::cos (angle);
        g.setColour (juce::Colour (0xFFF0F1F5));
        g.drawLine (cx - sinA * (capR * 0.82f), cy - cosA * (capR * 0.82f),
                    cx + sinA * (capR * 0.94f), cy + cosA * (capR * 0.94f), 6.5f);

        // Warm peach center cap dot
        const float dotR = capR * 0.28f;
        g.setColour (vbloom::kSunlitGold);
        g.fillEllipse (cx - dotR, cy - dotR, dotR * 2.0f, dotR * 2.0f);
        return;
    }

    if (onPeach)
    {
        // Dorothy bottom-left solid peach card mini-dials (dark #17181C circle + peach pointer)
        const float arcR = maxR - 1.5f;
        const float capR = maxR - 5.0f;

        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (vbloom::kScreenWell.withAlpha (0.28f));
        g.strokePath (bgArc, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPosProportional > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
            g.setColour (vbloom::kScreenWell);
            g.strokePath (valArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        g.setColour (vbloom::kParchment);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        if (hovered)
        {
            g.setColour (vbloom::kInkPrimary);
            g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.25f);
        }

        // Peach pointer tick
        g.setColour (vbloom::kSunlitGold);
        g.drawLine (cx + std::sin (angle) * (capR * 0.25f), cy - std::cos (angle) * (capR * 0.25f),
                    cx + std::sin (angle) * (capR * 0.88f), cy - std::cos (angle) * (capR * 0.88f), 2.2f);
        return;
    }

    // Standard Dorothy dark-card rotary dial (clean arc + matte circle + pointer + value)
    const float arcR = maxR - 1.5f;
    const float capR = maxR - 5.5f;

    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (vbloom::kBorderMid);
    g.strokePath (bgArc, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (sliderPosProportional > 0.005f)
    {
        juce::Path valArc;
        valArc.addCentredArc (cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (hovered ? vbloom::kCrystalBlue : vbloom::kSunlitGold);
        g.strokePath (valArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Live modulation dot on outer arc
    if (slider.getProperties().contains ("liveMod"))
    {
        const float modOffset = static_cast<float> (slider.getProperties()["liveMod"]);
        if (std::abs (modOffset) > 0.01f)
        {
            const float modNorm = std::clamp (sliderPosProportional + modOffset, 0.0f, 1.0f);
            const float ma = rotaryStartAngle + modNorm * (rotaryEndAngle - rotaryStartAngle);
            g.setColour (vbloom::kCrystalBlue);
            g.fillEllipse (cx + std::sin (ma) * arcR - 2.0f, cy - std::cos (ma) * arcR - 2.0f, 4.0f, 4.0f);
        }
    }

    g.setColour (vbloom::kBevelLight);
    g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (hovered ? vbloom::kSunlitGold : vbloom::kBorderDark);
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.25f);

    // Pointer tick
    g.setColour (vbloom::kInkPrimary);
    g.drawLine (cx + std::sin (angle) * (capR * 0.48f), cy - std::cos (angle) * (capR * 0.48f),
                cx + std::sin (angle) * (capR * 0.90f), cy - std::cos (angle) * (capR * 0.90f), 2.0f);

    // Clean numeric readout inside cap
    g.setFont (makeMonoFont (capR >= 22.0f ? 10.0f : 8.5f, false));
    g.setColour (vbloom::kInkPrimary);
    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (juce::roundToInt (cx - capR + 3.0f), juce::roundToInt (cy - 7.0f),
                                            juce::roundToInt ((capR - 3.0f) * 2.0f), 14),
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
    const juce::Colour accent = isBluePill ? vbloom::kCrystalBlue : vbloom::kSunlitGold;

    if (on)
    {
        drawSteppedWindow (g, b, accent, accent, accent, accent);
        g.setColour (vbloom::kScreenWell);
    }
    else
    {
        drawSteppedWindow (g, b,
                           shouldDrawButtonAsHighlighted ? vbloom::kBevelLight : vbloom::kParchment,
                           isBluePill ? vbloom::kCrystalBlue : (shouldDrawButtonAsHighlighted ? accent : vbloom::kBorderDark),
                           vbloom::kBevelLight,
                           vbloom::kBorderDark);
        g.setColour (isBluePill ? vbloom::kCrystalBlue : (shouldDrawButtonAsHighlighted ? vbloom::kInkPrimary : vbloom::kInkMuted));
    }

    auto font = makeMonoFont (10.5f, false);
    g.setFont (font);
    g.drawFittedText (button.getButtonText().toLowerCase(), b.reduced (4, 0), juce::Justification::centred, 1);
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

    // --- Primary Dorothy Bento Dials (Bangla sub-labels strictly in ()) ---
    setupDial (sagSlider,   sagLabel,   juce::String::fromUTF8 ("sag (\xe0\xa6\xad\xe0\xa6\xbe\xe0\xa6\x9f\xe0\xa6\xbe)"),   0.68,
               { "SAG", "POWER RAIL", "Dynamic power-rail droop. Loud hits dip pitch and apply soft-knee voltage choking.", "Hold Shift+Drag for 10x fine tune. Open SAG [+] for LR4 Cross-Band Starve.", 1 }, true);
    setupDial (cloudSlider, cloudLabel, juce::String::fromUTF8 ("cloud (\xe0\xa6\xae\xe0\xa7\x87\xe0\xa6\x98)"),            0.22,
               { "CLOUD", "GRANULAR", "Tonal granular halo reading a 1.0s circular buffer locked to musical intervals or MIDI.", "Open CLOUD [+] to latch MIDI Lock and play chords into RESONATE or CLOUD.", 3 }, true);
    setupDial (driftSlider, driftLabel, juce::String::fromUTF8 ("drift (\xe0\xa6\xa6\xe0\xa7\x8b\xe0\xa6\xb2)"),            0.58,
               { "DRIFT", "TAPE WOW", "Slow tape capstan wow & flutter modulating both main delay and Cloud grain heads.", "Open DRIFT [+] to engage DIM Mode I/II for Dimension-D BBD widening.", 4 }, true);
    setupDial (murkSlider,  murkLabel,  juce::String::fromUTF8 ("murk (\xe0\xa6\x9b\xe0\xa6\xbe\xe0\xa7\x9f\xe0\xa6\xbe)"), 0.62,
               { "MURK", "SAT + LPF", "Warm asymmetric tape saturation linked to a dark resonant 12/24 dB low-pass filter.", "When Cross-Band Starve is active, low hits bloom even-order harmonics here.", 5 }, true);

    sagSlider.getProperties().set ("heroDial", true);

    setupDrawerButton (sagDrawerBtn,      ActiveDrawer::Sag,      { "SAG BAY", "STAGE 01", "Calibrate Input Gain, Attack/Release, Pitch, Choke, Power Mode, and LR4 Cross-Band Starve.", "Peach ring = active; Blue ring = special mode (Diode Glue / Tube Bloom / Cross-Band Starve).", 1 });
    setupDrawerButton (cloudDrawerBtn,    ActiveDrawer::Cloud,    { "CLOUD BAY", "STAGE 03", "Shape Grain Size, Density, Scatter, Smear, Skip, Engine Mode, Vintage 10, and MIDI Lock.", "Route a MIDI track to VOLTAGE BLOOM and latch MIDI for sympathetic chords.", 3 });
    setupDrawerButton (driftDrawerBtn,    ActiveDrawer::Drift,    { "DRIFT BAY", "STAGE 04", "Fine-tune Wow/Flutter rates, L/R Phase Offset, and Dimension-D BBD chorus.", "Set Phase to 120-180 deg for wide stereo tape swimming.", 4 });
    setupDrawerButton (murkDrawerBtn,     ActiveDrawer::Murk,     { "MURK BAY", "STAGE 05", "Dial Cutoff, Resonance Q, Drive, Grit, L/R Offset, Tape Bias, Wear, and 12/24 dB Slope.", "Under-bias (<40%) gets crispy; over-bias (>65%) gets thick and dark.", 5 });
    setupDrawerButton (feedbackDrawerBtn, ActiveDrawer::Feedback, { "FEEDBACK & PRE-ECHO", "STAGE 06", "Configure Delay Tap, Amount, Ping-Pong, loop HPF/LPF haze, and Magnetic Print-Through Pre-Echo.", "Enable MIX (120ms) in header, then raise PRE-BLEED for smeared pre-echoes.", 6 });
    setupDrawerButton (halfTimeDrawerBtn, ActiveDrawer::HalfTime, { "HALF-TIME & SCRATCH", "STAGE 02", "Control Speed Ratio, Glide, Reel Brake/Mass, Reverse, and Ableton Vinyl Scratch.", "Click & drag the center halftone tape to audition manual scratching live.", 2 });

    // --- Bottom-Left Solid Peach Utility Card (mix, fbk, out) ---
    setupDial (mixSlider,      mixLabel,      juce::String::fromUTF8 ("mix (\xe0\xa6\xae\xe0\xa6\xbf\xe0\xa6\xb6\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa3)"), 0.85,
               { "MASTER MIX", "MASTER", "Global parallel dry/wet blend across the entire Voltage Bloom signal chain.", "Click the padlock beside MIX to keep your wet/dry ratio locked across presets.", 7 }, false);
    setupDial (feedbackSlider, feedbackLabel, juce::String::fromUTF8 ("fbk (\xe0\xa6\xaa\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xa4\xe0\xa6\xbf\xe0\xa6\xa7\xe0\xa7\x8d\xe0\xa6\xac\xe0\xa6\xa8\xe0\xa6\xbf)"), 0.24,
               { "FEEDBACK", "LOOP", "Feeds band-limited processed audio back before the Cloud and Murk stages.", "Combine with Ping-Pong and Cloud RESONATE for wide self-blooming tails.", 6 }, false);
    setupDial (outputSlider,   outputLabel,   juce::String::fromUTF8 ("out (\xe0\xa6\xae\xe0\xa6\xbe\xe0\xa6\xa4\xe0\xa7\x8d\xe0\xa6\xb0\xe0\xa6\xbe)"), 0.00,
               { "OUTPUT TRIM", "MASTER", "Final output level (-18 to +12 dB) feeding the -0.5 dBFS soft safety limiter.", "Click the padlock beside OUT to preserve output gain while browsing presets.", 7 }, false);

    mixSlider.getProperties().set ("peachCard", true);
    mixLabel.getProperties().set ("peachCard", true);
    feedbackSlider.getProperties().set ("peachCard", true);
    feedbackLabel.getProperties().set ("peachCard", true);
    outputSlider.getProperties().set ("peachCard", true);
    outputLabel.getProperties().set ("peachCard", true);
    mixLockBtn.getProperties().set ("peachCard", true);
    outLockBtn.getProperties().set ("peachCard", true);
    feedbackDrawerBtn.getProperties().set ("peachCard", true);
    halfTimeButton.getProperties().set ("bluePill", true);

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
    constexpr int pad = 10;
    constexpr int gap = 8;

    // Compact Dorothy Top Utility Bar (y = 7..29)
    bpmTitleLabel.setBounds  (148, 8, 24, 20);
    bpmValueEditor.setBounds (174, 8, 44, 20);
    hostBpmButton.setBounds  (222, 8, 42, 20);
    latencyModeBtn.setBounds (268, 8, 38, 20);
    slotABtn.setBounds       (312, 8, 20, 20);
    slotBBtn.setBounds       (334, 8, 20, 20);

    int rx = kBaseWidth - pad;
    infoToggleBtn.setBounds (rx - 44, 8, 44, 20); rx -= 48;
    zoomBtn.setBounds       (rx - 40, 8, 40, 20); rx -= 44;
    loadPresetBtn.setBounds (rx - 32, 8, 32, 20); rx -= 36;
    savePresetBtn.setBounds (rx - 32, 8, 32, 20); rx -= 36;
    nextPresetBtn.setBounds (rx - 18, 8, 18, 20); rx -= 20;
    presetBox.setBounds     (rx - 138, 8, 138, 20); rx -= 140;
    prevPresetBtn.setBounds (rx - 18, 8, 18, 20);

    // =========================================================================
    // DOROTHY 3-COLUMN BENTO GRID (y = 38 .. 404, 366 px tall)
    // =========================================================================
    const int topY = 38;
    const int col1X = pad;
    const int col1W = 224;
    const int col2X = col1X + col1W + gap; // 242
    const int col2W = 296;
    const int col3X = col2X + col2W + gap; // 546
    const int col3W = kBaseWidth - col3X - pad; // 224

    deckArea = juce::Rectangle<int> (pad, topY, kBaseWidth - pad * 2, 366);

    // --- LEFT COLUMN ---
    sagCardArea   = juce::Rectangle<int> (col1X, topY, col1W, 148);
    murkCardArea  = juce::Rectangle<int> (col1X, sagCardArea.getBottom() + gap, col1W, 102);
    peachCardArea = juce::Rectangle<int> (col1X, murkCardArea.getBottom() + gap, col1W, 100);

    // SAG Hero Card (large Dorothy morph-style silver dial on left, readout on right)
    sagLabel.setBounds     (sagCardArea.getX() + 10, sagCardArea.getY() + 8, 136, 18);
    sagDrawerBtn.setBounds (sagCardArea.getRight() - 42, sagCardArea.getY() + 8, 22, 16);
    sagSlider.setBounds    (sagCardArea.getX() + 14, sagCardArea.getY() + 34, 96, 96);

    // MURK Card
    murkLabel.setBounds     (murkCardArea.getX() + 10, murkCardArea.getY() + 7, 136, 18);
    murkDrawerBtn.setBounds (murkCardArea.getRight() - 42, murkCardArea.getY() + 7, 22, 16);
    murkSlider.setBounds    (murkCardArea.getX() + 16, murkCardArea.getY() + 30, 62, 62);

    // Bottom-Left Solid Warm Peach Utility Card (mix, fbk, out)
    {
        const int slotW = peachCardArea.getWidth() / 3;
        const int py = peachCardArea.getY();
        const int dialSz = 44;

        auto placePeachDial = [&] (int idx, PixelKnob& s, juce::Label& l)
        {
            const int cx = peachCardArea.getX() + idx * slotW + slotW / 2;
            s.setBounds (cx - dialSz / 2, py + 24, dialSz, dialSz);
            l.setBounds (cx - slotW / 2 - 4, py + 72, slotW + 8, 18);
        };

        placePeachDial (0, mixSlider,      mixLabel);
        placePeachDial (1, feedbackSlider, feedbackLabel);
        placePeachDial (2, outputSlider,   outputLabel);

        mixLockBtn.setBounds        (peachCardArea.getX() + 0 * slotW + slotW / 2 - 9, py + 5, 18, 15);
        feedbackDrawerBtn.setBounds (peachCardArea.getX() + 1 * slotW + slotW / 2 - 11, py + 5, 22, 15);
        outLockBtn.setBounds        (peachCardArea.getX() + 2 * slotW + slotW / 2 - 9, py + 5, 18, 15);
    }

    // --- CENTER COLUMN: HERO HALFTONE DOT-MATRIX VISUALIZER ---
    lcdArea = juce::Rectangle<int> (col2X, topY, col2W, 366);
    rebuildLcdGridCache();

    // Interactive scratch & freeze hitboxes on the center halftone canvas
    leftReelHit   = juce::Rectangle<int> (lcdArea.getX() + 40,  lcdArea.getY() + 90, 110, 150);
    rightReelHit  = juce::Rectangle<int> (lcdArea.getX() + 148, lcdArea.getY() + 110, 110, 150);
    tapeRibbonHit = juce::Rectangle<int> (lcdArea.getX() + 60,  lcdArea.getY() + 260, 176, 80);

    // --- RIGHT COLUMN ---
    cloudCardArea = juce::Rectangle<int> (col3X, topY, 116, 114);
    modeCardArea  = juce::Rectangle<int> (cloudCardArea.getRight() + gap, topY, col3W - 116 - gap, 114);
    driftCardArea = juce::Rectangle<int> (col3X, cloudCardArea.getBottom() + gap, col3W, 108);
    telemetryArea = juce::Rectangle<int> (col3X, driftCardArea.getBottom() + gap, col3W, 128);

    // CLOUD Card (top-left of right column)
    cloudLabel.setBounds     (cloudCardArea.getX() + 4, cloudCardArea.getY() + 7, 88, 18);
    cloudDrawerBtn.setBounds (cloudCardArea.getRight() - 26, cloudCardArea.getY() + 7, 20, 16);
    cloudSlider.setBounds    (cloudCardArea.getCentreX() - 32, cloudCardArea.getY() + 34, 64, 64);

    // MODES Card (stacked periwinkle & peach pills like Dorothy "voices / modes")
    halfTimeButton.setBounds    (modeCardArea.getX() + 8, modeCardArea.getY() + 10, modeCardArea.getWidth() - 16, 34);
    scratchButton.setBounds     (modeCardArea.getX() + 8, modeCardArea.getY() + 50, modeCardArea.getWidth() - 16, 34);
    halfTimeDrawerBtn.setBounds (modeCardArea.getCentreX() - 18, modeCardArea.getBottom() - 22, 36, 16);

    // DRIFT Card
    driftLabel.setBounds     (driftCardArea.getX() + 10, driftCardArea.getY() + 7, 136, 18);
    driftDrawerBtn.setBounds (driftCardArea.getRight() - 42, driftCardArea.getY() + 7, 22, 16);
    driftSlider.setBounds    (driftCardArea.getX() + 16, driftCardArea.getY() + 32, 62, 62);

    // Clickable meter hitboxes inside bottom-right telemetry card
    outBarHit = juce::Rectangle<int> (telemetryArea.getX() + 12, telemetryArea.getY() + 26, 48, 92);
    sagBarHit = juce::Rectangle<int> (telemetryArea.getX() + 66, telemetryArea.getY() + 26, 48, 92);
    mixBarHit = juce::Rectangle<int> (telemetryArea.getX() + 120, telemetryArea.getY() + 26, 94, 92);

    // --- EXPANDABLE BOTTOM CALIBRATION DRAWER (only visible when a [+] is toggled) ---
    drawerArea = juce::Rectangle<int> (pad, deckArea.getBottom() + gap, kBaseWidth - pad * 2, 164);

    // --- RIGHT-SIDE DYNAMIC INSPECTOR PANEL ---
    inspectorArea = juce::Rectangle<int> (kBaseWidth + 4, 8, kInspectorWidth - 14, getLogicalHeight() - 16);

    const int dX  = drawerArea.getX() + 12;
    const int dY1 = drawerArea.getY() + 22;
    const int dY2 = dY1 + 68;
    const int dW  = drawerArea.getWidth() - 24;
    const int dDial = 44;

    auto placeRowDial = [&] (int y, int idx, int totalCols, PixelKnob& s, juce::Label& l)
    {
        const int slotW = dW / totalCols;
        const int cx = dX + idx * slotW + slotW / 2;
        s.setBounds (cx - dDial / 2, y, dDial, dDial);
        l.setBounds (cx - 42, y + dDial + 1, 84, 14);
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
        sagPowerBox.setBounds   (c0 - 58, dY2 + 10, 116, 24);
        sagPowerLabel.setBounds (c0 - 44, dY2 + dDial + 1, 88, 14);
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
        cloudIntervalBox.setBounds   (c1 - 54, dY2 + 10, 108, 24);
        cloudIntervalLabel.setBounds (c1 - 44, dY2 + dDial + 1, 88, 14);

        const int c2 = dX + 2 * slotW + slotW / 2;
        cloudEngineBox.setBounds   (c2 - 48, dY2 + 10, 96, 24);
        cloudEngineLabel.setBounds (c2 - 44, dY2 + dDial + 1, 88, 14);

        const int c3 = dX + 3 * slotW + slotW / 2;
        cloudBitBox.setBounds   (c3 - 48, dY2 + 10, 96, 24);
        cloudBitLabel.setBounds (c3 - 44, dY2 + dDial + 1, 88, 14);

        const int c4 = dX + 4 * slotW + slotW / 2;
        cloudMidiLockButton.setBounds (c4 - 40, dY2 + 8, 80, 26);

        const int c5 = dX + 5 * slotW + slotW / 2;
        cloudFreezeButton.setBounds (c5 - 42, dY2 + 8, 84, 26);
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
        driftDimBox.setBounds   (cx - 40, dYMid + 10, 80, 24);
        driftDimLabel.setBounds (cx - 40, dYMid + dDial + 1, 80, 14);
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
        murkSlopeBox.setBounds   (c4 - 44, dY2 + 10, 88, 24);
        murkSlopeLabel.setBounds (c4 - 40, dY2 + dDial + 1, 80, 14);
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
        fbPingPongButton.setBounds (c2 - 52, dY2 + 8, 104, 28);
    }

    // Drawer 6: HALF-TIME, BRAKE & VINYL SCRATCH
    placeRowDial (dY1, 0, 7, halfTimeMixSlider, halfTimeMixLabel);
    {
        const int slotW = dW / 7;
        const int c1 = dX + 1 * slotW + slotW / 2;
        halfTimeRatioBox.setBounds   (c1 - 38, dY1 + 10, 76, 24);
        halfTimeRatioLabel.setBounds (c1 - 38, dY1 + dDial + 1, 76, 14);
    }
    placeRowDial (dY1, 2, 7, halfTimeWindowSlider, halfTimeWindowLabel);
    placeRowDial (dY1, 3, 7, glideTimeSlider,      glideTimeLabel);
    placeRowDial (dY1, 4, 7, reelMassSlider,       reelMassLabel);
    {
        const int slotW = dW / 7;
        const int c5 = dX + 5 * slotW + slotW / 2;
        halfTimeReverseButton.setBounds (c5 - 38, dY1 + 8, 76, 26);
        const int c6 = dX + 6 * slotW + slotW / 2;
        reelBrakeButton.setBounds       (c6 - 42, dY1 + 8, 84, 26);
    }

    placeRowDial (dY2, 0, 5, scratchMixSlider, scratchMixLabel);
    {
        const int slotW = dW / 5;
        const int c1 = dX + 1 * slotW + slotW / 2;
        scratchPatternBox.setBounds   (c1 - 54, dY2 + 10, 108, 24);
        scratchPatternLabel.setBounds (c1 - 44, dY2 + dDial + 1, 88, 14);

        const int c2 = dX + 2 * slotW + slotW / 2;
        scratchSyncBox.setBounds      (c2 - 46, dY2 + 10, 92, 24);
        scratchSyncLabel.setBounds    (c2 - 40, dY2 + dDial + 1, 80, 14);
    }
    placeRowDial (dY2, 3, 5, scratchRateSlider,  scratchRateLabel);
    placeRowDial (dY2, 4, 5, scratchDepthSlider, scratchDepthLabel);
}
void VoltageBloomContent::drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Dorothy by Bloops Hero Centerpiece: High-Contrast Halftone Dot-Matrix Visualizer
    // Renders our 45-degree buried cassette + spinning reels + drifting clouds + audio bloom
    // as a monochrome silver-white / warm-peach / periwinkle halftone dot matrix on pure black.
    g.setColour (vbloom::kScreenWell);
    g.fillRoundedRectangle (area.toFloat(), 6.0f);

    g.saveState();
    juce::Path clipPath;
    clipPath.addRoundedRectangle (area.toFloat().reduced (2.0f), 5.0f);
    g.reduceClipRegion (clipPath);

    constexpr int kCell = 7; // Crisp halftone pitch (~41 x 51 dots)
    const int cols = (area.getWidth() - 8) / kCell;
    const int rows = (area.getHeight() - 8) / kCell;
    const float x0 = static_cast<float> (area.getX() + (area.getWidth()  - cols * kCell) / 2);
    const float y0 = static_cast<float> (area.getY() + (area.getHeight() - rows * kCell) / 2);

    const float cxTape = static_cast<float> (cols) * 0.50f;
    const float cyTape = static_cast<float> (rows) * 0.56f;
    const float kInvSqrt2 = 0.70710678f;

    const float wearAmt   = static_cast<float> (murkWearSlider.getValue());
    const float cloudMix  = static_cast<float> (cloudSlider.getValue());
    const bool  freezeOn  = cloudFreezeButton.getToggleState();
    const float audioGlow = std::clamp (smoothedOutPeak * 1.4f, 0.0f, 1.0f);

    for (int r = 0; r < rows; ++r)
    {
        const float nr = static_cast<float> (r) / static_cast<float> (std::max (1, rows - 1));
        for (int c = 0; c < cols; ++c)
        {
            const float nc = static_cast<float> (c) / static_cast<float> (std::max (1, cols - 1));

            // 1. Atmospheric halftone sky + drifting soft cloud bands
            float lum = 0.14f + 0.24f * (1.0f - nr);
            const float driftPhase = skyCloudOffset * 0.06f;
            const float cloudWave = std::sin (nc * 6.5f + driftPhase) * std::cos (nr * 4.8f - driftPhase * 0.3f);
            if (nr < 0.62f && cloudWave > 0.15f)
                lum += (cloudWave - 0.15f) * 0.52f;

            // Soft moon/halo bloom behind upper-left
            const float dMoon = std::hypot (nc - 0.22f, nr - 0.20f);
            if (dMoon < 0.28f)
                lum += (0.28f - dMoon) * 1.75f;

            // Subtle audio-reactive ripple aura expanding from center
            const float dCenter = std::hypot (nc - 0.50f, nr - 0.54f);
            lum += audioGlow * 0.22f * std::max (0.0f, 0.5f + 0.5f * std::sin (dCenter * 22.0f - freezeShimmerPhase * 1.5f));

            bool isPeachTint = false;
            bool isBlueTint  = false;

            // 2. 45-degree inclined buried cassette monolith in halftone relief
            const float dx = static_cast<float> (c) - cxTape;
            const float dy = static_cast<float> (r) - cyTape;
            const float u  = (dx + dy) * kInvSqrt2; // length axis along 45 deg
            const float v  = (dy - dx) * kInvSqrt2; // height axis

            const float groundRow = static_cast<float> (rows) * 0.68f
                                  + std::sin (nc * 7.0f) * 1.8f;

            if (std::abs (u) <= 13.5f && std::abs (v) <= 8.2f && static_cast<float> (r) <= groundRow + 1.5f)
            {
                // Cassette outer shell highlight (bright crisp halftone dots)
                lum = 0.86f;
                if (std::abs (u) > 12.2f || std::abs (v) > 7.1f)
                    lum = 0.18f; // crisp dark outline around 45-deg shell
                else if (v >= -2.5f && v <= 4.0f && std::abs (u) <= 9.6f)
                {
                    // Dark recessed cassette window
                    lum = 0.14f;
                    if (freezeOn && std::abs (v - 0.8f) < 1.1f)
                    {
                        lum = 0.78f;
                        isBlueTint = true;
                    }

                    // Dual spinning reels tilted along 45 deg
                    for (int ri = 0; ri < 2; ++ri)
                    {
                        const float rcx = (ri == 0) ? -5.3f : 5.3f;
                        const float rx = u - rcx;
                        const float ry = v - 0.8f;
                        const float rd = std::hypot (rx, ry);
                        if (rd <= 3.3f)
                        {
                            if (rd <= 1.1f)
                            {
                                lum = 0.96f;
                                isPeachTint = true;
                            }
                            else
                            {
                                const float ang = std::atan2 (ry, rx) - (reelAngle + static_cast<float> (ri) * 0.6f);
                                const float spoke = std::abs (std::sin (ang * 1.5f));
                                lum = (spoke > 0.78f) ? 0.92f : 0.28f;
                                if (isDraggingReel || scratchActiveVisual)
                                    isPeachTint = true;
                            }
                        }
                    }
                }
                else if (v < -4.2f && std::abs (u) < 10.5f)
                {
                    // Warm peach cassette label band
                    lum = 0.76f;
                    isPeachTint = true;
                }

                // Weathered cracks across the 45-deg shell (darken or flash peach with wear/sag)
                const bool crack = (std::abs (u + 8.5f - v * 0.5f) < 0.65f && v < -1.0f)
                                || (std::abs (u - 6.0f + v * 0.6f) < 0.60f && v < 2.0f);
                if (crack)
                {
                    lum = (wearAmt > 0.15f && smoothedSagVisual > 0.18f) ? 0.95f : 0.08f;
                    isPeachTint = (wearAmt > 0.15f && smoothedSagVisual > 0.18f);
                }
            }

            // 3. Buried wasteland foreground horizon (darker high-contrast halftone earth)
            if (static_cast<float> (r) > groundRow)
            {
                const float depth = (static_cast<float> (r) - groundRow) / static_cast<float> (rows) * 3.0f;
                lum = std::max (0.06f, 0.36f - depth * 0.32f);
                if (((c * 7 + r * 3) % 11) == 0)
                    lum += 0.20f; // subtle rubble texture dots
            }

            // 4. Subtle peach/periwinkle bloom tint from live SAG & CLOUD
            if (! isPeachTint && ! isBlueTint)
            {
                if (smoothedSagVisual > 0.15f && nr > 0.50f && ((c + r) & 3) == 0)
                    isPeachTint = true;
                else if (cloudMix > 0.25f && nr < 0.45f && ((c * 3 + r) % 7) == 0)
                    isBlueTint = true;
            }

            lum = std::clamp (lum, 0.05f, 1.0f);

            // Halftone dot size scales with luminance (classic Dorothy dot-matrix print look!)
            const float dotSize = 1.1f + lum * (static_cast<float> (kCell) - 2.1f);
            const float px = x0 + static_cast<float> (c * kCell) + (static_cast<float> (kCell) - dotSize) * 0.5f;
            const float py = y0 + static_cast<float> (r * kCell) + (static_cast<float> (kCell) - dotSize) * 0.5f;

            juce::Colour dotCol = vbloom::kInkPrimary.withAlpha (0.28f + lum * 0.72f);
            if (isPeachTint)
                dotCol = vbloom::kSunlitGold.withAlpha (0.45f + lum * 0.55f);
            else if (isBlueTint)
                dotCol = vbloom::kCrystalBlue.withAlpha (0.45f + lum * 0.55f);

            g.setColour (dotCol);
            g.fillRoundedRectangle (px, py, dotSize, dotSize, dotSize * 0.35f);
        }
    }

    // Crisp outer border
    g.restoreState();
    g.setColour (vbloom::kBorderDark);
    g.drawRoundedRectangle (area.toFloat().reduced (0.75f), 6.0f, 1.35f);
}

void VoltageBloomContent::drawTelemetryStrip (juce::Graphics& g, juce::Rectangle<int> area) const
{
    // Dorothy "repeats"-style Twin Vertical Segmented Bar Meter Card
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, area, vbloom::kParchment,
                                                   vbloom::kBorderDark, vbloom::kBevelLight, vbloom::kInkPrimary);

    const int x = area.getX() + 10;
    const int y = area.getY() + 8;

    // Header: "levels" + hollow status ring
    g.setFont (sunlitLnf.makeMonoFont (11.0f, false));
    g.setColour (vbloom::kInkMuted);
    g.drawText ("levels", x, y, 70, 14, juce::Justification::centredLeft);

    const bool limLit = (limiterFlashAlpha > 0.15f);
    g.setColour (limLit ? vbloom::kSunlitGold : vbloom::kBorderDark);
    g.drawEllipse (static_cast<float> (area.getRight() - 16), static_cast<float> (y + 3), 7.0f, 7.0f, 1.25f);

    // Twin vertical segmented bars: LEFT = OUT (periwinkle blue), RIGHT = SAG (warm peach)
    auto drawVerticalBar = [&] (int bx, int by, int numSegs, float normVal, juce::Colour litCol, const char* tag)
    {
        g.setFont (sunlitLnf.makeMonoFont (8.5f, false));
        g.setColour (vbloom::kInkMuted);
        g.drawText (tag, bx - 4, by - 12, 32, 11, juce::Justification::centred);

        const int lit = juce::roundToInt (std::clamp (normVal, 0.0f, 1.0f) * static_cast<float> (numSegs));
        for (int i = 0; i < numSegs; ++i)
        {
            const int segIdxFromBottom = (numSegs - 1) - i;
            const bool active = (segIdxFromBottom < lit);
            g.setColour (active ? litCol : vbloom::kBorderMid);
            g.fillRoundedRectangle (static_cast<float> (bx), static_cast<float> (by + i * 7), 22.0f, 3.5f, 1.2f);
        }
    };

    const float outDb   = (smoothedOutPeak > 0.0001f) ? (20.0f * std::log10 (smoothedOutPeak)) : -60.0f;
    const float outNorm = std::clamp ((outDb + 48.0f) / 48.0f, 0.0f, 1.0f);
    const float sagDb   = -smoothedSagVisual * 12.0f;

    drawVerticalBar (x + 6,  y + 30, 11, outNorm, limLit ? vbloom::kSunlitGold : vbloom::kCrystalBlue, "out");
    drawVerticalBar (x + 44, y + 30, 11, smoothedSagVisual, vbloom::kSunlitGold, "sag");

    // Right side numeric readouts & status (preset, out dB, sag dB, lat/midi)
    const int rx = x + 84;
    const int rw = area.getRight() - rx - 10;

    g.setFont (sunlitLnf.makeMonoFont (10.0f, false));
    g.setColour (limLit ? vbloom::kSunlitGold : vbloom::kCrystalBlue);
    g.drawText (outDb <= -59.0f ? "-inf" : (juce::String (outDb, 1) + " dB"), rx, y + 26, rw, 15, juce::Justification::centredRight);

    g.setColour (vbloom::kSunlitGold);
    g.drawText (juce::String (sagDb, 1) + " dB", rx, y + 44, rw, 15, juce::Justification::centredRight);

    const int presetIdx = audioProcessor.getCurrentProgram();
    g.setFont (sunlitLnf.makeMonoFont (9.0f, false));
    g.setColour (vbloom::kInkPrimary);
    g.drawFittedText (audioProcessor.getProgramName (presetIdx).toLowerCase(),
                      juce::Rectangle<int> (rx, y + 66, rw, 14),
                      juce::Justification::centredRight, 1);

    g.setFont (sunlitLnf.makeMonoFont (8.2f, false));
    const bool midiOn = cloudMidiLockButton.getToggleState();
    const bool mixLat = latencyModeBtn.getToggleState();
    g.setColour (mixLat ? vbloom::kSunlitGold : vbloom::kInkMuted);
    g.drawText (mixLat ? "120ms mix" : "0ms trk", rx, y + 84, rw, 13, juce::Justification::centredRight);
    g.setColour (midiOn ? vbloom::kCrystalBlue : vbloom::kInkMuted);
    g.drawText (midiOn ? "midi lock" : "midi off", rx, y + 98, rw, 13, juce::Justification::centredRight);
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
    // 1. Matte Charcoal Dorothy Chassis (#1D1E22)
    g.fillAll (vbloom::kSunlitCream);

    // 2. Clean Minimal Top Header Bar (y = 0 .. 34)
    auto titleFont = sunlitLnf.makeMonoFont (13.0f, false);
    g.setFont (titleFont);
    g.setColour (vbloom::kInkPrimary);
    g.drawText ("voltage bloom", 12, 7, 108, 20, juce::Justification::centredLeft);

    g.setFont (sunlitLnf.makeMonoFont (8.5f, false));
    g.setColour (vbloom::kInkMuted);
    g.drawText ("vb-01", 112, 9, 34, 18, juce::Justification::centredLeft);

    auto drawCardStatusRing = [&] (juce::Rectangle<int> card, ActiveDrawer d)
    {
        const juce::Colour ringCol = getModuleLedColour (d);
        g.setColour (ringCol);
        g.drawEllipse (static_cast<float> (card.getRight() - 15), static_cast<float> (card.getY() + 11), 7.0f, 7.0f, 1.3f);
    };

    // 3. LEFT COLUMN CARDS
    // Card L1: SAG (warm peach border when expanded)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, sagCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Sag ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawCardStatusRing (sagCardArea, ActiveDrawer::Sag);
    {
        // Right side of SAG card: large peach numeric readout + Dorothy-style smooth envelope curve
        const int rx = sagCardArea.getX() + 118;
        const int ry = sagCardArea.getY() + 38;
        g.setFont (sunlitLnf.makeMonoFont (19.0f, false));
        g.setColour (vbloom::kSunlitGold);
        g.drawText (juce::String (juce::roundToInt (sagSlider.getValue() * 100.0)) + "%",
                    rx, ry, 92, 24, juce::Justification::centredRight);

        g.setFont (sunlitLnf.makeMonoFont (9.0f, false));
        g.setColour (vbloom::kInkMuted);
        g.drawText ("droop " + juce::String (-smoothedSagVisual * 12.0f, 1) + " dB",
                    rx, ry + 26, 92, 14, juce::Justification::centredRight);

        // Minimalist envelope / sag dip curve vector icon (Dorothy "smth" homage)
        juce::Path env;
        const float ex = static_cast<float> (rx + 18);
        const float ey = static_cast<float> (ry + 68);
        env.startNewSubPath (ex, ey);
        env.cubicTo (ex + 16.0f, ey, ex + 18.0f, ey - 20.0f, ex + 34.0f, ey - 18.0f);
        env.cubicTo (ex + 46.0f, ey - 16.0f, ex + 50.0f, ey - 4.0f + smoothedSagVisual * 8.0f, ex + 70.0f, ey - 2.0f);
        g.setColour (vbloom::kSunlitGold.withAlpha (0.85f));
        g.strokePath (env, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Card L2: MURK
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, murkCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Murk ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawCardStatusRing (murkCardArea, ActiveDrawer::Murk);
    {
        const int rx = murkCardArea.getX() + 92;
        const int ry = murkCardArea.getY() + 34;
        g.setFont (sunlitLnf.makeMonoFont (17.0f, false));
        g.setColour (vbloom::kSunlitGold);
        g.drawText (juce::String (juce::roundToInt (murkSlider.getValue() * 100.0)) + "%",
                    rx, ry, 118, 22, juce::Justification::centredRight);

        // Minimalist LPF slope vector icon
        juce::Path lpf;
        const float fx = static_cast<float> (rx + 40);
        const float fy = static_cast<float> (ry + 44);
        const float cutX = fx + 14.0f + static_cast<float> (1.0 - murkSlider.getValue()) * 32.0f;
        lpf.startNewSubPath (fx, fy - 14.0f);
        lpf.lineTo (cutX, fy - 14.0f);
        lpf.quadraticTo (cutX + 10.0f, fy - 14.0f, cutX + 18.0f, fy);
        g.setColour (vbloom::kInkMuted);
        g.strokePath (lpf, juce::PathStrokeType (1.5f));
    }

    // Card L3: Signature Dorothy Solid Warm Peach Utility Card (#D99B84)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, peachCardArea, vbloom::kSunlitGold,
                                                   activeDrawer == ActiveDrawer::Feedback ? vbloom::kInkPrimary : vbloom::kSunlitGold,
                                                   vbloom::kSunlitGold, vbloom::kSunlitGold);

    // 4. CENTER COLUMN: HERO HALFTONE DOT-MATRIX VISUALIZER
    drawTapeMachineLcd (g, lcdArea);

    // 5. RIGHT COLUMN CARDS
    // Card R1: CLOUD
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, cloudCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Cloud ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    // Card R2: MODES (Half-Time & Scratch Pills)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, modeCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::HalfTime ? vbloom::kCrystalBlue : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);

    // Card R3: DRIFT (with Dorothy 3D wireframe cube/wobble homage icon!)
    SunlitParchmentLookAndFeel::drawSteppedWindow (g, driftCardArea, vbloom::kParchment,
                                                   activeDrawer == ActiveDrawer::Drift ? vbloom::kSunlitGold : vbloom::kBorderDark,
                                                   vbloom::kBevelLight, vbloom::kInkPrimary);
    drawCardStatusRing (driftCardArea, ActiveDrawer::Drift);
    {
        const int rx = driftCardArea.getX() + 92;
        const int ry = driftCardArea.getY() + 34;

        // 3D wireframe cube icon gently tilting with DRIFT LFO (Dorothy "wobble/size" homage)
        const float wob = smoothedDriftX * 4.5f;
        const float bx = static_cast<float> (rx + 12);
        const float by = static_cast<float> (ry + 16);
        g.setColour (vbloom::kBorderDark);
        g.drawRect (bx, by, 24.0f, 18.0f, 1.2f);
        g.setColour (vbloom::kInkMuted);
        g.drawRect (bx + 8.0f + wob, by - 7.0f, 24.0f, 18.0f, 1.2f);
        g.drawLine (bx, by, bx + 8.0f + wob, by - 7.0f, 1.1f);
        g.drawLine (bx + 24.0f, by, bx + 32.0f + wob, by - 7.0f, 1.1f);
        g.drawLine (bx, by + 18.0f, bx + 8.0f + wob, by + 11.0f, 1.1f);
        g.drawLine (bx + 24.0f, by + 18.0f, bx + 32.0f + wob, by + 11.0f, 1.1f);

        g.setFont (sunlitLnf.makeMonoFont (17.0f, false));
        g.setColour (vbloom::kSunlitGold);
        g.drawText (juce::String (juce::roundToInt (driftSlider.getValue() * 100.0)) + "%",
                    rx + 46, ry + 8, 72, 22, juce::Justification::centredRight);
    }

    // Card R4: LEVELS / TWIN VERTICAL METERS
    drawTelemetryStrip (g, telemetryArea);

    // 6. Collapsible Bottom Calibration Bay (only drawn when expanded)
    drawDrawerBay (g);

    // 7. Expandable Right-Side Dynamic Inspector Panel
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
