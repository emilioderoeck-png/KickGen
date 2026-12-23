cmake_minimum_required(VERSION 3.22)

project(KickGen VERSION 1.5.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Universal binary (Apple Silicon + Intel) so it loads in Logic on either kind of Mac
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

# JUCE is downloaded automatically at configure time. -DKICKGEN_JUCE_DIR=/path/to/JUCE uses a local copy instead.
if(KICKGEN_JUCE_DIR)
    add_subdirectory(${KICKGEN_JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(KICKGEN_FORMATS AU VST3 Standalone)
else()
    set(KICKGEN_FORMATS VST3 Standalone)
endif()

juce_add_plugin(KickGen
    COMPANY_NAME            "AcidLab"
    BUNDLE_ID               com.acidlab.kickgen
    PLUGIN_MANUFACTURER_CODE Acdl
    PLUGIN_CODE             Kgn1
    PRODUCT_NAME            "KickGen"
    FORMATS                 ${KICKGEN_FORMATS}
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE            kAudioUnitType_MusicDevice
    VST3_CATEGORIES         Instrument Drum)

juce_add_binary_data(KickGenData SOURCES
    Resources/Fonts/Anton-Regular.ttf
    Resources/Fonts/SpecialElite-Regular.ttf)

target_sources(KickGen PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/UI/KickLookAndFeel.h
    Source/UI/Controls.h
    Source/UI/WaveformView.h
    Source/UI/LibraryPanel.h
    Source/UI/BoxerView.h
    Source/DSP/KickParams.h
    Source/DSP/Saturation.h
    Source/DSP/KickEngine.h
    Source/DSP/KickTargets.h
    Source/DSP/KickLibrary.h
    Source/DSP/KickGenerator.h)

target_include_directories(KickGen PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)

target_compile_definitions(KickGen PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(KickGen
    PRIVATE
        KickGenData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
