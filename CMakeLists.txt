cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS supported")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
# Windows: the C++ runtime goes inside the plug-in, so the PC needs no Visual C++ package. Must be set before JUCE.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Voculator VERSION 0.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(VOCULATOR_TESTS "Build the test programs" OFF)
if(MSVC)
    # No /arch: plain x64 (SSE2) runs on every 64-bit PC.
    add_compile_options(/utf-8 /bigobj /MP)
endif()

# Point JUCE_DIR_LOCAL at an existing checkout to skip the download.
set(JUCE_DIR_LOCAL "" CACHE PATH "Path to a JUCE checkout")
if(JUCE_DIR_LOCAL)
    add_subdirectory("${JUCE_DIR_LOCAL}" juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Voculator
    COMPANY_NAME "Qbot Audio"
    BUNDLE_ID com.qbotaudio.voculator
    PLUGIN_MANUFACTURER_CODE Qbta
    PLUGIN_CODE Vcl1
    FORMATS VST3 Standalone
    PRODUCT_NAME "VOCULATOR"
    VST3_CATEGORIES Fx Vocals
    NEEDS_MIDI_OUTPUT TRUE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "The standalone app needs an input to process."
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(VoculatorData SOURCES
    Assets/QbotVector-Regular.ttf
    Assets/QbotVector-Bold.ttf)

# RNNoise is plain C. names.h gives its functions private names: JUCE carries a copy of Opus with some of the same ones.
set(RNNOISE_C
    ThirdParty/rnnoise/celt_lpc.c
    ThirdParty/rnnoise/denoise.c
    ThirdParty/rnnoise/kiss_fft.c
    ThirdParty/rnnoise/pitch.c
    ThirdParty/rnnoise/rnn.c
    ThirdParty/rnnoise/rnn_data.c)
set(RNNOISE_NAMES "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/rnnoise/names.h")
if(MSVC)
    set_source_files_properties(${RNNOISE_C} PROPERTIES COMPILE_OPTIONS "/w;/D_USE_MATH_DEFINES;/D_CRT_SECURE_NO_WARNINGS;/FI${RNNOISE_NAMES}")
else()
    set_source_files_properties(${RNNOISE_C} PROPERTIES COMPILE_OPTIONS "-w;-fvisibility=hidden;-include;${RNNOISE_NAMES}")
endif()

target_sources(Voculator PRIVATE
    Source/Processor.cpp
    Source/Display.cpp
    Source/Scope.cpp
    Source/Panels.cpp
    Source/Pages.cpp
    Source/FxPage.cpp
    Source/VoicePage.cpp
    Source/CleanPage.cpp
    ${RNNOISE_C}
    Source/Editor.cpp)

target_include_directories(Voculator SYSTEM PUBLIC ThirdParty)

target_compile_definitions(Voculator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Voculator
    PRIVATE VoculatorData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

if(VOCULATOR_TESTS)
    juce_add_console_app(VoculatorTests PRODUCT_NAME "VoculatorTests")
    target_sources(VoculatorTests PRIVATE Tests/Tests.cpp)
    target_include_directories(VoculatorTests PRIVATE Source
        $<TARGET_PROPERTY:Voculator,INCLUDE_DIRECTORIES>)
    target_compile_definitions(VoculatorTests PRIVATE
        $<TARGET_PROPERTY:Voculator,COMPILE_DEFINITIONS>)
    target_link_libraries(VoculatorTests PRIVATE Voculator VoculatorData)
    juce_add_console_app(VoculatorHostTest PRODUCT_NAME "VoculatorHostTest")
    target_sources(VoculatorHostTest PRIVATE Tests/host_test.cpp)
    target_compile_definitions(VoculatorHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VoculatorHostTest PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)

    # The sound tests need no JUCE. Tests/run_tests.sh builds the same files by hand on a Mac.
    set(SOUND_TESTS make_voice fx_test tone_test voice_test voice_bench whisper_test clean_test)
    find_package(Threads REQUIRED)
    foreach(t ${SOUND_TESTS})
        add_executable(${t} Tests/${t}.cpp ${RNNOISE_C})
        target_include_directories(${t} PRIVATE Source)
        target_include_directories(${t} SYSTEM PRIVATE ThirdParty)
        target_link_libraries(${t} PRIVATE Threads::Threads)
        set_target_properties(${t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sound-tests")
    endforeach()
    add_custom_target(VoculatorSoundTests DEPENDS ${SOUND_TESTS})
    if(MSVC)
        foreach(t VoculatorTests VoculatorHostTest ${SOUND_TESTS})
            target_compile_definitions(${t} PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES NOMINMAX)
            target_link_options(${t} PRIVATE /STACK:8388608)      # as much as a Mac gives the main thread
        endforeach()
    endif()
endif()
