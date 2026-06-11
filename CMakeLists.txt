cmake_minimum_required(VERSION 3.22)
project(waekyuci VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(deps/JUCE)

set(WHISPER_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(deps/whisper.cpp)

juce_add_plugin(waekyuci
    COMPANY_NAME             "Smilegate"
    PLUGIN_MANUFACTURER_CODE Smgt
    PLUGIN_CODE              Wkci
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "waekyuci"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES          "Analyzer"
)

juce_generate_juce_header(waekyuci)

target_sources(waekyuci PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ModelManager.cpp
    Source/MarkerWriter.cpp
    Source/TranscriptionWorker.cpp
)

target_include_directories(waekyuci PRIVATE
    Source
    deps/whisper.cpp
)

target_compile_definitions(waekyuci PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(waekyuci PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    whisper
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

#==============================================================================
# Tests — console runner built on juce::UnitTest, registered with CTest
#==============================================================================
enable_testing()

juce_add_console_app(waekyuci_tests PRODUCT_NAME "waekyuci_tests")

juce_generate_juce_header(waekyuci_tests)

target_sources(waekyuci_tests PRIVATE
    Tests/TestMain.cpp
    Tests/RingBufferTest.cpp
    Tests/MarkerWriterTest.cpp
    Tests/PluginProcessorTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ModelManager.cpp
    Source/MarkerWriter.cpp
    Source/TranscriptionWorker.cpp
)

target_include_directories(waekyuci_tests PRIVATE
    Source
    deps/whisper.cpp
)

target_compile_definitions(waekyuci_tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_UNIT_TESTS=1
)

target_link_libraries(waekyuci_tests PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_gui_extra
    whisper
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

add_test(NAME waekyuci_tests COMMAND waekyuci_tests)
