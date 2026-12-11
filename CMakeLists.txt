cmake_minimum_required(VERSION 3.25)

project(Hansoku VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
endif()

option(HANSOKU_BUILD_TESTS "Build the DSP test and the UI snapshot tool" ON)

include(cmake/Dependencies.cmake)

# Fonts embedded in the binary (SIL OFL 1.1, licences in resources/fonts).
juce_add_binary_data(HansokuResources
    NAMESPACE HansokuData
    HEADER_NAME HansokuData.h
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts/Outfit-300.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts/Outfit-500.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts/Outfit-700.ttf
        ${CMAKE_CURRENT_SOURCE_DIR}/resources/fonts/NotoSansJP-Black-Hansoku.ttf)
set_target_properties(HansokuResources PROPERTIES POSITION_INDEPENDENT_CODE ON)

# HansokuCore: every plugin / UI source, compiled into each consumer (plugin, snapshot tool)
# so each binary gets exactly one copy of the JUCE modules.
add_library(HansokuCore INTERFACE)
file(GLOB_RECURSE HANSOKU_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/plugin/*.cpp)
target_sources(HansokuCore INTERFACE ${HANSOKU_SOURCES})
target_include_directories(HansokuCore INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(HansokuCore INTERFACE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_SILENCE_XCODE_15_LINKER_WARNING=1
    HANSOKU_VERSION_STRING="${PROJECT_VERSION}")
target_link_libraries(HansokuCore INTERFACE
    HansokuResources
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_recommended_config_flags)

set(HANSOKU_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND HANSOKU_FORMATS AU)
endif()

juce_add_plugin(Hansoku
    PRODUCT_NAME "Hansoku"
    COMPANY_NAME "Kotoba Audio"
    BUNDLE_ID "com.kotobaaudio.hansoku"
    PLUGIN_MANUFACTURER_CODE Ktba
    PLUGIN_CODE Hnsk
    FORMATS ${HANSOKU_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE)

target_link_libraries(Hansoku PRIVATE
    HansokuCore
    juce::juce_recommended_warning_flags
    juce::juce_recommended_lto_flags)

if(HANSOKU_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
