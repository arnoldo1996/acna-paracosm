cmake_minimum_required(VERSION 3.22)

project(ACNA_PARACOSM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/external/JUCE/CMakeLists.txt")
    add_subdirectory(external/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# Shared, host-independent DSP / core code used by both the plugin and tests.
# ---------------------------------------------------------------------------
set(PARACOSM_SHARED_SOURCES
    Source/DSP/Wavetable.cpp
    Source/DSP/Envelope.cpp
    Source/Core/EventBus.cpp
    Source/Core/PitchBus.cpp
    Source/Core/AudioGraph.cpp
    Source/Core/RoutingTable.cpp
    Source/Core/StateManager.cpp
    Source/Core/PresetManager.cpp
    Source/Core/Voice.cpp
    Source/Core/VoiceManager.cpp
    Source/Engines/AbyssEngine.cpp
    Source/Engines/FractureEngine.cpp
    Source/Engines/MutantEngine.cpp
    Source/Engines/ParasiteEngine.cpp
    Source/Engines/VoidEngine.cpp
    Source/Subcore/SubVoice.cpp
    Source/Modulation/LFO.cpp
    Source/Modulation/MSEG.cpp
    Source/Modulation/RandomMod.cpp
    Source/Regenesis/Harvest.cpp
    Source/Regenesis/Dissect.cpp
    Source/Regenesis/Shard.cpp
    Source/Regenesis/Phantom.cpp
    Source/Regenesis/Rebirth.cpp
    Source/Regenesis/Reconstruct.cpp
)

set(PARACOSM_SHARED_HEADERS
    Source/Core/Constants.h
    Source/Core/EngineBase.h
    Source/Core/VoiceSettings.h
    Source/Core/EventBus.h
    Source/Core/PitchBus.h
    Source/Core/AudioGraph.h
    Source/Core/RoutingTable.h
    Source/Core/StateManager.h
    Source/Core/PresetManager.h
    Source/Core/Voice.h
    Source/Core/VoiceManager.h
    Source/DSP/Wavetable.h
    Source/DSP/Envelope.h
    Source/DSP/Svf.h
    Source/DSP/Smoothing.h
    Source/Engines/AbyssEngine.h
    Source/Engines/FractureEngine.h
    Source/Engines/MutantEngine.h
    Source/Engines/ParasiteEngine.h
    Source/Engines/VoidEngine.h
    Source/DSP/PolyBlep.h
    Source/Subcore/SubVoice.h
    Source/Modulation/LFO.h
    Source/Modulation/MSEG.h
    Source/Modulation/RandomMod.h
    Source/Regenesis/Harvest.h
    Source/Regenesis/Dissect.h
    Source/Regenesis/Shard.h
    Source/Regenesis/Phantom.h
    Source/Regenesis/Rebirth.h
    Source/Regenesis/Reconstruct.h
)

juce_add_plugin(ACNA_PARACOSM
    COMPANY_NAME "ACNA Audio"
    BUNDLE_ID "audio.acna.paracosm"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Acna
    PLUGIN_CODE AcPc
    PRODUCT_NAME "ACNA PARACOSM"
    DESCRIPTION "Hybrid synthesis, sampling, resynthesis and intelligent sub-bass"
    PLUGIN_CATEGORY "Instrument"
    VST3_CATEGORIES "Instrument"
    AU_MAIN_TYPE "kAudioUnitType_MusicDevice"
    FORMATS VST3 Standalone
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/acna-icon.png"
    )

target_sources(ACNA_PARACOSM PRIVATE
    ${PARACOSM_SHARED_SOURCES}
    ${PARACOSM_SHARED_HEADERS}
    Source/Plugin/ParameterIDs.h
    Source/Plugin/ParameterLayout.h
    Source/Plugin/ParameterLayout.cpp
    Source/Plugin/PluginProcessor.h
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.h
    Source/Plugin/PluginEditor.cpp
    Source/UI/ParacosmLookAndFeel.h
    Source/UI/ParacosmLookAndFeel.cpp
    Source/UI/Controls.h
    Source/UI/Controls.cpp
    Source/UI/Views.h
    Source/UI/Views.cpp
)

target_include_directories(ACNA_PARACOSM PRIVATE Source)

target_compile_definitions(ACNA_PARACOSM PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(ACNA_PARACOSM
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# Unit tests (console executable).
# ---------------------------------------------------------------------------
juce_add_console_app(ParacosmTests PRODUCT_NAME "ParacosmTests")

target_sources(ParacosmTests PRIVATE
    ${PARACOSM_SHARED_SOURCES}
    ${PARACOSM_SHARED_HEADERS}
    Source/Plugin/ParameterIDs.h
    Source/Plugin/ParameterLayout.h
    Source/Plugin/ParameterLayout.cpp
    Source/Plugin/PluginProcessor.h
    Source/Plugin/PluginProcessor.cpp
    Source/Plugin/PluginEditor.h
    Source/Plugin/PluginEditor.cpp
    Source/UI/ParacosmLookAndFeel.h
    Source/UI/ParacosmLookAndFeel.cpp
    Source/UI/Controls.h
    Source/UI/Controls.cpp
    Source/UI/Views.h
    Source/UI/Views.cpp
    Tests/TestMain.cpp
    Tests/TestHostProcessor.h
)

target_include_directories(ParacosmTests PRIVATE Source)

target_compile_definitions(ParacosmTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
)

target_link_libraries(ParacosmTests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
)

# ---------------------------------------------------------------------------
# Optional host-level VST3 load check. Builds after the plugin and copies the
# bundle next to the test executable.
# ---------------------------------------------------------------------------
juce_add_console_app(ParacosmPluginLoadTest PRODUCT_NAME "ParacosmPluginLoadTest")

target_sources(ParacosmPluginLoadTest PRIVATE Tests/PluginLoadMain.cpp)

target_compile_definitions(ParacosmPluginLoadTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_PLUGINHOST_VST3=1
)

target_link_libraries(ParacosmPluginLoadTest
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
)

add_dependencies(ParacosmPluginLoadTest ACNA_PARACOSM_VST3)

add_custom_command(TARGET ParacosmPluginLoadTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_BINARY_DIR}/ACNA_PARACOSM_artefacts/$<CONFIG>/VST3/ACNA PARACOSM.vst3"
        "$<TARGET_FILE_DIR:ParacosmPluginLoadTest>/ACNA PARACOSM.vst3"
    COMMENT "Copying ACNA PARACOSM.vst3 next to the load test"
)
