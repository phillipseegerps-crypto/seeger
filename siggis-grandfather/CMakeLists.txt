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

include(FetchContent)

if(SG_JUCE_PATH)
    add_subdirectory(${SG_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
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

set(SG_SOURCES
    src/dsp/SynthEngine.cpp
    src/Presets.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/gui/Lettering.cpp
    src/gui/Controls.cpp
    src/gui/PanelBackground.cpp
    src/gui/PresetBar.cpp
    src/gui/Patchbay.cpp)

target_sources(SiggisGrandfather PRIVATE ${SG_SOURCES})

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

# ---------------------------------------------------------------- Unit-Tests
if(SG_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.16.1
        GIT_SHALLOW    TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(Catch2)

    # Die Tests kompilieren die Plugin-Quellen selbst mit (wie Pamplejuce), damit auch
    # Processor, State und Presets ohne Host testbar sind.
    juce_add_console_app(SgTests PRODUCT_NAME "SgTests")
    target_sources(SgTests PRIVATE
        ${SG_SOURCES}
        tests/DspTests.cpp
        tests/ProcessorTests.cpp
        tests/ModTests.cpp
        tests/SeqTests.cpp
        tests/FxTests.cpp)
    target_include_directories(SgTests PRIVATE src tests)
    target_compile_definitions(SgTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="Siggis Grandfather"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(SgTests PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        Catch2::Catch2WithMain
        juce::juce_recommended_config_flags)

    # Offscreen-Renderer fuer Panel-PNGs
    juce_add_console_app(SgRender PRODUCT_NAME "SgRender")
    target_sources(SgRender PRIVATE ${SG_SOURCES} tools/RenderPanel.cpp)
    target_include_directories(SgRender PRIVATE src)
    target_compile_definitions(SgRender PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Name="Siggis Grandfather"
        JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(SgRender PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags)

    # Lasttest-Host: laedt die gebaute VST3 mehrfach wie eine DAW
    juce_add_console_app(SgLoadTest PRODUCT_NAME "SgLoadTest")
    target_sources(SgLoadTest PRIVATE tools/LoadTest.cpp)
    target_compile_definitions(SgLoadTest PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=1
        JUCE_PLUGINHOST_VST3=1)
    target_link_libraries(SgLoadTest PRIVATE
        juce::juce_audio_processors
        juce::juce_recommended_config_flags)

    # Kontroll-Plugin (nur Diagnose in der CI): gleiches JUCE, gleiche Flags, kein eigener Code
    option(SG_BUILD_CONTROL_PLUGIN "Minimales Kontroll-Plugin fuer CI-Diagnose bauen" OFF)
    if(SG_BUILD_CONTROL_PLUGIN)
        juce_add_plugin(SgControl
            PRODUCT_NAME "SgControl" COMPANY_NAME "seeger" PLUGIN_MANUFACTURER_CODE Seeg PLUGIN_CODE SgCt
            FORMATS VST3 IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument)
        target_sources(SgControl PRIVATE tools/control/ControlPlugin.cpp)
        target_compile_definitions(SgControl PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
        target_link_libraries(SgControl PRIVATE juce::juce_audio_utils
            PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
    endif()

    enable_testing()
    add_test(NAME SgTests COMMAND SgTests)
endif()
