cmake_minimum_required(VERSION 3.22)
project(pitchbind LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

add_subdirectory(extern/JUCE JUCE)

add_executable(pitchbind
        src/Main.cpp
        src/MainComponent.h
        src/MainComponent.cpp
        src/KeyMapper.h
        src/PitchDetector.h
        src/UserSettings.h
 )

target_link_libraries(pitchbind PRIVATE
        juce::juce_gui_extra
        juce::juce_gui_basics
        juce::juce_audio_utils
        juce::juce_audio_devices
        juce::juce_dsp
)

target_compile_definitions(pitchbind PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="pitchbind"
        JUCE_APPLICATION_VERSION_STRING="0.1"
)

if (WIN32)
    # embed the app icon into the .exe
    target_sources(pitchbind PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/res/windows/app.rc)

    target_link_libraries(pitchbind PRIVATE user32)
    set_target_properties(pitchbind PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
