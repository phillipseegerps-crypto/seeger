cmake_minimum_required(VERSION 3.25)

project(SiggisVougeoder VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statische MSVC-Runtime: VST3 laeuft ohne VC++-Redistributable auf dem Zielrechner.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

option(SW_BUILD_TESTS "Unit-Tests bauen" ON)
option(SW_BUILD_PLUGINS "Plugins (VST3/Standalone) bauen" ON)
set(SW_JUCE_PATH "" CACHE PATH "Optional: lokaler JUCE-Checkout statt FetchContent")

# JUCE 9.0.6 = neuester stabiler Tag (geprueft per git ls-remote am 2026-11-28)
set(SW_JUCE_TAG "9.0.6")

include(FetchContent)

if(SW_JUCE_PATH)
    add_subdirectory(${SW_JUCE_PATH} juce EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        ${SW_JUCE_TAG}
        GIT_SHALLOW    TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(juce)
endif()

set(SW_DSP_SOURCES src/dsp/VocoderEngine.cpp)
set(SW_SOURCES ${SW_DSP_SOURCES} src/Presets.cpp src/PluginProcessor.cpp src/PluginEditor.cpp
    src/gui/Lettering.cpp src/gui/Controls.cpp src/gui/PanelBackground.cpp src/gui/PresetBar.cpp src/gui/Patchbay.cpp)
set(SW_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

# ---------------------------------------------------------------- Plugins
# Zwei Plugins aus einem Code: Instrument (Traeger per MIDI) und Effekt (Traeger = eigene Spur).
function(sw_add_plugin target product code is_synth fx categories)
    juce_add_plugin(${target}
        PRODUCT_NAME                "${product}"
        COMPANY_NAME                "seeger"
        BUNDLE_ID                   "de.seeger.${target}"
        PLUGIN_MANUFACTURER_CODE    Seeg
        PLUGIN_CODE                 ${code}
        FORMATS                     VST3 Standalone
        IS_SYNTH                    ${is_synth}
        NEEDS_MIDI_INPUT            ${is_synth}
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        VST3_CATEGORIES             ${categories}
        COPY_PLUGIN_AFTER_BUILD     FALSE)
    target_sources(${target} PRIVATE ${SW_SOURCES})
    target_include_directories(${target} PRIVATE src)
    target_compile_definitions(${target} PUBLIC ${SW_DEFS} SW_FX_VARIANT=${fx})
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endfunction()

if(SW_BUILD_PLUGINS)
    sw_add_plugin(SiggisVougeoder   "Siggis Vougeoder"    SgSw TRUE  0 "Instrument;Synth")
    sw_add_plugin(SiggisVougeoderFX "Siggis Vougeoder FX" SgSf FALSE 1 "Fx;Filter")
endif()

# ---------------------------------------------------------------- Unit-Tests
if(SW_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.16.1
        GIT_SHALLOW    TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(Catch2)

    juce_add_console_app(SwTests PRODUCT_NAME "SwTests")
    target_sources(SwTests PRIVATE ${SW_SOURCES} tests/DspTests.cpp tests/ProcessorTests.cpp tests/ModTests.cpp)
    target_include_directories(SwTests PRIVATE src tests)
    target_compile_definitions(SwTests PRIVATE ${SW_DEFS} JUCE_STANDALONE_APPLICATION=1 SW_FX_VARIANT=0
        JucePlugin_Name="Siggis Vougeoder" JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(SwTests PRIVATE juce::juce_audio_utils juce::juce_dsp Catch2::Catch2WithMain
        juce::juce_recommended_config_flags)

    # Offscreen-Renderer fuer Panel-PNGs
    juce_add_console_app(SwRender PRODUCT_NAME "SwRender")
    target_sources(SwRender PRIVATE ${SW_SOURCES} tools/RenderPanel.cpp)
    target_include_directories(SwRender PRIVATE src)
    target_compile_definitions(SwRender PRIVATE ${SW_DEFS} JUCE_STANDALONE_APPLICATION=1 SW_FX_VARIANT=0
        JucePlugin_Name="Siggis Vougeoder" JucePlugin_VersionString="${PROJECT_VERSION}")
    target_link_libraries(SwRender PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)

    # Lasttest-Host: laedt die gebaute VST3 mehrfach wie eine DAW
    juce_add_console_app(SwLoadTest PRODUCT_NAME "SwLoadTest")
    target_sources(SwLoadTest PRIVATE tools/LoadTest.cpp)
    target_compile_definitions(SwLoadTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JUCE_PLUGINHOST_VST3=1)
    target_link_libraries(SwLoadTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)

    enable_testing()
    add_test(NAME SwTests COMMAND SwTests)
endif()
