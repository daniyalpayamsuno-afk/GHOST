cmake_minimum_required(VERSION 3.22)
project(Ghost VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CTest)

add_executable(engine_tests Tests/engine_tests.cpp)
target_include_directories(engine_tests PRIVATE Source)
add_test(NAME engine COMMAND $<TARGET_FILE:engine_tests>)

option(GHOST_DSP_ONLY "Build only the portable engine tests" OFF)
if(GHOST_DSP_ONLY)
    return()
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(formats AU)
elseif(WIN32)
    set(formats VST3)
else()
    message(FATAL_ERROR "Use the DSP-only build on this platform")
endif()

juce_add_plugin(Ghost
    COMPANY_NAME "D.A PRODUCTION"
    BUNDLE_ID com.daproduction.ghost
    PLUGIN_MANUFACTURER_CODE DaPr
    PLUGIN_CODE GhAb
    PRODUCT_NAME "GHOST"
    FORMATS ${formats}
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Modulation
    COPY_PLUGIN_AFTER_BUILD FALSE
)

file(GLOB artwork CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.png")
juce_add_binary_data(AbsenceArt SOURCES ${artwork})

target_sources(Ghost PRIVATE Source/Plugin.cpp Source/Editor.cpp)
target_include_directories(Ghost PRIVATE Source)
target_compile_definitions(Ghost PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(Ghost PRIVATE
    AbsenceArt
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
)

juce_add_console_app(editor_capture PRODUCT_NAME editor_capture)
target_sources(editor_capture PRIVATE Tests/capture.cpp Source/Plugin.cpp Source/Editor.cpp)
target_include_directories(editor_capture PRIVATE Source)
target_compile_definitions(editor_capture PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(editor_capture PRIVATE
    AbsenceArt
    juce::juce_audio_utils
    juce::juce_recommended_config_flags
)
add_test(NAME editor_snapshots COMMAND $<TARGET_FILE:editor_capture> native-captures)
