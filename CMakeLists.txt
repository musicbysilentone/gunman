cmake_minimum_required(VERSION 3.22)
cmake_policy(SET CMP0091 NEW)
project(GUNMAN VERSION 1.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no VC++ redistributable needed

option(GUNMAN_BUILD_PLUGIN "Build the VST3 plugin" ON)
option(GUNMAN_BUILD_TESTS  "Build the headless render test" ON)
set(GUNMAN_JUCE_DIR "" CACHE PATH "Use a local JUCE checkout instead of downloading it")
set(GUNMAN_UPDATE_REPO "musicbysilentone/gunman" CACHE STRING "GitHub owner/repo whose releases the plugin checks for updates")

# ---- JUCE ---------------------------------------------------------------------------------
if (GUNMAN_JUCE_DIR)
    add_subdirectory(${GUNMAN_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.10
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# ---- Fonts (OFL) embedded as binary data --------------------------------------------------
juce_add_binary_data(GunmanData SOURCES
    Resources/Fonts/pirataone_PirataOne-Regular.ttf
    Resources/Fonts/cinzel_Cinzel.ttf
    Resources/Fonts/jetbrainsmono_JetBrainsMono.ttf)
set_target_properties(GunmanData PROPERTIES POSITION_INDEPENDENT_CODE ON)

# ---- Plugin -------------------------------------------------------------------------------
if (GUNMAN_BUILD_PLUGIN)
    juce_add_plugin(GUNMAN
        COMPANY_NAME            "silenTone"
        COMPANY_WEBSITE         "https://github.com/musicbysilentone/gunman"
        BUNDLE_ID               "com.silentone.gunman"
        PLUGIN_MANUFACTURER_CODE Slnt
        PLUGIN_CODE             Gunm
        FORMATS                 VST3
        PRODUCT_NAME            "GUNMAN"
        IS_SYNTH                TRUE
        NEEDS_MIDI_INPUT        TRUE
        NEEDS_MIDI_OUTPUT       FALSE
        IS_MIDI_EFFECT          FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        VST3_CATEGORIES         Instrument Synth
        COPY_PLUGIN_AFTER_BUILD FALSE)

    target_sources(GUNMAN PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

    target_compile_definitions(GUNMAN PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        GUNMAN_UPDATE_REPO="${GUNMAN_UPDATE_REPO}")

    target_link_libraries(GUNMAN
        PRIVATE GunmanData juce::juce_audio_utils juce::juce_dsp
        PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
endif()

# ---- Headless render test -------------------------------------------------------------------
if (GUNMAN_BUILD_TESTS)
    juce_add_console_app(GunmanRenderTest PRODUCT_NAME "GunmanRenderTest")
    target_sources(GunmanRenderTest PRIVATE tools/RenderTest.cpp)
    target_compile_definitions(GunmanRenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(GunmanRenderTest PRIVATE juce::juce_audio_formats juce::juce_dsp juce::juce_gui_basics
                          PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# ---- Host test (loads the built VST3 like a DAW) – developer tool, off by default ------------
option(GUNMAN_BUILD_HOSTTEST "Build the VST3 host test" OFF)
if (GUNMAN_BUILD_HOSTTEST)
    juce_add_console_app(GunmanHostTest PRODUCT_NAME "GunmanHostTest")
    target_sources(GunmanHostTest PRIVATE tools/HostTest.cpp)
    target_compile_definitions(GunmanHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(GunmanHostTest PRIVATE juce::juce_audio_processors juce::juce_gui_basics
                          PUBLIC juce::juce_recommended_config_flags)
endif()
if (GUNMAN_BUILD_HOSTTEST AND GUNMAN_BUILD_PLUGIN)
    juce_add_gui_app(GunmanUITest PRODUCT_NAME "GunmanUITest")
    target_sources(GunmanUITest PRIVATE tools/UITest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(GunmanUITest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(GunmanUITest PRIVATE GunmanData juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()
