# Runs the real Source/Plugin.cpp headless, with fake MIDI ports, clock and audio. Linux, no AU, nothing installed.
# Stand-alone on purpose: the main CMakeLists.txt and the Mac workflow do not use it.
#   cmake -S Tests/Host -B "$tmp/host" -DJUCE_DIR=/path/to/JUCE-8.0.10 && cmake --build "$tmp/host"
# Point TG_SOURCE at another checkout's Source folder to trace an older version.
cmake_minimum_required(VERSION 3.22)
project(TGHost VERSION 1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(JUCE_DIR "" CACHE PATH "JUCE 8.0.10 checkout")
set(TG_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../../Source" CACHE PATH "TG Capture Source folder")
add_subdirectory(${JUCE_DIR} juce EXCLUDE_FROM_ALL)
juce_add_binary_data(HostData SOURCES ${TG_SOURCE}/Alloy.html ${TG_SOURCE}/defaults.json)
set(targets NotesTrace)
if(EXISTS ${TG_SOURCE}/ChordRun.h)
 list(APPEND targets ChordHost ClockHost)
endif()
foreach(name ${targets})
 juce_add_console_app(${name} NEEDS_WEB_BROWSER TRUE)
 target_sources(${name} PRIVATE ${name}.cpp)
 target_include_directories(${name} PRIVATE ${TG_SOURCE})
 target_compile_definitions(${name} PRIVATE JUCE_WEB_BROWSER=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
 target_link_libraries(${name} PRIVATE juce::juce_audio_utils juce::juce_gui_extra HostData)
endforeach()
