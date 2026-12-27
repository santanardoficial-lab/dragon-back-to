cmake_minimum_required(VERSION 3.22)
project(DragonToBack VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)
endif()

# Usa -DJUCE_DIR=<carpeta de JUCE> para una copia local; si no, se descarga.
if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory("${JUCE_DIR}" juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                       GIT_TAG 8.0.18-security GIT_SHALLOW ON)
  FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(DragonToBack
  COMPANY_NAME "Dragon Audio"
  PRODUCT_NAME "Dragon To Back"
  PLUGIN_MANUFACTURER_CODE DrAu
  PLUGIN_CODE DgTb
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx Spatial
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  MICROPHONE_PERMISSION_ENABLED TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(DragonAssets SOURCES Resources/dragon.png Resources/titulo.png Resources/cola.png Resources/malla_izq.png Resources/malla_der.png)

target_sources(DragonToBack PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/PresetManager.cpp)
target_compile_definitions(DragonToBack PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(DragonToBack
  PRIVATE DragonAssets juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

add_executable(dsp_test Tests/dsp_test.cpp)
enable_testing()
add_test(NAME dsp COMMAND dsp_test)
