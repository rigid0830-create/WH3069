cmake_minimum_required(VERSION 3.22)
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()
project(WH3069 VERSION 1.1)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
if(APPLE)
  set(WH3069_FORMATS VST3 AU Standalone)
else()
  set(WH3069_FORMATS VST3 Standalone)
endif()
juce_add_plugin(WH3069
  COMPANY_NAME "White House Audio"
  PLUGIN_MANUFACTURER_CODE Whau
  PLUGIN_CODE Wh69
  FORMATS ${WH3069_FORMATS}
  PRODUCT_NAME "WH3069"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Fx Dynamics)
target_sources(WH3069 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
juce_add_binary_data(WH3069Data SOURCES Source/panel.png Source/logo.png Source/knob_blue_nopointer.png Source/toggle_up.png Source/toggle_down.png Source/meter_black.png Source/meter_black_off.png Source/jewel_red.png)
target_link_libraries(WH3069 PRIVATE WH3069Data)
target_compile_definitions(WH3069 PUBLIC WH3069_VERSION="${PROJECT_VERSION}" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(WH3069 PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(MINGW)
  # JUCE uses #pragma comment(lib,...) which MinGW ignores; link explicitly.
  target_link_libraries(WH3069 PRIVATE winmm shlwapi version ws2_32 wininet winhttp
    dwmapi dxgi d2d1 dwrite windowscodecs setupapi cfgmgr32 psapi bcrypt crypt32
    secur32 userenv powrprof propsys comctl32 comdlg32 ole32 oleaut32 uuid avrt
    dbghelp msimg32 gdi32 user32 kernel32 shell32 advapi32 imm32 oleacc
    uiautomationcore strmiids ksuser d3d11 dcomp sapi dxguid)
  target_link_options(WH3069 PRIVATE -static)
endif()
if(MINGW AND TARGET WH3069_VST3)
  target_link_options(WH3069_VST3 PRIVATE -static-libstdc++ -static-libgcc)
endif()
