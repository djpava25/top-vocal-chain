cmake_minimum_required(VERSION 3.22)

# macOS: compatible desde 10.13 (se compila Universal: Intel + Apple Silicon)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(TopVocalChain VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE: se descarga automaticamente (no hace falta instalar nada)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

# Formatos: VST3 en todas las plataformas, AU extra en macOS (Logic / GarageBand)
set(TVC_FORMATS VST3)
if(APPLE)
    list(APPEND TVC_FORMATS AU)
endif()

juce_add_plugin(TopVocalChain
    COMPANY_NAME                "TopVocal"
    COMPANY_WEBSITE             "https://github.com"
    BUNDLE_ID                   "com.topvocal.topvocalchain"
    PRODUCT_NAME                "Top Vocal Chain"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvc1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)

target_sources(TopVocalChain PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/ConsoleWidgets.cpp
)

target_include_directories(TopVocalChain PRIVATE Source)

target_compile_definitions(TopVocalChain PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(TopVocalChain
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_basics
        juce::juce_dsp
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# ---------------------------------------------------------------------------
# TOP TUNE: afinador en tiempo real (pitch, formant, MIDI, detector de tonalidad)
# ---------------------------------------------------------------------------
juce_add_plugin(TopTune
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.toptune"
    PRODUCT_NAME                "Top Tune"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Ttn1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Pitch Shift
    AU_MAIN_TYPE                kAudioUnitType_MusicEffect
)

target_sources(TopTune PRIVATE
    TopTune/Source/TopTuneProcessor.cpp
    TopTune/Source/TopTuneEditor.cpp
)
target_include_directories(TopTune PRIVATE Source TopTune/Source)
target_compile_definitions(TopTune PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopTune
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP SUMMING: sumador analogico estilo consola britanica (8816)
# ---------------------------------------------------------------------------
juce_add_plugin(TopSumming
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topsumming"
    PRODUCT_NAME                "Top Summing"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tsm1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Distortion
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopSumming PRIVATE
    TopSumming/Source/TopSummingProcessor.cpp
    TopSumming/Source/TopSummingEditor.cpp
    Source/UI/RackWidgets.cpp
)
target_include_directories(TopSumming PRIVATE Source TopSumming/Source)
target_compile_definitions(TopSumming PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopSumming
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP STRIP 737: channel strip de valvula (preamp + compresor optico + EQ 4 bandas)
# ---------------------------------------------------------------------------
juce_add_plugin(TopStrip
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topstrip737"
    PRODUCT_NAME                "Top Strip 737"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tst7
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopStrip PRIVATE
    TopStrip/Source/TopStripProcessor.cpp
    TopStrip/Source/TopStripEditor.cpp
    Source/UI/RackWidgets.cpp
)
target_include_directories(TopStrip PRIVATE Source TopStrip/Source)
target_compile_definitions(TopStrip PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopStrip
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP STRIP 737 V2: misma base que el 737 + respuesta medida con impulsos del hardware y panel afinado
# ---------------------------------------------------------------------------
juce_add_plugin(TopStrip2
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topstrip737v2"
    PRODUCT_NAME                "Top Strip 737 V2"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Ts72
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopStrip2 PRIVATE
    TopStrip2/Source/TopStrip2Processor.cpp
    TopStrip2/Source/TopStrip2Editor.cpp
)
target_include_directories(TopStrip2 PRIVATE Source TopStrip2/Source)
target_compile_definitions(TopStrip2 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopStrip2
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP STRIP 737 V3: base de la V2 + perillas animadas, VU retroiluminado, A/B, deshacer y barra premium
# ---------------------------------------------------------------------------
juce_add_plugin(TopStrip3
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topstrip737v3"
    PRODUCT_NAME                "Top Strip 737 V3"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Ts73
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopStrip3 PRIVATE
    TopStrip3/Source/TopStrip3Processor.cpp
    TopStrip3/Source/TopStrip3Editor.cpp
)
target_include_directories(TopStrip3 PRIVATE Source TopStrip3/Source)
target_compile_definitions(TopStrip3 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopStrip3
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP DRUMS: transient shaper + color + glue + asistente de mezcla con IA
# ---------------------------------------------------------------------------
juce_add_plugin(TopDrums
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topdrums"
    PRODUCT_NAME                "Top Drums"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tdr1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopDrums PRIVATE
    TopDrums/Source/TopDrumsProcessor.cpp
    TopDrums/Source/TopDrumsEditor.cpp
    Source/UI/RackWidgets.cpp
)
target_include_directories(TopDrums PRIVATE Source TopDrums/Source)
target_compile_definitions(TopDrums PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopDrums
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP BLUE COMP: compresor de color con armonicos de transformador
# ---------------------------------------------------------------------------
juce_add_plugin(TopComp
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topbluecomp"
    PRODUCT_NAME                "Top Blue Comp"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tbc1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopComp PRIVATE
    TopComp/Source/TopCompProcessor.cpp
    TopComp/Source/TopCompEditor.cpp
    Source/UI/RackWidgets.cpp
)
target_include_directories(TopComp PRIVATE Source TopComp/Source)
target_compile_definitions(TopComp PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopComp
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP CHOIR: genera coros (octavas y armonias) a partir de una voz
# ---------------------------------------------------------------------------
juce_add_plugin(TopChoir
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topchoir"
    PRODUCT_NAME                "Top Choir"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tch1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopChoir PRIVATE
    TopChoir/Source/TopChoirProcessor.cpp
    TopChoir/Source/ChoirEngine.cpp
    TopChoir/Source/TopChoirEditor.cpp
)
target_include_directories(TopChoir PRIVATE Source TopChoir/Source)
target_compile_definitions(TopChoir PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopChoir
    PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP VOICE MIDI: voz / tarareo / beatbox -> MIDI (notas, acordes, bend, CC, bateria)
# ---------------------------------------------------------------------------
juce_add_plugin(TopVoiceMidi
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topvoicemidi"
    PRODUCT_NAME                "Top Voice MIDI"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvm1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Analyzer
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopVoiceMidi PRIVATE
    TopVoiceMidi/Source/TopVoiceMidiProcessor.cpp
    TopVoiceMidi/Source/TopVoiceMidiEditor.cpp
)
target_include_directories(TopVoiceMidi PRIVATE Source TopVoiceMidi/Source)
target_compile_definitions(TopVoiceMidi PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVoiceMidi
    PRIVATE juce::juce_audio_processors juce::juce_audio_devices juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP NOTE EDITOR: editor de notas por blobs (tono, tiempo, vibrato, deriva, formantes, volumen)
# ---------------------------------------------------------------------------
juce_add_plugin(TopNoteEditor
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topnoteeditor"
    PRODUCT_NAME                "Top Note Editor"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tne1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Pitch Shift
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopNoteEditor PRIVATE
    TopNoteEditor/Source/NoteEngine.cpp
    TopNoteEditor/Source/TopNoteEditorProcessor.cpp
    TopNoteEditor/Source/TopNoteEditorEditor.cpp
)
target_include_directories(TopNoteEditor PRIVATE Source TopNoteEditor/Source)
target_compile_definitions(TopNoteEditor PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(TopNoteEditor
    PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP SMOOTH: supresor dinamico de resonancias (fase lineal o 0 ms)
# ---------------------------------------------------------------------------
juce_add_plugin(TopSmooth
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topsmooth"
    PRODUCT_NAME                "Top Smooth"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tsm1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopSmooth PRIVATE
    TopSmooth/Source/TopSmoothProcessor.cpp
    TopSmooth/Source/TopSmoothEditor.cpp
)
target_include_directories(TopSmooth PRIVATE Source TopSmooth/Source)
target_compile_definitions(TopSmooth PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopSmooth
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP MASTER: suite de mastering (13 modulos, asistente, loudness, referencia)
# ---------------------------------------------------------------------------
juce_add_plugin(TopMaster
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topmaster"
    PRODUCT_NAME                "Top Master"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tms1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Mastering
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMaster PRIVATE
    TopMaster/Source/TopMasterProcessor.cpp
    TopMaster/Source/TopMasterEditor.cpp
)
target_include_directories(TopMaster PRIVATE Source TopMaster/Source TopSmooth/Source)
target_compile_definitions(TopMaster PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1)
target_link_libraries(TopMaster
    PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP RACK: rack de 8 ranuras con 15 modulos, macros, dream strips y presets
# ---------------------------------------------------------------------------
juce_add_plugin(TopRack
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.toprack"
    PRODUCT_NAME                "Top Rack"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Trk1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopRack PRIVATE
    TopRack/Source/TopRackProcessor.cpp
    TopRack/Source/TopRackEditor.cpp
)
target_include_directories(TopRack PRIVATE Source TopRack/Source)
target_compile_definitions(TopRack PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopRack
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP CONSOLE B: canal de consola estilo serie 4000 B
# ---------------------------------------------------------------------------
juce_add_plugin(TopConsoleB
    VERSION                     2.1.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topconsoleb"
    PRODUCT_NAME                "Top Console B"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tcb1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopConsoleB PRIVATE
    TopConsoleB/Source/TopConsoleBProcessor.cpp
    TopConsoleB/Source/TopConsoleBEditor.cpp
)
target_include_directories(TopConsoleB PRIVATE Source TopConsoleB/Source)
target_compile_definitions(TopConsoleB PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopConsoleB
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP CONSOLE E: canal de consola ajustado con mediciones (plugin aparte; Top Console B 2.1 queda igual)
# ---------------------------------------------------------------------------
juce_add_plugin(TopConsoleE
    VERSION                     1.0.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topconsolee"
    PRODUCT_NAME                "Top Console E"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tce1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopConsoleE PRIVATE
    TopConsoleE/Source/TopConsoleEProcessor.cpp
    TopConsoleE/Source/TopConsoleEEditor.cpp
)
target_include_directories(TopConsoleE PRIVATE Source TopConsoleE/Source)
target_compile_definitions(TopConsoleE PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopConsoleE
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP TUNE 2: afinador ajustado con mediciones (plugin aparte; Top Tune queda igual)
# ---------------------------------------------------------------------------
juce_add_plugin(TopTune2
    VERSION                     1.0.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.toptune2"
    PRODUCT_NAME                "Top Tune 2"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tt2n
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Pitch Shift
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopTune2 PRIVATE
    TopTune2/Source/TopTune2Processor.cpp
    TopTune2/Source/TopTune2Editor.cpp
)
target_include_directories(TopTune2 PRIVATE Source TopTune2/Source)
target_compile_definitions(TopTune2 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopTune2
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP SUPERNOVA: saturador de 5 estilos con diseno espacial propio
# ---------------------------------------------------------------------------
juce_add_plugin(TopSupernova
    VERSION                     1.0.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topsupernova"
    PRODUCT_NAME                "Top Supernova"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tsnv
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Distortion
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopSupernova PRIVATE
    TopSupernova/Source/TopSupernovaProcessor.cpp
    TopSupernova/Source/TopSupernovaEditor.cpp
)
target_include_directories(TopSupernova PRIVATE TopSupernova/Source)
target_compile_definitions(TopSupernova PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopSupernova
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP EXPANSION: realzador de volumen con diseno espacial propio
# ---------------------------------------------------------------------------
juce_add_plugin(TopExpansion
    VERSION                     1.0.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topexpansion"
    PRODUCT_NAME                "Top Expansion"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Texp
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Mastering
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopExpansion PRIVATE
    TopExpansion/Source/TopExpansionProcessor.cpp
    TopExpansion/Source/TopExpansionEditor.cpp
)
target_include_directories(TopExpansion PRIVATE TopExpansion/Source)
target_compile_definitions(TopExpansion PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopExpansion
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP METER: medidor de sonoridad LUFS, True Peak, VU, goniometro y espectro
# ---------------------------------------------------------------------------
juce_add_plugin(TopMeter
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topmeter"
    PRODUCT_NAME                "Top Meter"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmt1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Analyzer
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMeter PRIVATE
    TopMeter/Source/TopMeterProcessor.cpp
    TopMeter/Source/TopMeterEditor.cpp
)
target_include_directories(TopMeter PRIVATE Source TopMeter/Source)
target_compile_definitions(TopMeter PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMeter
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP MINI CH: canal compacto (preamp, filtro 75 Hz, EQ 2 bandas, compresor de una perilla)
# ---------------------------------------------------------------------------
juce_add_plugin(TopMiniCH
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topminich"
    PRODUCT_NAME                "Top Mini CH"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmc1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMiniCH PRIVATE
    TopMiniCH/Source/TopMiniCHProcessor.cpp
    TopMiniCH/Source/TopMiniCHEditor.cpp
)
target_include_directories(TopMiniCH PRIVATE Source TopMiniCH/Source)
target_compile_definitions(TopMiniCH PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMiniCH
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP MIC COLLECTION: emulador de microfonos clasicos
# ---------------------------------------------------------------------------
juce_add_plugin(TopMic
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topmic"
    PRODUCT_NAME                "Top Mic Collection"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmi1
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
target_sources(TopMic PRIVATE
    TopMic/Source/TopMicProcessor.cpp
    TopMic/Source/TopMicEditor.cpp
)
target_include_directories(TopMic PRIVATE Source TopMic/Source)
target_compile_definitions(TopMic PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMic
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP LOCKER: coleccion virtual de microfonos con preamp y sala
# ---------------------------------------------------------------------------
juce_add_plugin(TopLocker
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.toplocker"
    PRODUCT_NAME                "Top Locker"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tlk1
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
target_sources(TopLocker PRIVATE
    TopLocker/Source/TopLockerProcessor.cpp
    TopLocker/Source/TopLockerEditor.cpp
    TopLocker/Source/MicArt.cpp
)
target_include_directories(TopLocker PRIVATE Source TopLocker/Source)
target_compile_definitions(TopLocker PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopLocker
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP EQ-1A: ecualizador pasivo a valvulas
# ---------------------------------------------------------------------------
juce_add_plugin(TopEQ
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topeq1a"
    PRODUCT_NAME                "Top EQ-1A"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Teq1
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
target_sources(TopEQ PRIVATE
    TopEQ/Source/TopEqProcessor.cpp
    TopEQ/Source/TopEqEditor.cpp
)
target_include_directories(TopEQ PRIVATE Source TopEQ/Source)
target_compile_definitions(TopEQ PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopEQ
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP 73: preamp + EQ clase A con transformadores (curvas medidas por impulso)
# ---------------------------------------------------------------------------
juce_add_plugin(Top73
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.top73"
    PRODUCT_NAME                "Top 73"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 T73p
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
target_sources(Top73 PRIVATE
    Top73/Source/Top73Processor.cpp
    Top73/Source/Top73Editor.cpp
)
target_include_directories(Top73 PRIVATE Source Top73/Source)
target_compile_definitions(Top73 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Top73
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP 73 V2: el Top 73 ajustado a una referencia medida (ganancia como el equipo, limpio hasta el recorte, EQ medido).
# Plugin aparte: el Top 73 original no cambia (los proyectos viejos suenan igual).
# ---------------------------------------------------------------------------
juce_add_plugin(Top73V2
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.top73v2"
    PRODUCT_NAME                "Top 73 V2"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 T73b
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
target_sources(Top73V2 PRIVATE
    Top73V2/Source/Top73Processor.cpp
    Top73V2/Source/Top73Editor.cpp
)
target_include_directories(Top73V2 PRIVATE Source Top73V2/Source)
target_compile_definitions(Top73V2 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Top73V2
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top VoxStrips (antes 6961P): canal de voz a valvulas (preamp + opto 3:1 + EQ pasivo + de-esser)
# ---------------------------------------------------------------------------
juce_add_plugin(P6961
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.p6961"
    PRODUCT_NAME                "Top VoxStrips"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 V961
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(P6961 PRIVATE
    P6961/Source/VbxProcessor.cpp
    P6961/Source/VbxEditor.cpp
)
target_include_directories(P6961 PRIVATE Source P6961/Source)
target_compile_definitions(P6961 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(P6961
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top 3A: nivelador optico de estado solido (celda T4 simulada, clase A + transformadores)
# ---------------------------------------------------------------------------
juce_add_plugin(Top3A
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.top3a"
    PRODUCT_NAME                "Top 3A"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 T3Ao
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(Top3A PRIVATE
    Top3A/Source/Top3AProcessor.cpp
    Top3A/Source/Top3AEditor.cpp
)
target_include_directories(Top3A PRIVATE Source Top3A/Source)
target_compile_definitions(Top3A PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Top3A
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top 76: limitador FET (estilo 1176LN) con lazo de realimentacion resuelto por muestra, a 4x
# ---------------------------------------------------------------------------
juce_add_plugin(Top76
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.top76"
    PRODUCT_NAME                "Top 76"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 T76f
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(Top76 PRIVATE
    Top76/Source/Top76Processor.cpp
    Top76/Source/Top76Editor.cpp
)
target_include_directories(Top76 PRIVATE Source Top76/Source Top3A/Source)
target_compile_definitions(Top76 PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Top76
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Furia: compresor VCA de 8 curvas con distorsion programable (panel rojo propio AnalogHM)
# ---------------------------------------------------------------------------
juce_add_plugin(TopFuria
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topfuria"
    PRODUCT_NAME                "Top Furia"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tfu8
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopFuria PRIVATE
    TopFuria/Source/TopFuriaProcessor.cpp
    TopFuria/Source/TopFuriaEditor.cpp
)
target_include_directories(TopFuria PRIVATE Source TopFuria/Source Top3A/Source)
target_compile_definitions(TopFuria PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopFuria
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Taller: preamp de valvula + compresor FET + EQ con piezas que se cambian por dentro (diseno propio AnalogHM)
# ---------------------------------------------------------------------------
juce_add_plugin(TopTaller
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.toptaller"
    PRODUCT_NAME                "Top Taller"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Ttl1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopTaller PRIVATE
    TopTaller/Source/TopTallerProcessor.cpp
    TopTaller/Source/TopTallerEditor.cpp
)
target_include_directories(TopTaller PRIVATE Source TopTaller/Source Top3A/Source)
target_compile_definitions(TopTaller PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopTaller
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Bus Bot: compresor VCA de bus estereo (robot propio AnalogHM)
# ---------------------------------------------------------------------------
juce_add_plugin(TopBusBot
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topbusbot"
    PRODUCT_NAME                "Top Bus Bot"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tbb1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopBusBot PRIVATE
    TopBusBot/Source/TopBusBotProcessor.cpp
    TopBusBot/Source/TopBusBotEditor.cpp
)
target_include_directories(TopBusBot PRIVATE Source TopBusBot/Source Top3A/Source)
target_compile_definitions(TopBusBot PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopBusBot
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Vox Bot: channel strip vocal de 4 modulos (proyecto del usuario corregido; tambien compila solo desde su carpeta)
# ---------------------------------------------------------------------------
juce_add_plugin(TopVoxBot
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.analoghm.topvoxbot"
    PRODUCT_NAME                "Top Vox Bot"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvx1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopVoxBot PRIVATE
    TopVoxBot/Source/PluginProcessor.cpp
    TopVoxBot/Source/PluginEditor.cpp
)
target_include_directories(TopVoxBot PRIVATE TopVoxBot/Source TopVoxBot/Source/DSP)
target_compile_definitions(TopVoxBot PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVoxBot
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Multibanda: compresor de 2/3/4 bandas (panel viejo propio de AnalogHM)
# ---------------------------------------------------------------------------
juce_add_plugin(TopMultibanda
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topmultibanda"
    PRODUCT_NAME                "Top Multibanda"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmb4
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMultibanda PRIVATE
    TopMultibanda/Source/TopMultibandaProcessor.cpp
    TopMultibanda/Source/TopMultibandaEditor.cpp
)
target_include_directories(TopMultibanda PRIVATE Source TopMultibanda/Source Top3A/Source)
target_compile_definitions(TopMultibanda PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMultibanda
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Mix Check: medidor para saber si la mezcla esta bien (sonoridad, picos, estereo, balance tonal, espectro, avisos)
# ---------------------------------------------------------------------------
juce_add_plugin(TopMixCheck
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topmixcheck"
    PRODUCT_NAME                "Top Mix Check"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tmc1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Analyzer
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopMixCheck PRIVATE
    TopMixCheck/Source/TopMixCheckProcessor.cpp
    TopMixCheck/Source/TopMixCheckEditor.cpp
)
target_include_directories(TopMixCheck PRIVATE Source TopMixCheck/Source TopMeter/Source Top3A/Source)
target_compile_definitions(TopMixCheck PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopMixCheck
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Vox Prime: cadena vocal completa (limpieza, grafica + pre, de-esser, pasiva, optico, doblador, limitador)
# ---------------------------------------------------------------------------
juce_add_plugin(TopVoxPrime
    VERSION                     1.0.0
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topvoxprime"
    PRODUCT_NAME                "Top Vox Prime"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvp1
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ Dynamics
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopVoxPrime PRIVATE
    TopVoxPrime/Source/TopVoxPrimeProcessor.cpp
    TopVoxPrime/Source/TopVoxPrimeEditor.cpp
)
target_include_directories(TopVoxPrime PRIVATE Source TopVoxPrime/Source Top3A/Source TopEQ/Source)
target_compile_definitions(TopVoxPrime PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVoxPrime
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Top Spectra EQ: EQ parametrico de 24 bandas con dinamica, dinamica espectral, fase lineal y caracter
# ---------------------------------------------------------------------------
juce_add_plugin(TopSpectra
    COMPANY_NAME                "AnalogHM"
    BUNDLE_ID                   "com.topvocal.topspectra"
    PRODUCT_NAME                "Top Spectra EQ"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 TSpq
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopSpectra PRIVATE
    TopSpectra/Source/SpqProcessor.cpp
    TopSpectra/Source/SpqEditor.cpp
)
target_include_directories(TopSpectra PRIVATE Source TopSpectra/Source)
target_compile_definitions(TopSpectra PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopSpectra
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP VOCAL CHAIN V2: mismo motor, interfaz oscura neon con macros de un clic
# ---------------------------------------------------------------------------
juce_add_plugin(TopVocalChainV2
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topvocalchainv2"
    PRODUCT_NAME                "Top Vocal Chain V2"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvc2
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopVocalChainV2 PRIVATE Source/PluginProcessor.cpp Source/V2/EditorV2.cpp)
target_include_directories(TopVocalChainV2 PRIVATE Source)
target_compile_definitions(TopVocalChainV2 PUBLIC
    TVC_V2=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVocalChainV2
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# TOP VOCAL CHAIN V3: modulos de color (Dynamics, Tone, Space, SFX) con paneles de detalle
# ---------------------------------------------------------------------------
juce_add_plugin(TopVocalChainV3
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topvocalchainv3"
    PRODUCT_NAME                "Top Vocal Galaxy"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tvc3
    FORMATS                     ${TVC_FORMATS}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
)
target_sources(TopVocalChainV3 PRIVATE Source/PluginProcessor.cpp Source/V3/EditorV3.cpp)
target_include_directories(TopVocalChainV3 PRIVATE Source)
target_compile_definitions(TopVocalChainV3 PUBLIC
    TVC_V3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopVocalChainV3
    PRIVATE juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Plugins escritos por Nemotron con el AnalogHM Plugin Builder (ramas nemotron/<Target>).
# Cada uno trae su propio <Target>/nemotron-plugin.cmake; en main no hay ninguno.
# ---------------------------------------------------------------------------
file(GLOB TVC_NEMOTRON_PLUGINS "${CMAKE_CURRENT_SOURCE_DIR}/*/nemotron-plugin.cmake")
foreach(tvc_np ${TVC_NEMOTRON_PLUGINS})
    include(${tvc_np})
endforeach()

# ---------------------------------------------------------------------------
# Prueba offline opcional:  cmake -DTVC_BUILD_TESTS=ON
# ---------------------------------------------------------------------------
option(TVC_BUILD_TESTS "Compilar prueba offline del DSP" OFF)
# ---------------------------------------------------------------------------
# TOP CAPSULA: gabinete de microfonos (quita el color de tu microfono y pone el de 8 clasicos)
# ---------------------------------------------------------------------------
juce_add_binary_data(TopCapsulaData HEADER_NAME TopCapsulaData.h NAMESPACE TopCapsulaData SOURCES
    TopCapsula/Resources/gabinete.jpg TopCapsula/Resources/luces.jpg TopCapsula/Resources/aguja.png TopCapsula/Resources/cursor.png
    TopCapsula/Resources/mic0.cap TopCapsula/Resources/mic1.cap TopCapsula/Resources/mic2.cap TopCapsula/Resources/mic3.cap
    TopCapsula/Resources/mic4.cap TopCapsula/Resources/mic5.cap TopCapsula/Resources/mic6.cap TopCapsula/Resources/mic7.cap
    TopCapsula/Resources/mic8.cap
    TopCapsula/Resources/CapsulaTitulo.ttf TopCapsula/Resources/CapsulaVersal.ttf
    TopCapsula/Resources/YsabeauOffice-SemiBold.ttf TopCapsula/Resources/YsabeauOffice-ExtraBold.ttf)
set_target_properties(TopCapsulaData PROPERTIES POSITION_INDEPENDENT_CODE ON)
juce_add_plugin(TopCapsula
    VERSION                     2.1.0
    COMPANY_NAME                "TopVocal"
    BUNDLE_ID                   "com.topvocal.topcapsula"
    PRODUCT_NAME                "Top Capsula"
    PLUGIN_MANUFACTURER_CODE    Tvoc
    PLUGIN_CODE                 Tcps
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
target_sources(TopCapsula PRIVATE
    TopCapsula/Source/TopCapsulaProcessor.cpp
    TopCapsula/Source/TopCapsulaEditor.cpp
    TopCapsula/Source/CapsulaArt.cpp
)
target_include_directories(TopCapsula PRIVATE TopCapsula/Source)
target_compile_definitions(TopCapsula PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TopCapsula
    PRIVATE TopCapsulaData juce::juce_audio_processors juce::juce_audio_basics juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Prueba de "quitar del mixer" (solo para GitHub Actions): carga un .vst3, abre y cierra la
# ventana, lo borra (descarga de la DLL) y avisa si se queda congelado.
# ---------------------------------------------------------------------------
option(TVC_PRUEBA_DESCARGA "Compilar la prueba de quitar plugins del mixer" OFF)
if(TVC_PRUEBA_DESCARGA)
    juce_add_console_app(PruebaDescarga PRODUCT_NAME "PruebaDescarga")
    target_sources(PruebaDescarga PRIVATE tests/PruebaDescarga.cpp)
    target_compile_definitions(PruebaDescarga PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(PruebaDescarga PRIVATE juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()

if(TVC_BUILD_TESTS)
    juce_add_console_app(TVCOfflineTest PRODUCT_NAME "TVCOfflineTest")
    target_sources(TVCOfflineTest PRIVATE tests/OfflineTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/UI/ConsoleWidgets.cpp)
    target_include_directories(TVCOfflineTest PRIVATE Source)
    target_compile_definitions(TVCOfflineTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Vocal Chain")
    target_link_libraries(TVCOfflineTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
                          juce::juce_recommended_config_flags)

    juce_add_console_app(TopTuneTest PRODUCT_NAME "TopTuneTest")
    target_sources(TopTuneTest PRIVATE tests/TopTuneTest.cpp TopTune/Source/TopTuneProcessor.cpp TopTune/Source/TopTuneEditor.cpp)
    target_include_directories(TopTuneTest PRIVATE Source TopTune/Source)
    target_compile_definitions(TopTuneTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Tune")
    target_link_libraries(TopTuneTest PRIVATE juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopSummingTest PRODUCT_NAME "TopSummingTest")
    target_sources(TopSummingTest PRIVATE tests/TopSummingTest.cpp TopSumming/Source/TopSummingProcessor.cpp
                   TopSumming/Source/TopSummingEditor.cpp Source/UI/RackWidgets.cpp)
    target_include_directories(TopSummingTest PRIVATE Source TopSumming/Source)
    target_compile_definitions(TopSummingTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Summing")
    target_link_libraries(TopSummingTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopStripTest PRODUCT_NAME "TopStripTest")
    target_sources(TopStripTest PRIVATE tests/TopStripTest.cpp TopStrip/Source/TopStripProcessor.cpp
                   TopStrip/Source/TopStripEditor.cpp Source/UI/RackWidgets.cpp)
    target_include_directories(TopStripTest PRIVATE Source TopStrip/Source)
    target_compile_definitions(TopStripTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Strip 737")
    target_link_libraries(TopStripTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopStrip2Test PRODUCT_NAME "TopStrip2Test")
    target_sources(TopStrip2Test PRIVATE tests/TopStrip2Test.cpp TopStrip2/Source/TopStrip2Processor.cpp TopStrip2/Source/TopStrip2Editor.cpp)
    target_include_directories(TopStrip2Test PRIVATE Source TopStrip2/Source)
    target_compile_definitions(TopStrip2Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Strip 737 V2")
    target_link_libraries(TopStrip2Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopStrip3Test PRODUCT_NAME "TopStrip3Test")
    target_sources(TopStrip3Test PRIVATE tests/TopStrip3Test.cpp TopStrip3/Source/TopStrip3Processor.cpp TopStrip3/Source/TopStrip3Editor.cpp)
    target_include_directories(TopStrip3Test PRIVATE Source TopStrip3/Source)
    target_compile_definitions(TopStrip3Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Strip 737 V3")
    target_link_libraries(TopStrip3Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopDrumsTest PRODUCT_NAME "TopDrumsTest")
    target_sources(TopDrumsTest PRIVATE tests/TopDrumsTest.cpp TopDrums/Source/TopDrumsProcessor.cpp
                   TopDrums/Source/TopDrumsEditor.cpp Source/UI/RackWidgets.cpp)
    target_include_directories(TopDrumsTest PRIVATE Source TopDrums/Source)
    target_compile_definitions(TopDrumsTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Drums")
    target_link_libraries(TopDrumsTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TVCV2Test PRODUCT_NAME "TVCV2Test")
    target_sources(TVCV2Test PRIVATE tests/V2Test.cpp Source/PluginProcessor.cpp Source/V2/EditorV2.cpp)
    target_include_directories(TVCV2Test PRIVATE Source)
    target_compile_definitions(TVCV2Test PRIVATE TVC_V2=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Vocal Chain V2")
    target_link_libraries(TVCV2Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TVCV3Test PRODUCT_NAME "TVCV3Test")
    target_sources(TVCV3Test PRIVATE tests/V3Test.cpp Source/PluginProcessor.cpp Source/V3/EditorV3.cpp)
    target_include_directories(TVCV3Test PRIVATE Source)
    target_compile_definitions(TVCV3Test PRIVATE TVC_V3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Vocal Galaxy")
    target_link_libraries(TVCV3Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopCompTest PRODUCT_NAME "TopCompTest")
    target_sources(TopCompTest PRIVATE tests/TopCompTest.cpp TopComp/Source/TopCompProcessor.cpp
                   TopComp/Source/TopCompEditor.cpp Source/UI/RackWidgets.cpp)
    target_include_directories(TopCompTest PRIVATE Source TopComp/Source)
    target_compile_definitions(TopCompTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Blue Comp")
    target_link_libraries(TopCompTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopChoirTest PRODUCT_NAME "TopChoirTest")
    target_sources(TopChoirTest PRIVATE tests/TopChoirTest.cpp TopChoir/Source/TopChoirProcessor.cpp
                   TopChoir/Source/TopChoirEditor.cpp TopChoir/Source/ChoirEngine.cpp)
    target_include_directories(TopChoirTest PRIVATE Source TopChoir/Source)
    target_compile_definitions(TopChoirTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Choir")
    target_link_libraries(TopChoirTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopVoiceMidiTest PRODUCT_NAME "TopVoiceMidiTest")
    target_sources(TopVoiceMidiTest PRIVATE tests/TopVoiceMidiTest.cpp TopVoiceMidi/Source/TopVoiceMidiProcessor.cpp
                   TopVoiceMidi/Source/TopVoiceMidiEditor.cpp)
    target_include_directories(TopVoiceMidiTest PRIVATE Source TopVoiceMidi/Source)
    target_compile_definitions(TopVoiceMidiTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ALSA=0 JUCE_JACK=0 JucePlugin_Name="Top Voice MIDI")
    target_link_libraries(TopVoiceMidiTest PRIVATE juce::juce_audio_processors juce::juce_audio_devices juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopNoteEditorTest PRODUCT_NAME "TopNoteEditorTest")
    target_sources(TopNoteEditorTest PRIVATE tests/TopNoteEditorTest.cpp TopNoteEditor/Source/NoteEngine.cpp
                   TopNoteEditor/Source/TopNoteEditorProcessor.cpp TopNoteEditor/Source/TopNoteEditorEditor.cpp)
    target_include_directories(TopNoteEditorTest PRIVATE Source TopNoteEditor/Source)
    target_compile_definitions(TopNoteEditorTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JucePlugin_Name="Top Note Editor")
    target_link_libraries(TopNoteEditorTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_gui_extra juce::juce_recommended_config_flags)
    juce_add_console_app(TopSmoothTest PRODUCT_NAME "TopSmoothTest")
    target_sources(TopSmoothTest PRIVATE tests/TopSmoothTest.cpp TopSmooth/Source/TopSmoothProcessor.cpp TopSmooth/Source/TopSmoothEditor.cpp)
    target_include_directories(TopSmoothTest PRIVATE Source TopSmooth/Source)
    target_compile_definitions(TopSmoothTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Smooth")
    target_link_libraries(TopSmoothTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopMasterTest PRODUCT_NAME "TopMasterTest")
    target_sources(TopMasterTest PRIVATE tests/TopMasterTest.cpp TopMaster/Source/TopMasterProcessor.cpp TopMaster/Source/TopMasterEditor.cpp)
    target_include_directories(TopMasterTest PRIVATE Source TopMaster/Source TopSmooth/Source)
    target_compile_definitions(TopMasterTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_USE_MP3AUDIOFORMAT=1 JucePlugin_Name="Top Master")
    target_link_libraries(TopMasterTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopRackTest PRODUCT_NAME "TopRackTest")
    target_sources(TopRackTest PRIVATE tests/TopRackTest.cpp TopRack/Source/TopRackProcessor.cpp TopRack/Source/TopRackEditor.cpp)
    target_include_directories(TopRackTest PRIVATE Source TopRack/Source)
    target_compile_definitions(TopRackTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Rack")
    target_link_libraries(TopRackTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopConsoleBTest PRODUCT_NAME "TopConsoleBTest")
    target_sources(TopConsoleBTest PRIVATE tests/TopConsoleBTest.cpp TopConsoleB/Source/TopConsoleBProcessor.cpp TopConsoleB/Source/TopConsoleBEditor.cpp)
    target_include_directories(TopConsoleBTest PRIVATE Source TopConsoleB/Source)
    target_compile_definitions(TopConsoleBTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Console B")
    target_link_libraries(TopConsoleBTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopConsoleETest PRODUCT_NAME "TopConsoleETest")
    target_sources(TopConsoleETest PRIVATE tests/TopConsoleETest.cpp TopConsoleE/Source/TopConsoleEProcessor.cpp TopConsoleE/Source/TopConsoleEEditor.cpp)
    target_include_directories(TopConsoleETest PRIVATE Source TopConsoleE/Source)
    target_compile_definitions(TopConsoleETest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Console E")
    target_link_libraries(TopConsoleETest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopTune2Test PRODUCT_NAME "TopTune2Test")
    target_sources(TopTune2Test PRIVATE tests/TopTune2Test.cpp TopTune2/Source/TopTune2Processor.cpp TopTune2/Source/TopTune2Editor.cpp)
    target_include_directories(TopTune2Test PRIVATE Source TopTune2/Source)
    target_compile_definitions(TopTune2Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Tune 2")
    target_link_libraries(TopTune2Test PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopSupernovaTest PRODUCT_NAME "TopSupernovaTest")
    target_sources(TopSupernovaTest PRIVATE tests/TopSupernovaTest.cpp TopSupernova/Source/TopSupernovaProcessor.cpp TopSupernova/Source/TopSupernovaEditor.cpp)
    target_include_directories(TopSupernovaTest PRIVATE TopSupernova/Source)
    target_compile_definitions(TopSupernovaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Supernova")
    target_link_libraries(TopSupernovaTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopExpansionTest PRODUCT_NAME "TopExpansionTest")
    target_sources(TopExpansionTest PRIVATE tests/TopExpansionTest.cpp TopExpansion/Source/TopExpansionProcessor.cpp TopExpansion/Source/TopExpansionEditor.cpp)
    target_include_directories(TopExpansionTest PRIVATE TopExpansion/Source)
    target_compile_definitions(TopExpansionTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Expansion")
    target_link_libraries(TopExpansionTest PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopMeterTest PRODUCT_NAME "TopMeterTest")
    target_sources(TopMeterTest PRIVATE tests/TopMeterTest.cpp TopMeter/Source/TopMeterProcessor.cpp TopMeter/Source/TopMeterEditor.cpp)
    target_include_directories(TopMeterTest PRIVATE Source TopMeter/Source)
    target_compile_definitions(TopMeterTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Meter")
    target_link_libraries(TopMeterTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopMiniCHTest PRODUCT_NAME "TopMiniCHTest")
    target_sources(TopMiniCHTest PRIVATE tests/TopMiniCHTest.cpp TopMiniCH/Source/TopMiniCHProcessor.cpp TopMiniCH/Source/TopMiniCHEditor.cpp)
    target_include_directories(TopMiniCHTest PRIVATE Source TopMiniCH/Source)
    target_compile_definitions(TopMiniCHTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Mini CH")
    target_link_libraries(TopMiniCHTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopMicTest PRODUCT_NAME "TopMicTest")
    target_sources(TopMicTest PRIVATE tests/TopMicTest.cpp TopMic/Source/TopMicProcessor.cpp TopMic/Source/TopMicEditor.cpp)
    target_include_directories(TopMicTest PRIVATE Source TopMic/Source)
    target_compile_definitions(TopMicTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Mic Collection")
    target_link_libraries(TopMicTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopLockerTest PRODUCT_NAME "TopLockerTest")
    target_sources(TopLockerTest PRIVATE tests/TopLockerTest.cpp TopLocker/Source/TopLockerProcessor.cpp TopLocker/Source/TopLockerEditor.cpp TopLocker/Source/MicArt.cpp)
    target_include_directories(TopLockerTest PRIVATE Source TopLocker/Source)
    target_compile_definitions(TopLockerTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Locker")
    target_link_libraries(TopLockerTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopEqTest PRODUCT_NAME "TopEqTest")
    target_sources(TopEqTest PRIVATE tests/TopEqTest.cpp TopEQ/Source/TopEqProcessor.cpp TopEQ/Source/TopEqEditor.cpp)
    target_include_directories(TopEqTest PRIVATE Source TopEQ/Source)
    target_compile_definitions(TopEqTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top EQ-1A")
    target_link_libraries(TopEqTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(Top73Test PRODUCT_NAME "Top73Test")
    target_sources(Top73Test PRIVATE tests/Top73Test.cpp Top73/Source/Top73Processor.cpp Top73/Source/Top73Editor.cpp)
    target_include_directories(Top73Test PRIVATE Source Top73/Source)
    target_compile_definitions(Top73Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top 73")
    target_link_libraries(Top73Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(Top73V2Test PRODUCT_NAME "Top73V2Test")
    target_sources(Top73V2Test PRIVATE tests/Top73V2Test.cpp Top73V2/Source/Top73Processor.cpp Top73V2/Source/Top73Editor.cpp)
    target_include_directories(Top73V2Test PRIVATE Source Top73V2/Source)
    target_compile_definitions(Top73V2Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top 73 V2")
    target_link_libraries(Top73V2Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(VbxTest PRODUCT_NAME "VbxTest")
    target_sources(VbxTest PRIVATE tests/VbxTest.cpp P6961/Source/VbxProcessor.cpp P6961/Source/VbxEditor.cpp)
    target_include_directories(VbxTest PRIVATE Source P6961/Source)
    target_compile_definitions(VbxTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top VoxStrips")
    target_link_libraries(VbxTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(Top3ATest PRODUCT_NAME "Top3ATest")
    target_sources(Top3ATest PRIVATE tests/Top3ATest.cpp Top3A/Source/Top3AProcessor.cpp Top3A/Source/Top3AEditor.cpp)
    target_include_directories(Top3ATest PRIVATE Source Top3A/Source)
    target_compile_definitions(Top3ATest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top 3A")
    target_link_libraries(Top3ATest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopFuriaTest PRODUCT_NAME "TopFuriaTest")
    target_sources(TopFuriaTest PRIVATE tests/TopFuriaTest.cpp TopFuria/Source/TopFuriaProcessor.cpp TopFuria/Source/TopFuriaEditor.cpp)
    target_include_directories(TopFuriaTest PRIVATE Source TopFuria/Source Top3A/Source)
    target_compile_definitions(TopFuriaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Furia")
    target_link_libraries(TopFuriaTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopTallerTest PRODUCT_NAME "TopTallerTest")
    target_sources(TopTallerTest PRIVATE tests/TopTallerTest.cpp TopTaller/Source/TopTallerProcessor.cpp TopTaller/Source/TopTallerEditor.cpp)
    target_include_directories(TopTallerTest PRIVATE Source TopTaller/Source Top3A/Source)
    target_compile_definitions(TopTallerTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Taller")
    target_link_libraries(TopTallerTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopBusBotTest PRODUCT_NAME "TopBusBotTest")
    target_sources(TopBusBotTest PRIVATE tests/TopBusBotTest.cpp TopBusBot/Source/TopBusBotProcessor.cpp TopBusBot/Source/TopBusBotEditor.cpp)
    target_include_directories(TopBusBotTest PRIVATE Source TopBusBot/Source Top3A/Source)
    target_compile_definitions(TopBusBotTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Bus Bot")
    target_link_libraries(TopBusBotTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopVoxBotTest PRODUCT_NAME "TopVoxBotTest")
    target_sources(TopVoxBotTest PRIVATE tests/TopVoxBotTest.cpp TopVoxBot/Source/PluginProcessor.cpp TopVoxBot/Source/PluginEditor.cpp)
    target_include_directories(TopVoxBotTest PRIVATE TopVoxBot/Source TopVoxBot/Source/DSP)
    target_compile_definitions(TopVoxBotTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Vox Bot")
    target_link_libraries(TopVoxBotTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopMultibandaTest PRODUCT_NAME "TopMultibandaTest")
    target_sources(TopMultibandaTest PRIVATE tests/TopMultibandaTest.cpp TopMultibanda/Source/TopMultibandaProcessor.cpp TopMultibanda/Source/TopMultibandaEditor.cpp)
    target_include_directories(TopMultibandaTest PRIVATE Source TopMultibanda/Source Top3A/Source)
    target_compile_definitions(TopMultibandaTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Multibanda")
    target_link_libraries(TopMultibandaTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopMixCheckTest PRODUCT_NAME "TopMixCheckTest")
    target_sources(TopMixCheckTest PRIVATE tests/TopMixCheckTest.cpp TopMixCheck/Source/TopMixCheckProcessor.cpp TopMixCheck/Source/TopMixCheckEditor.cpp)
    target_include_directories(TopMixCheckTest PRIVATE Source TopMixCheck/Source TopMeter/Source Top3A/Source)
    target_compile_definitions(TopMixCheckTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Mix Check")
    target_link_libraries(TopMixCheckTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(TopVoxPrimeTest PRODUCT_NAME "TopVoxPrimeTest")
    target_sources(TopVoxPrimeTest PRIVATE tests/TopVoxPrimeTest.cpp TopVoxPrime/Source/TopVoxPrimeProcessor.cpp TopVoxPrime/Source/TopVoxPrimeEditor.cpp)
    target_include_directories(TopVoxPrimeTest PRIVATE Source TopVoxPrime/Source Top3A/Source TopEQ/Source)
    target_compile_definitions(TopVoxPrimeTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Vox Prime")
    target_link_libraries(TopVoxPrimeTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)

    juce_add_console_app(Top76Test PRODUCT_NAME "Top76Test")
    target_sources(Top76Test PRIVATE tests/Top76Test.cpp Top76/Source/Top76Processor.cpp Top76/Source/Top76Editor.cpp)
    target_include_directories(Top76Test PRIVATE Source Top76/Source Top3A/Source)
    target_compile_definitions(Top76Test PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top 76")
    target_link_libraries(Top76Test PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopSpectraTest PRODUCT_NAME "TopSpectraTest")
    target_sources(TopSpectraTest PRIVATE tests/TopSpectraTest.cpp TopSpectra/Source/SpqProcessor.cpp TopSpectra/Source/SpqEditor.cpp)
    target_include_directories(TopSpectraTest PRIVATE Source TopSpectra/Source)
    target_compile_definitions(TopSpectraTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Spectra EQ")
    target_link_libraries(TopSpectraTest PRIVATE juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(TopCapsulaTest PRODUCT_NAME "TopCapsulaTest")
    target_sources(TopCapsulaTest PRIVATE tests/TopCapsulaTest.cpp TopCapsula/Source/TopCapsulaProcessor.cpp TopCapsula/Source/TopCapsulaEditor.cpp TopCapsula/Source/CapsulaArt.cpp)
    target_include_directories(TopCapsulaTest PRIVATE TopCapsula/Source)
    target_compile_definitions(TopCapsulaTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Top Capsula")
    target_link_libraries(TopCapsulaTest PRIVATE TopCapsulaData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
