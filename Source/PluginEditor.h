#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>
#include <map>
#include <memory>

namespace kanagawa
{
// Kanagawa Wave Matte Palette (Zero Neon / Zero Glow)
inline const juce::Colour kSumiInk1    { 0xFF1F1F28 }; // Chassis
inline const juce::Colour kSumiInk0    { 0xFF16161D }; // Recessed panels, drawers & scope glass
inline const juce::Colour kSumiInk4    { 0xFF54546D }; // Hairline borders, ticks, reticle rings & inactive tracks
inline const juce::Colour kFujiWhite   { 0xFFDCD7BA }; // Primary text
inline const juce::Colour kFujiGray    { 0xFF727169 }; // Muted labels & tooltips
inline const juce::Colour kOniViolet   { 0xFF957FB8 }; // Dial needles & active states
inline const juce::Colour kSpringGreen { 0xFF98BB6C }; // Sweep arm, Sag meter & radar blips
inline const juce::Colour kCrystalBlue { 0xFF7E9CD8 }; // Waveform trace
inline const juce::Colour kCarpYellow  { 0xFFE6C384 }; // Latch / highlight accent
} // namespace kanagawa

class KanagawaConsoleLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    KanagawaConsoleLookAndFeel();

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

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g,
                         juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& sectionName) override;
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

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeMonoFont (11.0f); }
    juce::Font getPopupMenuFont() override { return makeMonoFont (11.0f); }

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
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    enum class ActiveDrawer
    {
        None = 0,
        Sag,
        Cloud,
        Drift,
        Murk
    };

    void timerCallback() override;

    void setupDial (juce::Slider& slider,
                    juce::Label& label,
                    const juce::String& text,
                    double defaultVal,
                    const juce::String& tooltipText,
                    bool isLarge);
    void setupDrawerButton (juce::TextButton& btn, ActiveDrawer target, const juce::String& tooltipText);
    void toggleDrawer (ActiveDrawer target);
    void updateDrawerVisibility();

    void cyclePreset (int delta);
    void saveUserPreset();
    void loadUserPreset();
    juce::File getUserPresetDirectory() const;

    void drawCornerBrackets (juce::Graphics& g, juce::Rectangle<float> r, float armLen, juce::Colour col) const;
    void drawRadarScope (juce::Graphics& g, juce::Rectangle<float> area) const;
    void drawSideTelemetry (juce::Graphics& g) const;
    void drawDrawerBay (juce::Graphics& g) const;
    void drawHoverTooltip (juce::Graphics& g) const;

    SagCloudAudioProcessor& audioProcessor;
    KanagawaConsoleLookAndFeel consoleLnf;

    // Header: Preset Browser
    juce::TextButton prevPresetBtn { "<" };
    juce::ComboBox   presetBox;
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton savePresetBtn { "SAVE" };
    juce::TextButton loadPresetBtn { "LOAD" };
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Row 1: Primary Machined Dials + Drawer Toggles
    juce::Slider sagSlider, cloudSlider, driftSlider, murkSlider;
    juce::Label  sagLabel,  cloudLabel,  driftLabel,  murkLabel;
    juce::TextButton sagDrawerBtn   { "+" };
    juce::TextButton cloudDrawerBtn { "+" };
    juce::TextButton driftDrawerBtn { "+" };
    juce::TextButton murkDrawerBtn  { "+" };

    // Row 2: Utility Strip
    juce::Slider mixSlider, feedbackSlider, outputSlider;
    juce::Label  mixLabel,  feedbackLabel,  outputLabel;
    juce::ToggleButton halfTimeButton { "HALF-TIME" };

    // Drawer: SAG Controls
    juce::Slider inputGainSlider, sagAttackSlider, sagReleaseSlider, sagPitchSlider, sagChokeSlider;
    juce::Label  inputGainLabel,  sagAttackLabel,  sagReleaseLabel,  sagPitchLabel,  sagChokeLabel;

    // Drawer: CLOUD Controls
    juce::Slider cloudSizeSlider, cloudDensitySlider, cloudSpreadSlider;
    juce::Label  cloudSizeLabel,  cloudDensityLabel,  cloudSpreadLabel, cloudIntervalLabel;
    juce::ComboBox cloudIntervalBox;
    juce::ToggleButton cloudFreezeButton { "FREEZE" };

    // Drawer: DRIFT Controls
    juce::Slider driftWowRateSlider, driftWowDepthSlider, driftFlutterRateSlider, driftFlutterDepthSlider;
    juce::Label  driftWowRateLabel,  driftWowDepthLabel,  driftFlutterRateLabel,  driftFlutterDepthLabel;

    // Drawer: MURK Controls
    juce::Slider murkCutoffSlider, murkResSlider, murkDriveSlider, murkGritSlider, murkLrOffsetSlider;
    juce::Label  murkCutoffLabel,  murkResLabel,  murkDriveLabel,  murkGritLabel,  murkLrOffsetLabel;

    // APVTS Attachments
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttach> sagAttach, cloudAttach, driftAttach, murkAttach;
    std::unique_ptr<SliderAttach> mixAttach, feedbackAttach, outputAttach;
    std::unique_ptr<ButtonAttach> halfTimeAttach;

    std::unique_ptr<SliderAttach> inputGainAttach, sagAttackAttach, sagReleaseAttach, sagPitchAttach, sagChokeAttach;
    std::unique_ptr<SliderAttach> cloudSizeAttach, cloudDensityAttach, cloudSpreadAttach;
    std::unique_ptr<ComboAttach>  cloudIntervalAttach;
    std::unique_ptr<ButtonAttach> cloudFreezeAttach;
    std::unique_ptr<SliderAttach> driftWowRateAttach, driftWowDepthAttach, driftFlutterRateAttach, driftFlutterDepthAttach;
    std::unique_ptr<SliderAttach> murkCutoffAttach, murkResAttach, murkDriveAttach, murkGritAttach, murkLrOffsetAttach;

    // Layout geometry
    static constexpr int kWidth           = 720;
    static constexpr int kCollapsedHeight = 456;
    static constexpr int kExpandedHeight  = 564;

    ActiveDrawer activeDrawer = ActiveDrawer::None;
    juce::Rectangle<float> radarArea;
    juce::Rectangle<float> deckArea;
    juce::Rectangle<float> drawerArea;

    // Live radar & scope state (updated at lightweight 30 Hz)
    static constexpr uint32_t kScopePoints = 384;
    static constexpr int kTimerHz = 30;
    std::array<float, kScopePoints> scopeSamples {};
    float smoothedSagVisual = 0.0f;
    float smoothedDriftX = 0.0f;
    float smoothedDriftY = 0.0f;

    float sweepAngle = 0.0f; // radians [0, 2pi), 0 = top (000°)
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainPos {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainAmp {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> blipBrightness {};

    // 2.0-second delayed hover tooltip state
    std::map<juce::Component*, juce::String> tooltipMap;
    juce::Component* hoveredComponent = nullptr;
    int hoverTicks = 0;
    bool tooltipVisible = false;
    juce::String activeTooltipText;
    juce::Point<int> tooltipAnchor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessorEditor)
};
