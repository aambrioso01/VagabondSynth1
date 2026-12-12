cmake_minimum_required(VERSION 3.22)

project(VagabondSynth1 VERSION 0.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()

include(FetchContent)

# ---- JUCE -------------------------------------------------------------------
# Point JUCE_DIR at a local JUCE checkout to skip the download, e.g.
#   cmake -B build -DJUCE_DIR=~/JUCE
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---- Maximilian -------------------------------------------------------------
# Only the oscillators are used, so only maximilian.cpp is compiled.
FetchContent_Declare(Maximilian
    GIT_REPOSITORY https://github.com/micknoise/Maximilian.git
    GIT_TAG        f937afb71aee841607f87a7f8bbd9783581fbd30)
FetchContent_MakeAvailable(Maximilian)  # no CMakeLists upstream: this just downloads it

add_library(maximilian STATIC ${maximilian_SOURCE_DIR}/src/maximilian.cpp)
target_include_directories(maximilian SYSTEM PUBLIC ${maximilian_SOURCE_DIR}/src)
set_target_properties(maximilian PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
    target_compile_options(maximilian PRIVATE -w)
endif()

# ---- Plugin -----------------------------------------------------------------
juce_add_plugin(VagabondSynth1
    COMPANY_NAME "Vagabond VSTs"
    BUNDLE_ID com.vagabondvsts.vagabondsynth1
    PLUGIN_MANUFACTURER_CODE Vgbd
    PLUGIN_CODE Vgs1
    PRODUCT_NAME "VagabondSynth1"
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(VagabondSynth1)

target_sources(VagabondSynth1 PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    Oscillator.cpp
    Oscillator2.cpp
    Envelope.cpp
    Filter.cpp
    Filter2.cpp
    sliders/dirtyLookAndFeel1.cpp
    resources/pngBinaries.cpp)

target_compile_definitions(VagabondSynth1 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VagabondSynth1
    PRIVATE
        maximilian
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
