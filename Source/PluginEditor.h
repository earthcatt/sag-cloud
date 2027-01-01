#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <array>
#include <map>
#include <memory>

namespace vbloom
{
// Minimalist Kanagawa Wave Flat Color-Blocking Palette (Zero Cheap Gradients)
inline const juce::Colour kSunlitCream   { 0xFF16161D }; // sumiInk0 — Deep matte chassis
inline const juce::Colour kParchment     { 0xFF1F1F28 }; // sumiInk1 — Clean bento module cards
inline const juce::Colour kBevelLight    { 0xFF2A2A37 }; // sumiInk3 — Subtle hover surface
inline const juce::Colour kCapShadow     { 0xFF121218 }; // Deep shadow / black well
inline const juce::Colour kBorderDark    { 0xFF363646 }; // Crisp 1.5px bento card borders
inline const juce::Colour kBorderMid     { 0xFF2A2A38 }; // Secondary ticks & subtle dividers
inline const juce::Colour kInkPrimary    { 0xFFDCD7BA }; // fujiWhite — Primary typography & flat knob body
inline const juce::Colour kInkMuted      { 0xFF727169 }; // fujiGray — Muted captions

// Pure Black Dot-Matrix Peek Well & Dark Ink on Solid Gold/Blue Blocks
inline const juce::Colour kScreenWell    { 0xFF121218 }; // Pure black dot-matrix canvas & dark ink on accents
inline const juce::Colour kScreenShadow  { 0xFF0C0C10 };
inline const juce::Colour kScreenLip     { 0xFF2A2A37 };
inline const juce::Colour kScreenFrame   { 0xFF363646 };
inline const juce::Colour kScreenText    { 0xFFDCD7BA };
inline const juce::Colour kScreenMuted   { 0xFF727169 };

// Kanagawa Accents (Warm Gold, Crystal Blue, Muted Rose, Spring Green)
inline const juce::Colour kSpringGreen   { 0xFF98BB6C }; // SAG meter & active LED
inline const juce::Colour kCrystalBlue   { 0xFF7E9CD8 }; // Solid latched half-time/scratch & OUT meter
inline const juce::Colour kSunlitGold    { 0xFFE6C384 }; // carpYellow — Solid bottom master bar & gold cap dot
inline const juce::Colour kDeepGold      { 0xFFE6C384 }; // Active outer ticks
inline const juce::Colour kSakuraRose    { 0xFFE46876 }; // Muted rose — eye-edge dot tint, rose cap dot & clip
inline const juce::Colour kKnobSilver    { 0xFFDCD7BA }; // Flat matte fujiWhite knob body
} // namespace vbloom

struct InspectorEntry
{
    juce::String title;
    juce::String categoryTag;
    juce::String description;
    juce::String tip;
    int stageIndex = -1; // 0:IN, 1:SAG, 2:HALF, 3:CLOUD, 4:DRIFT, 5:MURK, 6:FBK, 7:OUT
};

// Precision Pixel Knob: supports Shift+Drag (10x fine tune), mouse-wheel scroll, and double-click reset
class PixelKnob final : public juce::Slider
{
public:
    PixelKnob()
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setScrollWheelEnabled (true);
        setMouseDragSensitivity (160);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        setMouseDragSensitivity (e.mods.isShiftDown() ? 1600 : 160);
        juce::Slider::mouseDown (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        setMouseDragSensitivity (e.mods.isShiftDown() ? 1600 : 160);
        juce::Slider::mouseDrag (e);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        setMouseDragSensitivity (160);
        juce::Slider::mouseUp (e);
    }
};

class SunlitParchmentLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    SunlitParchmentLookAndFeel();

    juce::Font makeMonoFont (float size, bool bold = false) const;
    juce::Font makeBanglaFont (float size, bool bold = true) const;

    void drawLabel (juce::Graphics& g, juce::Label& label) override;

    static void drawSteppedWindow (juce::Graphics& g,
                                   juce::Rectangle<int> bounds,
                                   juce::Colour fillCol,
                                   juce::Colour outerBorderCol,
                                   juce::Colour innerFrameCol,
                                   juce::Colour cornerCol);
    static void drawPixelCursor (juce::Graphics& g, int x, int y, juce::Colour col);
    static void drawPixelPadlock (juce::Graphics& g, int cx, int cy, bool locked, juce::Colour col);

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

    juce::Font getComboBoxFont (juce::ComboBox&) override { return makeMonoFont (9.5f, true); }
    juce::Font getPopupMenuFont() override { return makeMonoFont (10.0f, false); }

private:
    juce::String monoTypefaceName;
    juce::String banglaTypefaceName;
};

// Inner scalable content view so stepped integer zoom (100% / 125% / 150%) stays razor-sharp in all DAWs
class VoltageBloomContent final : public juce::Component,
                                  private juce::Timer
{
public:
    VoltageBloomContent (SagCloudAudioProcessor& p, std::function<void()> onSizeChanged);
    ~VoltageBloomContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    bool keyPressed (const juce::KeyPress& key) override;

    int   getLogicalWidth() const noexcept  { return kBaseWidth + (inspectorOpen ? kInspectorWidth : 0); }
    int   getLogicalHeight() const noexcept { return (activeDrawer != ActiveDrawer::None) ? kExpandedHeight : kCollapsedHeight; }
    float getZoomFactor() const noexcept    { return zoomFactor; }

private:
    enum class ActiveDrawer { None = 0, Sag, Cloud, Drift, Murk, Feedback, HalfTime };

    void timerCallback() override;
    void buildPaperGrainCache();
    void rebuildLcdGridCache();
    void buildDotMatrixPeekCache();

    void registerInspector (juce::Component* comp, const InspectorEntry& entry, juce::Component* valueSource = nullptr);
    void selectInspectedComponent (juce::Component* comp);
    juce::String getLiveValueString (juce::Component* comp) const;

    void setupDial (PixelKnob& slider,
                    juce::Label& label,
                    const juce::String& text,
                    double defaultVal,
                    const InspectorEntry& info,
                    bool isLarge);
    void setupDrawerButton (juce::TextButton& btn, ActiveDrawer target, const InspectorEntry& info);
    void toggleDrawer (ActiveDrawer target);
    void updateDrawerVisibility();

    void cyclePreset (int delta);
    void saveUserPreset();
    void loadUserPreset();
    juce::File getUserPresetDirectory() const;

    void switchAbSlot (bool toSlotB);
    void cycleZoom();

    juce::Colour getModuleLedColour (ActiveDrawer drawer) const noexcept;
    void drawTapeMachineLcd (juce::Graphics& g, juce::Rectangle<int> area) const;
    void drawTelemetryStrip (juce::Graphics& g, juce::Rectangle<int> area) const;
    void drawDrawerBay (juce::Graphics& g) const;
    void drawInspectorPanel (juce::Graphics& g) const;

    SagCloudAudioProcessor& audioProcessor;
    std::function<void()> sizeChangedCallback;
    SunlitParchmentLookAndFeel sunlitLnf;

    juce::Image paperGrainImage;
    juce::Image lcdDotGridCache;
    juce::Image singerPortrait;

    // Header Controls
    juce::Label        bpmTitleLabel;
    juce::Label        bpmValueEditor;
    juce::ToggleButton hostBpmButton    { "HOST" };
    juce::TextButton   latencyModeBtn   { "TRK" };
    juce::TextButton   slotABtn         { "A" };
    juce::TextButton   slotBBtn         { "B" };
    juce::TextButton   prevPresetBtn    { "<" };
    juce::ComboBox     presetBox;
    juce::TextButton   nextPresetBtn    { ">" };
    juce::TextButton   savePresetBtn    { "SAV" };
    juce::TextButton   loadPresetBtn    { "LOD" };
    juce::TextButton   zoomBtn          { "100%" };
    juce::TextButton   infoToggleBtn    { "? INFO" };
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Row 1: Primary Dials + Drawer Toggles
    PixelKnob sagSlider, cloudSlider, driftSlider, murkSlider;
    juce::Label sagLabel, cloudLabel, driftLabel, murkLabel;
    juce::TextButton sagDrawerBtn      { "+" };
    juce::TextButton cloudDrawerBtn    { "+" };
    juce::TextButton driftDrawerBtn    { "+" };
    juce::TextButton murkDrawerBtn     { "+" };

    // Row 2: Utility Strip + Preset Locks + Command Buttons
    PixelKnob mixSlider, feedbackSlider, outputSlider;
    juce::Label mixLabel, feedbackLabel, outputLabel;
    juce::ToggleButton mixLockBtn      { "L" };
    juce::ToggleButton outLockBtn      { "L" };
    juce::TextButton feedbackDrawerBtn { "+" };
    juce::TextButton halfTimeDrawerBtn { "+" };
    juce::ToggleButton halfTimeButton  { "HALF-TIME" };
    juce::ToggleButton scratchButton   { "SCRATCH" };

    // Drawer 1: SAG (2 rows: Mix/In/Atk/Rel/Pitch/Choke + Power/Split/Starve)
    PixelKnob sagMixSlider, inputGainSlider, sagAttackSlider, sagReleaseSlider, sagPitchSlider, sagChokeSlider;
    PixelKnob sagSplitSlider, sagStarveSlider;
    juce::Label sagMixLabel, inputGainLabel, sagAttackLabel, sagReleaseLabel, sagPitchLabel, sagChokeLabel;
    juce::Label sagPowerLabel, sagSplitLabel, sagStarveLabel;
    juce::ComboBox sagPowerBox;

    // Drawer 2: CLOUD (2 rows: Mix/Size/Density/Spread/Scatter/Smear + Skip/Interval/Engine/Tone/MIDI/Freeze)
    PixelKnob cloudMixSlider, cloudSizeSlider, cloudDensitySlider, cloudSpreadSlider;
    PixelKnob cloudScatterSlider, cloudSmearSlider, cloudSkipSlider;
    juce::Label cloudMixLabel, cloudSizeLabel, cloudDensityLabel, cloudSpreadLabel;
    juce::Label cloudScatterLabel, cloudSmearLabel, cloudSkipLabel;
    juce::Label cloudIntervalLabel, cloudEngineLabel, cloudBitLabel;
    juce::ComboBox cloudIntervalBox, cloudEngineBox, cloudBitBox;
    juce::ToggleButton cloudMidiLockButton { "MIDI" };
    juce::ToggleButton cloudFreezeButton   { "FREEZE" };

    // Drawer 3: DRIFT (Mix/WowHz/WowAmt/FltHz/FltAmt/Phase/DIM)
    PixelKnob driftMixSlider, driftWowRateSlider, driftWowDepthSlider, driftFlutterRateSlider, driftFlutterDepthSlider, driftPhaseSlider;
    juce::Label driftMixLabel, driftWowRateLabel, driftWowDepthLabel, driftFlutterRateLabel, driftFlutterDepthLabel, driftPhaseLabel, driftDimLabel;
    juce::ComboBox driftDimBox;

    // Drawer 4: MURK Controls (8 dials + Filter Slope)
    PixelKnob murkMixSlider, murkCutoffSlider, murkResSlider, murkDriveSlider;
    PixelKnob murkGritSlider, murkLrOffsetSlider, murkBiasSlider, murkWearSlider;
    juce::Label murkMixLabel, murkCutoffLabel, murkResLabel, murkDriveLabel;
    juce::Label murkGritLabel, murkLrOffsetLabel, murkBiasLabel, murkWearLabel, murkSlopeLabel;
    juce::ComboBox murkSlopeBox;

    // Drawer 5: FEEDBACK Controls (5 dials + Pre-Echo + Ping-Pong)
    PixelKnob fbMixSlider, fbDelaySlider, fbAmountSlider, fbHpfSlider, fbLpfSlider;
    PixelKnob preEchoBleedSlider, preEchoTimeSlider;
    juce::Label fbMixLabel, fbDelayLabel, fbAmountLabel, fbHpfLabel, fbLpfLabel;
    juce::Label preEchoBleedLabel, preEchoTimeLabel;
    juce::ToggleButton fbPingPongButton { "PING-PONG" };

    // Drawer 6: HALF-TIME, BRAKE & VINYL SCRATCH (2 rows)
    PixelKnob halfTimeMixSlider, halfTimeWindowSlider, glideTimeSlider, reelMassSlider;
    juce::Label halfTimeMixLabel, halfTimeRatioLabel, halfTimeWindowLabel, glideTimeLabel, reelMassLabel;
    juce::ComboBox halfTimeRatioBox;
    juce::ToggleButton halfTimeReverseButton { "REV" };
    juce::ToggleButton reelBrakeButton       { "BRAKE" };

    PixelKnob scratchMixSlider, scratchRateSlider, scratchDepthSlider;
    juce::Label scratchMixLabel, scratchPatternLabel, scratchSyncLabel, scratchRateLabel, scratchDepthLabel;
    juce::ComboBox scratchPatternBox, scratchSyncBox;

    // APVTS Attachments
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttach> sagAttach, cloudAttach, driftAttach, murkAttach;
    std::unique_ptr<SliderAttach> mixAttach, feedbackAttach, outputAttach;
    std::unique_ptr<ButtonAttach> halfTimeAttach, scratchTriggerAttach;

    std::unique_ptr<SliderAttach> sagMixAttach, inputGainAttach, sagAttackAttach, sagReleaseAttach, sagPitchAttach, sagChokeAttach;
    std::unique_ptr<SliderAttach> sagSplitAttach, sagStarveAttach;
    std::unique_ptr<ComboAttach>  sagPowerAttach;

    std::unique_ptr<SliderAttach> cloudMixAttach, cloudSizeAttach, cloudDensityAttach, cloudSpreadAttach;
    std::unique_ptr<SliderAttach> cloudScatterAttach, cloudSmearAttach, cloudSkipAttach;
    std::unique_ptr<ComboAttach>  cloudIntervalAttach, cloudEngineAttach, cloudBitAttach;
    std::unique_ptr<ButtonAttach> cloudMidiLockAttach, cloudFreezeAttach;

    std::unique_ptr<SliderAttach> driftMixAttach, driftWowRateAttach, driftWowDepthAttach, driftFlutterRateAttach, driftFlutterDepthAttach, driftPhaseAttach;
    std::unique_ptr<ComboAttach>  driftDimAttach;

    std::unique_ptr<SliderAttach> murkMixAttach, murkCutoffAttach, murkResAttach, murkDriveAttach;
    std::unique_ptr<SliderAttach> murkGritAttach, murkLrOffsetAttach, murkBiasAttach, murkWearAttach;
    std::unique_ptr<ComboAttach>  murkSlopeAttach;

    std::unique_ptr<SliderAttach> fbMixAttach, fbDelayAttach, fbAmountAttach, fbHpfAttach, fbLpfAttach;
    std::unique_ptr<SliderAttach> preEchoBleedAttach, preEchoTimeAttach;
    std::unique_ptr<ButtonAttach> fbPingPongAttach;

    std::unique_ptr<SliderAttach> halfTimeMixAttach, halfTimeWindowAttach, glideTimeAttach, reelMassAttach;
    std::unique_ptr<ComboAttach>  halfTimeRatioAttach;
    std::unique_ptr<ButtonAttach> halfTimeReverseAttach, reelBrakeAttach;
    std::unique_ptr<SliderAttach> scratchMixAttach, scratchRateAttach, scratchDepthAttach;
    std::unique_ptr<ComboAttach>  scratchPatternAttach, scratchSyncAttach;
    std::unique_ptr<ButtonAttach> hostBpmAttach;

    // Fixed-height accordion geometry
    static constexpr int kBaseWidth       = 900;
    static constexpr int kInspectorWidth  = 252;
    static constexpr int kCollapsedHeight = 504;
    static constexpr int kExpandedHeight  = 676;

    ActiveDrawer activeDrawer = ActiveDrawer::None; // Collapsed by default; expands on [ + ] click
    bool  inspectorOpen = false;
    int   zoomStep = 0; // 0=100%, 1=125%, 2=150%
    float zoomFactor = 1.0f;

    // A/B state compare (strictly UI-side)
    bool isSlotB = false;
    juce::ValueTree slotAState;
    juce::ValueTree slotBState;

    // Layout rects (Dorothy 3-Column Bento Grid)
    juce::Rectangle<int> lcdArea;       // Center Halftone Dot-Matrix Display
    juce::Rectangle<int> telemetryArea; // Bottom-Right Twin Meter Card
    juce::Rectangle<int> deckArea;      // Full bento workspace bounds (for repaints)
    juce::Rectangle<int> sagCardArea;
    juce::Rectangle<int> murkCardArea;
    juce::Rectangle<int> peachCardArea;
    juce::Rectangle<int> cloudCardArea;
    juce::Rectangle<int> modeCardArea;
    juce::Rectangle<int> driftCardArea;
    juce::Rectangle<int> drawerArea;
    juce::Rectangle<int> inspectorArea;

    // Interactive LCD hitboxes (direct reel scratch, ribbon freeze, bar click)
    juce::Rectangle<int> leftReelHit;
    juce::Rectangle<int> rightReelHit;
    juce::Rectangle<int> tapeRibbonHit;
    juce::Rectangle<int> sagBarHit;
    juce::Rectangle<int> mixBarHit;
    juce::Rectangle<int> outBarHit;
    bool isDraggingReel = false;
    int  reelDragStartX = 0;

    // Live Tape LCD state (30 Hz)
    static constexpr uint32_t kScopePoints = 192;
    static constexpr int kTimerHz = 30;
    std::array<float, kScopePoints> scopeSamples {};
    float smoothedSagVisual = 0.0f;
    float smoothedRailStarve = 0.0f;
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
    float flowerSwayState = 0.0f;
    float skyCloudOffset = 0.0f;
    static constexpr int kPeekGrid = 56;
    std::array<float, kPeekGrid * kPeekGrid> peekLum {};
    std::array<float, kPeekGrid * kPeekGrid> peekRose {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainPos {};
    std::array<float, sagcloud::ScopeTelemetry::kNumGrains> grainAmp {};

    // Inspector map & label->control value mapping
    std::map<juce::Component*, InspectorEntry> inspectorMap;
    std::map<juce::Component*, juce::Component*> inspectorValueSourceMap;
    juce::Component* selectedInspectedComp = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoltageBloomContent)
};

class SagCloudAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SagCloudAudioProcessorEditor (SagCloudAudioProcessor&);
    ~SagCloudAudioProcessorEditor() override = default;

    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override { return content.keyPressed (key); }

private:
    void applyZoomAndSize();
    VoltageBloomContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessorEditor)
};
