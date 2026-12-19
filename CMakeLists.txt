cmake_minimum_required(VERSION 3.22)
project(TGCapture VERSION 0.2.6 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
enable_testing()
add_executable(TGTests Tests/Engine.cpp)
add_test(NAME playback COMMAND TGTests)
add_executable(RackTests Tests/Rack.cpp)
add_test(NAME rack COMMAND RackTests)
add_executable(SampleArchiveTests Tests/SampleArchive.cpp)
add_test(NAME sample_archive COMMAND SampleArchiveTests)
add_executable(ProjectStateTests Tests/ProjectState.cpp)
add_test(NAME project_state COMMAND ProjectStateTests)
add_executable(EditingTests Tests/Editing.cpp)
add_test(NAME editing COMMAND EditingTests)
add_executable(TraceTests Tests/InputTrace.cpp)
add_test(NAME input_trace COMMAND TraceTests)
option(ENGINE_ONLY "Build portable tests alone" OFF)
if(ENGINE_ONLY)
 return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.10 URL_HASH SHA256=a84149d99dbb7ac04c0fc9a87ef0e61155416d6e13e09ae34bc7e829e1f650fd)
FetchContent_MakeAvailable(JUCE)
juce_add_binary_data(AlloyData SOURCES Source/Alloy.html Source/defaults.json)
juce_add_plugin(TGCapture
 COMPANY_NAME "Twisted Genetics" BUNDLE_ID com.twistedgenetics.tgcapture
 PLUGIN_MANUFACTURER_CODE TwGe PLUGIN_CODE TgCj
 FORMATS AU PRODUCT_NAME "TG Capture"
 IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
 MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "Record a synth or other audio input in TG Capture.")
target_sources(TGCapture PRIVATE Source/Plugin.cpp)
target_compile_definitions(TGCapture PUBLIC JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TGCapture PRIVATE juce::juce_audio_utils juce::juce_gui_extra AlloyData)


