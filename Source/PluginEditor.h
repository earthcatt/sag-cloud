#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"

#include <array>
#include <memory>
#include <vector>

class SagCloudAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                           private juce::Timer
{
public:
    explicit SagCloudAudioProcessorEditor (SagCloudAudioProcessor&);
    ~SagCloudAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void updateWindowSize();
    void switchAbSlot (bool toSlotB);
    void saveUserPreset();
    void loadUserPreset();
    juce::File getUserPresetDirectory() const;

    static std::optional<juce::WebBrowserComponent::Resource> getResource (const juce::String& url);

    SagCloudAudioProcessor& audioProcessor;

    // Layout state driven by WebView UI
    static constexpr int kBaseWidth        = 900;
    static constexpr int kInspectorWidth   = 240;
    static constexpr int kCollapsedHeight  = 506;
    static constexpr int kExpandedHeight   = 649; // +135px drawer + 8px gap

    bool  drawerOpen    = false;
    bool  inspectorOpen = false;
    float zoomFactor    = 1.0f;

    // UI-side A/B compare snapshots
    bool isSlotB = false;
    juce::ValueTree slotAState;
    juce::ValueTree slotBState;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    // Telemetry smoothing buffer (30 Hz)
    static constexpr uint32_t kScopePoints = 64;
    std::array<float, kScopePoints> scopeSamples {};
    float smoothedSagVisual = 0.0f;
    float smoothedOutPeak   = 0.0f;

    // IMPORTANT JUCE 9 destruction order:
    // 1. Relays live longest (declared first)
    // 2. WebBrowserComponent destroyed before relays (declared second)
    // 3. ParameterAttachments destroyed first (declared last)
    std::vector<std::unique_ptr<juce::WebSliderRelay>>       sliderRelays;
    std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>>     comboRelays;

    std::unique_ptr<juce::WebBrowserComponent> webView;

    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>       sliderAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>     comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SagCloudAudioProcessorEditor)
};
