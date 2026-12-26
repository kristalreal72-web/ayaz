cmake_minimum_required(VERSION 3.22)
project(VokalZinciri VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Vokal
  PRODUCT_NAME "Vokal Zinciri" COMPANY_NAME "BenimStudyom"
  PLUGIN_MANUFACTURER_CODE Bnst PLUGIN_CODE Vkl1 FORMATS VST3)
target_sources(Vokal PRIVATE Plugin.cpp)
target_compile_definitions(Vokal PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Vokal PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags)
