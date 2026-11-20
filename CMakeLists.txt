cmake_minimum_required(VERSION 3.22)

# macOS 11 (Big Sur) on Intel is the minimum; build universal (x86_64 + arm64).
# No -march flags anywhere: the DSP is scalar C++ and runs on any x86-64 (no AVX2 needed).
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # static CRT: no VC++ redist needed
endif()
project(SpeakChip VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- Core engine (no JUCE dependency, unit-testable) ----
add_library(speakchip_engine STATIC
    Source/engine/Phonemes.cpp
    Source/engine/Dictionary.cpp
    Source/engine/LetterRules.cpp
    Source/engine/Lyrics.cpp
    Source/engine/Voice.cpp
    Source/engine/Engine.cpp
    Source/engine/Presets.cpp)
target_include_directories(speakchip_engine PUBLIC Source/engine)
set_target_properties(speakchip_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(SPEAKCHIP_BUILD_TESTS "Build engine tests" ON)
if(SPEAKCHIP_BUILD_TESTS)
    add_executable(speakchip_tests tests/EngineTests.cpp)
    target_link_libraries(speakchip_tests PRIVATE speakchip_engine)
    enable_testing()
    add_test(NAME engine COMMAND speakchip_tests)
endif()

option(SPEAKCHIP_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(NOT SPEAKCHIP_BUILD_PLUGIN)
    return()
endif()

# ---- JUCE ----
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(SPEAKCHIP_PLUGIN_SOURCES
    Source/plugin/PluginProcessor.cpp
    Source/plugin/PluginEditor.cpp
    Source/plugin/Themes.cpp)

set(SPEAKCHIP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SPEAKCHIP_FORMATS AU)
endif()

juce_add_plugin(SpeakChip
    COMPANY_NAME "Speak Chip Audio"
    PLUGIN_MANUFACTURER_CODE Spkc
    PLUGIN_CODE Spc1
    FORMATS ${SPEAKCHIP_FORMATS}
    PRODUCT_NAME "Speak Chip"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)
target_sources(SpeakChip PRIVATE ${SPEAKCHIP_PLUGIN_SOURCES})
target_compile_definitions(SpeakChip PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(SpeakChip
    PRIVATE
        speakchip_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- UI snapshot + plugin smoke test (renders the editor to PNG for docs; not shipped) ----
option(SPEAKCHIP_BUILD_SNAPSHOT "Build the UI snapshot / smoke-test tool" OFF)
if(SPEAKCHIP_BUILD_SNAPSHOT)
    juce_add_console_app(SpeakChipSnapshot PRODUCT_NAME "SpeakChipSnapshot")
    target_sources(SpeakChipSnapshot PRIVATE tools/Snapshot.cpp ${SPEAKCHIP_PLUGIN_SOURCES})
    target_compile_definitions(SpeakChipSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Speak Chip" JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(SpeakChipSnapshot PRIVATE speakchip_engine juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
