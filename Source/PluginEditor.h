#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>

namespace sagcloud_ui
{
// CRT Oscilloscope / Raw Lab Gear Palette
inline const juce::Colour kChassisBg     { 0xFF0D0D12 };
inline const juce::Colour kBorder        { 0xFF242430 };
inline const juce::Colour kCrtBg         { 0xFF070B08 };
inline const juce::Colour kCrtBorder     { 0xFF1A2E22 };
inline const juce::Colour kViolet        { 0xFF8B5CF6 };
inline const juce::Colour kGreen         { 0xFF22C55E };
inline const juce::Colour kGreenBright   { 0xFF4ADE80 };
inline const juce::Colour kTextPrimary   { 0xFFE5E7EB };
inline const juce::Colour kTextMuted     { 0xFF6B7280 };
} // namespace sagcloud_ui

class LabLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LabLookAndFeel();

    juce::Font makeMonoFont (float size, bool bold = false) const;

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawToggleButton (juce::Graphics& g,
                           juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics& g,
                            const juce::Rectangle<int>& area,
                            bool isSeparator,
                            bool isActive,
                            bool isHighlighted,
                            bool isTicked,
                            bool hasSubMenu,
                            const juce::String& text,
                            const juce::String& shortcutKeyText,
                            const juce::Drawable* icon,
                            const juce::Colour* textColourToUse) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeMonoFont (11.5f); }
    juce::Font getPopupMenuFont() override { return makeMonoFont (11.5f); }

private:
    juce::String monoTypefaceName;
};

class SagCloudAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit SagCloudAudioProcessorEditor (SagCloudAudioProcessor&);
    ~SagCloudAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    void drawCornerBrackets (juce::Graphics& g, juce::Rectangle<float> r, float armLen, juce::Colour col) const;
    void drawCrtScope (juce::Graphics& g, juce::Rectangle<float> area) const;
    void setupKnob (juce::Slider& slider, juce::Label& label, const juce::String& text, bool isLarge);

    SagCloudAudioProcessor& audioProcessor;
    LabLookAndFeel labLnf;

    // Header
    juce::ComboBox presetBox;

    // Row 1: Primary Controls
    juce::Slider sagSlider, cloudSlider, driftSlider, murkSlider;
    juce::Label  sagLabel,  cloudLabel,  driftLabel,  murkLabel;

    // Row 2: Utility Strip
    juce::Slider mixSlider, feedbackSlider, outputSlider;
    juce::Label  mixLabel,  feedbackLabel,  outputLabel;
    juce::ToggleButton halfTimeButton { "[ HALF-TIME ]" };

    // APVTS Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sagAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cloudAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driftAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> murkAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> feedbackAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> halfTimeAttach;

    // Layout rects
    juce::Rectangle<float> crtArea;
    juce::Rectangle<float> deckArea;

    // Live scope state (updated on 45 Hz UI timer)
    static constexpr uint32_t kScopePoints = 512;
    std::array<float, kScopePoints> scopeSamples {};
    float smoothedSagVisual = 0.0f;
    float smoothedDriftX = 0.0f;
    float smoothedDriftY = 0.0f;
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainX {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainAmp {};
    float grainDriftPhase = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessorEditor)
};
