cmake_minimum_required(VERSION 3.22)
project(PetalBoard VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target")

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(PetalBoard
    PRODUCT_NAME "PetalBoard"
    COMPANY_NAME "PetalBoard"
    BUNDLE_ID    "com.petalboard.app"
)

juce_generate_juce_header(PetalBoard)

target_sources(PetalBoard PRIVATE
    src/Main.cpp
    src/MainComponent.cpp
    src/audio/EffectChain.cpp
    src/audio/ChainedAudioSource.cpp
    src/audio/AudioEngine.cpp
    src/audio/OfflineRenderer.cpp
    src/audio/effects/GainPedal.cpp
    src/audio/effects/DistortionPedal.cpp
)

target_include_directories(PetalBoard PRIVATE src)

target_compile_definitions(PetalBoard PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:PetalBoard,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:PetalBoard,JUCE_VERSION>"
)

target_link_libraries(PetalBoard PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# ---------- Tests ----------

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.5.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

juce_add_console_app(PetalBoardTests
    PRODUCT_NAME "PetalBoardTests"
)

juce_generate_juce_header(PetalBoardTests)

target_sources(PetalBoardTests PRIVATE
    tests/SmokeTest.cpp
    tests/audio/GainPedalTest.cpp
    tests/audio/EffectChainTest.cpp
    tests/audio/OfflineRendererTest.cpp
    src/audio/effects/GainPedal.cpp
    src/audio/EffectChain.cpp
    src/audio/ChainedAudioSource.cpp
    src/audio/OfflineRenderer.cpp
)

target_compile_definitions(PetalBoardTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
)

target_include_directories(PetalBoardTests PRIVATE src)

target_link_libraries(PetalBoardTests PRIVATE
    Catch2::Catch2WithMain
    juce::juce_dsp
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

include(CTest)
include(Catch)
catch_discover_tests(PetalBoardTests)
