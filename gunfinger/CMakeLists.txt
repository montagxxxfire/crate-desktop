cmake_minimum_required(VERSION 3.22)
project(Gunfinger VERSION 1.0.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(GUNFINGER_INSTALL "Copy the plugin into your plugin folder after building" ON)
option(GUNFINGER_TESTS   "Build the tests" OFF)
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

juce_add_plugin(Gunfinger
  PRODUCT_NAME "Gunfinger"
  COMPANY_NAME "Crate"
  DESCRIPTION "Wavetable and FM stabs, growls and tear-out guns"
  BUNDLE_ID com.crate.gunfinger
  PLUGIN_MANUFACTURER_CODE Crte
  PLUGIN_CODE Gnfg
  FORMATS ${FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${GUNFINGER_INSTALL})

target_sources(Gunfinger PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(Gunfinger PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(UNIX AND NOT APPLE)
  target_compile_definitions(Gunfinger PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()
target_link_libraries(Gunfinger
  PRIVATE juce::juce_audio_processors
  PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(GUNFINGER_TESTS)
  add_executable(EngineTests Tests/render.cpp)

  juce_add_console_app(PluginTests)
  target_sources(PluginTests PRIVATE Tests/plugin.cpp Source/Plugin.cpp Source/Editor.cpp)
  target_compile_definitions(PluginTests PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
  target_link_libraries(PluginTests PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
