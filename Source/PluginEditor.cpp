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
// LabLookAndFeel
//==============================================================================
LabLookAndFeel::LabLookAndFeel()
    : monoTypefaceName (resolveCrossPlatformMonoFont())
{
    setColour (juce::ComboBox::backgroundColourId, sagcloud_ui::kChassisBg);
    setColour (juce::ComboBox::outlineColourId, sagcloud_ui::kBorder);
    setColour (juce::ComboBox::textColourId, sagcloud_ui::kTextPrimary);
    setColour (juce::ComboBox::arrowColourId, sagcloud_ui::kTextMuted);

    setColour (juce::PopupMenu::backgroundColourId, sagcloud_ui::kChassisBg);
    setColour (juce::PopupMenu::textColourId, sagcloud_ui::kTextPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, sagcloud_ui::kViolet.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, sagcloud_ui::kTextPrimary);
}

juce::Font LabLookAndFeel::makeMonoFont (float size, bool bold) const
{
    auto options = juce::FontOptions (monoTypefaceName, size, bold ? juce::Font::bold : juce::Font::plain);
    return juce::Font (options);
}

void LabLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                       int x, int y, int width, int height,
                                       float sliderPosProportional,
                                       float rotaryStartAngle,
                                       float rotaryEndAngle,
                                       juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height));
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f - 4.0f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle recessed dark interior disc
    g.setColour (juce::Colour (0xFF121219));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 2.0f,
                   (radius - 2.0f) * 2.0f, (radius - 2.0f) * 2.0f);

    // Inactive arc track (dim slate, 2px)
    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (sagcloud_ui::kTextMuted.withAlpha (0.45f));
    g.strokePath (bgArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    // Active violet arc + soft phosphor glow pass
    if (sliderPosProportional > 0.001f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, angle, true);

        g.setColour (sagcloud_ui::kViolet.withAlpha (0.18f));
        g.strokePath (valArc, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        g.setColour (sagcloud_ui::kViolet);
        g.strokePath (valArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    // Crisp pointer tick
    const float innerR = radius * 0.52f;
    const float outerR = radius - 2.0f;
    const float sinA = std::sin (angle);
    const float cosA = -std::cos (angle);

    g.setColour (sagcloud_ui::kTextPrimary);
    g.drawLine (centre.x + sinA * innerR, centre.y + cosA * innerR,
                centre.x + sinA * outerR, centre.y + cosA * outerR,
                1.8f);

    // Numeric monospace readout centered in the knob
    const bool isLarge = (radius >= 24.0f);
    g.setFont (makeMonoFont (isLarge ? 11.5f : 10.0f, false));
    g.setColour (slider.isMouseOverOrDragging() ? sagcloud_ui::kTextPrimary : sagcloud_ui::kTextPrimary.withAlpha (0.88f));

    const juce::String valueText = slider.getTextFromValue (slider.getValue());
    g.drawFittedText (valueText,
                      juce::Rectangle<int> (static_cast<int> (centre.x - radius + 3.0f),
                                            static_cast<int> (centre.y - 8.0f),
                                            static_cast<int> ((radius - 3.0f) * 2.0f),
                                            16),
                      juce::Justification::centred, 1);
}

void LabLookAndFeel::drawToggleButton (juce::Graphics& g,
                                       juce::ToggleButton& button,
                                       bool shouldDrawButtonAsHighlighted,
                                       bool /*shouldDrawButtonAsDown*/)
{
    const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    if (on)
    {
        g.setColour (sagcloud_ui::kViolet);
        g.fillRect (r);
        g.setColour (sagcloud_ui::kViolet.brighter (0.15f));
        g.drawRect (r, 1.0f);
        g.setColour (sagcloud_ui::kChassisBg);
    }
    else
    {
        g.setColour (shouldDrawButtonAsHighlighted ? juce::Colour (0xFF151520) : sagcloud_ui::kChassisBg);
        g.fillRect (r);
        g.setColour (shouldDrawButtonAsHighlighted ? sagcloud_ui::kViolet.withAlpha (0.75f) : sagcloud_ui::kBorder);
        g.drawRect (r, 1.0f);
        g.setColour (shouldDrawButtonAsHighlighted ? sagcloud_ui::kTextPrimary : sagcloud_ui::kTextMuted);
    }

    auto font = makeMonoFont (11.0f, on);
    font.setExtraKerningFactor (0.12f);
    g.setFont (font);
    g.drawFittedText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
}

void LabLookAndFeel::drawComboBox (juce::Graphics& g,
                                   int width, int height,
                                   bool /*isButtonDown*/,
                                   int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                   juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
    const bool hovered = box.isMouseOver() || box.isPopupActive();

    g.setColour (juce::Colour (0xFF111118));
    g.fillRect (r);

    g.setColour (hovered ? sagcloud_ui::kViolet : sagcloud_ui::kBorder);
    g.drawRect (r, 1.0f);

    // Minimal geometric chevron on the right
    const float cx = static_cast<float> (width) - 12.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 3.5f, cy - 1.5f);
    arrow.lineTo (cx, cy + 2.5f);
    arrow.lineTo (cx + 3.5f, cy - 1.5f);

    g.setColour (hovered ? sagcloud_ui::kViolet : sagcloud_ui::kTextMuted);
    g.strokePath (arrow, juce::PathStrokeType (1.2f));
}

void LabLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 24, box.getHeight() - 2);
    label.setFont (makeMonoFont (11.0f));
    label.setColour (juce::Label::textColourId, sagcloud_ui::kTextPrimary);
}

void LabLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (sagcloud_ui::kChassisBg);
    g.setColour (sagcloud_ui::kBorder);
    g.drawRect (0, 0, width, height, 1);
}

void LabLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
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
        g.setColour (sagcloud_ui::kBorder);
        g.fillRect (area.reduced (6, area.getHeight() / 2));
        return;
    }

    auto r = area.reduced (2, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (sagcloud_ui::kViolet.withAlpha (0.24f));
        g.fillRect (r);
        g.setColour (sagcloud_ui::kViolet);
        g.fillRect (r.removeFromLeft (2));
    }

    g.setFont (makeMonoFont (11.0f, isTicked));
    g.setColour (isTicked ? sagcloud_ui::kViolet : sagcloud_ui::kTextPrimary);
    g.drawFittedText (text, area.reduced (10, 0), juce::Justification::centredLeft, 1);
}

//==============================================================================
// SagCloudAudioProcessorEditor
//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setLookAndFeel (&labLnf);
    setSize (720, 400);

    // Preset selector in header
    const auto& presets = SagCloudAudioProcessor::getFactoryPresets();
    for (int i = 0; i < SagCloudAudioProcessor::kNumPresets; ++i)
        presetBox.addItem (presets[static_cast<size_t> (i)].name, i + 1);

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.applyPreset (idx);
    };
    addAndMakeVisible (presetBox);

    // Row 1: Primary Controls (4 large custom rotary knobs)
    setupKnob (sagSlider,   sagLabel,   "[ SAG ]", true);
    setupKnob (cloudSlider, cloudLabel, "[ CLD ]", true);
    setupKnob (driftSlider, driftLabel, "[ DRF ]", true);
    setupKnob (murkSlider,  murkLabel,  "[ MRK ]", true);

    // Row 2: Compact Utility Strip
    setupKnob (mixSlider,      mixLabel,      "[ MIX ]", false);
    setupKnob (feedbackSlider, feedbackLabel, "[ FBK ]", false);
    setupKnob (outputSlider,   outputLabel,   "[ OUT ]", false);

    halfTimeButton.setClickingTogglesState (true);
    addAndMakeVisible (halfTimeButton);

    // Bind APVTS attachments
    auto& apvts = audioProcessor.getAPVTS();
    sagAttach      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "sag",      sagSlider);
    cloudAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "cloud",    cloudSlider);
    driftAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "drift",    driftSlider);
    murkAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "murk",     murkSlider);
    mixAttach      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "mix",      mixSlider);
    feedbackAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "feedback", feedbackSlider);
    outputAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "output",   outputSlider);
    halfTimeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "halftime", halfTimeButton);

    scopeSamples.fill (0.0f);
    grainX.fill (0.5f);
    grainAmp.fill (0.0f);

    startTimerHz (45);
}

SagCloudAudioProcessorEditor::~SagCloudAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SagCloudAudioProcessorEditor::setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, bool isLarge)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f,
                                true);
    slider.setDoubleClickReturnValue (true, text == "[ OUT ]" ? 0.0 : 0.5);
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    auto font = labLnf.makeMonoFont (isLarge ? 11.0f : 10.0f, false);
    font.setExtraKerningFactor (0.14f);
    label.setFont (font);
    label.setColour (juce::Label::textColourId, sagcloud_ui::kTextPrimary.withAlpha (0.85f));
    addAndMakeVisible (label);
}

void SagCloudAudioProcessorEditor::timerCallback()
{
    audioProcessor.getScopeBuffer().copyLatestSamples (scopeSamples.data(), kScopePoints);

    const auto& tel = audioProcessor.getTelemetry();
    const float rawSag = tel.sagLevel.load (std::memory_order_relaxed);
    smoothedSagVisual = smoothedSagVisual * 0.72f + rawSag * 0.28f;

    const float rawDriftX = tel.driftX.load (std::memory_order_relaxed);
    const float rawDriftY = tel.driftY.load (std::memory_order_relaxed);
    smoothedDriftX = smoothedDriftX * 0.85f + rawDriftX * 0.15f;
    smoothedDriftY = smoothedDriftY * 0.85f + rawDriftY * 0.15f;

    for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
    {
        grainX[i] = tel.grainPos[i].load (std::memory_order_relaxed);
        grainAmp[i] = tel.grainAmp[i].load (std::memory_order_relaxed);
    }

    grainDriftPhase += 0.015f;
    if (grainDriftPhase > juce::MathConstants<float>::twoPi)
        grainDriftPhase -= juce::MathConstants<float>::twoPi;

    // Repaint only the CRT oscilloscope region for ultra-low CPU overhead
    repaint (crtArea.toNearestInt().expanded (4));
}

void SagCloudAudioProcessorEditor::resized()
{
    constexpr int pad = 16;
    constexpr int headerH = 36;

    // Header preset dropdown (right side)
    presetBox.setBounds (getWidth() - pad - 176, 7, 176, 22);

    // Top half: CRT oscilloscope (~170px tall)
    crtArea = juce::Rectangle<float> (static_cast<float> (pad),
                                      static_cast<float> (headerH + 8),
                                      static_cast<float> (getWidth() - pad * 2),
                                      170.0f);

    // Bottom half: Control deck (2 rows framed by corner brackets)
    deckArea = juce::Rectangle<float> (static_cast<float> (pad),
                                       crtArea.getBottom() + 12.0f,
                                       static_cast<float> (getWidth() - pad * 2),
                                       static_cast<float> (getHeight()) - (crtArea.getBottom() + 12.0f) - static_cast<float> (pad));

    // Row 1: 4 large primary knobs
    const int deckX = static_cast<int> (deckArea.getX()) + 16;
    const int deckW = static_cast<int> (deckArea.getWidth()) - 32;
    const int row1Y = static_cast<int> (deckArea.getY()) + 8;

    const int colW = deckW / 4;
    const int bigKnobSize = 68;

    auto placeBigKnob = [&] (int col, juce::Slider& s, juce::Label& l)
    {
        const int cx = deckX + col * colW + colW / 2;
        s.setBounds (cx - bigKnobSize / 2, row1Y, bigKnobSize, bigKnobSize);
        l.setBounds (cx - 46, row1Y + bigKnobSize - 2, 92, 16);
    };

    placeBigKnob (0, sagSlider,   sagLabel);
    placeBigKnob (1, cloudSlider, cloudLabel);
    placeBigKnob (2, driftSlider, driftLabel);
    placeBigKnob (3, murkSlider,  murkLabel);

    // Row 2: Compact utility strip ([ MIX ], [ FBK ], [ OUT ] + [ HALF-TIME ])
    const int row2Y = row1Y + bigKnobSize + 20;
    const int smallKnobSize = 44;

    auto placeSmallKnob = [&] (int col, juce::Slider& s, juce::Label& l)
    {
        const int cx = deckX + col * colW + colW / 2;
        s.setBounds (cx - smallKnobSize / 2, row2Y - 2, smallKnobSize, smallKnobSize);
        l.setBounds (cx - 42, row2Y + smallKnobSize - 4, 84, 15);
    };

    placeSmallKnob (0, mixSlider,      mixLabel);
    placeSmallKnob (1, feedbackSlider, feedbackLabel);
    placeSmallKnob (2, outputSlider,   outputLabel);

    const int btnCx = deckX + 3 * colW + colW / 2;
    halfTimeButton.setBounds (btnCx - 64, row2Y + 8, 128, 30);
}

void SagCloudAudioProcessorEditor::drawCornerBrackets (juce::Graphics& g,
                                                       juce::Rectangle<float> r,
                                                       float armLen,
                                                       juce::Colour col) const
{
    g.setColour (col);
    const float x1 = r.getX();
    const float y1 = r.getY();
    const float x2 = r.getRight();
    const float y2 = r.getBottom();

    // Top-left ┌
    g.drawLine (x1, y1, x1 + armLen, y1, 1.0f);
    g.drawLine (x1, y1, x1, y1 + armLen, 1.0f);

    // Top-right ┐
    g.drawLine (x2, y1, x2 - armLen, y1, 1.0f);
    g.drawLine (x2, y1, x2, y1 + armLen, 1.0f);

    // Bottom-left └
    g.drawLine (x1, y2, x1 + armLen, y2, 1.0f);
    g.drawLine (x1, y2, x1, y2 - armLen, 1.0f);

    // Bottom-right ┘
    g.drawLine (x2, y2, x2 - armLen, y2, 1.0f);
    g.drawLine (x2, y2, x2, y2 - armLen, 1.0f);
}

void SagCloudAudioProcessorEditor::drawCrtScope (juce::Graphics& g, juce::Rectangle<float> area) const
{
    // Recessed phosphor glass fill
    g.setColour (sagcloud_ui::kCrtBg);
    g.fillRect (area);

    // Subtle 1px inner green-tinted vignette/border
    g.setColour (sagcloud_ui::kCrtBorder);
    g.drawRect (area, 1.0f);

    auto inner = area.reduced (2.0f);
    g.saveState();
    g.reduceClipRegion (inner.toNearestInt());

    // Ultra-faint green reticle grid (8x4 divisions at 0.08 alpha)
    g.setColour (sagcloud_ui::kGreenBright.withAlpha (0.08f));
    constexpr int cols = 8;
    constexpr int rows = 4;
    for (int c = 1; c < cols; ++c)
    {
        const float gx = inner.getX() + inner.getWidth() * (static_cast<float> (c) / static_cast<float> (cols));
        g.drawLine (gx, inner.getY(), gx, inner.getBottom(), 1.0f);
    }
    for (int r = 1; r < rows; ++r)
    {
        const float gy = inner.getY() + inner.getHeight() * (static_cast<float> (r) / static_cast<float> (rows));
        g.drawLine (inner.getX(), gy, inner.getRight(), gy, 1.0f);
    }

    // Center baseline reference tick
    g.setColour (sagcloud_ui::kGreenBright.withAlpha (0.12f));
    g.drawLine (inner.getX(), inner.getCentreY(), inner.getRight(), inner.getCentreY(), 1.0f);

    // Read current visual-physics macro values
    const float cloudMix = static_cast<float> (cloudSlider.getValue());
    const float driftVal = static_cast<float> (driftSlider.getValue());
    const float murkVal  = static_cast<float> (murkSlider.getValue());

    // Cloud Grain Particles: faint green horizontal ticks/dots drifting across CRT background
    if (cloudMix > 0.01f)
    {
        for (size_t i = 0; i < sagcloud::ScopeTelemetry::kNumGrains; ++i)
        {
            const float amp = grainAmp[i];
            if (amp <= 0.01f)
                continue;

            const float normX = std::fmod (grainX[i] + 0.04f * std::sin (grainDriftPhase + static_cast<float> (i) * 1.1f) + 1.0f, 1.0f);
            const float laneY = 0.16f + 0.68f * (static_cast<float> (i) / static_cast<float> (sagcloud::ScopeTelemetry::kNumGrains - 1));
            const float px = inner.getX() + normX * inner.getWidth();
            const float py = inner.getY() + laneY * inner.getHeight();

            const float alpha = std::clamp (cloudMix * amp * 0.65f, 0.05f, 0.65f);
            const float tickW = 6.0f + amp * 12.0f * cloudMix;

            g.setColour (sagcloud_ui::kGreenBright.withAlpha (alpha * 0.35f));
            g.fillRect (px - tickW * 0.5f, py - 1.5f, tickW, 3.0f);

            g.setColour (sagcloud_ui::kGreen.withAlpha (alpha));
            g.fillRect (px - tickW * 0.35f, py - 0.5f, tickW * 0.7f, 1.0f);
        }
    }

    // Visual physics offsets:
    // - Sag pulls waveform baseline downward slightly
    // - Drift adds subtle slow horizontal/vertical wander
    const float sagPullY = smoothedSagVisual * 22.0f;
    const float driftOffY = smoothedDriftY * driftVal * 11.0f;
    const float driftOffX = smoothedDriftX * driftVal * 10.0f;

    const float baselineY = inner.getCentreY() + sagPullY + driftOffY;
    const float ampScale  = inner.getHeight() * 0.42f;

    // Build oscilloscope waveform path
    juce::Path wavePath;
    const float stepX = inner.getWidth() / static_cast<float> (kScopePoints - 1);

    for (uint32_t i = 0; i < kScopePoints; ++i)
    {
        const float px = inner.getX() + static_cast<float> (i) * stepX + driftOffX;
        const float sample = std::clamp (scopeSamples[i], -1.2f, 1.2f);
        const float py = baselineY - sample * ampScale;

        if (i == 0)
            wavePath.startNewSubPath (px, py);
        else
            wavePath.lineTo (px, py);
    }

    // Murk widens/softens the glow pass behind the phosphor trace
    const float outerGlowWidth = 5.5f + murkVal * 9.5f;
    const float midGlowWidth   = 3.0f + murkVal * 3.5f;

    g.setColour (sagcloud_ui::kViolet.withAlpha (0.10f + murkVal * 0.08f));
    g.strokePath (wavePath, juce::PathStrokeType (outerGlowWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (sagcloud_ui::kViolet.withAlpha (0.18f));
    g.strokePath (wavePath, juce::PathStrokeType (midGlowWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (sagcloud_ui::kViolet);
    g.strokePath (wavePath, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Subtle 1px horizontal CRT scanlines (#000000 at 0.18 alpha every 3px)
    g.setColour (juce::Colours::black.withAlpha (0.18f));
    for (float sy = inner.getY(); sy < inner.getBottom(); sy += 3.0f)
        g.fillRect (inner.getX(), sy, inner.getWidth(), 1.0f);

    // Muted-green SAG meter line along bottom edge of CRT when Sag engages
    if (smoothedSagVisual > 0.005f)
    {
        const float meterW = inner.getWidth() * std::clamp (smoothedSagVisual, 0.0f, 1.0f);
        const float meterY = inner.getBottom() - 3.0f;

        g.setColour (sagcloud_ui::kGreen.withAlpha (0.25f));
        g.fillRect (inner.getX(), meterY - 1.0f, meterW, 4.0f);

        g.setColour (sagcloud_ui::kGreenBright.withAlpha (0.85f));
        g.fillRect (inner.getX(), meterY, meterW, 2.0f);
    }

    // Minimal corner lab telemetry readout inside CRT
    g.setFont (labLnf.makeMonoFont (9.5f));
    g.setColour (sagcloud_ui::kGreenBright.withAlpha (0.45f));
    g.drawText ("CRT // 45HZ",
                juce::Rectangle<int> (static_cast<int> (inner.getX()) + 7,
                                      static_cast<int> (inner.getY()) + 4,
                                      100, 14),
                juce::Justification::centredLeft);

    if (smoothedSagVisual > 0.02f)
    {
        g.setColour (sagcloud_ui::kGreenBright.withAlpha (std::clamp (0.35f + smoothedSagVisual * 0.65f, 0.0f, 1.0f)));
        g.drawText ("SAG " + juce::String (juce::roundToInt (smoothedSagVisual * 100.0f)) + "%",
                    juce::Rectangle<int> (static_cast<int> (inner.getRight()) - 86,
                                          static_cast<int> (inner.getBottom()) - 18,
                                          78, 13),
                    juce::Justification::centredRight);
    }

    g.restoreState();

    // Crisp outer ┌ ┐ └ ┘ corner brackets framing the CRT
    drawCornerBrackets (g, area.expanded (2.0f), 9.0f, sagcloud_ui::kTextMuted.withAlpha (0.65f));
}

void SagCloudAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Matte charcoal outer chassis
    g.fillAll (sagcloud_ui::kChassisBg);

    // Crisp 1px outer structural border
    g.setColour (sagcloud_ui::kBorder);
    g.drawRect (getLocalBounds().toFloat().reduced (0.5f), 1.0f);

    // Header separator line (36px header)
    g.setColour (sagcloud_ui::kBorder);
    g.drawLine (0.0f, 36.0f, static_cast<float> (getWidth()), 36.0f, 1.0f);

    // Header Left: Green LED status dot + tracked-out uppercase title "SAG // CLOUD"
    const float ledX = 16.0f;
    const float ledY = 18.0f;
    g.setColour (sagcloud_ui::kGreen.withAlpha (0.28f));
    g.fillEllipse (ledX - 5.0f, ledY - 5.0f, 10.0f, 10.0f);
    g.setColour (sagcloud_ui::kGreen);
    g.fillEllipse (ledX - 2.5f, ledY - 2.5f, 5.0f, 5.0f);

    auto titleFont = labLnf.makeMonoFont (13.0f, true);
    titleFont.setExtraKerningFactor (0.18f);
    g.setFont (titleFont);
    g.setColour (sagcloud_ui::kTextPrimary);
    g.drawText ("SAG // CLOUD", 30, 0, 220, 36, juce::Justification::centredLeft);

    // Preset label next to dropdown
    auto presetLblFont = labLnf.makeMonoFont (10.0f);
    presetLblFont.setExtraKerningFactor (0.12f);
    g.setFont (presetLblFont);
    g.setColour (sagcloud_ui::kTextMuted);
    g.drawText ("PRESET", getWidth() - 16 - 176 - 62, 0, 56, 36, juce::Justification::centredRight);

    // Top Half: Live CRT Oscilloscope Screen
    drawCrtScope (g, crtArea);

    // Bottom Half: Control Deck framed by corner brackets + subtle divider between Row 1 and Row 2
    g.setColour (sagcloud_ui::kBorder.withAlpha (0.55f));
    g.drawRect (deckArea, 1.0f);
    drawCornerBrackets (g, deckArea, 9.0f, sagcloud_ui::kTextMuted.withAlpha (0.65f));

    const float rowDividerY = deckArea.getY() + 96.0f;
    g.setColour (sagcloud_ui::kBorder.withAlpha (0.6f));
    g.drawLine (deckArea.getX() + 14.0f, rowDividerY, deckArea.getRight() - 14.0f, rowDividerY, 1.0f);
}
