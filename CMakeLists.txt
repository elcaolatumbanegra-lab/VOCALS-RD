cmake_minimum_required(VERSION 3.22)
project(VOCALS_RD VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estático en Windows: el usuario no necesita instalar el VC++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VOCALS_RD
    COMPANY_NAME "Flakito Gil Prod"
    PLUGIN_MANUFACTURER_CODE FgPr
    PLUGIN_CODE Vrd1
    FORMATS VST3 Standalone
    PRODUCT_NAME "VOCALS RD"
    VST3_CATEGORIES Fx
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VOCALS_RD PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PresetManager.cpp)

target_compile_definitions(VOCALS_RD PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VOCALS_RD
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Prueba numérica del motor de afinación (sin JUCE): ctest
enable_testing()
add_executable(pitch_test tests/pitch_test.cpp)
target_include_directories(pitch_test PRIVATE Source/DSP)
add_test(NAME pitch_engine COMMAND pitch_test)

# Prueba de integración del procesador completo (opcional): cmake --build build --target processor_test
juce_add_console_app(processor_test PRODUCT_NAME "processor_test")
target_sources(processor_test PRIVATE tests/processor_test.cpp
    Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PresetManager.cpp)
target_compile_definitions(processor_test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(processor_test PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
