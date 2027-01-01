#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>
#include <map>
#include <memory>

namespace kanagawa
{
// Weiss-Inspired Japanese Rack x Kanagawa Wave Matte Palette (Zero Neon / Zero Glow)
inline const juce::Colour kSumiInk1     { 0xFF1F1F28 }; // Outer rack faceplate
inline const juce::Colour kSumiInk0     { 0xFF121218 }; // Recessed LCD screen cavity & calibration bays
inline const juce::Colour kInnerShadow  { 0xFF0A0A0E }; // 1px dark top/left cavity shadow
inline const juce::Colour kBottomLip    { 0xFF2D2D3A }; // 1px subtle bottom cavity lip
inline const juce::Colour kCapTop       { 0xFF2A2A37 }; // Machined aluminum encoder top gradient
inline const juce::Colour kCapBottom    { 0xFF16161D }; // Machined aluminum encoder bottom gradient
inline const juce::Colour kSumiInk4     { 0xFF54546D }; // Hairline grid rules, encoder rings & ticks
inline const juce::Colour kFujiWhite    { 0xFFDCD7BA }; // Primary crisp legends
inline const juce::Colour kFujiGray     { 0xFF727169 }; // Muted legends, sub-labels & unlit LCD pixels
inline const juce::Colour kOniViolet    { 0xFF957FB8 }; // Primary encoder indicator accent
inline const juce::Colour kSpringGreen  { 0xFF98BB6C }; // Active bitmap pixels (Radar / Sag / Status)
inline const juce::Colour kCrystalBlue  { 0xFF7E9CD8 }; // Bitmap waveform pixels
inline const juce::Colour kCarpYellow   { 0xFFE6C384 }; // Latched LED slits & peak markers
} // namespace kanagawa

class WeissRackLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    WeissRackLookAndFeel();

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

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeMonoFont (10.5f); }
    juce::Font getPopupMenuFont() override { return makeMonoFont (10.5f); }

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
        Murk,
        Feedback,
        HalfTime
    };

    void timerCallback() override;

    void buildAnodizedGrainCache();
    void rebuildLcdGridCache();

    void setupDial (juce::Slider& slider,
                    juce::Label& label,
                    const juce::String& text,
                    double defaultVal,
                    const juce::String& tooltipText,
                    bool isLarge);
    void setupDrawerButton (juce::TextButton& btn, ActiveDrawer target, const juce::String& tooltipText);
    void toggleDrawer (ActiveDrawer target);
    void updateDrawerVisibility();
    bool isTwoRowDrawer() const noexcept { return activeDrawer == ActiveDrawer::Cloud || activeDrawer == ActiveDrawer::HalfTime; }

    void cyclePreset (int delta);
    void saveUserPreset();
    void loadUserPreset();
    juce::File getUserPresetDirectory() const;

    void drawCornerBrackets (juce::Graphics& g, juce::Rectangle<float> r, float armLen, juce::Colour col) const;
    void drawHardwareScrew (juce::Graphics& g, float cx, float cy) const;
    void drawBitmapLcdDisplay (juce::Graphics& g, juce::Rectangle<int> area) const;
    void drawDrawerBay (juce::Graphics& g) const;
    void drawHoverTooltip (juce::Graphics& g) const;

    SagCloudAudioProcessor& audioProcessor;
    WeissRackLookAndFeel rackLnf;

    // Cached offscreen textures (zero allocations inside paint())
    juce::Image anodizedGrainImage;
    juce::Image lcdDotGridCache;

    // Header: BPM Input + Preset Browser
    juce::Label        bpmTitleLabel;
    juce::Label        bpmValueEditor;
    juce::ToggleButton hostBpmButton { "HOST" };
    juce::TextButton   prevPresetBtn { "<" };
    juce::ComboBox     presetBox;
    juce::TextButton   nextPresetBtn { ">" };
    juce::TextButton   savePresetBtn { "SAVE" };
    juce::TextButton   loadPresetBtn { "LOAD" };
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Row 1: Primary Machined Encoders + Drawer Toggles
    juce::Slider sagSlider, cloudSlider, driftSlider, murkSlider;
    juce::Label  sagLabel,  cloudLabel,  driftLabel,  murkLabel;
    juce::TextButton sagDrawerBtn      { "+" };
    juce::TextButton cloudDrawerBtn    { "+" };
    juce::TextButton driftDrawerBtn    { "+" };
    juce::TextButton murkDrawerBtn     { "+" };

    // Row 2: Utility Strip + Feedback / Half-Time Drawer Toggles + Broadcast Push-Buttons
    juce::Slider mixSlider, feedbackSlider, outputSlider;
    juce::Label  mixLabel,  feedbackLabel,  outputLabel;
    juce::TextButton feedbackDrawerBtn { "+" };
    juce::TextButton halfTimeDrawerBtn { "+" };
    juce::ToggleButton halfTimeButton  { "HALF-TIME" };
    juce::ToggleButton scratchButton   { "SCRATCH" };

    // Drawer 1: SAG Controls
    juce::Slider sagMixSlider, inputGainSlider, sagAttackSlider, sagReleaseSlider, sagPitchSlider, sagChokeSlider;
    juce::Label  sagMixLabel,  inputGainLabel,  sagAttackLabel,  sagReleaseLabel,  sagPitchLabel,  sagChokeLabel;

    // Drawer 2: CLOUD Controls
    juce::Slider cloudMixSlider, cloudSizeSlider, cloudDensitySlider, cloudSpreadSlider;
    juce::Slider cloudScatterSlider, cloudSmearSlider, cloudSkipSlider;
    juce::Label  cloudMixLabel,  cloudSizeLabel,  cloudDensityLabel,  cloudSpreadLabel;
    juce::Label  cloudScatterLabel, cloudSmearLabel, cloudSkipLabel, cloudIntervalLabel;
    juce::ComboBox cloudIntervalBox;
    juce::ToggleButton cloudFreezeButton { "FREEZE" };

    // Drawer 3: DRIFT Controls
    juce::Slider driftMixSlider, driftWowRateSlider, driftWowDepthSlider, driftFlutterRateSlider, driftFlutterDepthSlider, driftPhaseSlider;
    juce::Label  driftMixLabel,  driftWowRateLabel,  driftWowDepthLabel,  driftFlutterRateLabel,  driftFlutterDepthLabel,  driftPhaseLabel;

    // Drawer 4: MURK Controls
    juce::Slider murkMixSlider, murkCutoffSlider, murkResSlider, murkDriveSlider, murkGritSlider, murkLrOffsetSlider;
    juce::Label  murkMixLabel,  murkCutoffLabel,  murkResLabel,  murkDriveLabel,  murkGritLabel,  murkLrOffsetLabel;

    // Drawer 5: FEEDBACK Controls
    juce::Slider fbMixSlider, fbDelaySlider, fbAmountSlider, fbHpfSlider, fbLpfSlider;
    juce::Label  fbMixLabel,  fbDelayLabel,  fbAmountLabel,  fbHpfLabel,  fbLpfLabel;

    // Drawer 6: HALF-TIME & VINYL SCRATCH Controls
    juce::Slider halfTimeMixSlider, halfTimeWindowSlider, glideTimeSlider;
    juce::Label  halfTimeMixLabel,  halfTimeRatioLabel,   halfTimeWindowLabel, glideTimeLabel;
    juce::ComboBox halfTimeRatioBox;
    juce::ToggleButton halfTimeReverseButton { "REVERSE" };

    juce::Slider scratchMixSlider, scratchRateSlider, scratchDepthSlider;
    juce::Label  scratchMixLabel,  scratchPatternLabel, scratchSyncLabel, scratchRateLabel, scratchDepthLabel;
    juce::ComboBox scratchPatternBox, scratchSyncBox;

    // APVTS Attachments
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttach> sagAttach, cloudAttach, driftAttach, murkAttach;
    std::unique_ptr<SliderAttach> mixAttach, feedbackAttach, outputAttach;
    std::unique_ptr<ButtonAttach> halfTimeAttach, scratchTriggerAttach;

    std::unique_ptr<SliderAttach> sagMixAttach, inputGainAttach, sagAttackAttach, sagReleaseAttach, sagPitchAttach, sagChokeAttach;
    std::unique_ptr<SliderAttach> cloudMixAttach, cloudSizeAttach, cloudDensityAttach, cloudSpreadAttach;
    std::unique_ptr<SliderAttach> cloudScatterAttach, cloudSmearAttach, cloudSkipAttach;
    std::unique_ptr<ComboAttach>  cloudIntervalAttach;
    std::unique_ptr<ButtonAttach> cloudFreezeAttach;
    std::unique_ptr<SliderAttach> driftMixAttach, driftWowRateAttach, driftWowDepthAttach, driftFlutterRateAttach, driftFlutterDepthAttach, driftPhaseAttach;
    std::unique_ptr<SliderAttach> murkMixAttach, murkCutoffAttach, murkResAttach, murkDriveAttach, murkGritAttach, murkLrOffsetAttach;
    std::unique_ptr<SliderAttach> fbMixAttach, fbDelayAttach, fbAmountAttach, fbHpfAttach, fbLpfAttach;
    std::unique_ptr<SliderAttach> halfTimeMixAttach, halfTimeWindowAttach, glideTimeAttach;
    std::unique_ptr<ComboAttach>  halfTimeRatioAttach;
    std::unique_ptr<ButtonAttach> halfTimeReverseAttach;
    std::unique_ptr<SliderAttach> scratchMixAttach, scratchRateAttach, scratchDepthAttach;
    std::unique_ptr<ComboAttach>  scratchPatternAttach, scratchSyncAttach;
    std::unique_ptr<ButtonAttach> hostBpmAttach;

    // Layout geometry
    static constexpr int kWidth            = 720;
    static constexpr int kCollapsedHeight  = 472;
    static constexpr int kDrawer1RowHeight = 584;
    static constexpr int kDrawer2RowHeight = 656;

    ActiveDrawer activeDrawer = ActiveDrawer::None;
    juce::Rectangle<int>   lcdArea;
    juce::Rectangle<float> deckArea;
    juce::Rectangle<float> drawerArea;

    // Live LCD & radar telemetry (updated at lightweight 30 Hz)
    static constexpr uint32_t kScopePoints = 192;
    static constexpr int kTimerHz = 30;
    std::array<float, kScopePoints> scopeSamples {};
    float smoothedSagVisual = 0.0f;
    float smoothedOutPeak = 0.0f;
    float smoothedDriftX = 0.0f;
    float smoothedDriftY = 0.0f;
    float currentGlideRatio = 1.0f;
    bool  scratchActiveVisual = false;
    float scratchVelocityVisual = 0.0f;
    float scratchFlashAlpha = 0.0f;

    float sweepAngle = 0.0f;
    float jitterPhase = 0.0f;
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
