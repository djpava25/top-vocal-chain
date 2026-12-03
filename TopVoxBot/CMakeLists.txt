# Top Vox Bot (AnalogHM) - proyecto independiente: se puede compilar solo desde esta carpeta.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release
#   cmake --build build --config Release
cmake_minimum_required(VERSION 3.22)
# Windows: runtime de C++ estatico (no depende de las DLL de Visual C++ que trae cada DAW; evita cierres en FL Studio)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(TopVoxBot VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

set(TVX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TVX_FORMATS AU)
endif()

juce_add_plugin(TopVoxBot
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.analoghm.topvoxbot"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvx1
    FORMATS                     ${TVX_FORMATS}
    PRODUCT_NAME                "Top Vox Bot"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx
    AU_MAIN_TYPE                kAudioUnitType_Effect
)

target_sources(TopVoxBot PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(TopVoxBot PRIVATE Source Source/DSP)
target_compile_definitions(TopVoxBot PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVoxBot
    PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
