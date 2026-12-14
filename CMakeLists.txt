cmake_minimum_required(VERSION 3.22)
project(MyDreamSequencer VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Build architectures for macOS" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "Minimum macOS deployment target" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MyDreamSequencer
    COMPANY_NAME "Choon Works"
    COMPANY_WEBSITE "https://github.com/choonworks"
    COMPANY_EMAIL "hello@choonworks.local"
    BUNDLE_ID "com.choonworks.mydreamsequencer"
    PLUGIN_MANUFACTURER_CODE Chwk
    PLUGIN_CODE Mds6
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    AU_MAIN_TYPE kAudioUnitType_MIDIProcessor
    FORMATS AU Standalone
    PRODUCT_NAME "My Dream Sequencer"
)

target_sources(MyDreamSequencer
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/StepColumnComponent.cpp
        Source/StepColumnComponent.h
        Source/PinMatrixComponent.cpp
        Source/PinMatrixComponent.h
        Source/ModularLookAndFeel.cpp
        Source/ModularLookAndFeel.h
        Source/SequencerEngine.cpp
        Source/SequencerEngine.h
        Source/Scales.h
        Source/Presets.h
)

target_compile_definitions(MyDreamSequencer
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(MyDreamSequencer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

add_executable(SequencerTests
    Tests/SequencerEngineTests.cpp
    Source/SequencerEngine.cpp
    Source/SequencerEngine.h
    Source/Scales.h
)

target_include_directories(SequencerTests
    PRIVATE
        Source
)

target_compile_definitions(SequencerTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(SequencerTests
    PRIVATE
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
