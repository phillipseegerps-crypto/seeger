cmake_minimum_required(VERSION 3.25)

project(SiggisGrandfather VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statische MSVC-Runtime: VST3 laeuft ohne VC++-Redistributable auf dem Zielrechner.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(SG_BUILD_TESTS "Unit-Tests bauen" ON)
set(SG_JUCE_PATH "" CACHE PATH "Optional: lokaler JUCE-Checkout statt FetchContent")

# JUCE 9.0.6 = neuester stabiler Tag (geprueft per git ls-remote am 2026-11-28)
set(SG_JUCE_TAG "9.0.6")

if(SG_JUCE_PATH)
    add_subdirectory(${SG_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${SG_JUCE_TAG}
        GIT_SHALLOW    TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(SiggisGrandfather
    PRODUCT_NAME                "Siggis Grandfather"
    COMPANY_NAME                "seeger"
    BUNDLE_ID                   "de.seeger.siggisgrandfather"
    PLUGIN_MANUFACTURER_CODE    Seeg
    PLUGIN_CODE                 SgGf
    FORMATS                     VST3 Standalone
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Instrument Synth
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(SiggisGrandfather PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp)

target_include_directories(SiggisGrandfather PRIVATE src)

target_compile_definitions(SiggisGrandfather PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(SiggisGrandfather
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
