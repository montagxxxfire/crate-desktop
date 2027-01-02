cmake_minimum_required(VERSION 3.22)
project(Longlight VERSION 2.0.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(LONGLIGHT_INSTALL "Copy the plugin into your plugin folder after building" ON)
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
    set(AAX_ARGS AAX_IDENTIFIER "com.crate.highlife" AAX_CATEGORY AAX_ePlugInCategory_SWGenerators)
endif()

juce_add_plugin(Longlight
  PRODUCT_NAME "Longlight"
  COMPANY_NAME "Crate"
  DESCRIPTION "Morphing pad synth for large, strange and beautiful atmospheres"
  BUNDLE_ID com.crate.highlife
  PLUGIN_MANUFACTURER_CODE Crte
  PLUGIN_CODE Hilf
  FORMATS ${FORMATS} ${AAX_ARGS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${LONGLIGHT_INSTALL})

juce_add_binary_data(LonglightData SOURCES Assets/Outfit-Regular.ttf Assets/Outfit-Bold.ttf)
set_target_properties(LonglightData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Longlight PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(Longlight PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(UNIX AND NOT APPLE)
  target_compile_definitions(Longlight PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()
target_link_libraries(Longlight
  PRIVATE LonglightData juce::juce_audio_processors juce::juce_audio_formats
  PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)


option(LONGLIGHT_TESTS "Build the checks" OFF)
if(LONGLIGHT_TESTS)
  juce_add_console_app(LonglightTests PRODUCT_NAME "LonglightTests")
  target_sources(LonglightTests PRIVATE Tests/Main.cpp Source/Plugin.cpp Source/Editor.cpp)
  target_compile_definitions(LonglightTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
  target_link_libraries(LonglightTests PRIVATE LonglightData juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
