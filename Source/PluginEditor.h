#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>
#include <map>
#include <memory>

namespace vbloom
{
// Sunlit Japanese Parchment & Cream Hardware Palette (Zero Neon / Zero Dominant Violet)
inline const juce::Colour kSunlitCream   { 0xFFE8E1C8 }; // Outer chassis / dominant faceplate
inline const juce::Colour kParchment     { 0xFFF2ECDA }; // Secondary window / drawer fill & dial highlight
inline const juce::Colour kBevelLight    { 0xFFFAF6EA }; // Crisp top bevel highlights
inline const juce::Colour kCapShadow     { 0xFFCFC6AA }; // Dial cap bottom-right shadow
inline const juce::Colour kBorderDark    { 0xFF5C594E }; // Primary stepped outer borders & hairlines
inline const juce::Colour kBorderMid     { 0xFF8A8575 }; // Secondary ticks & grid dividers
inline const juce::Colour kInkPrimary    { 0xFF1F1F28 }; // Primary faceplate typography, needles & icons
inline const juce::Colour kInkMuted      { 0xFF6E6A5E }; // Muted text & Japanese sub-labels

// Recessed Contrast Screen Well (Tape Machine LCD & [ ? INFO ] Inspector)
inline const juce::Colour kScreenWell    { 0xFF181820 }; // Dark recessed LCD & inspector interior
inline const juce::Colour kScreenShadow  { 0xFF101016 }; // 1px dark top/left inner shadow
inline const juce::Colour kScreenLip     { 0xFF2D2D3A }; // 1px subtle bottom lip
inline const juce::Colour kScreenFrame   { 0xFF54546D }; // Stepped inner screen frame
inline const juce::Colour kScreenText    { 0xFFDCD7BA }; // Crisp parchment text inside dark wells
inline const juce::Colour kScreenMuted   { 0xFF727169 }; // Muted text & unlit LCD pixels

// Accents (Sunlit Gold, Spring Green, Crystal Blue)
inline const juce::Colour kSpringGreen   { 0xFF98BB6C }; // Tape loop shimmer, SAG bars & active stage
inline const juce::Colour kCrystalBlue   { 0xFF7E9CD8 }; // Stepped waveform trace & MIX bar
inline const juce::Colour kSunlitGold    { 0xFFE6C384 }; // Latched buttons, cursor ▸, scratch spark & peak
inline const juce::Colour kDeepGold      { 0xFFD4A94E }; // Active encoder progress arc on cream faceplate
} // namespace vbloom

struct InspectorEntry
{
    juce::String title;
    juce::String jpSub;
    juce::String description;
    juce::String tip;
    int stageIndex = -1; // 0:IN, 1:SAG, 2:HALF, 3:CLOUD, 4:DRIFT, 5:MURK, 6:FBK, 7:OUT
};

class SunlitParchmentLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    SunlitParchmentLookAndFeel();

    juce::Font makeMonoFont (float size, bool bold = false) const;

    static void drawSteppedWindow (juce::Graphics& g,
                                   juce::Rectangle<int> bounds,
                                   juce::Colour fillCol,
                                   juce::Colour outerBorderCol,
                                   juce::Colour innerFrameCol,
                                   juce::Colour cornerCol);
    static void drawPixelCursor (juce::Graphics& g, int x, int y, juce::Colour col);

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

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeMonoFont (10.0f, true); }
    juce::Font getPopupMenuFont() override { return makeMonoFont (10.0f, false); }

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
    void mouseDown (const juce::MouseEvent& event) override;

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

    void buildPaperGrainCache();
    void rebuildLcdGridCache();
    void updateEditorDimensions();

    void registerInspector (juce::Component* comp, const InspectorEntry& entry);
    void selectInspectedComponent (juce::Component* comp);
    juce::String getLiveValueString (juce::Component* comp) const;

    void setupDial (juce::Slider& slider,
                    juce::Label& label,
                    const juce::String& text,
                    double defaultVal,
                    const InspectorEntry& info,
                    bool isLarge);
    void setupDrawerButton (juce::TextButton& btn, ActiveDrawer target, const InspectorEntry& info);
    void toggleDrawer (ActiveDrawer target);
    void updateDrawerVisibility();
    bool isTwoRowDrawer() const noexcept
    {
        return activeDrawer == ActiveDrawer::Cloud
            || activeDrawer == ActiveDrawer::Murk
            || activeDrawer == ActiveDrawer::HalfTime;
    }

    void cyclePreset (int delta);
    void saveUserPreset();
    void loadUserPreset();
    juce::File getUserPresetDirectory() const;

    void drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const;
    void drawDrawerBay (juce::Graphics& g) const;
    void drawInspectorPanel (juce::Graphics& g) const;

    SagCloudAudioProcessor& audioProcessor;
    SunlitParchmentLookAndFeel sunlitLnf;

    // Pre-rendered offscreen pixel textures (zero allocations inside paint())
    juce::Image paperGrainImage;
    juce::Image lcdDotGridCache;

    // Header: BPM Input + Preset Browser + [ ? INFO ] Inspector Toggle
    juce::Label        bpmTitleLabel;
    juce::Label        bpmValueEditor;
    juce::ToggleButton hostBpmButton { "HOST" };
    juce::TextButton   prevPresetBtn { "<" };
    juce::ComboBox     presetBox;
    juce::TextButton   nextPresetBtn { ">" };
    juce::TextButton   savePresetBtn { "SAVE" };
    juce::TextButton   loadPresetBtn { "LOAD" };
    juce::TextButton   infoToggleBtn { "? INFO" };
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Row 1: Primary Bitmap Hardware Dials + Drawer Toggles
    juce::Slider sagSlider, cloudSlider, driftSlider, murkSlider;
    juce::Label  sagLabel,  cloudLabel,  driftLabel,  murkLabel;
    juce::TextButton sagDrawerBtn      { "+" };
    juce::TextButton cloudDrawerBtn    { "+" };
    juce::TextButton driftDrawerBtn    { "+" };
    juce::TextButton murkDrawerBtn     { "+" };

    // Row 2: Utility Strip + Feedback / Half-Time Drawer Toggles + Command Buttons
    juce::Slider mixSlider, feedbackSlider, outputSlider;
    juce::Label  mixLabel,  feedbackLabel,  outputLabel;
    juce::TextButton feedbackDrawerBtn { "+" };
    juce::TextButton halfTimeDrawerBtn { "+" };
    juce::ToggleButton halfTimeButton  { "HALF-TIME" };
    juce::ToggleButton scratchButton   { "SCRATCH" };

    // Drawer 1: SAG Controls (6 dials + Power Mode ComboBox)
    juce::Slider sagMixSlider, inputGainSlider, sagAttackSlider, sagReleaseSlider, sagPitchSlider, sagChokeSlider;
    juce::Label  sagMixLabel,  inputGainLabel,  sagAttackLabel,  sagReleaseLabel,  sagPitchLabel,  sagChokeLabel, sagPowerLabel;
    juce::ComboBox sagPowerBox;

    // Drawer 2: CLOUD Controls (7 dials + Interval/Engine/Tone + Freeze)
    juce::Slider cloudMixSlider, cloudSizeSlider, cloudDensitySlider, cloudSpreadSlider;
    juce::Slider cloudScatterSlider, cloudSmearSlider, cloudSkipSlider;
    juce::Label  cloudMixLabel,  cloudSizeLabel,  cloudDensityLabel,  cloudSpreadLabel;
    juce::Label  cloudScatterLabel, cloudSmearLabel, cloudSkipLabel;
    juce::Label  cloudIntervalLabel, cloudEngineLabel, cloudBitLabel;
    juce::ComboBox cloudIntervalBox, cloudEngineBox, cloudBitBox;
    juce::ToggleButton cloudFreezeButton { "FREEZE" };

    // Drawer 3: DRIFT Controls (6 dials + DIM Mode ComboBox)
    juce::Slider driftMixSlider, driftWowRateSlider, driftWowDepthSlider, driftFlutterRateSlider, driftFlutterDepthSlider, driftPhaseSlider;
    juce::Label  driftMixLabel,  driftWowRateLabel,  driftWowDepthLabel,  driftFlutterRateLabel,  driftFlutterDepthLabel,  driftPhaseLabel, driftDimLabel;
    juce::ComboBox driftDimBox;

    // Drawer 4: MURK Controls (8 dials across 2 rows)
    juce::Slider murkMixSlider, murkCutoffSlider, murkResSlider, murkDriveSlider;
    juce::Slider murkGritSlider, murkLrOffsetSlider, murkBiasSlider, murkWearSlider;
    juce::Label  murkMixLabel,  murkCutoffLabel,  murkResLabel,  murkDriveLabel;
    juce::Label  murkGritLabel, murkLrOffsetLabel, murkBiasLabel, murkWearLabel;

    // Drawer 5: FEEDBACK Controls (5 dials)
    juce::Slider fbMixSlider, fbDelaySlider, fbAmountSlider, fbHpfSlider, fbLpfSlider;
    juce::Label  fbMixLabel,  fbDelayLabel,  fbAmountLabel,  fbHpfLabel,  fbLpfLabel;

    // Drawer 6: HALF-TIME, REEL BRAKE & VINYL SCRATCH Controls (2 rows)
    juce::Slider halfTimeMixSlider, halfTimeWindowSlider, glideTimeSlider, reelMassSlider;
    juce::Label  halfTimeMixLabel,  halfTimeRatioLabel,   halfTimeWindowLabel, glideTimeLabel, reelMassLabel;
    juce::ComboBox halfTimeRatioBox;
    juce::ToggleButton halfTimeReverseButton { "REV" };
    juce::ToggleButton reelBrakeButton       { "BRAKE" };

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
    std::unique_ptr<ComboAttach>  sagPowerAttach;

    std::unique_ptr<SliderAttach> cloudMixAttach, cloudSizeAttach, cloudDensityAttach, cloudSpreadAttach;
    std::unique_ptr<SliderAttach> cloudScatterAttach, cloudSmearAttach, cloudSkipAttach;
    std::unique_ptr<ComboAttach>  cloudIntervalAttach, cloudEngineAttach, cloudBitAttach;
    std::unique_ptr<ButtonAttach> cloudFreezeAttach;

    std::unique_ptr<SliderAttach> driftMixAttach, driftWowRateAttach, driftWowDepthAttach, driftFlutterRateAttach, driftFlutterDepthAttach, driftPhaseAttach;
    std::unique_ptr<ComboAttach>  driftDimAttach;

    std::unique_ptr<SliderAttach> murkMixAttach, murkCutoffAttach, murkResAttach, murkDriveAttach;
    std::unique_ptr<SliderAttach> murkGritAttach, murkLrOffsetAttach, murkBiasAttach, murkWearAttach;

    std::unique_ptr<SliderAttach> fbMixAttach, fbDelayAttach, fbAmountAttach, fbHpfAttach, fbLpfAttach;

    std::unique_ptr<SliderAttach> halfTimeMixAttach, halfTimeWindowAttach, glideTimeAttach, reelMassAttach;
    std::unique_ptr<ComboAttach>  halfTimeRatioAttach;
    std::unique_ptr<ButtonAttach> halfTimeReverseAttach, reelBrakeAttach;
    std::unique_ptr<SliderAttach> scratchMixAttach, scratchRateAttach, scratchDepthAttach;
    std::unique_ptr<ComboAttach>  scratchPatternAttach, scratchSyncAttach;
    std::unique_ptr<ButtonAttach> hostBpmAttach;

    // Layout geometry
    static constexpr int kBaseWidth        = 720;
    static constexpr int kInspectorWidth   = 244;
    static constexpr int kCollapsedHeight  = 472;
    static constexpr int kDrawer1RowHeight = 584;
    static constexpr int kDrawer2RowHeight = 656;

    ActiveDrawer activeDrawer = ActiveDrawer::None;
    bool inspectorOpen = false; // Strictly UI-side (not stored in APVTS)

    juce::Rectangle<int> lcdArea;
    juce::Rectangle<int> deckArea;
    juce::Rectangle<int> drawerArea;
    juce::Rectangle<int> inspectorArea;

    // Live Tape Machine LCD state (updated at lightweight 30 Hz)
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
    float limiterFlashAlpha = 0.0f;

    float reelAngle = 0.0f;
    float freezeShimmerPhase = 0.0f;
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainPos {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainAmp {};

    // Click-reactive Inspector state (strictly UI-side)
    std::map<juce::Component*, InspectorEntry> inspectorMap;
    juce::Component* selectedInspectedComp = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessorEditor)
};
