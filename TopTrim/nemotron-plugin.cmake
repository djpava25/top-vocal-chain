# Top Trim: utilidad de nivel, ancho, fase y graves en mono (escrito por Nemotron, plan de Claude).
# Lo incluye el CMakeLists.txt raiz; las rutas son relativas a la raiz del repositorio.
juce_add_plugin(TopTrim
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.toptrim"
    PRODUCT_NAME                "Top Trim"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Ttr1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Tools
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopTrim PRIVATE
    TopTrim/Source/TopTrimProcessor.cpp
    TopTrim/Source/TopTrimEditor.cpp
)
target_include_directories(TopTrim PRIVATE TopTrim/Source)
target_compile_definitions(TopTrim PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopTrim
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
