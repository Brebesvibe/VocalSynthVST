cmake_minimum_required(VERSION 3.22)
project(VocalSynthVST VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VocalSynthVST
    COMPANY_NAME "VocalSynthStudio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Vss1
    PLUGIN_CODE Vs01
    FORMATS VST3 Standalone
    VST3_AUTO_MANIFEST FALSE
    PRODUCT_NAME "VocalSynthVST"
)

target_sources(VocalSynthVST
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/PianoRollComponent.cpp
        Source/PianoRollComponent.h
)

target_compile_definitions(VocalSynthVST
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(VocalSynthVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Link ONNX Runtime (Windows x64)
set(ONNXRUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime")
if(EXISTS "${ONNXRUNTIME_DIR}/include")
    target_include_directories(VocalSynthVST PRIVATE "${ONNXRUNTIME_DIR}/include")
    target_link_libraries(VocalSynthVST PRIVATE "${ONNXRUNTIME_DIR}/lib/onnxruntime.lib")
    target_compile_definitions(VocalSynthVST PRIVATE HAS_ONNXRUNTIME=1)
endif()

