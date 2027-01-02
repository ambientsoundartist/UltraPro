cmake_minimum_required(VERSION 3.22)
project(UltraProteusVST3 VERSION 1.2.10 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Point JUCE_DIR to a local JUCE checkout, or let FetchContent pull JUCE 8.
if(DEFINED ENV{JUCE_DIR} AND EXISTS "$ENV{JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("$ENV{JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce")
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(UltraProteusVST3
    COMPANY_NAME "OpenZPlane"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE OpZp
    PLUGIN_CODE Up94
    FORMATS VST3 Standalone
    PRODUCT_NAME "UltraProteus Z-Plane"
)

juce_add_binary_data(UltraProAssets
    SOURCES
        Source/Assets/collab_badge.png
)
set_target_properties(UltraProAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(UltraProteusVST3
    PRIVATE
        Source/DSP/FunctionGenerator.h
        Source/DSP/FunctionGenerator.cpp
        Source/DSP/DualEffects.h
        Source/DSP/LFO.h
        Source/DSP/ZPlaneFilter.h
        Source/DSP/ZPlaneFilter.cpp
        Source/DSP/ZPlaneCubeLibrary.h
        Source/DSP/ZPlaneFilterCatalog288.cpp
        Source/DSP/Envelopes.h
        Source/DSP/ModMatrix.h
        Source/DSP/SampleOscillator.h
        Source/DSP/MultiSample.h
        Source/DSP/ExbLoader.h
        Source/DSP/Voice.h
        Source/UltraProLookAndFeel.h
        Source/LiveScopes.h
        Source/PresetManager.h
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
)

target_compile_definitions(UltraProteusVST3
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(UltraProteusVST3
    PRIVATE
        UltraProAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
