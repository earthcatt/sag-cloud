cmake_minimum_required(VERSION 3.22)

if(APPLE)
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS Universal architectures" FORCE)
    endif()
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version" FORCE)
    endif()
endif()

project(SagCloud VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optional legacy VST2 support (does not break build if absent)
option(BUILD_VST2 "Build legacy VST2 plugin format (requires VST2_SDK_PATH)" OFF)
set(VST2_SDK_PATH "" CACHE PATH "Path to local VST2 SDK (e.g., /path/to/vstsdk2.4)")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

set(SAGCLOUD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SAGCLOUD_FORMATS AU)
endif()

if(BUILD_VST2)
    if(VST2_SDK_PATH AND EXISTS "${VST2_SDK_PATH}")
        juce_set_vst2_sdk_path("${VST2_SDK_PATH}")
        list(APPEND SAGCLOUD_FORMATS VST)
        message(STATUS "SAG // CLOUD: Legacy VST2 format enabled (${VST2_SDK_PATH})")
    else()
        message(WARNING "SAG // CLOUD: BUILD_VST2=ON was requested, but VST2_SDK_PATH is unset or missing. Building without VST2.")
    endif()
endif()

juce_add_plugin(SagCloud
    COMPANY_NAME "SagCloudLab"
    BUNDLE_ID "com.sagcloudlab.sagcloud"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Sglb
    PLUGIN_CODE Sgcl
    FORMATS ${SAGCLOUD_FORMATS}
    PRODUCT_NAME "SagCloud"
    VST3_CATEGORIES Fx Distortion Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(SagCloud
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/DSP/LockFreeScopeBuffer.h
        Source/DSP/SagEngine.h
        Source/DSP/VarispeedBuffer.h
        Source/DSP/CloudGranular.h
        Source/DSP/DriftModulator.h
        Source/DSP/MurkProcessor.h
        Source/DSP/FeedbackDelay.h
        Source/DSP/PrintThroughPreEcho.h
)

target_include_directories(SagCloud
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(SagCloud
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

juce_add_binary_data(SagCloudAssets
    SOURCES
        ui/index.html
        ui/style.css
        ui/app.js
        Assets/portrait.png
)
set_target_properties(SagCloudAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_link_libraries(SagCloud
    PRIVATE
        SagCloudAssets
        juce::juce_audio_utils
        juce::juce_gui_extra
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
