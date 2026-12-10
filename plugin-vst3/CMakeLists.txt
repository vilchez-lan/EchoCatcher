cmake_minimum_required(VERSION 3.22)

project(EchoCatcher VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(EchoCatcher
    COMPANY_NAME                "OceanBreezeAudio"
    COMPANY_WEBSITE             "https://oceanbreezeaudio.local"
    COMPANY_EMAIL               "support@oceanbreezeaudio.local"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    OBAu
    PLUGIN_CODE                 EcCh
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "EchoCatcher"
    VST3_CAN_REPLACE_VST2       FALSE
)

target_sources(EchoCatcher
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/LiquidGlassLookAndFeel.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
)

target_compile_definitions(EchoCatcher
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(EchoCatcher
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
