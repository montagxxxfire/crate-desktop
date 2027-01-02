cmake_minimum_required(VERSION 3.22)
project(Updraft VERSION 1.0.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(UPDRAFT_INSTALL "Copy the plugin into your plugin folder after building" ON)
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

juce_add_plugin(Updraft
  PRODUCT_NAME "Updraft"
  COMPANY_NAME "Crate"
  DESCRIPTION "Risers, impacts, downers and whooshes you can drag straight into a song"
  BUNDLE_ID com.crate.updraft
  PLUGIN_MANUFACTURER_CODE Crte
  PLUGIN_CODE Updr
  FORMATS ${FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${UPDRAFT_INSTALL})

juce_add_binary_data(UpdraftData SOURCES Assets/Outfit-Regular.ttf Assets/Outfit-Bold.ttf)
set_target_properties(UpdraftData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Updraft PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_compile_definitions(Updraft PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(UNIX AND NOT APPLE)
  target_compile_definitions(Updraft PUBLIC JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
endif()
target_link_libraries(Updraft
  PRIVATE UpdraftData juce::juce_audio_processors juce::juce_audio_formats
  PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)


option(UPDRAFT_TESTS "Build the checks" OFF)
if(UPDRAFT_TESTS)
  juce_add_console_app(UpdraftTests PRODUCT_NAME "UpdraftTests")
  target_sources(UpdraftTests PRIVATE Tests/Main.cpp Source/Plugin.cpp Source/Editor.cpp)
  target_compile_definitions(UpdraftTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 UPDRAFT_TESTS=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
  target_link_libraries(UpdraftTests PRIVATE UpdraftData juce::juce_audio_processors juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()
