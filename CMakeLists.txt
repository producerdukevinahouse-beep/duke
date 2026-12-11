cmake_minimum_required(VERSION 3.22)
project(DukeVST VERSION 0.4.1)

# CI rebuild marker: hosted Windows 2022 runner with Visual Studio 2022 x64.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(DukeVST
    COMPANY_NAME "Duke Entertainment"
    BUNDLE_ID "com.dukeentertainment.dukevst"
    PLUGIN_MANUFACTURER_CODE DkEn
    PLUGIN_CODE DkV1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Duke VST"
    DESCRIPTION "Duke VST sample instrument and sound shaper"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(DukeVST PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)
target_compile_features(DukeVST PRIVATE cxx_std_17)
target_compile_definitions(DukeVST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(DukeVST PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)
