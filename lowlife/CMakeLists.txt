cmake_minimum_required(VERSION 3.22)
project(Lowlife VERSION 1.2.1 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(LOWLIFE_INSTALL "Copy the plugin into your plugin folder after building" ON)
set(JUCE_PATH "" CACHE PATH "Existing JUCE checkout (downloaded when empty)")

if(JUCE_PATH)
  add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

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
    set(AAX_ARGS AAX_IDENTIFIER "com.crate.lowlife" AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)
endif()

juce_add_plugin(Lowlife
  PRODUCT_NAME "Lowlife"
  COMPANY_NAME "Crate"
  DESCRIPTION "Reese bass synth with a drawn Performer"
  BUNDLE_ID com.crate.lowlife
  PLUGIN_MANUFACTURER_CODE Crte
  PLUGIN_CODE Lowl
  FORMATS ${FORMATS} ${AAX_ARGS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${LOWLIFE_INSTALL})

juce_add_binary_data(LowlifeData SOURCES Assets/Outfit-Regular.ttf Assets/Outfit-Bold.ttf)
set_target_properties(LowlifeData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Lowlife PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(Lowlife PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(UNIX AND NOT APPLE)
  target_compile_definitions(Lowlife PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()
target_link_libraries(Lowlife
  PRIVATE LowlifeData juce::juce_audio_processors juce::juce_audio_formats
  PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)


option(LOWLIFE_TESTS "Build the checks" OFF)
if(LOWLIFE_TESTS)
  juce_add_console_app(LowlifeTests PRODUCT_NAME "LowlifeTests")
  target_sources(LowlifeTests PRIVATE Tests/Main.cpp Source/Plugin.cpp Source/Editor.cpp)
  target_compile_definitions(LowlifeTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
  target_link_libraries(LowlifeTests PRIVATE LowlifeData juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
