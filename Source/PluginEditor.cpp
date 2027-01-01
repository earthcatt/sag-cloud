#include "PluginEditor.h"
#include "BinaryData.h"

#include <cmath>
#include <cstring>

namespace
{
juce::WebBrowserComponent::Resource makeResource (const char* data, int size, const char* mimeType)
{
    std::vector<std::byte> bytes (static_cast<size_t> (size));
    if (size > 0 && data != nullptr)
        std::memcpy (bytes.data(), data, static_cast<size_t> (size));
    return { std::move (bytes), mimeType };
}
} // namespace

//==============================================================================
SagCloudAudioProcessorEditor::SagCloudAudioProcessorEditor (SagCloudAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p)
{
    setResizable (false, false);

    auto& apvts = audioProcessor.getAPVTS();
    slotAState = apvts.copyState();
    slotBState = apvts.copyState();

    // Build WebBrowserComponent::Options with ResourceProvider + Native Integration
    auto options = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (
            juce::WebBrowserComponent::Options::WinWebView2 {}
                .withUserDataFolder (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                         .getChildFile ("VoltageBloom_WebView2"))
                .withStatusBarDisabled()
                .withBuiltInErrorPageDisabled()
                .withBackgroundColour (juce::Colour (0xFF16161D)))
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withNativeIntegrationEnabled()
        .withResourceProvider ([] (const auto& url) { return getResource (url); });

    // 1. Register native JUCE 9 relays for every single APVTS parameter
    std::vector<juce::RangedAudioParameter*> sliderParams;
    std::vector<juce::RangedAudioParameter*> toggleParams;
    std::vector<juce::RangedAudioParameter*> comboParams;

    for (auto* baseParam : audioProcessor.getParameters())
    {
        if (auto* boolParam = dynamic_cast<juce::AudioParameterBool*> (baseParam))
        {
            auto relay = std::make_unique<juce::WebToggleButtonRelay> (boolParam->getParameterID());
            options = options.withOptionsFrom (*relay);
            toggleRelays.push_back (std::move (relay));
            toggleParams.push_back (boolParam);
        }
        else if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (baseParam))
        {
            auto relay = std::make_unique<juce::WebComboBoxRelay> (choiceParam->getParameterID());
            options = options.withOptionsFrom (*relay);
            comboRelays.push_back (std::move (relay));
            comboParams.push_back (choiceParam);
        }
        else if (auto* rangedParam = dynamic_cast<juce::RangedAudioParameter*> (baseParam))
        {
            auto relay = std::make_unique<juce::WebSliderRelay> (rangedParam->getParameterID());
            options = options.withOptionsFrom (*relay);
            sliderRelays.push_back (std::move (relay));
            sliderParams.push_back (rangedParam);
        }
    }

    // 2. Register UI action event listeners (presets, A/B, locks, layout, undo/redo)
    options = options
        .withEventListener ("uiLayoutChanged", [this] (const juce::var& ev)
        {
            if (auto* obj = ev.getDynamicObject())
            {
                drawerOpen    = static_cast<bool> (obj->getProperty ("drawerOpen"));
                inspectorOpen = static_cast<bool> (obj->getProperty ("inspectorOpen"));
                const float z = static_cast<float> (obj->getProperty ("zoom"));
                zoomFactor    = (z >= 0.9f && z <= 2.0f) ? z : 1.0f;
                updateWindowSize();
            }
        })
        .withEventListener ("selectPreset", [this] (const juce::var& ev)
        {
            if (auto* obj = ev.getDynamicObject())
            {
                const int idx = static_cast<int> (obj->getProperty ("index"));
                audioProcessor.applyPreset (idx);
                if (webView != nullptr)
                {
                    juce::DynamicObject::Ptr out { new juce::DynamicObject };
                    out->setProperty ("index", audioProcessor.getCurrentProgram());
                    webView->emitEventIfBrowserIsVisible ("presetChanged", out.get());
                }
            }
        })
        .withEventListener ("savePreset", [this] (const juce::var&) { saveUserPreset(); })
        .withEventListener ("loadPreset", [this] (const juce::var&) { loadUserPreset(); })
        .withEventListener ("switchAbSlot", [this] (const juce::var& ev)
        {
            if (auto* obj = ev.getDynamicObject())
                switchAbSlot (static_cast<bool> (obj->getProperty ("slotB")));
        })
        .withEventListener ("setLockMix", [this] (const juce::var& ev)
        {
            if (auto* obj = ev.getDynamicObject())
                audioProcessor.setLockMix (static_cast<bool> (obj->getProperty ("locked")));
        })
        .withEventListener ("setLockOut", [this] (const juce::var& ev)
        {
            if (auto* obj = ev.getDynamicObject())
                audioProcessor.setLockOut (static_cast<bool> (obj->getProperty ("locked")));
        })
        .withEventListener ("undo", [this] (const juce::var&) { audioProcessor.getUndoManager().undo(); })
        .withEventListener ("redo", [this] (const juce::var&) { audioProcessor.getUndoManager().redo(); });

    // 3. Construct WebBrowserComponent and attach all parameters
    webView = std::make_unique<juce::WebBrowserComponent> (options);
    addAndMakeVisible (*webView);

    auto* undoMgr = &audioProcessor.getUndoManager();
    for (size_t i = 0; i < sliderRelays.size(); ++i)
        sliderAttachments.push_back (std::make_unique<juce::WebSliderParameterAttachment> (*sliderParams[i], *sliderRelays[i], undoMgr));

    for (size_t i = 0; i < toggleRelays.size(); ++i)
        toggleAttachments.push_back (std::make_unique<juce::WebToggleButtonParameterAttachment> (*toggleParams[i], *toggleRelays[i], undoMgr));

    for (size_t i = 0; i < comboRelays.size(); ++i)
        comboAttachments.push_back (std::make_unique<juce::WebComboBoxParameterAttachment> (*comboParams[i], *comboRelays[i], undoMgr));

    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    updateWindowSize();
    startTimerHz (30);
}

SagCloudAudioProcessorEditor::~SagCloudAudioProcessorEditor()
{
    stopTimer();
}

std::optional<juce::WebBrowserComponent::Resource> SagCloudAudioProcessorEditor::getResource (const juce::String& url)
{
    const auto cleanUrl = url.upToFirstOccurrenceOf ("?", false, false);

    if (cleanUrl == "/" || cleanUrl == "/index.html")
        return makeResource (BinaryData::index_html, BinaryData::index_htmlSize, "text/html");

    if (cleanUrl == "/style.css")
        return makeResource (BinaryData::style_css, BinaryData::style_cssSize, "text/css");

    if (cleanUrl == "/app.js")
        return makeResource (BinaryData::app_js, BinaryData::app_jsSize, "text/javascript");

    if (cleanUrl == "/Assets/portrait.png" || cleanUrl == "/portrait.png")
        return makeResource (BinaryData::portrait_png, BinaryData::portrait_pngSize, "image/png");

    return std::nullopt;
}

void SagCloudAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF16161D));
}

void SagCloudAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());
}

bool SagCloudAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown())
    {
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            if (key.getModifiers().isShiftDown())
                audioProcessor.getUndoManager().redo();
            else
                audioProcessor.getUndoManager().undo();
            return true;
        }
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            audioProcessor.getUndoManager().redo();
            return true;
        }
    }
    return false;
}

void SagCloudAudioProcessorEditor::updateWindowSize()
{
    const int logicalW = kBaseWidth + (inspectorOpen ? kInspectorWidth : 0);
    const int logicalH = drawerOpen ? kExpandedHeight : kCollapsedHeight;
    setSize (juce::roundToInt (static_cast<float> (logicalW) * zoomFactor),
             juce::roundToInt (static_cast<float> (logicalH) * zoomFactor));
}

void SagCloudAudioProcessorEditor::switchAbSlot (bool toSlotB)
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
}

juce::File SagCloudAudioProcessorEditor::getUserPresetDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("VOLTAGE_BLOOM_Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

void SagCloudAudioProcessorEditor::saveUserPreset()
{
    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Save VOLTAGE BLOOM Preset",
        getUserPresetDirectory().getChildFile ("MyPreset.xml"),
        "*.xml");

    activeFileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc)
                                    {
                                        const auto file = fc.getResult();
                                        if (file == juce::File())
                                            return;

                                        auto stateTree = audioProcessor.getAPVTS().copyState();
                                        if (auto xml = stateTree.createXml())
                                            xml->writeTo (file.withFileExtension (".xml"));
                                    });
}

void SagCloudAudioProcessorEditor::loadUserPreset()
{
    activeFileChooser = std::make_unique<juce::FileChooser> (
        "Load VOLTAGE BLOOM Preset",
        getUserPresetDirectory(),
        "*.xml");

    activeFileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                    [this] (const juce::FileChooser& fc)
                                    {
                                        const auto file = fc.getResult();
                                        if (! file.existsAsFile())
                                            return;

                                        if (auto xml = juce::XmlDocument::parse (file))
                                        {
                                            auto tree = juce::ValueTree::fromXml (*xml);
                                            if (tree.isValid() && tree.hasType (audioProcessor.getAPVTS().state.getType()))
                                                audioProcessor.getAPVTS().replaceState (tree);
                                        }
                                    });
}

void SagCloudAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    // 1. Read lock-free waveform & telemetry atomics from audio thread
    audioProcessor.getScopeBuffer().copyLatestSamples (scopeSamples.data(), kScopePoints);

    float rawPeak = 0.0f;
    for (uint32_t i = 0; i < kScopePoints; ++i)
        rawPeak = std::max (rawPeak, std::abs (scopeSamples[i]));

    const auto& tel = audioProcessor.getTelemetry();
    const float rawSag = tel.sagLevel.load (std::memory_order_relaxed);
    smoothedSagVisual  = smoothedSagVisual * 0.72f + rawSag * 0.28f;
    smoothedOutPeak    = std::max (rawPeak, smoothedOutPeak * 0.84f);

    const float driftX   = tel.driftX.load (std::memory_order_relaxed);
    const float driftY   = tel.driftY.load (std::memory_order_relaxed);
    const float reelSpd  = tel.glideRatio.load (std::memory_order_relaxed);
    const bool  limAct   = tel.limiterEngaged.load (std::memory_order_relaxed);
    const float scrPos   = audioProcessor.getAPVTS().getRawParameterValue ("scratchPosition")->load (std::memory_order_relaxed);
    const bool  isFrozen = audioProcessor.getAPVTS().getRawParameterValue ("cloudFreeze")->load (std::memory_order_relaxed) >= 0.5f;

    juce::Array<juce::var> waveArr;
    waveArr.ensureStorageAllocated (static_cast<int> (kScopePoints));
    for (uint32_t i = 0; i < kScopePoints; ++i)
        waveArr.add (scopeSamples[i]);

    juce::DynamicObject::Ptr payload { new juce::DynamicObject };
    payload->setProperty ("sagEnv",        smoothedSagVisual);
    payload->setProperty ("driftLfo",      driftX);
    payload->setProperty ("driftY",        driftY);
    payload->setProperty ("outPeak",       smoothedOutPeak);
    payload->setProperty ("limiterActive", limAct);
    payload->setProperty ("reelSpeed",     reelSpd);
    payload->setProperty ("scratchPos",    scrPos);
    payload->setProperty ("isFrozen",      isFrozen);
    payload->setProperty ("wave",          waveArr);

    webView->emitEventIfBrowserIsVisible ("telemetry", payload.get());
}
