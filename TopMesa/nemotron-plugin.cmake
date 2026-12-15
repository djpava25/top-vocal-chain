# Top Mesa: EQ de consola de 3 bandas con filtro paso alto y saturacion (escrito por Nemotron, plan de Claude).
# Lo incluye el CMakeLists.txt raiz; las rutas son relativas a la raiz del repositorio.
juce_add_plugin(TopMesa
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topmesa"
    PRODUCT_NAME                "Top Mesa"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmz1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMesa PRIVATE
    TopMesa/Source/TopMesaProcessor.cpp
    TopMesa/Source/TopMesaEditor.cpp
)
target_include_directories(TopMesa PRIVATE TopMesa/Source)
target_compile_definitions(TopMesa PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMesa
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Pruebas de audio (cmake -DTVC_BUILD_TESTS=ON, objetivo TopMesaTest). Las corre el workflow de Nemotron.
if(TVC_BUILD_TESTS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/TopMesaTest.cpp")
    juce_add_console_app(TopMesaTest PRODUCT_NAME "TopMesaTest")
    target_sources(TopMesaTest PRIVATE tests/TopMesaTest.cpp TopMesa/Source/TopMesaProcessor.cpp TopMesa/Source/TopMesaEditor.cpp)
    target_include_directories(TopMesaTest PRIVATE TopMesa/Source)
    target_compile_definitions(TopMesaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Mesa")
    target_link_libraries(TopMesaTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
