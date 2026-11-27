cmake_minimum_required(VERSION 3.22)
project(GrimyDrums VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

if(MSVC)
    add_compile_options(/utf-8)
endif()

# --- JUCE: use a local copy (-DJUCE_DIR=...) or download it automatically ---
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

set(GRIMY_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND GRIMY_FORMATS AU)
endif()

juce_add_plugin(GrimyDrums
    COMPANY_NAME "Grimy Audio"
    PRODUCT_NAME "Grimy Drums"
    BUNDLE_ID "com.grimyaudio.grimydrums"
    PLUGIN_MANUFACTURER_CODE Grmy
    PLUGIN_CODE GrDr
    FORMATS ${GRIMY_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Dynamics
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(GrimyDrums)

target_sources(GrimyDrums PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(GrimyDrums PRIVATE Source)

target_compile_definitions(GrimyDrums PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GrimyDrums
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Offline DSP test (no JUCE needed):  ctest  or  ./engine_test
enable_testing()
add_executable(engine_test tests/engine_test.cpp)
add_test(NAME engine_test COMMAND engine_test)
