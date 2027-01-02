# PocketKit: a drum machine plugin (VST3, and AU on the Mac) with a sound map and kick and snare designers.
# The drum engine, genres, Drum Rack export and colours are in Shared/. They came from the Crate Bridge, which no longer has a kit.
cmake_minimum_required(VERSION 3.22)
project(PocketKit VERSION 2.6.1 LANGUAGES C CXX)
if(APPLE)
    enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Where JUCE is")
option(POCKETKIT_TESTS "Build the checks" OFF)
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
    set(AAX_ARGS AAX_IDENTIFIER "com.crate.pocketkit" AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)
endif()

juce_add_plugin(PocketKit
    COMPANY_NAME "Crate"
    BUNDLE_ID "com.crate.pocketkit"
    PLUGIN_MANUFACTURER_CODE Crte
    PLUGIN_CODE Pktk
    FORMATS ${FORMATS} ${AAX_ARGS}
    PRODUCT_NAME "PocketKit"
    DESCRIPTION "Drum machine with a sound map, faces and a jungle break cutter"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)
juce_generate_juce_header(PocketKit)
juce_add_binary_data(PocketKitData SOURCES Assets/Inter-Regular.ttf Assets/Inter-SemiBold.ttf Assets/Sora-Bold.ttf)
set_target_properties(PocketKitData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(PocketKit PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Library.cpp Source/StudioKick.cpp Source/StudioSnare.cpp)
# Crate Kick and Crate Snare are built in. On your Mac their code comes along in Drums; in the repository it's next door
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Drums/Processor.cpp")
    set(DRUMS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Drums")
else()
    set(DRUMS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../drums/Source")
endif()
set(STUDIO_DEFS "DRUMS_PROCESSOR_H=\"${DRUMS_DIR}/Processor.h\"" "DRUMS_PROCESSOR_CPP=\"${DRUMS_DIR}/Processor.cpp\"" "DRUMS_EDITOR_CPP=\"${DRUMS_DIR}/Editor.cpp\"")
set_source_files_properties(Source/StudioKick.cpp Source/StudioSnare.cpp PROPERTIES COMPILE_DEFINITIONS "${STUDIO_DEFS}")
target_include_directories(PocketKit PUBLIC Source Shared)
target_compile_definitions(PocketKit PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(UNIX AND NOT APPLE)
    # these only add extras on Linux; without them fewer system packages are needed to build
    target_compile_definitions(PocketKit PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
endif()
target_link_libraries(PocketKit
    PRIVATE PocketKitData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags)

if(POCKETKIT_TESTS)
    juce_add_console_app(PocketKitTests PRODUCT_NAME "PocketKitTests")
    juce_generate_juce_header(PocketKitTests)
    target_sources(PocketKitTests PRIVATE Tests/Main.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Library.cpp Source/StudioKick.cpp Source/StudioSnare.cpp)
    target_include_directories(PocketKitTests PRIVATE Source Shared)
    target_compile_definitions(PocketKitTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0
        JucePlugin_Name="PocketKit" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0)
    target_link_libraries(PocketKitTests PRIVATE PocketKitData juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
