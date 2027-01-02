# Crate Score: Crate's orchestra, classical library and piece builder as an instrument plug-in (VST3, and AU on the Mac)
cmake_minimum_required(VERSION 3.22)
project(CrateScore VERSION 2.2.1 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Where JUCE is")
option(SCORE_TESTS "Build the checks" OFF)
add_subdirectory("${JUCE_DIR}" JUCE)

set(FORMATS VST3)
if(APPLE)
    list(APPEND FORMATS AU)
endif()
# Pro Tools (AAX), on the Mac and Windows, only when AAX_SDK_PATH is a folder with Avid's AAX SDK in it. Without it, everything below is as it was
set(AAX_SDK_PATH "" CACHE PATH "Avid's AAX SDK, to build for Pro Tools as well")
set(AAX_ARGS)
if((APPLE OR WIN32) AND AAX_SDK_PATH AND EXISTS "${AAX_SDK_PATH}/Interfaces/AAX.h" AND EXISTS "${AAX_SDK_PATH}/Interfaces/ACF")
    juce_set_aax_sdk_path("${AAX_SDK_PATH}")
    list(APPEND FORMATS AAX)
    set(AAX_ARGS AAX_IDENTIFIER "com.crate.score" AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)
endif()

juce_add_plugin(CrateScore
    COMPANY_NAME "Crate"
    BUNDLE_ID "com.crate.score"
    PLUGIN_MANUFACTURER_CODE Crte
    PLUGIN_CODE Cscr
    FORMATS ${FORMATS} ${AAX_ARGS}
    PRODUCT_NAME "Crate Score"
    DESCRIPTION "Pick a score, play the chords, and a whole ensemble follows"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)
juce_generate_juce_header(CrateScore)
juce_add_binary_data(CrateScoreData SOURCES Assets/Inter-Regular.ttf Assets/Inter-SemiBold.ttf Assets/Sora-Bold.ttf Assets/scores.json Assets/instruments.json Assets/classical.json.gz Assets/live.json.gz)
set_target_properties(CrateScoreData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(CrateScore PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Widgets.cpp)
target_include_directories(CrateScore PUBLIC Source)
set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(UNIX AND NOT APPLE)
    # these only add extras on Linux; without them fewer system packages are needed to build
    list(APPEND DEFS JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
endif()
target_compile_definitions(CrateScore PUBLIC ${DEFS} JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=1)
target_link_libraries(CrateScore
    PRIVATE CrateScoreData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags)

if(SCORE_TESTS)
    juce_add_console_app(CrateScoreTests PRODUCT_NAME "CrateScoreTests")
    juce_generate_juce_header(CrateScoreTests)
    target_sources(CrateScoreTests PRIVATE Tests/Main.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Widgets.cpp)
    target_include_directories(CrateScoreTests PRIVATE Source)
    target_compile_definitions(CrateScoreTests PRIVATE ${DEFS} JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="Crate Score" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0)
    target_link_libraries(CrateScoreTests PRIVATE CrateScoreData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
    juce_add_console_app(CrateScoreExport PRODUCT_NAME "CrateScoreExport")
    juce_generate_juce_header(CrateScoreExport)
    target_sources(CrateScoreExport PRIVATE Tests/Export.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Widgets.cpp)
    target_include_directories(CrateScoreExport PRIVATE Source)
    target_compile_definitions(CrateScoreExport PRIVATE ${DEFS} JucePlugin_Name="Crate Score" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0)
    target_link_libraries(CrateScoreExport PRIVATE CrateScoreData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
