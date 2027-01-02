# PocketKit inside Crate for Android: the plug-in's own source (../../pocketkit, unchanged)
# built as a library, with Shell.h fitting its window to a touch screen.
# On Linux this builds the shell's checks instead: cmake -S . -B build && cmake --build build
cmake_minimum_required(VERSION 3.22)
project(CratePocketKit VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(PK "${CMAKE_CURRENT_SOURCE_DIR}/../../pocketkit")

# The same JUCE as the plug-in: its build.sh names the version.
set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Where JUCE is")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE is missing. Run android/pocketkit/get-juce.sh first")
endif()
add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_binary_data(PocketKitData SOURCES "${PK}/Assets/Inter-Regular.ttf" "${PK}/Assets/Inter-SemiBold.ttf" "${PK}/Assets/Sora-Bold.ttf")
set_target_properties(PocketKitData PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(PK_SOURCES "${PK}/Source/PluginProcessor.cpp" "${PK}/Source/PluginEditor.cpp" "${PK}/Source/Library.cpp" "${PK}/Source/StudioKick.cpp" "${PK}/Source/StudioSnare.cpp")
set(DRUMS_DIR "${PK}/../drums/Source")      # Crate Kick and Crate Snare are built in
set_source_files_properties("${PK}/Source/StudioKick.cpp" "${PK}/Source/StudioSnare.cpp" PROPERTIES COMPILE_DEFINITIONS "DRUMS_PROCESSOR_H=\"${DRUMS_DIR}/Processor.h\";DRUMS_PROCESSOR_CPP=\"${DRUMS_DIR}/Processor.cpp\";DRUMS_EDITOR_CPP=\"${DRUMS_DIR}/Editor.cpp\"")
if(ANDROID)
    set(TARGET juce_jni)          # the name JUCE's own Java class loads
    juce_add_gui_app(${TARGET} PRODUCT_NAME "juce_jni" COMPANY_NAME "Crate" BUNDLE_ID "app.crate.pocketkit")
    set(MINE Jni.cpp)
else()
    set(TARGET ShellTest)
    juce_add_console_app(${TARGET} PRODUCT_NAME "ShellTest" COMPANY_NAME "Crate")
    set(MINE ShellTest.cpp)
    target_compile_definitions(${TARGET} PRIVATE JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_ALSA=0 JUCE_JACK=0)
endif()
juce_generate_juce_header(${TARGET})
target_sources(${TARGET} PRIVATE ${MINE} ${PK_SOURCES})
set_source_files_properties(${MINE} ${PK_SOURCES} PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/Touch.h")
target_include_directories(${TARGET} PRIVATE . "${PK}/Source" "${PK}/Shared")
target_compile_definitions(${TARGET} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JucePlugin_Name="PocketKit" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0)
target_link_libraries(${TARGET} PRIVATE PocketKitData juce::juce_audio_devices juce::juce_audio_processors juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics juce::juce_recommended_config_flags)
